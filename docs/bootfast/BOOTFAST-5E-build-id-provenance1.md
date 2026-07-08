# BOOTFAST-5E-BUILD-ID-PROVENANCE1

**Status:** IMPLEMENTED
**Phase:** Build/Deploy Provenance Guard

## Objective
Prevent runtime execution with a binary that does not match the current source code.
After BOOTFAST-5E-SAFE-RETRY1 crashed with a binary mismatch, this phase adds
mandatory identity verification before any IOCTL runtime call.

## What was added

### 1. Build Identity (`inc/appex_build_identity.h`, `appex_build_identity.c`)
- Static identity embedded at compile time: phase name, build ID (major.minor.patch), date, time
- `APPEX_GIT_HEAD` macro (default "unknown") for git hash
- Identity IOCTL at function code **0x904** (safe, no VMX, no runtime)

### 2. IOCTL `IOCTL_APPEX_BUILD_IDENTITY` (0x904)
- No VMXON, VMXOFF, VMPTRLD, VMCLEAR, VMREAD, VMWRITE, VMLAUNCH, VMRESUME
- Output: `APPEX_BUILD_IDENTITY` struct with `RuntimeAllowed=0`, `FinalHardBlock=1`
- Function code 0x904 avoids forbidden 0x8F3/0x8F5 range

### 3. Deploy guard (`scripts/bootfast/prepare_appex_driver_for_runtime.ps1`)
- Cleans old build, rebuilds, computes SHA256 of .sys
- Copies to C:\APPEXTest, recomputes hash
- Aborts if source and destination hashes mismatch
- Writes `build_manifest.txt` to C:\APPEXTest

### 4. METHOD_BUFFERED fix (`appex_5e_vmcs_alloc.c`)
- `RuntimeEnableOnce` and `RequestedCycles` are now saved **BEFORE** `ClearResult`
- Fixes the zero-loss bug where METHOD_BUFFERED reuses the same buffer for input/output

### 5. User-mode test updated (`test_appex_5e_vmcs_alloc_runtime.cpp`)
- Calls `IOCTL_APPEX_BUILD_IDENTITY` before any `IOCTL_APPEX_5E_VMCS_ALLOC`
- Aborts if phase name, RuntimeAllowed, or FinalHardBlock mismatch

## Files created/modified
- `driver/appexhyper/inc/appex_build_identity.h` (new)
- `driver/appexhyper/appex_build_identity.c` (new)
- `driver/appexhyper/inc/appexhyper.h` (added IOCTL_APPEX_BUILD_IDENTITY)
- `driver/appexhyper/driver.c` (added handler call)
- `driver/appexhyper/appexhyper.vcxproj` (added new source/header)
- `driver/appexhyper/appex_5e_vmcs_alloc.c` (METHOD_BUFFERED fix)
- `tests/native-backend/test_appex_5e_vmcs_alloc_runtime.cpp` (identity check)
- `tests/native-backend/test_appex_build_identity_offline.cpp` (new)
- `tests/native-backend/test_appex_5e_method_buffered_offline.cpp` (new)
- `scripts/bootfast/prepare_appex_driver_for_runtime.ps1` (new)
- `docs/bootfast/BOOTFAST-5E-build-id-provenance1.md` (this file)
- `docs/bootfast/BOOTFAST-5E-safe-retry-invalidated-by-binary-mismatch.md`
- `docs/bootfast/BOOTFAST-runtime-binary-verification-rule.md`
