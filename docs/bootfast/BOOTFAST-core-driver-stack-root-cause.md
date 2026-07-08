# BOOTFAST-CORE-DRIVER-STACK-ROOT-CAUSE

## Histórico de Crashes
Todos os crashes abaixo tiveram a MESMA causa raiz:

| Fase | BSOD | Offset | Data |
|------|------|--------|------|
| 5.0D | 0x50 PAGE_FAULT_IN_NONPAGED_AREA | appexhyper+0x295e | 26/06 |
| 5E (0x903) | 0x50 PAGE_FAULT_IN_NONPAGED_AREA | appexhyper+0x5e7f | 07/07 |
| 5E2 (0x905) | 0x50 PAGE_FAULT_IN_NONPAGED_AREA | appexhyper+0x5e7f | 08/07 |

## Causa Raiz Única
`AppexDeviceControl` em `driver.c` tornou-se uma função gigante com:
- ~2342 linhas de corpo
- 209 IOCTL case blocks no switch
- Dezenas de variáveis locais (structs grandes, arrays, ponteiros)
- Stack frame estimado > 4KB

O compilador MSVC emite `_chkstk` (stack probing) quando uma função aloca mais de 4KB de stack. A função `_chkstk` toca cada página do novo frame para garantir que está comprometida. Quando o kernel stack disponível é insuficiente para o probe, ocorre PAGE_FAULT_IN_NONPAGED_AREA.

## Stack trace típico
```
nt!KeBugCheckEx
nt!MiSystemFault
nt!MmAccessFault
nt!KiPageFault
nt!_chkstk+0x36          ← probe de pilha falhou
appexhyper+0x5e7f         ← dentro de AppexDeviceControl
```

## Evidência
- Arg1 do bugcheck: endereço próximo ao fundo do kernel stack
- Arg2: 0 (leitura) - _chkstk faz `test byte ptr [r11], r11b`
- Arg3: nt!_chkstk+0x36 - instruction pointer exato do probe
- PROCESS_NAME: sempre `test_appex_5e_*` (runtime test executando IOCTL)

## Mitigação
BOOTFAST-CORE-DISPATCH-SPLIT1: `AppexDeviceControl` foi refatorado para:
- ~20 linhas (thin dispatch)
- 0 variáveis locais grandes
- 0 arrays no stack
- Delega todo processamento para handlers externos com stack frames pequenos
