# Fase 4.8R-TRACE1 - Minimal Guest Kernel Harness Flight Recorder Split

## Objetivo

Dividir o harness 4.8R em etapas menores com flight recorder granular para descobrir exatamente qual handler corrompe contexto/stack. Nao executar o harness completo `0x857` ainda.

## Contexto

A tentativa anterior da 4.8R causou BSOD:

- Dump: `062426-10078-01.dmp`
- Bugcheck: `IRQL_NOT_LESS_OR_EQUAL (0xA)`
- Arg1=`00007fffffff0000`
- Arg2=`2` / DISPATCH_LEVEL
- Arg3=`0` / read
- Arg4=`nt!RtlpxVirtualUnwind+0x419`
- `appexhyper` nao apareceu como frame recuperavel
- Causa provavel: corrupcao tardia de contexto/stack/unwind apos runtime VMX integrado

A fase `4.8R-BSOD1-AUTOFORENSICS` ja implementou o gate persistente e autopilot. O runtime `0x857` permanece `BLOCKED`.

## Flight Recorder Expandido

Campos adicionados ao `APPEX_RUNTIME_FLIGHT_RECORDER` (v2, 408 bytes):

```
CurrentSubPhase
LastHandlerName[32]
LastHandlerId
LastExitIndex
LastExitQualification
LastGuestRipBefore
LastGuestRipAfter
LastRipAdvanceAttempted
LastRipAdvanceSucceeded
LastVmEntryInjectionPrepared
LastVmEntryIntrInfo
LastVmEntryErrorCode
LastSerialBufferLength
LastSerialByte
LastCpuidLeaf
LastMsrIndex
LastMsrValue
LastPfLinearAddress
LastHandlerMagic
LastHostCleanupStarted
LastHostCleanupFinished
```

### Marcadores de SubPhase

```
APPEX_SUBPHASE_BEFORE_CPUID_HANDLER   12 / AFTER_CPUID_HANDLER   13
APPEX_SUBPHASE_BEFORE_RDMSR_HANDLER   14 / AFTER_RDMSR_HANDLER   15
APPEX_SUBPHASE_BEFORE_WRMSR_HANDLER   16 / AFTER_WRMSR_HANDLER   17
APPEX_SUBPHASE_BEFORE_IO_OUT_HANDLER  18 / AFTER_IO_OUT_HANDLER  19
APPEX_SUBPHASE_BEFORE_IO_IN_HANDLER   20 / AFTER_IO_IN_HANDLER   21
APPEX_SUBPHASE_BEFORE_PF_DECODE       22 / AFTER_PF_DECODE       23
APPEX_SUBPHASE_BEFORE_PF_INJECTION    24 / AFTER_PF_INJECTION    25
APPEX_SUBPHASE_BEFORE_VMRESUME        26 / AFTER_VMRESUME         27
APPEX_SUBPHASE_BEFORE_CLEANUP         28 / AFTER_CLEANUP          29
```

Marcadores gravados no ASM stub `Appex48rMinimalGuestKernelHarnessStub` no campo `CurrentSubPhase` (offset +216 do flight recorder).

## Subfases Parciais Criadas

### A. PART1: Serial + CPUID (0x85A)

```
IOCTL_APPEX_48R_PART1_SERIAL_CPUID = 0x85A
```

Fluxo do guest:
1. COM1 OUT 'B'
2. CPUID leaf 0
3. COM1 OUT 'C'
4. HLT

Max VMRESUME: 2

Estrutura de resultado: `APPEX_48R_PART1_SERIAL_CPUID_RESULT`

### B. PART2: Serial + MSR (0x85B)

```
IOCTL_APPEX_48R_PART2_SERIAL_MSR = 0x85B
```

Fluxo do guest:
1. COM1 OUT 'M'
2. RDMSR IA32_EFER
3. WRMSR IA32_EFER (emulated value 0xD01)
4. COM1 OUT 'S'
5. HLT

Max VMRESUME: 4

Estrutura de resultado: `APPEX_48R_PART2_SERIAL_MSR_RESULT`

### C. PART3: Serial + PF Injection (0x85C)

```
IOCTL_APPEX_48R_PART3_SERIAL_PF_INJECTION = 0x85C
```

Fluxo do guest:
1. COM1 OUT 'P'
2. Load de GPA 0x7000 (unmapped na EPT) -> #PF
3. Handler escreve COM1 OUT 'H'
4. Handler carrega RAX = 0x1122AA55CC33DD44
5. HLT

Max VMRESUME: 3

Estrutura de resultado: `APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT`

### Reutilizacao de Stubs

