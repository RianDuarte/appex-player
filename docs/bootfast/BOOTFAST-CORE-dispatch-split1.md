# BOOTFAST-CORE-DISPATCH-SPLIT1

## Objetivo
Refatorar `AppexDeviceControl` em `driver.c` de uma função gigante (~2342 linhas, 209 IOCTL cases) para um dispatch thin que delega para handlers externos pequenos, eliminando o risco de `_chkstk` stack probe failure.

## Causa Raiz
A função `AppexDeviceControl` acumulou milhares de linhas de switch com 209 case blocks. O compilador emite `_chkstk` quando o stack frame de uma função excede 4KB, e o kernel stack não suporta o probe. Todos os crashes 5E e 5E2 (PAGE_FAULT_IN_NONPAGED_AREA em nt!_chkstk+0x36) tiveram essa mesma causa raiz.

## O que foi feito
1. `AppexDeviceControl` reduzido para ~20 linhas (thin dispatch wrapper):
   - Extrai ioctlCode, inputLength, outputLength
   - Valida buffer nulo
   - Chama `AppexDispatchIoctl`
   - Chama `AppexCompleteDeviceControl`

2. `appex_ioctl_dispatch.c` criado com 208 handlers estáticos:
   - Cada handler é uma função separada com stack frame pequeno
   - Nenhum handler declara structs grandes ou arrays no stack
   - Todos seguem o padrão: extrair devExt, validar input, obter output buffer, chamar função existente

3. `AppexDispatchIoctl` no dispatch file:
   - Switch thin com 208 cases
   - Cada case chama um handler específico
   - Nenhuma lógica inline, nenhuma variável local grande

## Arquivos criados/modificados
- **Criado**: `driver/appexhyper/inc/appex_ioctl_dispatch.h`
- **Criado**: `driver/appexhyper/appex_ioctl_dispatch.c` (5065 linhas)
- **Modificado**: `driver/appexhyper/driver.c` (AppexDeviceControl thin, #include do dispatch)
- **Modificado**: `driver/appexhyper/build_driver.bat` (inalterado - dispatch #included em driver.c)

## Estado dos IOCTLs
- 0x903: FAIL-BLOCKED (AppexFill5eFailBlocked)
- 0x905: dispatch externo, sem VMX
- 0x8F2/0x8F4: hard-blocked (legacy blocked fill)
- 0x8F3/0x8F5: bloqueados (não existem)
- 3B2/3C: bloqueados via AppexFill3b2LegacyBlocked / AppexFill3cLegacyBlocked
- 5.4 loop: bloqueado
