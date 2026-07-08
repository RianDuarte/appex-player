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

| Código | Nome | Descrição |
|--------|------|-----------|
| 0x900 | IOCTL_APPEXHYPER_OFFICIAL_BUILD_IDENTITY | Retorna identity do driver |
| 0x901 | IOCTL_APPEXHYPER_OFFICIAL_PING | Retorna ping counter e safety flags |
| 0x902 | IOCTL_APPEXHYPER_OFFICIAL_GET_VERSION | Retorna versão (Major=1, Minor=0, Patch=0) |
| 0x906 | IOCTL_APPEXHYPER_OFFICIAL_GET_STATUS | Retorna estado do driver/device e flags VMX |
| 0x907 | IOCTL_APPEXHYPER_OFFICIAL_GET_SAFETY_FLAGS | Retorna todas as flags de segurança |
| 0x908 | IOCTL_APPEXHYPER_OFFICIAL_GET_BUILD_INFO | Retorna metadados completos do build |

Proibidos: 0x903, 0x905, 0x904, 0x8F2, 0x8F3, 0x8F4, 0x8F5.

## Regras

- RuntimeAllowed = 0 em todas as respostas
- FinalHardBlock = 1 em todas as respostas
- VmxEnabled = 0, VmcsAllocated = 0, HyperPlatformLinked = 0
- LegacyDriverCompiled = 0, LegacyDriverLoaded = 0
- VmxCodePresent = 0, VmcsCodePresent = 0, AndroidBootAllowed = 0
- Sem VMX, runtime, HyperPlatform

## Structs

### APPEXHYPER_OFFICIAL_BUILD_IDENTITY (0x900)
| Campo | Tipo | Valor |
|-------|------|-------|
| Size | ULONG | sizeof |
| Version | ULONG | 1 |
| Magic | ULONG | 'HCPA' |
| RuntimeAllowed | ULONG | 0 |
| FinalHardBlock | ULONG | 1 |
| DriverName[64] | CHAR | "APPEXHyper" |
| PhaseName[96] | CHAR | "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1" |
| BuildId[128] | CHAR | timestamp |

### APPEXHYPER_OFFICIAL_PING_RESULT (0x901)
| Campo | Tipo | Valor |
|-------|------|-------|
| Size | ULONG | sizeof |
| Version | ULONG | 1 |
| Magic | ULONG | 'HCPA' |
| PingOk | ULONG | 1 |
| RuntimeAllowed | ULONG | 0 |
| FinalHardBlock | ULONG | 1 |
| Counter | ULONGLONG | InterlockedIncrement64 |

### APPEXHYPER_OFFICIAL_VERSION_RESULT (0x902)
| Campo | Tipo | Valor |
|-------|------|-------|
| Size | ULONG | sizeof |
| Version | ULONG | 1 |
| Magic | ULONG | 'HCPA' |
| Major | ULONG | 1 |
| Minor | ULONG | 0 |
| Patch | ULONG | 0 |
| RuntimeAllowed | ULONG | 0 |
| FinalHardBlock | ULONG | 1 |

### APPEXHYPER_OFFICIAL_STATUS_RESULT (0x906)
| Campo | Tipo | Valor |
|-------|------|-------|
| Size | ULONG | sizeof |
| Version | ULONG | 1 |
| Magic | ULONG | 'HCPA' |
| DriverLoaded | ULONG | 1 |
| DeviceReady | ULONG | 1 |
| RuntimeAllowed | ULONG | 0 |
| FinalHardBlock | ULONG | 1 |
| VmxAvailableReported | ULONG | 0 |
| VmxEnabled | ULONG | 0 |
| VmcsAllocated | ULONG | 0 |
| HyperPlatformLinked | ULONG | 0 |

### APPEXHYPER_OFFICIAL_SAFETY_FLAGS_RESULT (0x907)
| Campo | Tipo | Valor |
|-------|------|-------|
| Size | ULONG | sizeof |
| Version | ULONG | 1 |
| Magic | ULONG | 'HCPA' |
| RuntimeAllowed | ULONG | 0 |
| FinalHardBlock | ULONG | 1 |
| LegacyDriverCompiled | ULONG | 0 |
| LegacyDriverLoaded | ULONG | 0 |
| HyperPlatformLinked | ULONG | 0 |
| VmxCodePresent | ULONG | 0 |
| VmcsCodePresent | ULONG | 0 |
| AndroidBootAllowed | ULONG | 0 |
| Reserved | ULONG | 0 |

### APPEXHYPER_OFFICIAL_BUILD_INFO_RESULT (0x908)
| Campo | Tipo | Valor |
|-------|------|-------|
| Size | ULONG | sizeof |
| Version | ULONG | 1 |
| Magic | ULONG | 'HCPA' |
| RuntimeAllowed | ULONG | 0 |
| FinalHardBlock | ULONG | 1 |
| DriverName[64] | CHAR | "APPEXHyper" |
| PhaseName[96] | CHAR | "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1" |
| BuildId[128] | CHAR | timestamp |
| SourceMode[64] | CHAR | "OFFICIAL_CLEAN_CORE" |
| SafetyMode[64] | CHAR | "NO_VMX_NO_RUNTIME_FINAL_HARDBLOCK" |

## Phase History

| Phase | Date | Description |
|-------|------|-------------|
| BOOTFAST-CORE-CLEAN-INTEGRATION1 | 2026-07-08 | Promote clean core to official APPEXHyper |
| BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1 | 2026-07-08 | Add safe metadata IOCTLs |
