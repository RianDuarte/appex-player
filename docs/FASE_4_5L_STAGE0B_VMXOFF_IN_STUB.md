# Fase 4.5L - Stage0B: VMXOFF + CR4.VMXE clear no ASM stub

Data: 2026-06-22

## Motivo

Stage0A (Fase 4.5K) causou `IRQL_NOT_LESS_OR_EQUAL` (0x0A) com IRQL=0xFF. A analise do dump em WinDbg/cdb confirmou:

```
appexhyper+0x233b → nt!IofCompleteRequest+0x17 → ... → nt!memcpy+0x113 (page fault)
```

O IOCTL handler chamou `IoCompleteRequest` enquanto a CPU ainda estava em VMX root operation. O IO manager tentou copiar o buffer de saida para user-mode via `memcpy`, e o page fault handler (`KiPageFault`) detectou IRQL=0xFF (invalido, corrompido pela operacao VMX).

**Causa raiz:** O Stage0A propositalmente pulou o VMXOFF no stub, deixando a CPU em VMX root mode quando o codigo C executou apos o trampoline. Mesmo que `AppexAsmVmxoffStatus()` tenha executado `vmxoff` com sucesso, o estado de interrupcao (IRQL/CR8) ja estava corrompido.

## Solucao

Stage0B executa **VMXOFF + CR4.VMXE clear inteiramente no ASM stub**, antes que qualquer codigo C execute apos o VMEXIT.

## Diferenca entre Stage0 e Stage0B

Stage0 original (Fase 4.5G):

```text
CPUID -> VMEXIT -> AppexVmexitStage0StubAsm -> VMXOFF no stub -> trampoline -> C (CR4.VMXE clear)
```

Stage0B (esta fase):

```text
CPUID -> VMEXIT -> AppexVmexitStage0BVmxoffStubAsm -> VMXOFF + CR4.VMXE clear no stub -> trampoline -> C
```

A diferenca critica: Stage0B faz o CR4.VMXE clear tambem no ASM, eliminando qualquer janela onde C execute em VMX root.

## Novo IOCTL

```c
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x830, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

## Breadcrumbs

O Stage0B reusa os mesmos breadcrumbs do Stage0. A sequencia esperada e:

```text
BC_STAGE0_BEFORE_VMLAUNCH   (0xB0000005)
BC_STAGE0_AFTER_VMEXIT_STUB (0xB0000006)  — marcado pelo stub
BC_STAGE0_AFTER_VMXOFF      (0xB0000007)  — marcado apos VMXOFF + CR4.VMXE
BC_STAGE0_AFTER_TRAMPOLINE  (0xB0000008)  — marcado pelo AppexVmlaunchSafeAfterVmexit
BC_STAGE0_RETURN_TO_C       (0xB0000009)  — marcado pelo C apos cleanups
```

## Stub Stage0B

```asm
AppexVmexitStage0BVmxoffStubAsm PROC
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
    mov rcx, 0B0000007h
    mov QWORD PTR [g_Stage0Breadcrumb], rcx

    mov rax, cr4
    mov rcx, 0FFFFFFFFFFFFDFFFh  ; ~(1 << 13)
    and rax, rcx
    mov cr4, rax

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStage0BVmxoffStubAsm ENDP
```

O stub NÃO executa:

```text
VMREAD
call C
DbgPrint
VMRESUME
```

## C handler

```c
static NTSTATUS AppexVmLaunchStage0BVmxoffTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                PAPPEX_VMLAUNCH_RESULT Result)
{
    return AppexVmLaunchStage0ModeTest(DevExt,
                                       Result,
                                       (UINT64)AppexVmexitStage0BVmxoffStubAsm,
                                       FALSE,
                                       "STAGE0B_VMXOFF");
}
```

O uso de `NoVmxoffInStub=FALSE` faz com que o `AppexVmLaunchStage0Helper` trate Stage0B como o Stage0 original (stub fez VMXOFF). O `__writecr4(__readcr4() & ~CR4_VMXE)` no C sera um no-op porque CR4.VMXE ja foi limpo pelo stub.

## Stage0A bloqueado

```c
case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB:
    DbgPrint("APPEX: Stage0A disabled after IRQL_NOT_LESS_OR_EQUAL BSOD\n");
    status = STATUS_NOT_SUPPORTED;
    break;
