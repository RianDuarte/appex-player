# Fase 4.7B — Controlled VMCS Smoke Test (No-Launch)

## Goal
Execute a controlled VMCS smoke sequence on a single pinned processor:

```
CR4.VMXE ON → VMXON → VMCLEAR → VMPTRLD → VMWRITE/VMREAD (safe fields) → VMCLEAR → VMXOFF → CR4 restore
```

No `VMLAUNCH`, no `VMRESUME`, no `INVEPT`, no guest code, no destructive runtime.

## Implementation

### New IOCTL
- **`IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH`** (0x83D) — `METHOD_BUFFERED`, `FILE_ANY_ACCESS`.

### New Output Struct
- **`APPEX_VMCS_SMOKE_TEST_RESULT`** (~264 bytes)
  - `Size`, `Version`, `TargetCpu`
  - `RuntimeExecuted`, `VmxonExecuted/VmxonSucceeded`, `VmxoffExecuted/VmxoffSucceeded`
  - `VmlaunchExecuted`, `VmresumeExecuted`, `InveptExecuted`
  - `VmclearExecuted/VmclearSucceeded`, `VmptrldExecuted/VmptrldSucceeded`
  - `VmwriteExecuted/VmwriteSucceeded`, `VmreadExecuted/VmreadSucceeded`
  - `FinalVmclearExecuted/FinalVmclearSucceeded`
  - `Cr4Original`, `Cr4WithVmxe`, `Cr4Restored`
  - `Ia32VmxBasic`, `VmcsRevisionId`
  - `VmxonRegionPa`, `VmcsRegionPa`, `VmInstructionError`
  - `TestField`, `TestValueWritten`, `TestValueRead`
  - `FailureMask` (UINT64, 17 bits defined)
  - `Flags` (UINT64, 5 flags defined)

### Failure Mask Bits
| Bit | Mask | Description |
|-----|------|-------------|
| 0 | `0x0001` | Set VMXE failed |
| 1 | `0x0002` | VMXON region allocation failed |
| 2 | `0x0004` | VMCS region allocation failed |
| 3 | `0x0008` | Physical address invalid |
| 4 | `0x0010` | VMXON instruction failed |
| 5 | `0x0020` | Initial VMCLEAR failed |
| 6 | `0x0040` | VMPTRLD failed |
| 7 | `0x0080` | VMWRITE failed |
| 8 | `0x0100` | VMREAD failed |
| 9 | `0x0200` | Read value mismatch |
| 10 | `0x0400` | Final VMCLEAR failed |
| 11 | `0x0800` | VMXOFF failed |
| 12 | `0x1000` | CR4 not restored |
| 13 | `0x2000` | VMXON residual after test |
| 14 | `0x4000` | VMCS loaded residual after test |
| 15 | `0x8000` | Accidental launch/resume detected |
| 16 | `0x10000` | Exception occurred |

### Flags
| Bit | Mask | Description |
|-----|------|-------------|
| 0 | `0x01` | No runtime flag (set) |
| 1 | `0x02` | No-launch flag (set) |
| 2 | `0x04` | No-resume flag (set) |
| 3 | `0x08` | No-invept flag (set) |
| 4 | `0x10` | VMCS smoke pass flag (set when VMXON + VMXOFF + VMCLEAR + VMPTRLD all succeeded) |

### New Source Files
- **`driver/appexhyper/inc/appex_vmcs_smoke.h`** — declares `AppexVmcsSmokeTestNoLaunch`
- **`driver/appexhyper/appex_vmcs_smoke.c`** — implementation:
  1. Pin to current CPU, save CR4
  2. Read `IA32_VMX_BASIC` MSR for revision ID
  3. Allocate VMXON region (2 pages, 4KB-aligned, pool tag `'XMVN'`)
  4. Allocate VMCS region (2 pages, 4KB-aligned, pool tag `'SMVC'`)
  5. Write revision ID to both regions
  6. Set `CR4.VMXE`
  7. `__vmx_on` (MSVC intrinsic)
  8. `__vmx_vmclear` (MSVC intrinsic)
  9. `__vmx_vmptrld` (MSVC intrinsic)
  10. Loop over 7 safe VMCS fields: `VMCS_GUEST_VMCS_LINK_PTR` (0x2800, write `0xFFFFFFFFFFFFFFFF`), `VMCS_EXCEPTION_BITMAP`, `VMCS_VM_INSTRUCTION_ERROR`, `VMCS_PIN_BASED_CTLS`, `VMCS_CPU_BASED_CTLS`, `VMCS_GUEST_GUEST_INTERRUPTIBILITY_STATE`, `VMCS_GUEST_ACTIVITY_STATE` — each written then read back
  11. `__vmx_vmclear` (final)
  12. `__vmx_off`
  13. Restore CR4, verify restoration
  14. Free both region allocations
  15. Fill `FailureMask`, `Flags` in result struct

