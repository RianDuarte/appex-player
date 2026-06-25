# FASE 4.9J — Tick Driven HLT Wake Loop

## Status

**PENDENTE** — Aguardando build do driver e execução.

## Objetivo

Substituir `CPUID` como gerador de VMEXIT por `HLT` como ponto de espera de timer. O guest faz `HLT`, o hypervisor intercepta, injeta INT20 se houver ticks pendentes, e faz VMRESUME. Quando `pending=0`, o HLT é tratado como final e a VM é limpa.

## Contexto (4.9I)

| Métrica | Valor |
|---|---|
| TimerTicksDelivered | 3 |
| HandlerReached | 3 |
| LoopExitReached | 1 |
| SerialBuffer | `ATTTLR` |

## Fluxo 4.9J

```
OUT 'A' → tick_count=0, done_flag=0 → write IDT gate → STI+NOP → LOOP:
  mov rax, [tick_count]
  cmp rax, 3 → jae done
  HLT  ← hypervisor: pending>0? safety OK? → inject INT20, VMRESUME (wake)
  jmp loop
done: done_flag=1 → OUT 'L' → OUT 'R' → HLT (final, pending=0 → cleanup)
```

Serial esperado: `ATTTLR`

## Mecanismo HLT Wake

No stub `Appex48rHandleHlt`:
```
if g_49jPendingTicks == 0 → cleanup (final HLT)
safety: RFLAGS.IF? Interruptibility=0?
OK: dec pending, inc delivered, vmwrite VM_ENTRY_INTR_INFO, VMRESUME
FAIL: cleanup (skip wake)
```

Resume path: `jmp Appex48rResumeGuest` (sem advance RIP — HLT exit já tem RIP em HLT+1).

## IOCTLs

| IOCTL | Código | Tipo |
|---|---|---|
| `IOCTL_APPEX_49J_HLT_TICK_LOOP_AUDIT_NO_RUNTIME` | `0x889` | Audit |
| `IOCTL_APPEX_49J_HLT_TICK_LOOP_RUNTIME` | `0x88A` | Runtime |

## Payload

| Campo | Valor |
|---|---|
| SHA256 | `A983ADA596D7A382914346EF2508E5F8B8167E9D9804D3EB67B2F05F7D91DC8D` |
| Tamanho | 598 bytes |
| TEXT | 103 bytes |

## Arquivos

| Arquivo | Ação |
|---|---|
| `payloads/guest_hlt_tick_loop/src/main.asm` | Novo — HLT wait loop + done_flag |
| `payloads/guest_hlt_tick_loop/tools/build_payload.ps1` | Novo |
| `driver/appexhyper/vmx_helpers.asm` | HLT handler modificado (wake vs final) |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +globals, +audit, +runtime |
| `driver/appexhyper/inc/appexhyper.h` | +IOCTLs 0x889/0x88A, +flags |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +declarações |
| `driver/appexhyper/driver.c` | +dispatch cases |
| `tests/native-backend/test_49j_hlt_tick_loop.cpp` | Novo |
