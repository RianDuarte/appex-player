# BOOTFAST Legacy Runtime Block Policy

## Política

Os seguintes IOCTLs de runtime legados estão **HARD-BLOCKED** no dispatch
do driver e não podem mais ser executados:

| IOCTL | Code | Status | Motivo |
|---|---|---|---|
| IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT | 0x8F2 | HARD-BLOCKED | Handler pesado com VMCS/VMLAUNCH |
| IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT | 0x8F4 | HARD-BLOCKED | Handler pesado com Fields[96] (~4KB stack) |
| 0x8F3 | N/A | NÃO DEFINIDO | Removido (era readback freeze path) |
| 0x8F5 | N/A | NÃO DEFINIDO | Removido (era runtime 1HLT) |

## Mecanismo

O bloqueio é feito no **nível do dispatch** (`AppexDeviceControl`), ANTES
de qualquer entrada em handler. O resultado preenche o struct de saída com:

- `GateInitial = 0`
- `HardBlockInitial = 1`
- `GateFinal = 0`
- `HardBlockFinal = 1`
- `Status = STATUS_ACCESS_DENIED`
- `AbortReason = 1`

Isto garante que:
- Nenhum VMXON/VMXOFF/VMLAUNCH é executado
- Nenhum stack frame grande é alocado
- Nenhuma struct grande (como APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN) é criada
- O resultado é deterministicamente bloqueado

## Implementação

`inc/appex_legacy_runtime_guard.h` contém:

```c
int AppexIsLegacyRuntimeBlocked(ULONG IoctlCode);
void AppexFill3b2LegacyBlocked(void* ResultBuffer);
void AppexFill3cLegacyBlocked(void* ResultBuffer);
```

Usado em `driver.c` nos cases 0x8F2 e 0x8F4.

## Verificação

`test_appex_legacy_runtime_guard_offline.cpp` valida:
- 0x8F2 é detectado como legacy blocked
- 0x8F4 é detectado como legacy blocked
- 0x8F3 NÃO é legacy blocked (não existe)
- 0x8F5 NÃO é legacy blocked (não existe)
- O resultado preenchido tem estado bloqueado correto
- Handler pesado NÃO é chamado quando bloqueado
