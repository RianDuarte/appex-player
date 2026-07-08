# BOOTFAST-CORE-MINIMAL-DRIVER-STABLE-PLAN

## Fase atual: BOOTFAST-CORE-DISPATCH-SPLIT1
O dispatch de IOCTL foi refatorado para eliminar o crash `_chkstk` por stack frame gigante.

## Próximas fases (em ordem)

### Fase 2: Core Driver Load/Unload + Ping
- Carregar appexhyper.sys
- Executar IOCTL_APPEX_PING
- IOCTL_APPEX_BUILD_IDENTITY
- IOCTL_APPEX_GET_VERSION
- IOCTL_APPEX_GET_CAPABILITIES
- Descarregar driver
- Confirmar sem crashes
- NENHUM VMXON, NENHUMA operação VMX

### Fase 3: VMXON/VMXOFF Controlado
- IOCTL_BOOTFAST_3A_VMXON_VMXOFF (CPU0 apenas)
- Sem VMCS, sem VMLAUNCH
- Validar _chkstk não ocorre mais

### Fase 4: VMCS Allocation (Heap Context)
- BOOTFAST-5E2: heap context, VA/PA separation
- Sem VMXON, sem VMPTRLD

### Fase 5: Incremental VMX Enablement
- Reintroduzir IOCTLs anteriormente bloqueados
- Cada fase com teste offline + runtime controlado

## Status atual
- [x] CORE-DISPATCH-SPLIT1: dispatch thin com handlers externos
- [ ] Driver load/unload + ping
- [ ] VMXON/VMXOFF CPU0
- [ ] VMCS allocation seguro
- [ ] VMLAUNCH controlado
- [ ] Runtime incremental
