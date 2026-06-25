# FASE 4.9I — Tick Driven Guest Loop

## Status

**PENDENTE** — Aguardando build do driver e execução.

## Objetivo

Provar que o guest consegue progredir baseado em timer interrupts, não apenas receber ticks em CPUIDs sequenciais. O guest entra em loop, espera pelos ticks, e sai quando `tick_count >= 3`.

## Contexto (4.9H)

| Métrica | Valor |
|---|---|
| TimerTicksDelivered | 3 |
| HandlerReached | 3 |
| SerialBuffer | `ATTTR` |
| GuestIF per tick | 1 |
| SafetyChecksPassed | 1 per tick |

## Fluxo 4.9I

```
OUT 'A' → init tick_count=0 → write IDT gate → STI+NOP → LOOP:
  CPUID → [hypervisor: pending>0 → safety? → inject INT20 → handler: inc tick_count, OUT 'T', IRETQ]
  check tick_count >= 3? → no: loop,  yes: exit
→ OUT 'L' → OUT 'R' → HLT
```

Serial esperado: `ATTTLR`

## Diferença da 4.9H

| | 4.9H (Ticks Sequenciais) | 4.9I (Loop) |
|---|---|---|
| CPUIDs | 3 fixas no source | Loop condicional |
| Contador | No hypervisor (pending/delivered) | Guest-side `tick_count` em `.data` |
| Handler | OUT 'T', IRETQ | OUT 'T', **inc [tick_count]**, IRETQ |
| Saída do loop | Implícita (fim do `.text`) | Condicional (`cmp tick_count, 3`) |
| Serial | `ATTTR` | `ATTTLR` |

## Mecanismo

- `tick_count` em GPA `0x0500` (.data), inicializado como 0 pelo main
- Handler (`0x0400`): `inc qword [0x0500]` — incrementa contador
- Main loop: `cpuid` → `mov rax, [0x0500]` → `cmp rax, 3` → `jb tick_loop`
- Hypervisor: pending=3, safety checks por tick, decrementa após injeção
- Limite de segurança: ExitCount > 32 → `FAIL_TICK_LOOP_TIMEOUT`

## IOCTLs

| IOCTL | Código | Tipo |
|---|---|---|
| `IOCTL_APPEX_49I_TICK_LOOP_AUDIT_NO_RUNTIME` | `0x887` | Audit |
| `IOCTL_APPEX_49I_TICK_LOOP_RUNTIME` | `0x888` | Runtime |

## Resultados Esperados

| Campo | Esperado |
|---|---|
| TimerTicksRequested | 3 |
| TimerTicksDelivered | 3 |
| HandlerReachedCount | 3 |
| LoopExitReached | 1 |
| ReturnedAfterAllTicks | 1 |
| SerialBuffer | `ATTTLR` |
| FinalExitReason | HLT |
| VmxoffSucceeded | 1 |
| Sem BSOD | Sim |

## Payload

| Campo | Valor |
|---|---|
| SHA256 | `7E3CFCCFE1342FBDBB47A431F955F75AA4FEF4CE35479B75FB23A7030CB9F67E` |
| Tamanho | 575 bytes |
| TEXT | 80 bytes |
| HAND | 39 bytes (com `inc [0x0500]`) |

## Arquivos

| Arquivo | Ação |
|---|---|
| `payloads/guest_tick_loop/src/main.asm` | Novo — loop com CPUID + check tick_count |
| `payloads/guest_tick_loop/src/timer_handler.asm` | Novo — inc tick_count + OUT 'T' |
| `payloads/guest_tick_loop/tools/build_payload.ps1` | Novo |
| `driver/appexhyper/vmx_helpers.asm` | +check_49i, EXTERNs, fluxo h→i |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +globals arrays, +audit, +runtime |
| `driver/appexhyper/inc/appexhyper.h` | +IOCTLs 0x887/0x888, +struct, +flags |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +declarações |
| `driver/appexhyper/driver.c` | +dispatch cases |
| `tests/native-backend/test_49i_tick_driven_guest_loop.cpp` | Novo |
