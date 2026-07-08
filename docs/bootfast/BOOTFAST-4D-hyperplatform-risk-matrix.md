# BOOTFAST-4D: HyperPlatform Risk Matrix

## Risk Matrix

| # | Risk | Probability | Impact | Mitigation | Phase |
|---|---|---|---|---|---|
| R1 | HyperPlatform .sys compiles but crashes on load due to WDK/SDK version mismatch | Medium | High | Test on target Win11 build 22631; verify no unresolved imports via dumpbin | 5C |
| R2 | HVCI/VBS (Hypervisor-Protected Code Integrity) prevents VMXON | Medium | High | Check `IsVbsEnabled()` or HyperPlatform check; document as known limitation | 5C |
| R3 | Hyper-V role conflicts with HyperPlatform (only one hypervisor) | High | High | Check if Hyper-V is running; require disable before load | 5C |
| R4 | Windows Defender Credential Guard blocks Intel VT-x | Medium | Medium | Already documented by HyperPlatform README; require disable | 5C |
| R5 | Driver signing required for test/load | High | High | Test signing mode (`bcdedit /set testsigning on`); or use cert | 5C |
| R6 | IRQL issues — VMEXIT handler runs at DISPATCH_LEVEL | Low | Medium | HyperPlatform already raises IRQL; verify APPEX doesn't conflict | 5B |
| R7 | VMXOFF unload fails on some processors | Low | High | Test per-CPU teardown; follow HyperPlatform VmTermination exactly | 5D |
| R8 | Legacy APPEX VMX code conflicts with HyperPlatform VMCS | Medium | High | Remove/disable all legacy VMXON/VMLAUNCH paths before HyperPlatform | 4E |
| R9 | Adapter layer accidentally calls runtime before approval | Medium | Critical | Keep RuntimeEnabled=0 gate; hardware block on VMLAUNCH path | 4E-5A |
| R10 | License notice not preserved when distributing combined work | Low | Medium | Preserve MIT copyright in NOTICE or documentation | 4B (done) |
| R11 | Upstream build fails on newer VS versions | Low | Medium | Manual build script handles version; will maintain | Ongoing |
| R12 | EPT identity mapping conflicts with APPEX memory layout | Medium | High | Review EPT setup in HyperPlatform; may need custom EPT | 5D |
| R13 | CPU hotplug/power management callbacks untested in APPEX context | Medium | Medium | Reuse HyperPlatform callbacks; test S3/S4 transitions | 5D |
| R14 | Adapter design becomes too coupled to upstream (hard to switch to hvpp) | Low | Medium | Keep adapter interface abstract; `AppexVmxEngineHvpp` enum already exists | 4E |
| R15 | Accidentally committing upstream .sys or build artifacts | Low | Low | .gitignore for build/ and upstream/ build outputs | Now |

## Severity Scale
- **Critical**: System crash, data loss, unrecoverable freeze
- **High**: Cannot load, BSOD on load, functionality blocked
- **Medium**: Feature limitation, requires workaround
- **Low**: Minor issue, documentation gap

## Critical Path Items
1. **R3** (Hyper-V conflict) — must be checked before any VMXON attempt
2. **R5** (Signing) — must be resolved before any driver load
3. **R9** (Premature runtime) — must be enforced via gate for entire BOOTFAST-4 series

## Items Already Mitigated
- **R10** (License): ✅ MIT notice preserved in both upstream/ and third_party/ hyperplatform/
- **R11** (Build compatibility): ✅ Manual build script works with VS 2026 + WDK 10.0.28000.0
