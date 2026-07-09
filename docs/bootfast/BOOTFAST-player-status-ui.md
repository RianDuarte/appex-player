# BOOTFAST-PLAYER-STATUS-UI — APPEX Player Driver Status UI

## Localização Atual
O status do driver é exibido no console via `engine-core/src/Engine.cpp`, dentro do método `Run()`, imediatamente após a inicialização do Engine e antes do loop principal.

```cpp
// engine-core/src/Engine.cpp — Run()
AppexHyperClient client;
DriverStatusSnapshot status = client.GetFullStatusSnapshot();
// exibe no console via printf
```

## Campos Exibidos

| Campo | Origem | Descrição |
|-------|--------|----------|
| Status | DriverAvailable | "ONLINE" ou "OFFLINE" |
| Driver | DriverName | Nome do driver (ex: "APPEXHyper") |
| Phase | PhaseName | Nome da fase (ex: "BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1") |
| Build | BuildId | Identificador do build |
| Version | VersionMajor.Minor.Patch | Versão do driver |
| ABI | AbiOk | "OK" ou "MISMATCH" |
| Runtime | RuntimeAllowed | "ALLOWED" ou "LOCKED" |
| HardBlock | FinalHardBlock | "ACTIVE" ou "INACTIVE" |
| VMX | VmxEnabled | "ENABLED" ou "DISABLED" |
| VMCS | VmcsAllocated | "ALLOCATED" ou "NOT ALLOCATED" |
| HyperPlatform | HyperPlatformLinked | "LINKED" ou "NOT LINKED" |
| Android Boot | AndroidBootAllowed | "ALLOWED" ou "BLOCKED" |
| Ping Counter | PingCounter | Número de pings respondidos |

## Estados Visuais

### Driver Offline
```
Status:        OFFLINE
Error:         [2] Driver not installed (service not created)
Timestamp:     2026-07-09 14:30:00
```
Exibido quando `CreateFileW` falha. O Player continua rodando normalmente.

### Driver Online / Safe
```
Status:        ONLINE
Driver:        APPEXHyper
Phase:         BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1
ABI:           OK
Runtime:       LOCKED
HardBlock:     ACTIVE
VMX:           DISABLED
VMCS:          NOT ALLOCATED
```
Estado esperado: RuntimeAllowed=0, FinalHardBlock=1.

### ABI Mismatch
```
ABI:           MISMATCH
```
Ocorre se `Magic != APPEXHYPER_CONTRACT_MAGIC` ou `AbiVersion != APPEXHYPER_CONTRACT_ABI_VERSION` ou `RuntimeAllowed != 0` ou `FinalHardBlock != 1`. Indica que o driver não corresponde ao contrato esperado.

### Runtime Locked
```
Runtime:       LOCKED
```
RuntimeAllowed=0. Estado esperado e seguro. Indica que runtime VMX/guest não está disponível — o driver está em modo de segurança.

### Error
```
Status:        OFFLINE
Error:         [5] Access denied (run as Administrator)
```
Exibido quando o device file abre mas um IOCTL falha, ou quando o acesso é negado.

## Notas Importantes

1. **Não mostrar "Android Ready"** — Nenhum runtime Android foi executado. O campo `AndroidBootAllowed` pode estar como "ALLOWED" (se o safety flag permitir), mas isso NÃO significa que Android está pronto para bootar.
2. **RuntimeAllowed=0 e FinalHardBlock=1 são esperados** — Este é o estado correto do driver limpo. O driver não deve ter runtime habilitado até que fases futuras autorizem explicitamente.
3. **A UI atual é console-only** — `launcher-ui/AppexLauncher` é um scaffold WPF vazio. Não há interface gráfica. Quando a GUI for implementada, o `DriverStatusSnapshot` deverá ser exibido na janela principal.

## Formato de Saída (Console)
```
=== APPEXHyper Driver Status ===
  Status:        ONLINE
  Driver:        APPEXHyper
  Phase:         BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1
  Build:         abc1234
  Version:       1.0.0
  ABI:           OK
  Runtime:       LOCKED
  HardBlock:     ACTIVE
  VMX:           DISABLED
  VMCS:          NOT ALLOCATED
  HyperPlatform: NOT LINKED
  Android Boot:  BLOCKED
  Ping Counter:  0
  Timestamp:     2026-07-09 14:30:00
=================================
```