```

O codigo do Stage0A permanece no driver para referencia historica, mas nunca executa.

## Arquivos alterados

| Arquivo | Alteracao |
|---------|-----------|
| `driver/appexhyper/inc/appexhyper.h` | Novo IOCTL `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB` (0x830), prototipo `AppexVmexitStage0BVmxoffStubAsm`. |
| `driver/appexhyper/vmx_helpers.asm` | Novo stub `AppexVmexitStage0BVmxoffStubAsm`. |
| `driver/appexhyper/driver.c` | `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB` bloqueado com `STATUS_NOT_SUPPORTED`. Novo case `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB`. Nova funcao `AppexVmLaunchStage0BVmxoffTest`. |
| `docs/FASE_4_5K_STAGE0A_NO_VMXOFF_IN_STUB.md` | Atualizado com resultados da analise WinDbg, descoberta da causa raiz, conclusao. |
| `docs/FASE_4_5L_STAGE0B_VMXOFF_IN_STUB.md` | Este documento. |

## Criterio de PASS do Stage0B

- O sistema nao congela.
- O IOCTL retorna.
- `g_SafeStageMarker == 0xE1000001`.
- `g_SafeStageVmxoffStatus == 0` (VMXOFF bem sucedido).
- `AppexVmlaunchSafeEnterAsm` retorna `0`.
- O servico para normalmente (sc stop APPEXHyper).

## Build, assinatura e deploy

```
Driver build: OK
Driver build errors: 0
Driver build warnings: 0
Assinatura: valida
Certificado: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
signtool verify /pa /v: OK
Deploy: C:\APPEXTest\appexhyper.sys
Tamanho implantado: 66560 bytes
SHA256 final implantado: 0A8B180B228B7D9DC39E92D405DBE7B22236D90AA2AD47CE363B09E82BA4B8F3
APPEXHyper status final: STOPPED
Start type: DEMAND_START
Binary path: \??\C:\APPEXTest\appexhyper.sys
Runtime Stage0B: NAO EXECUTADO
VMLAUNCH/VMRESUME nesta fase: NAO EXECUTADO
```

## Runtime BSOD

Status atualizado em 2026-06-22: **Runtime BSOD**.

Dump coletado:

```text
Origem: C:\Windows\Minidump\062226-9078-01.dmp
Copia: C:\APPEXTest\crash_dumps\062226-9078-01.dmp
Analise: C:\APPEXTest\crash_dumps\stage0b_cdb_analysis.txt
MEMORY.DMP: ausente
```

Resumo WinDbg/cdb:

```text
Bugcheck: IRQL_NOT_LESS_OR_EQUAL (0xA)
Arg1: 0x000000BE5513FA50 - endereco referenciado
Arg2: 0x00000000000000FF - IRQL reportado pelo bugcheck
Arg3: 0x0000000000000000 - leitura
Arg4: 0xFFFFF8071102CFD3 - nt!memcpy+0x113
Processo: vmx_stage0b_vm
Fault bucket: AV_appexhyper!unknown_function
Modulo APPEX na stack: appexhyper.sys, appexhyper+0x234e
!irql: debugger saved IRQL for processor 0xa -- 1 (APC_LEVEL)
```

Stack relevante:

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

Conclusao:

```text
O crash voltou a ocorrer durante a conclusao do IOCTL, no caminho
IofCompleteRequest/IopProcessBufferedIoCompletion/memcpy, com Arg2=0xFF.
Isso reforca a hipotese de retorno ao IO manager com estado host corrompido,
especialmente CR8/IRQL e/ou RFLAGS apos VMEXIT/VMXOFF.
```

Decisao:

```text
Stage0B foi desativado em runtime.
Novo caminho recomendado: Stage0C com restauracao explicita de CR8/RFLAGS no ASM.
```
