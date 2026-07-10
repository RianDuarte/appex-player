# BOOTFAST-appexhyper-official-clean-contract

| Item | Valor |
|------|-------|
| sys | `appexhyper.sys` |
| Service | `APPEXHyper` |
| Device | `\Device\APPEXHyper` |
| Symlink | `\DosDevices\APPEXHyper` |
| User-mode | `\\.\APPEXHyper` |
| Deploy path | `C:\APPEXTest\appexhyper.sys` |
| Shared header | `shared/appexhyper/appexhyper_contract.h` (fonte canônica) |

## IOCTLs

| Código | Nome | Descrição |
|--------|------|-----------|
| 0x900 | IOCTL_APPEXHYPER_BUILD_IDENTITY | Retorna identity do driver |
| 0x901 | IOCTL_APPEXHYPER_PING | Retorna ping counter e safety flags |
| 0x902 | IOCTL_APPEXHYPER_GET_VERSION | Retorna versão (Major=1, Minor=0, Patch=0) |
| 0x906 | IOCTL_APPEXHYPER_GET_STATUS | Retorna estado do driver/device e flags VMX |
| 0x907 | IOCTL_APPEXHYPER_GET_SAFETY_FLAGS | Retorna todas as flags de segurança |
| 0x908 | IOCTL_APPEXHYPER_GET_BUILD_INFO | Retorna metadados completos do build |
| 0x909 | IOCTL_APPEXHYPER_GET_ABI_SUMMARY | Retorna sumário ABI |
| 0x90A | IOCTL_APPEXHYPER_GET_VMX_CAPABILITY | Retorna capacidade VMX (CPUID, MSR) |
| 0x90B | IOCTL_APPEXHYPER_VMXON_OFF_BLOCKED_CHECK | Verificação bloqueada, não executa VMXON |
| 0x90C | IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE | VMXON/VMXOFF single cycle, uma vez |
| 0x90D | IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS | VMX MSR capability (read-only, sem VMXON) |
| 0x90E | IOCTL_APPEXHYPER_VMCS_ALLOC_LOAD_ONCE | VMCS allocate, VMCLEAR, VMPTRLD, VMXOFF (one call per load) |

Proibidos: 0x903, 0x904, 0x905, 0x8F2, 0x8F3, 0x8F4, 0x8F5.

## Regras

- RuntimeAllowed = 0 em todas as respostas
- FinalHardBlock = 1 em todas as respostas
- VmxEnabled = 0, VmcsAllocated = 0, HyperPlatformLinked = 0
- LegacyDriverCompiled = 0, LegacyDriverLoaded = 0
- VmxCodePresent = 0, VmcsCodePresent = 0, AndroidBootAllowed = 0
- Sem VMX, runtime, HyperPlatform

## Phase History

| Phase | Date | Description |
|-------|------|-------------|
| BOOTFAST-CORE-CLEAN-INTEGRATION1 | 2026-07-08 | Promote clean core to official APPEXHyper |
| BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1 | 2026-07-08 | Add safe metadata IOCTLs |
| BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1 | 2026-07-09 | Shared ABI contract, 0x909 GET_ABI_SUMMARY |
| BOOTFAST-VMX-CLEAN-CAPABILITY1 | 2026-07-09 | VMX capability IOCTL 0x90A, ABI v2 |
| BOOTFAST-VMX-CLEAN-CAPABILITY-RUNTIME1 | 2026-07-09 | Runtime validation of 0x90A |
| BOOTFAST-VMX-CLEAN-VMXON-OFF1 | 2026-07-09 | VMXON/VMXOFF single cycle, 0x90B/0x90C, ABI v3 |
| BOOTFAST-VMX-CLEAN-MSR-CAPS1 | 2026-07-09 | VMX MSR caps, 0x90D, ABI v4 |
| BOOTFAST-VMCS-CLEAN-ALLOC1 | 2026-07-10 | VMCS alloc/clear/load, 0x90E, ABI v5 |
