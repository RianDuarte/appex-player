# BOOTFAST-CLEAN-CORE-NEXT-STEP-AFTER-VMX-CAPABILITY1

## Próxima Fase Recomendada

**BOOTFAST-VMX-CLEAN-VMXON-OFF1**

## Pré-requisitos

Executar VMXON-OFF1 **somente se**:

- [ ] `VmxAllowedForNextPhase == 1` (confirmado via IOCTL 0x90A runtime)
- [ ] TestSigning está ON
- [ ] Sem BSOD na fase atual
- [ ] Capability result coerente em 3 ciclos de runtime

## O Que VMXON-OFF1 Deve Fazer

1. Alocar VMXON region (nonpaged, alinhado a 4 KB)
2. Setar CR4.VMXE
3. Executar VMXON
4. Executar VMXOFF
5. Limpar CR4.VMXE
6. Liberar VMXON region
7. Não executar VMCS
8. Não executar VMLAUNCH
9. Não executar guest

## O Que Ainda Está Bloqueado

- Runtime (IOCTLs 0x903-0x905) permanece proibido
- VMCS (IOCTLs 0x8F4-0x8F5) permanece proibido
- Android permanece bloqueado
- QEMU permanece bloqueado
- Driver legado permanece congelado
