# Fase 4.8R-FIX1 - Full Harness Rebuild From Passing Split Parts

## Objetivo

Reconstruir o runtime `0x857` combinando os fluxos validados das PARTs separadas (Serial+CPUID, Serial+MSR, Serial+#PF+handler), eliminando o fluxo integrado antigo que causou BSOD.

## Contexto

A tentativa original da 4.8R causou BSOD (`IRQL_NOT_LESS_OR_EQUAL`, Arg1=`00007fffffff0000`, Arg2=`DISPATCH_LEVEL`). O dump nao continha `appexhyper!` como frame recuperavel, indicando corrupcao de contexto/stack/unwind apos runtime VMX integrado.

As fases TRACE1/TRACE2/TRACE3 dividiram o harness em 3 subfases que passaram individualmente:

| Subfase | IOCTL | Serial | Exits | VMRESUMEs | Resultado |
|---------|-------|--------|-------|-----------|-----------|
| PART1 | 0x85A | BC | 4 | 3 | PASS |
| PART2 | 0x85B | MS | 5 | 4 | PASS |
| PART3 | 0x85C | PH | 4 | 3 | PASS |

## Mudancas no Codigo

### `APPEX_48R_MAX_EXITS` aumentado de 8 para 16

O fluxo combinado produz 11 exits, exigindo arrays maiores no result struct.

### ASM stub (`vmx_helpers.asm`)

Limites de exit count e vmresume count alterados de 8 para 16.

### Gate Bypass

Adicionada flag global `g_Appex48rFullRebuildReady`. O gate `g_Appex48rAutoforensicsGateBlocked` continua ativo, mas permite passagem se `g_Appex48rFullRebuildReady == 1`. A flag e setada pelo rebuild audit quando todas as validacoes passam.

### Guest Code Combinado

O guest code do `0x857` foi substituido pela sequencia completa:

1. OUT 'B' (0x42)
2. CPUID leaf 0
3. OUT 'C' (0x43)
4. OUT 'M' (0x4D)
5. RDMSR IA32_EFER
6. WRMSR IA32_EFER (0xD01)
7. OUT 'S' (0x53)
8. OUT 'P' (0x50)
9. Load de GPA 0x7000 -> #PF via EPT
10. Handler: OUT 'H' (0x48), load magic RAX
11. HLT

### IOCTLs Novos

```
IOCTL_APPEX_48R_FULL_REBUILD_AUDIT_NO_RUNTIME = 0x85E
```

### Estrutura de Auditoria

`APPEX_48R_FULL_REBUILD_AUDIT_RESULT`:

| Campo | Descricao |
|-------|-----------|
| Runtime | Deve ser 0 |
| Vmxon/Vmlaunch/Vmresume | Devem ser 0 |
| FullHarnessRebuiltFromSplitParts | 1 se rebuild ready |
| OldFullHarnessPathDisabled | Sempre 1 (codigo antigo substituido) |
| Gate0x857CanBeReleasedOnlyAfterAudit | 1 se gate ativo |
| FlightRecorderV2Enabled | 1 se flight recorder v2 ativo |
| MaxExitLimitConfigured/Value | 1 / 16 |
| MaxVmresumeLimitConfigured/Value | 1 / 12 |
| AutopilotEnabled | Sempre 1 |

## Execucao: 4.8R-FIX1 (24/06/2026 15:17)

### Auditorias no-runtime

| Teste | Resultado |
|-------|-----------|
| ioctl_buffer_audit_test.exe | PASS |
| vmexit_stub_context_audit_no_runtime_test.exe | PASS |
| open_source_guided_vmcs_audit_no_launch_test.exe | PASS |
| autoforensics_gate_audit_no_runtime_test.exe | PASS |
| IOCTL 0x85D split audit | PASS |
| **IOCTL 0x85E rebuild audit** | **PASS** (FullRebuilt=1, FailMask=0x0) |

### Runtime 0x857 Full Rebuild

```
VmlaunchExecuted=1 VmlaunchSucceeded=1
ExitCount=11 VmresumeCount=10 MaxVmresumeLimit=12
SerialBuffer='BCMSPH' (len=6)
CpuidExitSeen=1 CpuidLeaf0Seen=1
RdmsrExitSeen=1 RdmsrIndex=0xC0000080 RdmsrValue=0xD01
WrmsrExitSeen=1 WrmsrIndex=0xC0000080 WrmsrValue=0xD01
PageFaultSeen=1 PageFaultInjected=1 PfLinearAddress=0x7000
PfHandlerReached=1 HandlerMagicRax=0x1122AA55CC33DD44 MagicMatches=1
FinalExitReason=0xC (HLT) basic=12 FinalGuestRip=0x111
VmEntryIntrInfo=0x80000B0E VmEntryExceptionErrorCode=0
VmInstructionErrorAfterLaunch=0 VmInstructionErrorAfterResume=0
VmxoffSucceeded=1
Cr4Original=0xB50EF8 Cr4Restored=0xB50EF8
FailureMask=0x0 Flags=0xFF
```

### Flight Recorder pos-0x857

```
LastIoctl=0x22215C (CTL_CODE 0x857)
LastPhase='4.8R-FIX1' LastRuntimeName='Full Rebuild Harness'
LastStep=8 (AFTER_CLEANUP)
ExitCount=11 LastExitReason=0xC (HLT)
LastGuestRip=0x111 VmresumeCount=10
LastFailureMask=0x0 VmInstructionError=0
SubPhase=29 (AFTER_CLEANUP)
LastCleanupPath=1
VmxoffAttempted=1 VmxoffSucceeded=1
```

### Tabela dos Exits

| Exit | Tipo | Acao |
|------|------|------|
| 1 | I/O OUT 'B' (0x3F8) | Serial store + VMRESUME |
| 2 | CPUID leaf 0 | Emulacao vendor APPEX + VMRESUME |
| 3 | I/O OUT 'C' (0x3F8) | Serial store + VMRESUME |
| 4 | I/O OUT 'M' (0x3F8) | Serial store + VMRESUME |
| 5 | RDMSR IA32_EFER | Emulacao ret 0xD01 + VMRESUME |
| 6 | WRMSR IA32_EFER | Emulacao store 0xD01 + VMRESUME |
| 7 | I/O OUT 'S' (0x3F8) | Serial store + VMRESUME |
| 8 | I/O OUT 'P' (0x3F8) | Serial store + VMRESUME |
| 9 | Exception #PF GLA 0x7000 | Decode + inject #PF + VMRESUME |
| 10 | I/O OUT 'H' (0x3F8) | Serial store by handler + VMRESUME |
| 11 | HLT | Captura estado final + cleanup |

## Status Final

```
Runtime 0x857:              RECONSTRUIDO E EXECUTADO (24/06/2026 15:17) - PASS
  SerialBuffer='BCMSPH'     11 exits     10 VMRESUMEs     FailureMask=0x0
  CPUID leaf 0:              Visto
  RDMSR IA32_EFER:           Visto (0xD01)
  WRMSR IA32_EFER:           Visto (0xD01)
  #PF GLA 0x7000:            Visto e injetado
  Handler magic:             0x1122AA55CC33DD44
  HLT final:                 Sim (RIP=0x111)
  Vmxoff:                    Sucesso
  CR4:                       Restaurado (0xB50EF8)

Fluxo antigo 0x857:         DESATIVADO (substituido pelo rebuild)
Gate persistente:           MANTIDO (pode autobloquear)
APPEXHyper:                 STOPPED, DEMAND_START
Novo minidump:              NAO
Eventos 41/1001/6008:       NAO
Commit automatico:          NAO REALIZADO
```

## Fase Seguinte: 4.8S

A fase `FASE_4_8S_EXTERNAL_FLAT_GUEST_PAYLOAD_LOADER.md` implementa um loader de payload guest externo via IOCTL, substituindo o modelo de guest code hardcoded. O payload e carregado de um arquivo `.bin` externo em vez de estar fixo no driver. O runtime 4.8S foi executado com sucesso (Payload=60 bytes, Serial=`LCMH`, FailureMask=0x0).
