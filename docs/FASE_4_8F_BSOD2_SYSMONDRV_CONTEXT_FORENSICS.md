# Fase 4.8F-BSOD2 - SysmonDrv Crash and VMEXIT Context Forensics

## Objetivo

Investigar os BSODs ocorridos apos a fase 4.8F e corrigir o caminho de contexto do stub 4.8F sem reexecutar runtime destrutivo.

Regra aplicada nesta fase:

- `cpuid_emulation_basic_test.exe`: nao executado.
- IOCTL runtime `0x847`: nao executado com buffer valido.
- Runtimes 4.8D/4.8E: nao executados.
- Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17: nao executados.
- Apenas coleta, analise, correcao estatica, build/sign/deploy e audit no-runtime.

## Dumps Coletados

Diretorio: `C:\APPEXTest\crash_dumps\`

Mais recentes:

```text
062226-8937-01.dmp    2026-06-22 22:07:16    3,355,478 bytes
062226-8875-01.dmp    2026-06-22 21:49:54    4,812,290 bytes
```

Analises geradas:

```text
C:\APPEXTest\crash_dumps\062226-8937-01_48f_bsod2_analysis.txt
C:\APPEXTest\crash_dumps\062226-8875-01_48f_bsod2_analysis.txt
C:\APPEXTest\crash_dumps\system_events_after_48f_bsod2_recent.txt
```

## Eventos do Windows

Eventos relevantes próximos aos crashes:

```text
2026-06-22 21:49:49Z  Kernel-Power 41
2026-06-22 21:49:56Z  WER-SystemErrorReporting 1001
2026-06-22 21:49:57Z  EventLog 6008

2026-06-22 22:07:11Z  Kernel-Power 41
2026-06-22 22:07:18Z  WER-SystemErrorReporting 1001
2026-06-22 22:07:19Z  EventLog 6008
```

Servicos:

```text
APPEXHyper: STOPPED, DEMAND_START, \??\C:\APPEXTest\appexhyper.sys
SysmonDrv: RUNNING, BOOT_START, \SystemRoot\SysmonDrv.sys
```

## WinDbg - Dump 062226-8937-01.dmp

Bugcheck:

```text
SYSTEM_THREAD_EXCEPTION_NOT_HANDLED (7e)
Arg1 = FFFFFFFFC0000005
Arg2 = FFFFF803640D6879
Arg3 = FFFFA00B5F5BEDE8
Arg4 = FFFFA00B5F5BE600
Failure.Bucket = AV_SysmonDrv!unknown_function
PROCESS_NAME = System
```

Exception:

```text
ExceptionAddress = SysmonDrv+0x6879
ExceptionCode = c0000005
Access type = read
Read address = 0x0
```

Register/context excerpt:

```text
rax=ffffa00b5f5bf1e8 rbx=0000000000000000 rcx=0000000000000012
rdx=ffffa00b5f5bf5b0 rsi=0000000000000000 rdi=ffffa00b5f5bf1a8
rip=fffff803640d6879 rsp=ffffa00b5f5bf020 rbp=ffffa00b5f5bf0e9
r8=0000000000000004  r9=ffffa00b5f5bf1a8 r10=0000000000000000
r11=ffff8e0d75c341c0 r12=ffffa00b5f5bf5d0 r13=ffffa00b5f5bf5c8
r14=00000000ffffffff r15=ffff8e0d83283600
```

Faulting instruction:

```text
SysmonDrv+0x6879:
mov rcx, qword ptr [rbx]
rbx = 0
```

Stack:

```text
SysmonDrv+0x6879
0xffffa00b`5f5bf0ff
```

IRQL:

```text
LOW_LEVEL
```

Module:

```text
SysmonDrv.sys
Base = fffff803`640d0000
End  = fffff803`640fe000
Offset = 0x6879
Timestamp = Tue Feb 13 09:11:05 2024
```

`appexhyper` did not appear in the minidump loaded module output/stack for this dump.

## WinDbg - Dump 062226-8875-01.dmp

Bugcheck:

```text
IRQL_NOT_LESS_OR_EQUAL (a)
Arg1 = 00007fffffff0000
Arg2 = 0000000000000002
Arg3 = 0000000000000000
Arg4 = fffff800482b1199
Failure.Bucket = AV_nt!RtlpxVirtualUnwind
PROCESS_NAME = csrss.exe
```

