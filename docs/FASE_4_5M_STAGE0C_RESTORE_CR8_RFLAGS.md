# Fase 4.5M - Stage0C restaura CR8/RFLAGS

Data: 2026-06-22

## Contexto

Nao rodar nenhum teste destrutivo nesta fase.

Stage0B tambem gerou BSOD:

```text
Stop Code: IRQL_NOT_LESS_OR_EQUAL
What failed: ntoskrnl.exe
Bugcheck: 0xA
Arg2: 0xFF
Processo: vmx_stage0b_vm
Stack: nt!memcpy -> IopProcessBufferedIoCompletion -> IopCompleteRequest -> IofCompleteRequest -> appexhyper+0x234e
```

Isso indica que o driver voltou para o C/IO manager com estado host inconsistente apos VMEXIT/VMXOFF. O foco desta fase e CR8/IRQL e RFLAGS.

## Dump analisado

```text
Minidump copiado: C:\APPEXTest\crash_dumps\062226-9078-01.dmp
Analise cdb: C:\APPEXTest\crash_dumps\stage0b_cdb_analysis.txt
MEMORY.DMP: ausente
```

Resultado principal:

```text
IRQL_NOT_LESS_OR_EQUAL (a)
Arg1: 000000be5513fa50
Arg2: 00000000000000ff
Arg3: 0000000000000000
Arg4: fffff8071102cfd3
Faulting instruction: nt!memcpy+0x113
Modulo APPEX na stack: appexhyper.sys, appexhyper+0x234e
!irql: saved IRQL for processor 0xa -- 1 (APC_LEVEL)
```

Stack:

```text
nt!KeBugCheckEx
nt!KiBugCheckDispatch
nt!KiPageFault
nt!memcpy+0x113
nt!IopProcessBufferedIoCompletion+0x8c
nt!IopCompleteRequest+0x92
nt!KiDeliverApc
nt!KiExitDispatcher
nt!KeInsertQueueApc
nt!IopfCompleteRequest+0x44a
nt!IofCompleteRequest+0x17
appexhyper+0x234e
```

## Hipotese

`Arg2=0xFF` no bugcheck e critico porque indica um IRQL absurdamente alto no momento da falha. Mesmo que `!irql` tenha mostrado APC_LEVEL salvo pelo debugger, o bugcheck registrou `0xFF` como IRQL efetivo da referencia invalida.

Hipotese atual:

```text
VMEXIT/VMXOFF retorna ao C com CR8/IRQL e/ou RFLAGS corrompidos.
O driver entao completa o IOCTL e o IO manager chama memcpy em
IopProcessBufferedIoCompletion com estado de IRQL invalido.
```

## Stage0B bloqueado

`IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB` agora retorna `STATUS_NOT_SUPPORTED`:

```c
DbgPrint("APPEX: Stage0B disabled after IRQL_NOT_LESS_OR_EQUAL; use Stage0C with CR8/RFLAGS restore\n");
status = STATUS_NOT_SUPPORTED;
```

## Novo IOCTL Stage0C

```c
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x831, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

Stage0C usa:

```text
Guest code: AppexGuestCpuidCodeAsm (.text): CPUID; HLT; JMP
HOST_RIP: AppexVmexitStage0CRestoreStateStubAsm
```

## Save antes do VMLAUNCH

`AppexVmlaunchSafeEnterAsm` salva CR8/RFLAGS imediatamente antes de `vmlaunch`:

```asm
mov rax, cr8
mov QWORD PTR [g_VmlaunchSavedCr8], rax
pushfq
pop rax
mov QWORD PTR [g_VmlaunchSavedRflags], rax
mov rax, 0B000000Bh
mov QWORD PTR [g_Stage0Breadcrumb], rax

