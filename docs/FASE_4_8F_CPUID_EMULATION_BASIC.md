# Fase 4.8F - CPUID Emulation Basic

## Status Antes da Forense

A fase 4.8F havia reportado PASS:

```text
IOCTL_APPEX_48F_CPUID_EMULATION_BASIC = 0x847
VMLAUNCH = PASS
CPUID exit = PASS
CPUID leaf 0 emulado
VMRESUME count = 1
HLT exit = PASS
FailureMask = 0
Signed SHA256 = ED74D7DF9F7DF4CA4341964FB379C0C930D1881D07777B2374D1A36A5002B7C8
```

## Bloqueio Pos-BSOD

Apos a fase 4.8F ocorreram dois BSODs:

```text
IRQL_NOT_LESS_OR_EQUAL
SYSTEM_THREAD_EXCEPTION_NOT_HANDLED / SysmonDrv.sys
```

Runtime 4.8F permanece bloqueado:

- Nao executar `cpuid_emulation_basic_test.exe`.
- Nao executar IOCTL runtime `0x847`.
- Nao executar runtimes 4.8D/4.8E/4.8G.
- Nao executar Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17.

## Correcao Pos-Forense

Ver detalhes em:

```text
docs/FASE_4_8F_BSOD2_SYSMONDRV_CONTEXT_FORENSICS.md
```

Resumo:

- Criado contexto explicito `APPEX_48F_VMEXIT_CONTEXT`.
- Stub 4.8F agora salva todos os GPRs guest no VMEXIT.
- Stub 4.8F restaura GPRs guest nao afetados por CPUID antes do VMRESUME.
- Stub 4.8F nao chama C.
- Novo audit no-runtime `0x849` passou.

## Build Atual Pos-Correcao

```text
Unsigned SHA256: 6FE930EE0B7CF3B9F1B3A5C3390DE921975CE0B4D90A5108EBBB5E3C023E81B4
Signed/deployed SHA256: 00F4A1051203716771F9E1B2CD209891B050C33E1AF144C279F225C47F4BC790
APPEXHyper final: STOPPED / DEMAND_START
```

Nenhum runtime 4.8F foi reexecutado durante a forense.

## 4.8F-RERUN1 - Resultado Runtime Apos Context Fix

Runtime autorizado e executado uma unica vez em 2026-06-23, apos os audits no-launch.

Pre-flight:

```text
Driver deployed SHA256: 00F4A1051203716771F9E1B2CD209891B050C33E1AF144C279F225C47F4BC790
APPEXHyper inicial: STOPPED / DEMAND_START
ioctl_buffer_audit_test: PASS
vmexit_stub_context_audit_no_runtime_test: PASS
open_source_guided_vmcs_audit_no_launch_test: PASS
```

Runtime:

```text
Using IOCTL: 0x847 / IOCTL_APPEX_48F_CPUID_EMULATION_BASIC
ContextFix=1
SavesAllGuestGprs=1
SeparateGuestContext=1

VMLAUNCH succeeded: PASS
First exit CPUID: PASS
CPUID output correct: PASS
VMRESUME x1 succeeded: PASS
Second exit HLT: PASS
VmInstructionError=0: PASS
VMXOFF: PASS
CR4 restored: PASS
FailureMask=0: PASS
AnyVmxOnAfter=0
AnyLaunchedAfter=0
```

Valores principais:

```text
FirstExitReason = 0xA
CpuidInputEax = 0xB000000B
CpuidInputEcx = 0x40BEFE000
CpuidOutputEax = 0x1
CpuidOutputEbx = 0x45505041
CpuidOutputEcx = 0x21565245
CpuidOutputEdx = 0x50594858
GuestRipBeforeAdvance = 0x0
GuestRipTarget = 0x2
GuestRipReadbackAfterWrite = 0x2
VmresumeCount = 1
SecondExitReason = 0xC
FinalGuestRip = 0x2
VmInstructionErrorAfterLaunch = 0
VmInstructionErrorAfterResume = 0
FailureMask = 0x0
Cr4Original = 0xB50EF8
Cr4Restored = 0xB50EF8
```

Resultado:

```text
4.8F-RERUN1: PASS
Novo BSOD/freeze: nao observado
Novo minidump: nao observado
SysmonDrv em crash novo: nao observado
APPEXHyper final: STOPPED / DEMAND_START
```

Logs:

```text
C:\APPEXTest\logs\48f_rerun1_sequence_20260623_202215.log
C:\APPEXTest\logs\48f_rerun1_cpuid_emulation_after_context_fix_20260623_202215.log
C:\APPEXTest\logs\48f_rerun1_post_events_recent.txt
```

## Continuidade - 4.8G

A fase 4.8G foi criada para corrigir a entrada CPUID nao controlada observada na 4.8F-RERUN1:

```text
4.8F CpuidInputEax = 0xB000000B
4.8F CpuidInputEcx = 0x40BEFE000
```

Na 4.8G o guest inicializa explicitamente `EAX` e `ECX` antes de cada CPUID:

```asm
mov eax, 0
xor ecx, ecx
cpuid
mov eax, 1
xor ecx, ecx
cpuid
hlt
```

Resultado 4.8G:

```text
IOCTL 0x848: PASS
CPUID[0] input: EAX=0, ECX=0
CPUID[1] input: EAX=1, ECX=0
VMRESUME count = 2
Final exit = HLT 0xC
FailureMask = 0x0
Novo BSOD/freeze: nao observado
Signed/deployed SHA256: D560596DD1BD3D9656A06146DB783F2F2CCA1F7F61BAFEE890564979B20958AC
```

Detalhes:

```text
docs/FASE_4_8G_CPUID_MULTI_LEAF_EMULATION.md
```
