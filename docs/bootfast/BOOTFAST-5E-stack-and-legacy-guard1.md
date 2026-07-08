# BOOTFAST-5E-STACK-AND-LEGACY-GUARD1

**Status**: PASS (OFFLINE/ESTRUTURAL)

## Objetivo

Reduzir risco de stack frame gigante no driver e reforçar bloqueio de
legacy runtime paths antes de qualquer retry 5E.

## Stack Risk — Achados da Auditoria

| # | Severidade | Local | Problema | Tamanho Stack |
|---|---|---|---|---|
| 1 | CRÍTICO | `driver.c` (6 funções wrapper) | `APPEX_VCPU_QUERY_STATE` x2 (vcpuBefore/vcpuAfter) | ~15.4KB combinado |
| 2 | CRÍTICO | `appex_bootfast_3c_runtime_preflight.c:139` | `APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan` com `Fields[96]` | ~4.0KB |
| 3 | ALTO | `driver.c` (10 funções) | `APPEX_VCPU_QUERY_STATE` instância única | ~7.7KB cada |
| 4 | MODERADO | `appex_bootfast_3b2_runtime.c` | 5 structs de contrato (~276 bytes) | < 1KB |
| 5 | BAIXO | Diversos | Arrays pequenos (< 256 bytes) | Insignificante |

## Mitigações Aplicadas

1. **0x8F2 e 0x8F4 bloqueados no dispatch** (sem entrar em handler pesado)
2. **AppexDeviceControl confirmado como thin dispatch** (sem arrays/locais grandes)
3. **Legacy guard inline header** criado em `inc/appex_legacy_runtime_guard.h`
4. **Documentação de stack risk rule** (ver BOOTFAST-kernel-stack-risk-rule.md)

## Arquivos Criados/Modificados

| Arquivo | Ação |
|---|---|
| `driver/appexhyper/inc/appex_legacy_runtime_guard.h` | CRIADO |
| `driver/appexhyper/driver.c` | MODIFICADO (0x8F2/0x8F4 bloqueados, include do guard) |
| `tests/native-backend/test_appex_stack_guard_offline.cpp` | CRIADO |
| `tests/native-backend/test_appex_legacy_runtime_guard_offline.cpp` | CRIADO |

## Pré-requisitos para Retry 5E (Safe Retry 3)

Ver BOOTFAST-5E-safe-retry3-plan.md