### Modified Files
- **`driver/appexhyper/inc/appexhyper.h`** — added `IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH`, `APPEX_VMCS_SMOKE_TEST_RESULT` struct, 17 failure mask `#define`s, 5 flag `#define`s
- **`driver/appexhyper/driver.c`** — added `#include "inc/appex_vmcs_smoke.h"`, forward declaration `AppexVmcsSmokeNoLaunchWrapper`, wrapper function (queries vCPU state before/after), IOCTL dispatch case for 0x83D
- **`driver/appexhyper/build_driver.bat`** — added `appex_vmcs_smoke.c` compilation, object move, and linker input
- **`tests/native-backend/vmcs_smoke_no_launch_test.cpp`** — new test executable (17 subtests in 5 groups)
- **`tests/native-backend/ioctl_buffer_audit_test.cpp`** — added tiny/zero buffer failure tests for 0x83D

### Test Executable (vmcs_smoke_no_launch_test.exe)
- 5 tests with 17 subtotal subtests:
  - **Test 1**: Basic sanity IOCTLs (GET_VERSION, GET_CAPABILITIES)
  - **Test 2**: vCPU state before — no VMXON, no launched
  - **Test 3**: VMCS smoke IOCTL — 15 subtests:
    - Struct size, version
    - No runtime, no VMLAUNCH, no VMRESUME, no INVEPT
    - VMXON executed/succeeded
    - VMXOFF executed/succeeded
    - Initial VMCLEAR executed/succeeded
    - VMPTRLD executed/succeeded
    - VMWRITE all 7 fields (executed == succeeded)
    - VMREAD all 7 fields (executed == succeeded)
    - Final VMCLEAR executed/succeeded
    - CR4 restored to original
    - Physical addresses valid and page-aligned
    - MSR reading non-zero, revision ID non-zero
    - Target CPU valid (< 64)
    - FailureMask == 0
    - Flags have all expected bits (NO_RUNTIME, NO_LAUNCH, NO_RESUME, NO_INVEPT, VMCS_PASS)
  - **Test 4**: vCPU state after — no residual VMXON, no launched
  - **Test 5**: Buffer auditing (tiny and zero output buffer — expect failure)

## Build Results

### 4.7B Binary
- **Build size (unsigned)**: 98,816 bytes
- **SHA256 (unsigned)**: `C76444B244B446A30C20A36DF9056904BC302BB1F6779A95B5DDB9B0275E4479`
- **SHA256 (signed)**: `C704A275BF61030839C8EBE15E46924B1B8673DEDD4964BF47A6ECF4E88F7D14`
- **Service state**: STOPPED / DEMAND_START
- **Timestamp**: 2026-06-22 18:27 (build), 18:32 (sign)

## Test Results

```
=== VMCS SMOKE NO-LAUNCH PASS ===
```

All 10 old no-launch regression tests PASS:
- VMXON smoke (4.7A)
- EPT build dry-run (4.6J)
- Guest memory + EPT model (4.6I)
- CPUID + MSR model (4.6H)
- AEHD import model (4.6G)
- Stage0 clean dry-run (4.6F)
- VMEXIT path plan (4.6E)
- VMCS plan (4.6D)
- VCPU state (4.6C)
- IOCTL buffer audit (all phases)

## Verification
- `vmxon_started == TRUE` → VMXON succeeded
- `vmxon_started == FALSE` or `VmxoffSucceeded == 0` after cleaning → cleanup is reliable
- `Cr4Restored == Cr4Original` → CR4 restored on all paths
- `VmxonRegionPa != 0 && (VmxonRegionPa & 0xFFF) == 0` → valid page-aligned PA
- `VmcsRegionPa != 0 && (VmcsRegionPa & 0xFFF) == 0` → valid page-aligned PA
- `FailureMask == 0` → no failures
- `Flags` has expected bits

## Security / Safety
- No `VMLAUNCH`, `VMRESUME`, or `INVEPT` executed
- All VMX instructions wrapped in `__try/__except`
- CR4 saved before setting VMXE; restored on all cleanup paths
- Both allocations freed on all paths (via `__finally`-style explicit cleanup and __except handler)
- Final `VMCLEAR` executed before `VMXOFF` to ensure VMCS is not active
- Buffer audit: only tiny/zero-size tests in `ioctl_buffer_audit_test`; actual smoke IOCTL is called only by dedicated test executable
