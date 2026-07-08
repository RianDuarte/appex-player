# BOOTFAST-appexhyper-legacy-driver-frozen

## Status

| Item | Valor |
|------|-------|
| Diretório | `driver/appexhyper/` |
| Estado | Congelado (não modificado) |
| Carregado | Não |
| Build | Não (apenas clean scaffold) |
| BSOD anterior | Confirmado (PAGE_FAULT_IN_NONPAGED_AREA 0x50) |
| BOOTFAST-CORE-CLEAN-RUNTIME1 | PASS — 3 ciclos, 0 BSODs, appexhyper_clean.sys carregado com sucesso |
| Confirmação pós-runtime1 | APPEXHyper principal ainda intocado |

## O que foi preservado

O driver antigo não foi apagado, movido ou modificado. Permanece no repositório
para consulta forense.

## O que não foi incluído

- `driver/appexhyper/driver.c` NÃO foi compilado no clean scaffold.
- `driver/appexhyper/appex_ioctl_dispatch.c` NÃO foi compilado.
- Nenhum arquivo do diretório `driver/appexhyper/` foi linkado.

## IOCTLs proibidos do legado

| Código | Status |
|--------|--------|
| 0x903 | Proibido (runtime) |
| 0x905 | Proibido (runtime2) |
| 0x8F2 | Proibido |
| 0x8F3 | Proibido |
| 0x8F4 | Proibido |
| 0x8F5 | Proibido |

## Observação

O BSOD original (PAGE_FAULT_IN_NONPAGED_AREA em `_chkstk` chamado de
`appexhyper+0x5f3b`) não foi repetido. O clean scaffold de 12-30 KB
não causa stack overflow.
