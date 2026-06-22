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

Atualizacao final antes de runtime:

```text
Foi adicionado CLD no fim do stub Stage0C, depois da restauracao/leitura de
RFLAGS e antes de restaurar RSP + jmp para o trampoline.
```

Motivo:

```text
O BSOD anterior caiu em nt!memcpy durante IofCompleteRequest. Antes de retornar
para codigo C/Windows, o Direction Flag precisa estar limpo. Mesmo que RFLAGS
seja restaurado, o stub agora executa CLD explicitamente para garantir DF=0
antes de qualquer codigo compiler-generated ou IO manager executar.
```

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

    cld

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
SHA256 final implantado: B8CA90391E42D7A3E9E242EEA62B9B402BC17FD853A698AA60E3725B33A8BCAE
APPEXHyper status final: STOPPED
Start type: DEMAND_START
Binary path: \??\C:\APPEXTest\appexhyper.sys
Runtime Stage0/Stage0A/Stage0B/Stage0C/SAFE/Test17/Stage1: NAO EXECUTADO
VMLAUNCH/VMRESUME nesta fase: NAO EXECUTADO
```

## Auditoria final pre-runtime

```text
CR8 salvo imediatamente antes de vmlaunch: OK
RFLAGS salvo imediatamente antes de vmlaunch: OK
Stage0C executa VMXOFF no stub: OK
Stage0C limpa CR4.VMXE no stub: OK
Stage0C restaura CR8 no stub: OK
Stage0C restaura RFLAGS no stub: OK
Stage0C executa CLD antes de retornar ao C: OK
Stage0C restaura RSP e salta para trampoline: OK
C pos-retorno Stage0C nao executa VMXOFF novamente: OK
C pos-retorno Stage0C nao limpa CR4.VMXE novamente: OK
C valida/corrige CR8 antes de completar IOCTL: OK
Stage0A bloqueado com STATUS_NOT_SUPPORTED: OK
Stage0B bloqueado com STATUS_NOT_SUPPORTED: OK
Runtime nesta fase: NAO EXECUTADO
```

## Runtime PASS

Execucao autorizada em 2026-06-22:

```text
Teste executado: build\native-backend\vmx_stage0c_restore_state_test.exe
Log salvo em: logs\stage0c_restore_state_20260622_131931.log
Exit code: 0
Sistema congelou: NAO
BSOD: NAO
Servico final: STOPPED
```

Resultado do IOCTL Stage0C:

```text
DeviceIoControl returned: TRUE
Bytes returned: 272
DriverStatus: 0x00000000
AppexVmlaunchSafeEnterAsm/VmlaunchStatus: 0x0
SafeExitSeen: 1
g_SafeStageMarker: 0xE1000001
g_SafeStageVmxoffStatus: 0x0
g_Stage0Breadcrumb final: 0xB000000E (BC_STAGE0_SAFE_TO_COMPLETE_IRP)
g_Stage0LastCpu: 0x12
g_Stage0LaunchStatus: 0x0
g_Stage0VmxoffStatus: 0x0
g_Stage0HostRip: 0xFFFFF800B55CAC74
g_Stage0HostRsp: 0xFFFF9F8A97285000
g_Stage0GuestRip: 0xFFFFF800B55CA9B0
g_Stage0GuestRsp: 0xFFFF9F8A8A9EF000
```

Estado CR8/RFLAGS:

```text
SavedCr8: 0x0
Cr8BeforeReturn: 0x0
Cr8AfterRestore: 0x0
CurrentCr8InC: 0x0
Cr8GuardFixed: 0x0
SavedRflags: 0x40282
RflagsBeforeRestore: 0x2
RflagsAfterRestore: 0x40282
Direction Flag after restore: limpo (DF bit 0x400 nao setado)
CLD executado no stub antes do retorno ao C: sim
```

Validacao:

```text
IOCTL retornou sucesso: PASS
g_SafeStageMarker == 0xE1000001: PASS
g_Stage0VmxoffStatus == 0: PASS
Cr8AfterRestore == SavedCr8: PASS
CurrentCr8InC == SavedCr8: PASS
Direction Flag limpo antes de retornar ao C: PASS
Breadcrumb final SAFE_TO_COMPLETE_IRP: PASS
Servico parou normalmente: PASS
```

Observacao:

```text
O resultado user-mode carrega o snapshot final dos breadcrumbs, nao um historico
de todos os valores intermediarios. A chegada ao valor final
BC_STAGE0_SAFE_TO_COMPLETE_IRP implica que o caminho passou pelo retorno ao C e
pela guarda final de CR8. Para uma auditoria de sequencia completa, adicionar
um buffer/ring de breadcrumbs em fase posterior.
```

Proximo passo:

```text
Nao implementar Stage1 ainda. A proxima fase recomendada e adicionar um
VMREAD minimo pos-retorno, fora do stub, para validar ExitReason de CPUID
sem reintroduzir leitura VMCS no caminho critico de VMEXIT.
```
