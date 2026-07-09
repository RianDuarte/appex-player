# BOOTFAST-PLAYER-APPEXHYPER-CLIENT-CONTRACT — AppexHyperClient API Contract

## API do AppexHyperClient

### Open()
Abre o device handle via `CreateFileW(APPEXHYPER_USER_PATH_W, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL)`.

Retorna `true` se o handle for válido, `false` caso contrário.

### Close()
Fecha o device handle via `CloseHandle`. Invalida o handle e marca `available = false`.

### IsAvailable()
Retorna `true` se o handle for válido e `available` for `true`.

### GetBuildIdentity()
IOCTL 0x900 — `IOCTL_APPEXHYPER_BUILD_IDENTITY`. Retorna `APPEXHYPER_BUILD_IDENTITY` com `DriverName`, `PhaseName`, `BuildId`, `RuntimeAllowed`, `FinalHardBlock`.

### Ping()
IOCTL 0x901 — `IOCTL_APPEXHYPER_PING`. Retorna `APPEXHYPER_PING_RESULT` com `PingOk` e `Counter`.

### GetVersion()
IOCTL 0x902 — `IOCTL_APPEXHYPER_GET_VERSION`. Retorna `APPEXHYPER_VERSION_RESULT` com `Major`, `Minor`, `Patch`.

### GetStatus()
IOCTL 0x906 — `IOCTL_APPEXHYPER_GET_STATUS`. Retorna `APPEXHYPER_STATUS_RESULT` com `VmxEnabled`, `VmcsAllocated`, `HyperPlatformLinked`.

### GetSafetyFlags()
IOCTL 0x907 — `IOCTL_APPEXHYPER_GET_SAFETY_FLAGS`. Retorna `APPEXHYPER_SAFETY_FLAGS_RESULT` com `AndroidBootAllowed`.

### GetAbiSummary()
IOCTL 0x909 — `IOCTL_APPEXHYPER_GET_ABI_SUMMARY`. Retorna `APPEXHYPER_ABI_SUMMARY` com `Magic`, `AbiVersion`, `RuntimeAllowed`, `FinalHardBlock`. Usado para validar o contrato: `Magic == APPEXHYPER_CONTRACT_MAGIC && AbiVersion == APPEXHYPER_CONTRACT_ABI_VERSION && RuntimeAllowed == 0 && FinalHardBlock == 1`.

### GetFullStatusSnapshot()
Executa todos os IOCTLs seguros (0x900-0x902, 0x906-0x909) em sequência e monta um `DriverStatusSnapshot` completo. Se qualquer IOCTL falhar, retorna snapshot com `LastErrorCode` e `LastErrorMessage`.

## Device Path
`\\.\APPEXHyper` — definido como `APPEXHYPER_USER_PATH_W` no shared ABI.

## Uso do Shared ABI
`shared/appexhyper/appexhyper_contract.h` — único include para todos os tipos, IOCTLs e structs. Nenhuma definição duplicada no código do Player.

## Tratamento de Driver Offline

`CreateFileW` pode falhar com:
- `ERROR_FILE_NOT_FOUND` (2): driver não instalado → `DriverAvailable = false`, mensagem "Driver not installed (service not created)"
- `ERROR_ACCESS_DENIED` (5): processo sem privilégios → `DriverAvailable = false`, mensagem "Access denied (run as Administrator)"
- `ERROR_SERVICE_DOES_NOT_EXIST` (1060): serviço não existe → `DriverAvailable = false`, mensagem "Driver service does not exist"

Nenhum desses erros é fatal. O Player continua executando normalmente e exibe "OFFLINE" no status.

## IOCTLs Proibidos (Não Usar)

| IOCTL | Function | Motivo |
|-------|----------|--------|
| 0x903 | (runtime) | Execução de guest |
| 0x904 | (runtime2) | Execução de guest |
| 0x905 | (runtime3) | Execução de guest |
| 0x8F2 | VMXON | Ativação VMX |
| 0x8F3 | VMXOFF | Desativação VMX |
| 0x8F4 | VMCS_LOAD | Carregamento VMCS |
| 0x8F5 | VMCS_UNLOAD | Descarregamento VMCS |

Esses IOCTLs não são chamados pelo AppexHyperClient. Não devem ser chamados em nenhuma circunstância até que uma fase dedicada autorize explicitamente.

## Regras

1. **Não iniciar driver automaticamente** — O AppexHyperClient não cria serviço, não chama `sc start`, não modifica o estado do driver.
2. **Não chamar VMX** — Nenhum IOCTL VMX é invocado.
3. **Não iniciar Android** — Nenhum runtime de guest ou Android é iniciado.
4. **Não usar QEMU** — QEMU não é usado como fallback ou alternativa.
