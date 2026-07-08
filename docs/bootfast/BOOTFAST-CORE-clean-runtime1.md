# BOOTFAST-CORE-CLEAN-RUNTIME1

| Field | Value |
|-------|-------|
| Fase | BOOTFAST-CORE-CLEAN-RUNTIME1 |
| Objetivo | Primeiro runtime seguro do APPEXHyperClean core |
| Driver | `appexhyper_clean.sys` (12.800 bytes) |
| Serviço | `APPEXHyperClean` |
| Device | `\Device\APPEXHyper` / `\\.\APPEXHyper` |
| IOCTLs | 0x900 (BUILD_IDENTITY), 0x901 (PING) |
| Baseline | APPEXCoreProbe runtime PASS + BOOTFAST-CORE-CLEAN-SCAFFOLD1 PASS |

## Resultados

| Fase | Status |
|------|--------|
| Precheck | PASS (TestSigning ON, SecureBoot OFF, HVCI 0, APPEXHyper 1060) |
| Build | PASS (12.800 bytes, SHA256 453824f2) |
| Sign | PASS (/pa PASS, cert 1BCF557B) |
| Deploy | MATCH=1 |
| Verify | VERIFIED=1 |
| Teste user-mode | Compilado (150.528 bytes) |
| Runtime ciclo 1 | PASS (28/28 IOCTL) |
| Runtime ciclo 2 | PASS (28/28 IOCTL) |
| Runtime ciclo 3 | PASS (28/28 IOCTL) |

## Observações

- Counter PING reseta para 1 a cada load do driver (global reinicializada).
- PhaseName retorna `BOOTFAST-CORE-CLEAN-SCAFFOLD1` (herdado do scaffold, contém `BOOTFAST-CORE-CLEAN`).
- Magic `0x48435041` = `'HCPA'` (APPEXHYPER_CLEAN_MAGIC).
- Nenhum BSOD em 3 ciclos.
- Nenhum minidump novo.
- APPEXHyper principal intocado (1060).
