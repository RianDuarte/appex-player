# BOOTFAST-CORE-CLEAN-INTEGRATION1

| Field | Value |
|-------|-------|
| Fase | BOOTFAST-CORE-CLEAN-INTEGRATION1 |
| Objetivo | Promover clean core para nome oficial APPEXHyper |
| Driver | `appexhyper.sys` |
| Serviço | `APPEXHyper` |
| Device | `\Device\APPEXHyper` |
| IOCTLs | 0x900 (BUILD_IDENTITY), 0x901 (PING) |
| Baseline | BOOTFAST-CORE-CLEAN-RUNTIME1 PASS |

## Resultados

| Fase | Status |
|------|--------|
| Build | PASS (12.800 bytes, SHA256 feb1970e) |
| Sign | PASS (/pa OK, cert 80307DEE) |
| Deploy | MATCH=1 |
| Verify | VERIFIED=1 |
| Teste offline | PASS (29/29) |
| Runtime ciclo 1 | PASS (28/28 IOCTL) |
| Runtime ciclo 2 | PASS (28/28 IOCTL) |
| Runtime ciclo 3 | PASS (28/28 IOCTL) |

## Observações

- Driver `appexhyper.sys` (12.800 bytes) carregou com nome oficial `APPEXHyper`.
- Device `\\.\APPEXHyper` respondeu BUILD_IDENTITY e PING.
- DriverName: `APPEXHyper`, PhaseName: `BOOTFAST-CORE-CLEAN-INTEGRATION1`.
- Nenhum BSOD, nenhum minidump novo.
- Driver legado não foi tocado.
