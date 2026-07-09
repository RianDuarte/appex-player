# BOOTFAST-PLAYER-DRIVER-STATUS1 — APPEX Player Driver Status Integration

## Objetivo da Fase
Integrar o APPEX Player com o driver APPEXHyper usando o shared ABI contract, criando uma camada user-mode client e exibindo o status do driver na saída do Player.

## Status: PASS-OFFLINE
Todas as condições offline foram validadas (23/23 PASS). O runtime test foi pulado porque TestSigning está OFF — exigiria reboot para ativar. Será executado em fase dedicada futura se necessário.

## Player Localizado

- **Framework:** C++20 / CMake
- **Entrypoint:** `src/main.cpp`
- **Core library:** `engine-core` (static library)
- **Arquitetura:** `Engine` → `ModuleManager` → módulos (IHypervisorBackend, IInputEngine, IRenderBridge, etc.)
- **UI atual:** `launcher-ui/AppexLauncher` — WPF scaffold vazio (sem arquivos .cs ou .xaml)
- **Build presets:** `CMakePresets.json` — debug (Vcpkg, tests ON) e release (static, tests OFF)

## AppexHyperClient Criado

### Paths
- `engine-core/modules/AppexHyperClient.hpp` — header da classe client
- `engine-core/src/AppexHyperClient.cpp` — implementação

### API
- `Open()` — `CreateFileW(APPEXHYPER_USER_PATH_W, ...)`
- `Close()` — `CloseHandle`
- `IsAvailable()` — verifica se device handle está válido
- `GetFullStatusSnapshot()` — executa todos os IOCTLs seguros e retorna `DriverStatusSnapshot`

### DriverStatusSnapshot
Campos: DriverAvailable, DeviceOpen, AbiOk, DriverName, PhaseName, BuildId, VersionMajor/Minor/Patch, RuntimeAllowed, FinalHardBlock, VmxEnabled, VmcsAllocated, HyperPlatformLinked, AndroidBootAllowed, PingOk, PingCounter, LastErrorCode, LastErrorMessage, Timestamp.

## IOCTLs Usados

| IOCTL | Function | Descrição |
|-------|----------|----------|
| 0x900 | BUILD_IDENTITY | Nome do driver, fase, build, RuntimeAllowed, FinalHardBlock |
| 0x901 | PING | PingOk, contador |
| 0x902 | GET_VERSION | Major, Minor, Patch |
| 0x906 | GET_STATUS | VmxEnabled, VmcsAllocated, HyperPlatformLinked |
| 0x907 | GET_SAFETY_FLAGS | AndroidBootAllowed |
| 0x909 | GET_ABI_SUMMARY | Magic, AbiVersion, RuntimeAllowed, FinalHardBlock |

IOCTLs proibidos (runtime, VMX) NÃO foram usados: 0x903-0x905, 0x8F2-0x8F5.

## Runtime Test
Pulado. Driver compilado (13.824 bytes, 0 legacy refs) e assinado com cert APPEX Test (self-signed, /pa OK, /kp falha esperada). TestSigning OFF — reboot necessário para carregar driver. Nenhum VMX/runtime/Android executado.

## Resultado Offline

`tests/native-backend/test_appex_player_driver_status_offline.cpp`:
- 23/23 PASS, 0/23 FAIL
- Seções: shared ABI, IOCTLs seguros, IOCTLs proibidos, QEMU ausente, safety contract, driver offline (CreateFile → ERROR_FILE_NOT_FOUND tratado como "Driver Offline")