Todas as tres subfases reutilizam o mesmo ASM stub `Appex48rMinimalGuestKernelHarnessStub` da fase 4.8R original. Nenhum stub novo foi criado. O guest code foi simplificado para cada subfase.

### Gate para 0x857

O gate `g_Appex48rAutoforensicsGateBlocked` (inicializado como 1) protege todas as subfases. Se o gate estiver ativo, as subfases retornam bloqueio controlado sem executar VMXON/VMLAUNCH/VMRESUME.

## Audit No-Runtime 4.8R Split (0x85D)

```
IOCTL_APPEX_48R_SPLIT_AUDIT_NO_RUNTIME = 0x85D
```

Validacoes:
- Runtime=0
- VMXON=0
- VMLAUNCH=0
- VMRESUME=0
- Gate0x857Blocked=1
- Part1Available=1
- Part2Available=1
- Part3Available=1
- FlightRecorderEnabled=1
- PersistentStateEnabled=1
- AutopilotScriptExists=1
- FailureMask=0

Estrutura de resultado: `APPEX_48R_SPLIT_AUDIT_RESULT`

## Arquivos Alterados

| Arquivo | Alteracao |
|---------|-----------|
| `driver\appexhyper\inc\appexhyper.h` | Novos IOCTLs (0x85A-0x85D), flight recorder v2, subphase constants, result structs, fail/flags |
| `driver\appexhyper\inc\appex_48c_open_source_guided.h` | Declaracoes das novas funcoes PART e split audit |
| `driver\appexhyper\appex_48c_open_source_guided.c` | Implementacao PART1/PART2/PART3/split audit, flight recorder init v2 |
| `driver\appexhyper\vmx_helpers.asm` | Subphase markers no ASM stub 4.8R |
| `driver\appexhyper\driver.c` | Wrappers e dispatch cases para os 4 novos IOCTLs |
| `docs\FASE_4_8R_TRACE1_FLIGHT_RECORDER_SPLIT.md` | Este documento |
| `docs\FASE_4_8R_BSOD1_AUTOFORENSICS.md` | Atualizado com referencia ao TRACE1 |

## IOCTLs Novos

```
IOCTL_APPEX_48R_PART1_SERIAL_CPUID           = 0x85A
IOCTL_APPEX_48R_PART2_SERIAL_MSR             = 0x85B
IOCTL_APPEX_48R_PART3_SERIAL_PF_INJECTION    = 0x85C
IOCTL_APPEX_48R_SPLIT_AUDIT_NO_RUNTIME       = 0x85D
```

## Execucao: 4.8R-TRACE1-AUDIT-AND-PART1 (24/06/2026 14:58)

### Etapa 1 — Auditorias no-runtime

| Teste | Resultado |
|-------|-----------|
| ioctl_buffer_audit_test.exe | PASS |
| vmexit_stub_context_audit_no_runtime_test.exe | PASS |
| open_source_guided_vmcs_audit_no_launch_test.exe | PASS |
| autoforensics_gate_audit_no_runtime_test.exe | PASS (audit OK) |
| IOCTL 0x85D split audit | PASS |

### Split Audit 0x85D — Validacao

```
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
Gate0x857Blocked=1
Part1Available=1 Part2Available=1 Part3Available=1
FlightRecorderEnabled=1 PersistentStateEnabled=1 AutopilotScriptExists=1
FailureMask=0x0 Flags=0x1F
```

### Etapa 2 — PART1 0x85A

```
VmlaunchExecuted=1 VmlaunchSucceeded=1
ExitCount=4 VmresumeCount=3 MaxVmresumeLimit=2
SerialBuffer='BC' (len=2)
CpuidExitSeen=1 CpuidLeaf0Seen=1
FinalExitReason=0xC (HLT) basic=12
FinalGuestRip=0x12
VmInstructionErrorAfterLaunch=0 VmInstructionErrorAfterResume=0
VmxoffSucceeded=1
Cr4Original=0xB50EF8 Cr4Restored=0xB50EF8
FailureMask=0x0 Flags=0x1F
```

### Flight Recorder pos-PART1

```
Size=408 Version=2
LastIoctl=0x222168 (CTL_CODE 0x85A)
LastPhase='4.8R-TRACE1' LastRuntimeName='PART1 Serial CPUID'
LastStep=8 (AFTER_CLEANUP)
ExitCount=4 LastExitReason=0xC (HLT)
LastGuestRip=0x12 VmresumeCount=3
LastFailureMask=0x0 VmInstructionError=0
SubPhase=29 (AFTER_CLEANUP)
LastCleanupPath=1
VmxoffAttempted=1 VmxoffSucceeded=1
```

