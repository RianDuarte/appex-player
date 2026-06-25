# FASE 4.9G — STI-Enabled Safe VM Entry INT20 Injection

## Status

**PENDENTE** — Aguardando build do driver e execução.

## Objetivo

Fazer o guest chegar no VMEXIT de CPUID com `RFLAGS.IF=1`, permitindo a injeção segura do interrupt vector `0x20` via VM-entry. A fase 4.9F provou que o safety check funciona: quando IF=0, a injeção é bloqueada com segurança. Esta fase adiciona `STI` + `NOP` antes do `CPUID` para ativar IF no guest.

## Contexto da 4.9F

| Métrica | 4.9F Resultado |
|---|---|
| GuestRflagsAtCpuid | `0x46` (IF=0) |
| GuestIF | 0 |
| InjectSkipReason | 1 (IF=0) |
| SafetyChecksPassed | 0 |
| SerialBuffer | `AR` |
| FinalExitReason | HLT |
| Sem BSOD | Sim |

## O Que Muda na 4.9G

### Payload

```asm
sti          ; enable interrupts (IF=1)
nop          ; consume STI blocking (1-instruction delay)
xor eax, eax
cpuid        ; VM-exit with IF=1, no blocking
```

### Stub (check_49g em vmx_helpers.asm)

Idêntico ao check_49f — mesmos safety checks (IF, interruptibility, activity). O stub lê os campos do VMCS no momento do CPUID exit e armazena nos globals 49G.

### Driver

Mesmo padrão da 49F: `g_49gPendingStiInt20Inject` como flag, `Appex49gStiSafeInt20Inject` como wrapper.

## IOCTLs

| IOCTL | Código | Tipo |
|---|---|---|
| `IOCTL_APPEX_49G_STI_INT20_AUDIT_NO_RUNTIME` | `0x883` | Audit |
| `IOCTL_APPEX_49G_STI_SAFE_INT20_INJECT` | `0x884` | Runtime |

## Estruturas

Reutiliza `APPEX_49F_SAFE_INT20_RESULT` e `APPEX_49F_AUDIT_RESULT` da 4.9F.

## Resultados Esperados

| Campo | Valor |
|---|---|
| GuestRflagsAtCpuid | `0x246` (IF=1) |
| GuestIF | 1 |
| GuestInterruptibilityAtCpuid | 0 |
| GuestActivityStateAtCpuid | 0 |
| SafetyChecksPassed | 1 |
| InjectionPrepared | 1 |
| VmEntryIntrInfo | `0x80000020` |
| TimerHandlerReached | 1 |
| ReturnedAfterInterrupt | 1 |
| SerialBuffer | `ATR` |
| FinalExitReason | HLT (12) |
| Sem BSOD | Sim |

## Se Ainda Vier IF=0

- `sti` pode não ter efeito se o guest RFLAGS inicial no VMCS tiver IF=0
- Solução: ajustar `GUEST_RFLAGS` inicial no VMCS builder para `0x202` (IF=1)

## Payload 49G

| Campo | Valor |
|---|---|
| Arquivo | `payload_49g.apxv` |
| SHA256 | `0A8C0C1F239E01EE1A898DCECADE6E2B2CD9485DAD67A43B87CD39F021C6D0C1` |
| Tamanho | 475 bytes |
| TEXT | 51 bytes |
| HAND | 31 bytes |

## Arquivos

| Arquivo | Ação |
|---|---|
| `payloads/guest_sti_int20/src/main.asm` | Novo — STI+NOP antes de CPUID |
| `payloads/guest_sti_int20/src/timer_handler.asm` | Novo — mesmo handler |
| `payloads/guest_sti_int20/tools/build_payload.ps1` | Novo |
| `driver/appexhyper/vmx_helpers.asm` | +check_49g (safety checks + inject) |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +globals, +audit, +runtime |
| `driver/appexhyper/inc/appexhyper.h` | +IOCTLs 0x883/0x884 |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +declarations |
| `driver/appexhyper/driver.c` | +dispatch cases |
| `tests/native-backend/test_49g_sti_safe_int20_inject.cpp` | Novo |

## Resultado da Execução (2026-06-25)

**PASS — Injection real com IF=1:**
- GuestRflagsAtCpuid: `0x246` (IF=1)
- SafetyChecksPassed: 1
- InjectionPrepared: 1
- VmEntryIntrInfo: `0x80000020`
- SerialBuffer: `ATR`
- FinalExitReason: HLT
- Sem BSOD

## Atualização 4.9H (2026-06-25)

Criada Fase 4.9H (`Periodic INT20 Timer Ticks`) com 3 ticks:
- **IOCTLs:** `0x885` (audit), `0x886` (runtime)
- **3 CPUID calls** no payload, 3 injeções com safety checks por tick
- **Contador:** pending=3, delivered por tick
- **Docs:** [FASE_4_9H_PERIODIC_INT20_TIMER_TICKS.md](./FASE_4_9H_PERIODIC_INT20_TIMER_TICKS.md)
