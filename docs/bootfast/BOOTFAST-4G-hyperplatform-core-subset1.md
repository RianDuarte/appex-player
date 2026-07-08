# BOOTFAST-4G: HyperPlatform Core Subset 1 — Safe Definitions

## Objective
Create and compile within APPEX a safe subset of HyperPlatform type definitions (ia32_type.h, common.h), without asm.h, VMX runtime, DriverEntry, or any executable VMX instructions.

## Files Created

| File | Description |
|---|---|
| `driver/appexhyper/inc/appex_hyperplatform_subset.h` | Subset status header with state enum and query functions |
| `driver/appexhyper/oss/hyperplatform_subset/appex_hyperplatform_subset.c` | Subset status implementation |
| `driver/appexhyper/oss/hyperplatform_subset/include/hp_common_subset.h` | Safe definitions from upstream `common.h` (MIT preserved) |
| `driver/appexhyper/oss/hyperplatform_subset/include/hp_ia32_type_subset.h` | Safe definitions from upstream `ia32_type.h` (MIT preserved) |

## Definitions Included

### From common.h (hp_common_subset.h)
- `kHyperPlatformCommonPoolTag` constant
- `HyperPlatformBugCheck` enum
- `IsX64()` and `IsReleaseBuild()` constexpr functions
- No `HYPERPLATFORM_COMMON_DBG_BREAK` or `HYPERPLATFORM_COMMON_BUG_CHECK` macros (excluded — contain `__debugbreak()` / `KeBugCheckEx()`)

### From ia32_type.h (hp_ia32_type_subset.h)
- `kVmxMaxVmcsSize`, `kHyperVCpuidInterface` constants
- `FlagRegister` union (EFLAGS/RFLAGS bitfields)
- `GpRegistersX64`, `GpRegistersX86` structs
- `Msr` enum (key IA32 MSR indices)
- `VmcsField` enum (all major VMCS field encodings)
- `VmxExitReason` enum (all exit reasons)
- `Cr0`, `Cr4` unions
- `VmxPinBasedControls`, `VmxProcessorBasedControls`, `VmxSecondaryProcessorBasedControls`, `VmxVmExitControls`, `VmxVmEntryControls` unions
- No `#pragma clang` (removed — harmless but not needed)
- No inline assembly
- No executable code

## License
- All derived files preserve the MIT copyright notice from upstream:
  `Copyright (c) 2015-2019, Satoshi Tanda. All rights reserved.`
- Upstream remains untouched in `third_party/hyperplatform/upstream/`
- `git diff -- third_party/hyperplatform/upstream` = zero diff

## Subset Status

| Field | Expected | Actual | Status |
|---|---|---|---|
| `SubsetCompiled` | 1 | 1 | PASS |
| `Ia32TypesAvailable` | 1 | 1 | PASS |
| `CommonDefinitionsAvailable` | 1 | 1 | PASS |
| `VmxConstantsAvailable` | 1 | 1 | PASS |
| `MsrConstantsAvailable` | 1 | 1 | PASS |
| `UpstreamUnmodified` | 1 | 1 | PASS |
| `LicenseNoticePreserved` | 1 | 1 | PASS |
| `IncludesAsmHeader` | 0 | 0 | PASS |
| `IncludesRuntimeSource` | 0 | 0 | PASS |
| `IncludesDriverEntry` | 0 | 0 | PASS |
| `IncludesVmxInstructions` | 0 | 0 | PASS |
| `RuntimeLinked` | 0 | 0 | PASS |
| `RuntimeEnabled` | 0 | 0 | PASS |

## Build/Test Results

| Test | Result |
|---|---|
| APPEX driver build | PASS (499,712 bytes) |
| Subset test `--full` | PASS (4/4 checks) |
| Bridge test `--full` | PASS (4/4 checks) |
| Adapter test `--full` | PASS (5/5 checks) |
| Engine selection test `--full` | PASS (4/4 checks) |

## Source Audit
- No `__vmx_on`, `__vmx_vmlaunch`, `__vmx_vmread`, `__vmx_vmresume` in files
- No `VmInitialization(`, `VmLaunch(`, `VmTermination(`, `VmmVmExitHandler(`
- No `0x8F3`, `0x8F5`, `runtime_1hlt`
- Zero diff against upstream

## Risks
- None identified — subset is pure definitions-only with no executable paths
- Future upstream changes to `ia32_type.h` would need manual sync to subset files

## Next Phase
See `BOOTFAST-4H-hyperplatform-core-compile-plan.md`
