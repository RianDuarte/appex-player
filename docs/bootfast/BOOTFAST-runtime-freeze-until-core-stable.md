# BOOTFAST-RUNTIME-FREEZE-UNTIL-CORE-STABLE

## Status: runtime CONGELADO
Todos os runtimes estão congelados até que o core driver esteja estável.

## O que significa runtime congelado
- NENHUM driver carregado
- NENHUM serviço criado
- NENHUMA chamada IOCTL runtime
- NENHUM VMXON / VMXOFF
- NENHUM VMPTRLD / VMCLEAR / VMREAD / VMWRITE
- NENHUM VMLAUNCH / VMRESUME

## IOCTLs permitidos (offline/build-id apenas)
- Nenhum. Apenas compilação e testes offline (sem driver).

## IOCTLs bloqueados
Todos os IOCTLs que envolvem execução:

| IOCTL | Status | Razão |
|-------|--------|-------|
| 0x8F0 (BOOTFAST-3A) | Bloqueado | VMXON runtime |
| 0x8F2 (BOOTFAST-3B2) | Hard-blocked | VMLAUNCH runtime |
| 0x8F4 (BOOTFAST-3C) | Hard-blocked | Preflight runtime |
| 0x903 (5E) | FAIL-BLOCKED | Crash recorrente |
| 0x904 (BuildIdentity) | Offline only | Query sem runtime |
| 0x905 (5E2) | Offline only | Alocação sem VMX |

## Próximo passo
Após esta fase (CORE-DISPATCH-SPLIT1), a próxima fase segura será:
- Driver load/unload + Ping + BuildIdentity APENAS
- Sem VMXON, sem VMCS, sem runtime
