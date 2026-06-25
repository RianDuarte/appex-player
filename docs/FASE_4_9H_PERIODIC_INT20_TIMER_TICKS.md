# FASE 4.9H — Controlled Periodic INT20 Timer Ticks

## Status

**PENDENTE** — Aguardando build do driver e execução.

## Objetivo

Entregar 3 interrupções `INT20` sintéticas ao guest (uma por VMEXIT CPUID), mantendo safety checks antes de cada injeção. A 4.9G provou que injeção única funciona com IF=1; esta fase escala para múltiplos ticks com contador interno.

## Contexto (4.9G)

| Métrica | Valor |
|---|---|
| GuestIF | 1 |
| SafetyChecksPassed | 1 |
| InjectionPrepared | 1 |
| SerialBuffer | `ATR` |
| FinalExitReason | HLT |

## Fluxo 4.9H

```
OUT 'A' → STI+NOP → CPUID#1 → [inject INT20 → handler: OUT 'T', IRETQ]
                  → CPUID#2 → [inject INT20 → handler: OUT 'T', IRETQ]
                  → CPUID#3 → [inject INT20 → handler: OUT 'T', IRETQ]
                  → OUT 'R' → HLT
```

Serial esperado: `ATTTR`

## Mecanismo de Ticks

| Global | Descrição |
|---|---|
| `g_49hPendingTicks` | Inicia em 3, decrementa a cada tick injetado |
| `g_49hDeliveredTicks` | Incrementa a cada tick entregue (índice do array) |
| `g_49hTickGuestRflags[3]` | RFLAGS por tick |
| `g_49hTickGuestIF[3]` | IF bit por tick |
| `g_49hTickInterruptibility[3]` | Interruptibility por tick |
| `g_49hTickSafetyPassed[3]` | Safety check passou por tick |

O stub (check_49h) usa `g_49hDeliveredTicks` como índice para armazenar diagnósticos por tick. Se um tick falhar safety, zera pending (cancela restantes) e segue sem injeção.

## IOCTLs

| IOCTL | Código | Tipo |
|---|---|---|
| `IOCTL_APPEX_49H_PERIODIC_INT20_AUDIT_NO_RUNTIME` | `0x885` | Audit |
| `IOCTL_APPEX_49H_PERIODIC_INT20_TICKS` | `0x886` | Runtime |

## Resultados Esperados

| Campo | Esperado |
|---|---|
| TimerTicksRequested | 3 |
| TimerTicksDelivered | 3 |
| TimerHandlerReachedCount | 3 |
| ReturnedAfterInterruptCount | 1 (R após último T) |
| SerialBuffer | `ATTTR` |
| FinalExitReason | HLT (12) |
| VmxoffSucceeded | 1 |
| Sem BSOD | Sim |

## Payload

| Campo | Valor |
|---|---|
| SHA256 | `0B4C81249CE8D690414DDE8A77FC3F93710A1834EEE3E75634D0C4E26CE2061F` |
| Tamanho | 483 bytes |
| TEXT | 59 bytes |
| Serial alvo | `ATTTR` |

## Arquivos

| Arquivo | Ação |
|---|---|
| `payloads/guest_periodic_int20/src/main.asm` | Novo — 3x CPUID |
| `payloads/guest_periodic_int20/tools/build_payload.ps1` | Novo |
| `driver/appexhyper/vmx_helpers.asm` | +check_49h, EXTERNs, fluxo check_49g→check_49h |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +8 globals, +audit, +runtime (~170 linhas) |
| `driver/appexhyper/inc/appexhyper.h` | +IOCTLs 0x885/0x886, +struct, +flags |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +declarações |
| `driver/appexhyper/driver.c` | +dispatch cases |
| `tests/native-backend/test_49h_periodic_int20_ticks.cpp` | Novo |
