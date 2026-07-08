# BOOTFAST-appexhyper-main-remains-frozen

## Status do APPEXHyper Principal

**APPEXHyper não foi tocado durante esta fase.**

- APPEXHyper principal não foi modificado
- APPEXHyper não foi carregado
- Nenhum IOCTL foi enviado para APPEXHyper
- Nenhum runtime do APPEXHyper foi ativado
- O BSOD anterior (PAGE_FAULT_IN_NONPAGED_AREA) não foi repetido

## Proibições Mantidas

| Operação | Status |
|----------|--------|
| 0x903 | BLOQUEADO |
| 0x905 | BLOQUEADO |
| 0x8F2 | BLOQUEADO |
| 0x8F3 | AUSENTE |
| 0x8F4 | BLOQUEADO |
| 0x8F5 | AUSENTE |
| VMXON | NÃO EXECUTADO |
| VMLAUNCH | NÃO EXECUTADO |
| Runtime | CONGELADO |

## Apenas APPEXCoreProbe

O micro-driver APPEXCoreProbe é um projeto separado:
- Pasta própria: `driver/appexcoreprobe/`
- Build independente
- Assinatura própria
- Deploy em `C:\APPEXCoreProbeTest\` (não C:\APPEXTest\)
- Serviço `APPEXCoreProbe` (não APPEXHyper)
- Nenhum arquivo do APPEXHyper foi alterado

## Se APPEXCoreProbe PASSAR

Isso confirma que o ambiente de test signing, carga e IOCTL seguro funciona.
O problema está no corpo do driver APPEXHyper principal.

## Se APPEXCoreProbe FALHAR

Isso sugere um problema de ambiente (test signing, assinatura, WDK, linker) ou no próprio design mínimo.
