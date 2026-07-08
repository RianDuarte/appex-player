# BOOTFAST-appexhyper-clean-core-contract

## Device e Symlink

| Item | Valor |
|------|-------|
| Device name | `\Device\APPEXHyper` |
| Symbolic link | `\DosDevices\APPEXHyper` |
| User-mode path | `\\.\APPEXHyper` |
| Service name | `APPEXHyperClean` |

## IOCTLs Permitidos

| Código | Nome | Descrição |
|--------|------|-----------|
| 0x900 | IOCTL_APPEXHYPER_CLEAN_BUILD_IDENTITY | Retorna identidade do driver |
| 0x901 | IOCTL_APPEXHYPER_CLEAN_PING | Retorna status ping com contador |

## IOCTLs Proibidos

| Código | Motivo |
|--------|--------|
| 0x903 | Runtime — proibido |
| 0x905 | Runtime2 — proibido |
| 0x8F2 | Antigo — proibido |
| 0x8F3 | Antigo — proibido |
| 0x8F4 | Antigo — proibido |
| 0x8F5 | Antigo — proibido |

## Structs

### APPEXHYPER_CLEAN_BUILD_IDENTITY
```
Size:         sizeof(APPEXHYPER_CLEAN_BUILD_IDENTITY)
Version:      APPEXHYPER_CLEAN_VERSION (1)
Magic:        'HCPA' (0x48504341)
RuntimeAllowed: 0
FinalHardBlock: 1
DriverName:   "APPEXHyperClean"
PhaseName:    "BOOTFAST-CORE-CLEAN-SCAFFOLD1"
BuildId:      __DATE__ " " __TIME__
```

### APPEXHYPER_CLEAN_PING_RESULT
```
Size:         sizeof(APPEXHYPER_CLEAN_PING_RESULT)
Version:      APPEXHYPER_CLEAN_VERSION (1)
Magic:        'HCPA' (0x48504341)
PingOk:       1
RuntimeAllowed: 0
FinalHardBlock: 1
Counter:      InterlockedIncrement64
```

## Regras

- RuntimeAllowed sempre 0.
- FinalHardBlock sempre 1.
- PingOk sempre 1.
- Counter usa InterlockedIncrement64.
- Nenhum runtime, VMX, HyperPlatform, VMCS.
