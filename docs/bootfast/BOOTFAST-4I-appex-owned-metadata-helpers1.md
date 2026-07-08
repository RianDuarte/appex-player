# BOOTFAST-4I: APPEX-Owned Metadata Helpers 1

## Objective
Create small, safe APPEX-owned helper functions for VMCS/MSR/exit-reason metadata lookups, pure bit helpers, and allowed-mask calculation — without copying any HyperPlatform code or including runtime.

## Why APPEX-Owned
All helpers are written from scratch using Intel SDM public architectural constants (VMCS field encodings, MSR indices, VM-exit reasons). No code is copied from HyperPlatform. This ensures:
- No dependency on upstream `asm.h` or `util.cpp`
- No VMX instruction execution
- No runtime activation
- Full ownership by APPEX

## Files Created

| File | Description |
|---|---|
| `driver/appexhyper/inc/appex_vmx_metadata.h` | Metadata structs, helper function declarations, encoding constants |
| `driver/appexhyper/appex_vmx_metadata.c` | Implementation, static tables |

## Helpers

| Function | Purpose | Safe? |
|---|---|---|
| `AppexVmxApplyAllowedMask(Desired, Allowed0, Allowed1)` | Apply VMX allowed-0/allowed-1 mask formula | ✅ Pure math |
| `AppexVmxBitIsSet64(Value, Bit)` | Test if a bit is set (0-63) | ✅ Pure math |
| `AppexVmxFindFieldMeta(Encoding)` | Look up VMCS field by encoding | ✅ Static table |
| `AppexVmxFindMsrMeta(Msr)` | Look up MSR by index | ✅ Static table |
| `AppexVmxFindExitReasonMeta(Reason)` | Look up VM-exit reason | ✅ Static table |
| `AppexVmxGetFieldMetaCount()` | Number of field entries | ✅ Constant |
| `AppexVmxGetMsrMetaCount()` | Number of MSR entries | ✅ Constant |
| `AppexVmxGetExitReasonMetaCount()` | Number of exit reason entries | ✅ Constant |

## Tables

### VMCS Fields (116 entries)
- Guest state: selectors, base, limit, AR bytes, CR0/3/4, RIP, RSP, RFLAGS, segments, etc.
- Host state: CR0/3/4, RIP, RSP, segments, FS/GS base, etc.
- Controls: pin-based, primary/secondary proc-based, exit, entry
- Read-only: exit reason, qualification, instruction info
- All encodings from Intel SDM Appendix B

### MSRs (35 entries)
- VMX capability MSRs: IA32_VMX_BASIC through IA32_VMX_VMFUNC
- System MSRs: IA32_EFER, IA32_FEATURE_CONTROL, IA32_PAT, IA32_APIC_BASE, etc.
- Per-CPU MSRs: IA32_FS_BASE, IA32_GS_BASE, IA32_KERNEL_GS_BASE

### Exit Reasons (61 entries)
- All standard VM-exit reasons from Intel SDM Table 24-1
- Includes `ExpectedIn1Hlt` and `FatalIfUnexpected` qualifiers

## Build/Test Results

| Test | Result |
|---|---|
| APPEX driver build | PASS |
| Metadata test `--full` | PASS (6/6 checks) |
| Subset test `--full` | PASS (4/4) |
| Bridge test `--full` | PASS (4/4) |
| Adapter test `--full` | PASS (5/5) |
| Engine selection test `--full` | PASS (4/4) |

## Source Audit
- No `__vmx_*` instructions
- No `__readmsr` / `__writemsr`
- No `VmInitialization`, `VmLaunch`, `VmmVmExitHandler`
- No `DriverEntry`, `DriverUnload`
- No `0x8F3`, `0x8F5`
- Upstream untouched (zero diff)

## Safety
- All helpers are **definitions-only or stateless pure functions**
- No kernel API calls, no memory allocation, no MSR access
- No runtime activation
- Can be called at any IRQL

## Next Phase
See `BOOTFAST-4J-hyperplatform-core-integration-decision.md`