vmlaunch
```

## Stub Stage0C

`AppexVmexitStage0CRestoreStateStubAsm` nao faz VMREAD, nao chama C, nao faz DbgPrint e nao faz VMRESUME.

Resumo:

```asm
AppexVmexitStage0CRestoreStateStubAsm PROC
    mov rax, 0B0000006h
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    mov rax, 0E1000001h
    mov QWORD PTR [g_SafeStageMarker], rax

    vmxoff
    setz al
    setc dl
    movzx eax, al
    shl dl, 1
    or al, dl
    movzx eax, al
    mov QWORD PTR [g_SafeStageVmxoffStatus], rax
    mov QWORD PTR [g_Stage0VmxoffStatus], rax

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh
    and rax, rcx
    mov cr4, rax

    mov rax, cr8
    mov QWORD PTR [g_VmlaunchCr8BeforeReturn], rax
    mov rax, QWORD PTR [g_VmlaunchSavedCr8]
    mov cr8, rax
    mov rax, cr8
    mov QWORD PTR [g_VmlaunchCr8AfterRestore], rax

    pushfq
    pop rax
    mov QWORD PTR [g_VmlaunchRflagsBeforeRestore], rax
    mov rax, QWORD PTR [g_VmlaunchSavedRflags]
    push rax
    popfq
    pushfq
    pop rax
    mov QWORD PTR [g_VmlaunchRflagsAfterRestore], rax

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStage0CRestoreStateStubAsm ENDP
```

## Guarda CR8 antes de completar IOCTL

Antes de completar o IOCTL de launch, o driver verifica CR8:

```c
static VOID AppexGuardCr8BeforeComplete(PAPPEX_VMLAUNCH_RESULT Result)
{
    UINT64 savedCr8 = g_VmlaunchSavedCr8;
    UINT64 currentCr8 = __readcr8();

    Result->CurrentCr8InC = currentCr8;
    Result->Cr8GuardFixed = 0;

    if (currentCr8 != savedCr8) {
        __writecr8(savedCr8);
        Result->Cr8GuardFixed = 1;
        Result->CurrentCr8InC = __readcr8();
    }

    g_Stage0Breadcrumb = BC_STAGE0_SAFE_TO_COMPLETE_IRP;
}
```

Campos adicionados ao resultado:

```text
SavedCr8
Cr8BeforeReturn
Cr8AfterRestore
CurrentCr8InC
SavedRflags
RflagsBeforeRestore
RflagsAfterRestore
Cr8GuardFixed
```

## Novos breadcrumbs

```c
#define BC_STAGE0_CR8_SAVED            0xB000000B
#define BC_STAGE0_CR8_RESTORED         0xB000000C
#define BC_STAGE0_RFLAGS_RESTORED      0xB000000D
#define BC_STAGE0_SAFE_TO_COMPLETE_IRP 0xB000000E
```

## Arquivos alterados

| Arquivo | Alteracao |
|---------|-----------|
| `driver/appexhyper/inc/appexhyper.h` | Novo IOCTL Stage0C, novos breadcrumbs, campos CR8/RFLAGS no resultado, prototipo do stub Stage0C. |
| `driver/appexhyper/vmx_helpers.asm` | Save CR8/RFLAGS antes de `vmlaunch`; novo stub `AppexVmexitStage0CRestoreStateStubAsm`. |
| `driver/appexhyper/driver.c` | Globals CR8/RFLAGS, guarda CR8, Stage0B bloqueado, Stage0C no modo comum. |
| `tests/native-backend/vmx_stage0c_restore_state_test.cpp` | Novo teste Stage0C, nao executado nesta fase. |
| `docs/FASE_4_5L_STAGE0B_VMXOFF_IN_STUB.md` | Atualizada como Runtime BSOD. |
| `docs/FASE_4_5M_STAGE0C_RESTORE_CR8_RFLAGS.md` | Este documento. |

## Build, assinatura e deploy

```text
Driver build: OK
Driver build errors: 0
Driver build warnings: 0
Test build: OK
Testes compilados:
  build\native-backend\vmx_stage0_test.exe
  build\native-backend\vmx_stage0a_no_vmxoff_test.exe
  build\native-backend\vmx_stage0b_vmxoff_test.exe
  build\native-backend\vmx_stage0c_restore_state_test.exe
  build\native-backend\stage0_breadcrumb_read_test.exe
Assinatura: valida
Certificado: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
signtool verify /pa /v: OK
Deploy: C:\APPEXTest\appexhyper.sys
Tamanho implantado: 69000 bytes
SHA256 final implantado: E31F0812ED38F4864FDC1B0E8400FB2F0B12EBC6EB51144767AA59E7553C9B11
APPEXHyper status final: STOPPED
Start type: DEMAND_START
Binary path: \??\C:\APPEXTest\appexhyper.sys
Runtime Stage0/Stage0A/Stage0B/Stage0C/SAFE/Test17/Stage1: NAO EXECUTADO
VMLAUNCH/VMRESUME nesta fase: NAO EXECUTADO
```
