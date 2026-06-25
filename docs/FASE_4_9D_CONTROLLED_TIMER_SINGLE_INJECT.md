# FASE 4.9D — Controlled Timer Single Injection

## Status

**BLOQUEADO** — BSOD1: `IRQL_NOT_LESS_OR_EQUAL` (0xA) após execução do timer single inject (0x87D).

Crash atrasado (1h37m de uptime) em `nt!RtlpxVirtualUnwind+419`, causado por corrupção de contexto/stack originada do VM-entry interrupt injection. O driver `appexhyper.sys` estava descarregado no momento do crash (14 instâncias em unloaded list).

## Gate

| IOCTL | Nome | Status | Razão |
|---|---|---|---|
| `0x87D` | `IOCTL_APPEX_49D_TIMER_SINGLE_INJECT` | **BLOQUEADO** | BSOD 4.9D-BSOD1: IRQL_NOT_LESS_OR_EQUAL |
| `0x875` | `IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX` | **BLOQUEADO** | Gate preventivo 4.9C-BSOD1 |
| `0x873` | `IOCTL_APPEX_49B_TIMER_INTERRUPT_INJECTION` | **BLOQUEADO** | Gate preventivo 4.9C-BSOD1 |

## BSOD Details

| Campo | Valor |
|---|---|
| Bugcheck | `0xA` IRQL_NOT_LESS_OR_EQUAL |
| What Failed | `ntoskrnl.exe` — `nt!RtlpxVirtualUnwind+0x419` |
| Fault Address | `0x00007fffffff0000` |
| IRQL | 2 (DISPATCH_LEVEL) |
| appexhyper na Stack | Não (descarregado) |
| Uptime até Crash | 1h 37min 20s (atrasado) |
| Dump | `062526-9640-01.dmp` |

## Causa Provável

VM-entry interrupt injection (`VM_ENTRY_INTR_INFO=0x80000020`) com `GUEST_RFLAGS |= 0x200` em guest com IDT inválida para vetor 0x20 e/ou stack insuficiente. A corrupção resultante do guest state propagou para kernel memory, causando crash atrasado no unwinder de exceções do kernel.

Ver documento completo: [FASE_4_9D_BSOD1_TIMER_SINGLE_INJECT_FORENSICS.md](./FASE_4_9D_BSOD1_TIMER_SINGLE_INJECT_FORENSICS.md)

## Audit No-Runtime

| IOCTL | Nome | Status |
|---|---|---|
| `0x87C` | `IOCTL_APPEX_49D_TIMER_SINGLE_INJECT_AUDIT_NO_RUNTIME` | Disponível (validação pré-existente) |
| `0x87E` | `IOCTL_APPEX_49D_BSOD1_AUDIT_NO_RUNTIME` | Disponível (forense pós-BSOD) |

## Histórico

- **2026-06-25 00:00:** BSOD1 durante/após execução do timer single inject
- **2026-06-25 00:03:** Autopilot executado, dump analisado, gates bloqueados
- **2026-06-25:** Criado audit 0x87E, documentação forense completa

## Próximos Passos

1. Executar audit 0x87E para validar estado no-runtime
2. Executar audit 0x87C para validar integridade do driver
3. **Fase 4.9E:** Validar guest self-INT20 handler (sem VM-entry injection) — ver [FASE_4_9E_GUEST_SELF_INT20_HANDLER_VALIDATION.md](./FASE_4_9E_GUEST_SELF_INT20_HANDLER_VALIDATION.md)
4. NÃO repetir 0x87D, 0x875, 0x873 até que 4.9E seja validado com serial `ATR`