Stack:

```text
nt!KeBugCheckEx
nt!KiBugCheckDispatch+0x69
nt!KiPageFault+0x474
```

IRQL:

```text
DISPATCH_LEVEL
```

Interpretation:

- Fault occurred while unwinding or processing a kernel context.
- Read address `0x00007fffffff0000` is suspicious for a corrupted or invalid stack/context pointer.
- `appexhyper` did not appear in the stack, but the failure pattern is compatible with delayed context corruption.

## Suspeita Principal

Nao culpar `SysmonDrv.sys` como causa raiz neste momento. O dump mais recente mostra `SysmonDrv` dereferenciando `rbx = 0`, mas isso pode ser consequencia de corrupcao anterior.

A auditoria do stub 4.8F encontrou risco real:

- O stub 4.8F usava registradores nonvolatile/sensíveis (`RBX`, `R12`, `R15`) como scratch ou guest output.
- O stub nao tinha um contexto unico e explicito com todos os GPRs guest.
- Antes do `VMRESUME`, apenas `RAX/RBX/RCX/RDX` eram preparados como saida CPUID; os demais GPRs guest podiam ser clobberados por leituras VMCS e temporarios.
- O retorno host depende do trampoline `AppexVmlaunchSafeEnterAsm`, que salva/restaura nonvolatile antes/depois do VMLAUNCH; por isso o stub precisa separar claramente contexto guest de contexto host.

## Correcao Aplicada

Foi criada estrutura explicita:

```c
typedef struct _APPEX_48F_VMEXIT_CONTEXT {
    UINT64 Rax;
    UINT64 Rcx;
    UINT64 Rdx;
    UINT64 Rbx;
    UINT64 Rsp;
    UINT64 Rbp;
    UINT64 Rsi;
    UINT64 Rdi;
    UINT64 R8;
    UINT64 R9;
    UINT64 R10;
    UINT64 R11;
    UINT64 R12;
    UINT64 R13;
    UINT64 R14;
    UINT64 R15;
    UINT64 Rflags;
} APPEX_48F_VMEXIT_CONTEXT;
```

Mudancas no stub `Appex48fCpuidEmulationBasicStub`:

- Salva todos os GPRs guest imediatamente no VMEXIT.
- Salva `GUEST_RSP` e `GUEST_RFLAGS` via VMREAD no contexto.
- Mantem saida CPUID somente em `RAX/RBX/RCX/RDX`.
- Antes do `VMRESUME`, restaura os GPRs guest que CPUID nao deve alterar: `RBP/RSI/RDI/R8-R15`.
- Nao restaura guest GPRs no caminho de cleanup host.
- Nao chama C dentro do stub.
- Continua retornando ao Windows pelo trampoline, que restaura `RSP`, nonvolatile host, CR8, RFLAGS e executa `cld`.

Comparacao com projetos maduros:

- HyperPlatform/SimpleVisor/hvpp/AEHD separam contexto guest e estado host.
- Stubs de VMEXIT nao devem misturar guest GPRs com retorno host.
- Chamadas C, quando existirem, precisam respeitar shadow space e alinhamento; o stub 4.8F corrigido nao chama C, entao `ShadowSpaceRequired = 0`.

## Audit No-Runtime

Novo IOCTL seguro:

```text
IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME = 0x849
```

Teste:

```text
C:\APPEXTest\vmexit_stub_context_audit_no_runtime_test.exe
```

Logs:

```text
C:\APPEXTest\logs\48f_bsod2_context_audit_sequence_20260623_200740.log
C:\APPEXTest\logs\48f_bsod2_ioctl_buffer_audit_20260623_200740.log
C:\APPEXTest\logs\48f_bsod2_vmexit_context_audit_0x849_20260623_200740.log
```

Resultado:

```text
Runtime = 0
VMXON = 0
VMLAUNCH = 0
VMRESUME = 0
ContextSize = 136
Offsets:
RAX=0 RCX=8 RDX=16 RBX=24 RSP=32 RBP=40 RSI=48 RDI=56
R8=64 R9=72 R10=80 R11=88 R12=96 R13=104 R14=112 R15=120 RFLAGS=128
SavesAllGuestGprs = 1
RestoresGuestNonCpuid = 1
SeparateGuestContext = 1
CallsC = 0
ShadowSpaceRequired = 0
HostNonvolatileByTrampoline = 1
Cleanup RSP/CR8/RFLAGS+CLD = 1
FailureMask = 0x0
Flags = 0x7
```

