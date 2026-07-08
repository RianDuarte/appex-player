# BOOTFAST-runtime-remains-frozen

**Estado do congelamento de runtime — BOOTFAST-CORE-MINIMAL-STABLE1**

---

## Kill switches ativos

Todos os kill switches que bloqueiam runtime permanecem congelados:

| Global | Valor | Efeito |
|--------|-------|--------|
| `g_51iEnableLinuxRuntime` | 0 | Linux runtime bloqueado |
| `g_51hEnableLinuxPreflight` | 0 | Preflight grande bloqueado |
| `g_51hEnableLinuxSparsePreflight` | 0 | Sparse preflight bloqueado |
| `g_51iEnableLinuxVmcsDryRun` | 0 | VMCS dry-run bloqueado |
| `g_51ossRefcore2HardBlock` | 1 | VMXON real bloqueado |
| `g_51ossRefcore2AllowVmxonReal` | 0 | VMXON real bloqueado |
| `g_51rAllowVmcs3FullSetupAudit` | 0 | VMCS3 bloqueado |
| `g_51sAllowVmcs4EntryPreflight` | 0 | VMCS4 bloqueado |
| `g_51tAllowGuest0Readiness` | 0 | Guest readiness bloqueado |
| `g_51vAllowEntry0VmlaunchSmoke` | 0 | VMLAUNCH bloqueado |
| `g_54fHardBlockRuntimeAfterBsod` | 1 | 5.4 runtime scaffold bloqueado |
| `g_54fAllowRuntimeGateScaffold` | 0 | Runtime scaffold bloqueado |

## IOCTLs de runtime congelados

| IOCTL | Status |
|-------|--------|
| 0x903 (5E VMCS ALLOC) | `STATUS_NOT_SUPPORTED` |
| 0x905 (5E2 VMCS ALLOC) | `STATUS_NOT_SUPPORTED` |
| 0x8F2 (3B2 VMLAUNCH) | `STATUS_NOT_SUPPORTED` |
| 0x8F4 (3C PREFLIGHT) | `STATUS_NOT_SUPPORTED` |
| 0x8F3 (3x RUNTIME) | Ausente |
| 0x8F5 (3C RUNTIME2) | Ausente |
| 0x8AD (50A BOOT) | Bloqueado por kill switch |
| 0x8B1 (50B RUNTIME) | Bloqueado por kill switch |
| 0x8B4 (50D RUNTIME) | Bloqueado por `g_50dEnableRuntime` |
| 0x8BB (51I RUNTIME) | Bloqueado por `g_51iEnableLinuxRuntime=0` |

## IOCTLs seguros disponíveis

| IOCTL | Código | Handler |
|-------|--------|---------|
| PING | 0x800 | `Handle_PING` — sem VMX, sem runtime |
| GET_VERSION | 0x801 | `Handle_GET_VERSION` — query version struct |
| GET_CAPABILITIES | 0x802 | `Handle_GET_CAPABILITIES` — query CPU caps |
| BUILD_IDENTITY | 0x904 | `Handle_BUILD_IDENTITY` — build provenance |

## Conclusão

Runtime permanece **completamente congelado**. Nenhum IOCTL de runtime, VMX, VMLAUNCH, VMRESUME ou alocação de VMCS pode ser acionado através dos handlers de IOCTL seguros. O driver carregado com test signing responde apenas a PING, GET_VERSION, GET_CAPABILITIES e BUILD_IDENTITY.