### Pos-execucao

- Nenhum novo minidump apos a execucao
- Nenhum novo evento 41/1001/6008
- APPEXHyper: RUNNING (sem BSOD — sem necessidade de stop)
- 0x857: BLOCKED (nao executado)
- PART2: NAO EXECUTADO
- PART3: NAO EXECUTADO

## Execucao: 4.8R-TRACE2-PART2-SERIAL-MSR (24/06/2026 ~15:00)

### Etapa 1 — Auditorias no-runtime

| Teste | Resultado |
|-------|-----------|
| ioctl_buffer_audit_test.exe | PASS |
| vmexit_stub_context_audit_no_runtime_test.exe | PASS |
| open_source_guided_vmcs_audit_no_launch_test.exe | PASS |
| autoforensics_gate_audit_no_runtime_test.exe | PASS |
| IOCTL 0x85D split audit | PASS |

### Split Audit 0x85D

```
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
Gate0x857Blocked=1
Part1Available=1 Part2Available=1 Part3Available=1
FlightRecorderEnabled=1 PersistentStateEnabled=1 AutopilotScriptExists=1
FailureMask=0x0 Flags=0x1F
```

### Etapa 2 — PART2 0x85B

```
VmlaunchExecuted=1 VmlaunchSucceeded=1
ExitCount=5 VmresumeCount=4 MaxVmresumeLimit=4
SerialBuffer='MS' (len=2)
RdmsrExitSeen=1 RdmsrIndex=0xC0000080 RdmsrValue=0xD01
WrmsrExitSeen=1 WrmsrIndex=0xC0000080 WrmsrValue=0xD01
FinalExitReason=0xC (HLT) basic=12
FinalGuestRip=0x23
VmInstructionErrorAfterLaunch=0 VmInstructionErrorAfterResume=0
VmxoffSucceeded=1
Cr4Original=0xB50EF8 Cr4Restored=0xB50EF8
FailureMask=0x0 Flags=0x1F
```

### Flight Recorder pos-PART2

```
Size=408
LastIoctl=0x22216C (CTL_CODE 0x85B)
LastPhase='4.8R-TRACE1' LastRuntimeName='PART2 Serial MSR'
LastStep=8 (AFTER_CLEANUP)
ExitCount=5 LastExitReason=0xC (HLT)
LastGuestRip=0x23 VmresumeCount=4
LastFailureMask=0x0 VmInstructionError=0
SubPhase=29 (AFTER_CLEANUP)
LastCleanupPath=1
VmxoffAttempted=1 VmxoffSucceeded=1
```

### Tabela dos exits

| Exit | Tipo | Acao |
|------|------|------|
| 1 | I/O OUT 'M' (0x3F8) | Serial store + VMRESUME |
| 2 | RDMSR IA32_EFER | Emulacao (ret 0xD01) + VMRESUME |
| 3 | WRMSR IA32_EFER | Emulacao (store 0xD01) + VMRESUME |
| 4 | I/O OUT 'S' (0x3F8) | Serial store + VMRESUME |
| 5 | HLT | Captura final + cleanup |

### Pos-execucao

- Nenhum novo minidump apos a execucao
- Nenhum novo evento 41/1001/6008
- APPEXHyper: RUNNING (sem BSOD)
- 0x857: BLOCKED (nao executado)
- PART1: NAO EXECUTADO novamente
- PART3: NAO EXECUTADO

## Execucao: 4.8R-TRACE3-PART3-SERIAL-PF-INJECTION (24/06/2026 ~15:01)

### Etapa 1 — Auditorias no-runtime

| Teste | Resultado |
|-------|-----------|
| ioctl_buffer_audit_test.exe | PASS |
| vmexit_stub_context_audit_no_runtime_test.exe | PASS |
| open_source_guided_vmcs_audit_no_launch_test.exe | PASS |
| autoforensics_gate_audit_no_runtime_test.exe | PASS |
| IOCTL 0x85D split audit | PASS |

### Split Audit 0x85D

```
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
Gate0x857Blocked=1
Part1Available=1 Part2Available=1 Part3Available=1
FailureMask=0x0 Flags=0x1F
```

### Etapa 2 — PART3 0x85C