Status: PASS.

## Build / Sign / Deploy

```text
Driver build: OK
Tests build: OK
Unsigned SHA256: 6FE930EE0B7CF3B9F1B3A5C3390DE921975CE0B4D90A5108EBBB5E3C023E81B4
Signed/deployed SHA256: 00F4A1051203716771F9E1B2CD209891B050C33E1AF144C279F225C47F4BC790
Certificate: CN=APPEX Test Driver 2
Signature verify: OK
Final APPEXHyper status: STOPPED
StartType: DEMAND_START
```

## Status

PASS forense/no-runtime.

Runtime 4.8F permanece bloqueado. Nao reexecutar `0x847` ate autorizacao explicita apos revisao destes resultados.

## 4.8F-RERUN1 - Runtime After Context Fix

Autorizacao recebida para reexecutar o runtime `0x847` uma unica vez apos a correcao de preservacao de contexto.

Sequencia executada em 2026-06-23:

```text
1. ioctl_buffer_audit_test.exe
2. vmexit_stub_context_audit_no_runtime_test.exe
3. open_source_guided_vmcs_audit_no_launch_test.exe
4. cpuid_emulation_basic_test.exe, IOCTL 0x847, uma unica vez
```

Audits pre-runtime:

```text
ioctl_buffer_audit_test: PASS
vmexit_stub_context_audit_no_runtime_test: PASS
  Runtime=0
  VMXON=0
  VMLAUNCH=0
  VMRESUME=0
  ContextSize=136
  SavesAllGuestGprs=1
  RestoresGuestNonCpuid=1
  SeparateGuestContext=1
  CallsC=0
  Cleanup RSP/CR8/RFLAGS+CLD=1
  FailureMask=0x0
open_source_guided_vmcs_audit_no_launch_test: PASS
  OpenSourceGuidedValidationPass=1
  FailureMask=0x0
  VMLAUNCH=0
  VMRESUME=0
```

Runtime `0x847`:

```text
Using IOCTL: 0x847 / IOCTL_APPEX_48F_CPUID_EMULATION_BASIC
ContextFix=1
SavesAllGuestGprs=1
SeparateGuestContext=1

VmxonEx=1 Ok=1
Vmclear=1 Vmptrld=1
VmcsBuilt=1 VmcsValid=1
VmlaunchEx=1 Ok=1
FirstVmexit=1 ExitReason=0xA
CPUID input: EAX=0xB000000B ECX=0x40BEFE000
CPUID output: EAX=0x1 EBX=0x45505041 ECX=0x21565245 EDX=0x50594858
GuestRip before=0x0 target=0x2 readback=0x2 match=1
VmresumeEx=1 Ok=1 Count=1
SecondVmexit=1 ExitReason=0xC
FinalGuestRip=0x2
VmErrLaunch=0 VmErrResume=0
VmxoffOk=1
Cr4Orig=0xB50EF8 Cr4Rest=0xB50EF8
FailMask=0x0 Flags=0x3B
AnyVmxOnAfter=0 AnyLaunchedAfter=0
```

Resultado:

```text
4.8F-RERUN1: PASS
Novo BSOD/freeze: nao observado
Novo minidump: nao observado
SysmonDrv reapareceu em crash novo: nao
APPEXHyper final: STOPPED
StartType: DEMAND_START
Signed/deployed SHA256: 00F4A1051203716771F9E1B2CD209891B050C33E1AF144C279F225C47F4BC790
```

Logs:

```text
C:\APPEXTest\logs\48f_rerun1_sequence_20260623_202215.log
C:\APPEXTest\logs\48f_rerun1_cpuid_emulation_after_context_fix_20260623_202215.log
C:\APPEXTest\logs\48f_rerun1_ioctl_buffer_audit_20260623_202215.log
C:\APPEXTest\logs\48f_rerun1_vmexit_context_audit_0x849_20260623_202215.log
C:\APPEXTest\logs\48f_rerun1_48c_audit_0x843_20260623_202215.log
C:\APPEXTest\logs\48f_rerun1_post_events.txt
C:\APPEXTest\logs\48f_rerun1_post_events_recent.txt
```

Eventos pos-runtime:

```text
No EventID 41/1001/6008 in last 6 hours.
```
