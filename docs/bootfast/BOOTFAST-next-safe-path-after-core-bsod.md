# BOOTFAST-next-safe-path-after-core-bsod

## Plano Sugerido

### Opção A: BOOTFAST-CORE-BSOD-FIX1
- **Descrição**: Corrigir a causa exata do stack overflow no driver atual
- **Pré-requisito**: Causa exata identificada (parcialmente — stack overflow confirmado, mas função exata não mapeada sem PDB)
- **Ação**: Reduzir stack frame da função em offset `0x5f3b` (atualmente não identificada sem .map/.pdb)
- **Risco**: Sem .map, não sabemos qual função está em 0x5f3b. Tentativa cega pode não resolver.

### Opção B: BOOTFAST-CORE-MICRODRIVER-PROBE1 (RECOMENDADO)
- **Descrição**: Criar driver mínimo separado `APPEXHyperCoreProbe` com apenas:
  - DriverEntry, Unload, CreateClose, DeviceControl
  - IOCTL_PING (0x800)
  - IOCTL_BUILD_IDENTITY (0x904)
  - Zero VMX, zero runtime, zero HyperPlatform, zero APPEX legacy
  - Build/Sign/Deploy/Load/Unload independente
- **Vantagem**: Isola completamente se o BSOD é do driver grande ou da estrutura básica
- **Risco**: Baixo — driver mínimo não tem código ofensivo

### Opção C: Reduzir driver atual
- **Descrição**: Remover progressivamente funções grandes do driver atual
- **Problema**: O código fonte está em ~12050 linhas (driver.c) + 5467 (dispatch). Sem .map não sabemos de onde vem o crash.

## Recomendação Principal

**Opção B** — micro-driver `APPEXHyperCoreProbe`.

Justificativa:
1. Causa NÃO é 100% identificada (offset mapeado, mas função exata não)
2. O driver atual é muito grande para debug cego
3. Micro-driver isola o problema de forma limpa
4. Se o micro-driver carregar sem BSOD, o problema está no código grande/stale do driver atual
5. Se o micro-driver também crashar, o problema é na base (assinatura, linkage, etc.)

## Riscos
- **Risco A-Ineficaz**: Tentar corrigir offset cego sem .map pode não resolver
- **Risco B-Tempo**: Criar micro-driver leva tempo adicional
- **Risco C-Incompleto**: Reduzir driver atual não garante que a função ofensora seja removida
