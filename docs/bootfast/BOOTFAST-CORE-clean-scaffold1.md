# BOOTFAST-CORE-CLEAN-SCAFFOLD1

| Field | Value |
|-------|-------|
| Fase | BOOTFAST-CORE-CLEAN-SCAFFOLD1 |
| Objetivo | Criar scaffold limpo do driver principal APPEXHyper baseado no padrão APPEXCoreProbe |
| Driver | `appexhyper_clean.sys` |
| Serviço futuro | `APPEXHyperClean` |
| Device futuro | `\Device\APPEXHyper` |
| Symlink futuro | `\DosDevices\APPEXHyper` |
| IOCTLs | 0x900 (BUILD_IDENTITY), 0x901 (PING) |
| Runtime | Proibido |
| VMX | Proibido |
| HyperPlatform | Proibido |
| Baseline | APPEXCoreProbe PASS (BOOTFAST-CORE-MICRODRIVER-PROBE1) |

## Motivo

O driver APPEXHyper principal (legado) causa BSOD `PAGE_FAULT_IN_NONPAGED_AREA` (0x50)
em `_chkstk` chamado de `appexhyper+0x5f3b`. O micro-driver APPEXCoreProbe (12.800 bytes)
provou que o ambiente de teste funciona. Agora é necessário criar um core limpo do
APPEXHyper seguindo o mesmo padrão aprovado.

## O que foi criado

- `driver/appexhyper_clean/appexhyper_clean.c` — kernel driver limpo
- `driver/appexhyper_clean/appexhyper_clean.h` — IOCTL definitions
- `driver/appexhyper_clean/build_appexhyper_clean_driver.bat` — build independente
- `driver/appexhyper_clean/sign_appexhyper_clean_driver.ps1` — assinatura
- `driver/appexhyper_clean/deploy_appexhyper_clean_driver.ps1` — deploy offline
- `driver/appexhyper_clean/verify_appexhyper_clean_driver.ps1` — verify offline
- `driver/appexhyper_clean/README.md`

## Resultados

| Fase | Status |
|------|--------|
| Build | PASS |
| Sign | PASS |
| Deploy | PASS (offline) |
| Verify | PASS (offline) |
| Testes offline | PASS |

## Status Final

**PASS** — Scaffold criado e validado offline. Nenhum driver carregado.
