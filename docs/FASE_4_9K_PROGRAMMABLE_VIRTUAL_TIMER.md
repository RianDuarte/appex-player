# FASE 4.9K — Programmable Virtual Timer

## Status

**PENDENTE** — Aguardando build do driver e execução.

## Objetivo

Remover o número fixo de ticks (3) e tornar o timer configurável. O runtime define `TargetTicks` (ex: 5), e o guest lê `target_ticks` da `.data` section (GPA 0x0510), saindo do loop quando `tick_count >= target_ticks`.

## Contexto (4.9J)

| Métrica | Valor |
|---|---|
| Ticks delivered | 3 |
| SerialBuffer | `ATTTLR` |
| LoopExit | 1 |
| HLT wake | Funcionando |

## Mecanismo

1. Runtime escreve `TargetTicks` no payload buffer (DATA section, offset GPA 0x0510-0x0500=0x10)
2. `g_49kPendingTicks = TargetTicks` (stub HLT handler)
3. Guest lê `[0x0510]` (`target_ticks`), compara com `[0x0500]` (`tick_count`)
4. Mesmo fluxo HLT-wake da 4.9J (safety checks + RIP advance + inject + resume)

## Guest (payload_49k.apxv)

```asm
tick_loop:
    mov rax, [0x0500]    ; tick_count
    mov rbx, [0x0510]    ; target_ticks (preenchido pelo hypervisor)
    cmp rax, rbx
    jae done
    hlt
    jmp tick_loop
```

## IOCTLs

| IOCTL | Código | Tipo |
|---|---|---|
| `IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_AUDIT_NO_RUNTIME` | `0x88B` | Audit |
| `IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_RUNTIME` | `0x88C` | Runtime (TargetTicks=5) |

## Payload

| Campo | Valor |
|---|---|
| SHA256 | `B1FAD5A095F27331B37854734262A252B15E2B0E85E3E260DD73A7EC047EF89D` |
| Tamanho | 605 bytes |
| TEXT | 110 bytes |

## Arquivos

| Arquivo | Ação |
|---|---|
| `payloads/guest_prog_timer/src/main.asm` | Novo — lê target_ticks de [0x0510] |
| `driver/appexhyper/vmx_helpers.asm` | +check_49k (HLT handler), EXTERNs |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +globals, runtime (parse APXV + write GPA 0x0510), audit |
| `driver/appexhyper/inc/appexhyper.h` | +IOCTLs 0x88B/0x88C, +flags |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +declarações |
| `driver/appexhyper/driver.c` | +dispatch cases |
| `tests/native-backend/test_49k_programmable_timer.cpp` | Novo |