```
VmlaunchExecuted=1 VmlaunchSucceeded=1
ExitCount=4 VmresumeCount=3 MaxVmresumeLimit=3
SerialBuffer='PH' (len=2)
PageFaultSeen=1 PageFaultInjected=1 PfLinearAddress=0x7000
PfHandlerReached=1 HandlerMagicRax=0x1122AA55CC33DD44 MagicMatches=1
FinalExitReason=0xC (HLT) basic=12 FinalGuestRip=0x111
VmEntryIntrInfo=0x80000B0E VmEntryExceptionErrorCode=0
VmInstructionErrorAfterLaunch=0 VmInstructionErrorAfterResume=0
VmxoffSucceeded=1
Cr4Original=0xB50EF8 Cr4Restored=0xB50EF8
FailureMask=0x0 Flags=0x3F
```

### Flight Recorder pos-PART3

```
Size=408
LastIoctl=0x222170 (CTL_CODE 0x85C)
LastPhase='4.8R-TRACE1' LastRuntimeName='PART3 Serial PF Injection'
LastStep=8 (AFTER_CLEANUP)
ExitCount=4 LastExitReason=0xC (HLT)
LastGuestRip=0x111 VmresumeCount=3
LastFailureMask=0x0 VmInstructionError=0
SubPhase=29 (AFTER_CLEANUP)
LastCleanupPath=1
VmxoffAttempted=1 VmxoffSucceeded=1
```

### Tabela dos exits

| Exit | Tipo | Acao |
|------|------|------|
| 1 | I/O OUT 'P' (0x3F8) | Serial store + VMRESUME |
| 2 | Exception #PF (GLA 0x7000) | Decode + inject #PF + VMRESUME |
| 3 | I/O OUT 'H' (0x3F8) | Serial store + VMRESUME |
| 4 | HLT | Captura final + cleanup |

### Pos-execucao

- Nenhum novo minidump apos a execucao
- Nenhum novo evento 41/1001/6008
- APPEXHyper: RUNNING (sem BSOD)
- 0x857: BLOCKED (nao executado)
- PART1: NAO EXECUTADO novamente
- PART2: NAO EXECUTADO novamente

## Status Final

```
Runtime 0x857:             BLOCKED (gate persistente)
0x857 VMLAUNCH/VMRESUME:   Nao executado
PART2 0x85B:               NAO EXECUTADO
PART3 0x85C:               NAO EXECUTADO
PART1 0x85A:               EXECUTADO (24/06/2026 14:58) - PASS
  - VmlaunchExecuted=1 VmlaunchSucceeded=1
  - ExitCount=4 VmresumeCount=3
  - SerialBuffer='BC'
  - CpuidLeaf0Seen=1
  - FinalExitReason=HLT
  - FailureMask=0x0
  - VmxoffSucceeded=1
  - Cr4 restored (0xB50EF8)
  - Sem BSOD/freeze
PART2 0x85B:               EXECUTADO (24/06/2026 15:00) - PASS
  - VmlaunchExecuted=1 VmlaunchSucceeded=1
  - ExitCount=5 VmresumeCount=4
  - SerialBuffer='MS'
  - RdmsrIdx=0xC0000080 RdmsrVal=0xD01
  - WrmsrIdx=0xC0000080 WrmsrVal=0xD01
  - FinalExitReason=HLT
  - FailureMask=0x0
  - VmxoffSucceeded=1
  - Cr4 restored (0xB50EF8)
  - Sem BSOD/freeze
PART3 0x85C:               EXECUTADO (24/06/2026 15:01) - PASS
  - VmlaunchExecuted=1 VmlaunchSucceeded=1
  - ExitCount=4 VmresumeCount=3
  - SerialBuffer='PH'
  - PageFaultInjected=1 PfHandlerReached=1 MagicMatch=1
  - FinalExitReason=HLT
  - FailureMask=0x0
  - VmxoffSucceeded=1
  - Cr4 restored (0xB50EF8)
  - Sem BSOD/freeze
Audit no-runtime split:    EXECUTADO x3 - PASS (FailureMask=0x0)
APPEXHyper:                RUNNING
Commit automatico:         nao realizado
```

## Fase Seguinte: 4.8R-FIX1

A fase `FASE_4_8R_FIX1_FULL_HARNESS_REBUILD.md` reconstruiu o runtime `0x857` combinando os fluxos validados das tres PARTs, eliminando o codigo antigo que causou BSOD. O rebuild foi executado com sucesso:

```text
Runtime 0x857: RECONSTRUIDO E EXECUTADO - PASS
  SerialBuffer = 'BCMSPH'   ExitCount=11  VmresumeCount=10
  CPUID/RDMSR/WRMSR/#PF:    OK
  HandlerMagic:             0x1122AA55CC33DD44
  FailureMask=0x0            Flags=0xFF
  Sem BSOD/freeze
APPEXHyper: STOPPED, DEMAND_START
```
