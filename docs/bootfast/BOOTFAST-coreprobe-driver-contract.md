# BOOTFAST-coreprobe-driver-contract

## Driver Identity

| Property | Value |
|----------|-------|
| Nome do driver | APPEXCoreProbe |
| Nome do .sys | `appexcoreprobe.sys` |
| Nome do serviço | `APPEXCoreProbe` |
| Device name | `\Device\APPEXCoreProbe` |
| Symbolic link | `\DosDevices\APPEXCoreProbe` |
| User-mode path | `\\.\APPEXCoreProbe` |

## IOCTL Definitions

| IOCTL | Function Code | Method | Access |
|-------|--------------|--------|--------|
| IOCTL_APPEX_COREPROBE_BUILD_IDENTITY | 0x900 | METHOD_BUFFERED | FILE_ANY_ACCESS |
| IOCTL_APPEX_COREPROBE_PING | 0x901 | METHOD_BUFFERED | FILE_ANY_ACCESS |

## Output Structures

### APPEX_COREPROBE_BUILD_IDENTITY

| Field | Type | Value |
|-------|------|-------|
| Size | ULONG | sizeof(struct) |
| Version | ULONG | 1 |
| Magic | ULONG | 'PCXA' |
| RuntimeAllowed | ULONG | 0 (always) |
| FinalHardBlock | ULONG | 1 (always) |
| DriverName | CHAR[64] | "APPEXCoreProbe" |
| PhaseName | CHAR[96] | "BOOTFAST-CORE-MICRODRIVER-PROBE1" |
| BuildId | CHAR[128] | __DATE__ " " __TIME__ |

### APPEX_COREPROBE_PING_RESULT

| Field | Type | Value |
|-------|------|-------|
| Size | ULONG | sizeof(struct) |
| Version | ULONG | 1 |
| Magic | ULONG | 'PCXA' |
| PingOk | ULONG | 1 |
| RuntimeAllowed | ULONG | 0 (always) |
| FinalHardBlock | ULONG | 1 (always) |
| Counter | ULONGLONG | InterlockedIncrement64 |

## Guarantees

- RuntimeAllowed = 0 sempre
- FinalHardBlock = 1 sempre
- Nenhuma instrução VMX
- Nenhuma alocação de VMCS
- Nenhuma chamada de runtime
- Nenhuma referência ao APPEXHyper principal
- Nenhuma inclusão de arquivos antigos (driver.c, appex_ioctl_dispatch.c, HyperPlatform)
- Todos os buffers usam METHOD_BUFFERED com checagem de tamanho
- Strings copiadas com RtlStringCbCopyA/RtlStringCbPrintfA (nunca strcpy/sprintf)
- PDB e MAP preservados pós-build
