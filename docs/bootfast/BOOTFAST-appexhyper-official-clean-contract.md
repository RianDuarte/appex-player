# BOOTFAST-appexhyper-official-clean-contract

| Item | Valor |
|------|-------|
| sys | `appexhyper.sys` |
| Service | `APPEXHyper` |
| Device | `\Device\APPEXHyper` |
| Symlink | `\DosDevices\APPEXHyper` |
| User-mode | `\\.\APPEXHyper` |
| Deploy path | `C:\APPEXTest\appexhyper.sys` |

## IOCTLs

| Código | Nome |
|--------|------|
| 0x900 | IOCTL_APPEXHYPER_OFFICIAL_BUILD_IDENTITY |
| 0x901 | IOCTL_APPEXHYPER_OFFICIAL_PING |

Proibidos: 0x903, 0x905, 0x8F2, 0x8F3, 0x8F4, 0x8F5.

## Regras

- RuntimeAllowed = 0
- FinalHardBlock = 1
- PingOk = 1
- Counter = InterlockedIncrement64
- Sem VMX, runtime, HyperPlatform
