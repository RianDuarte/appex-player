# FASE 4.7A — Controlled VMXON Smoke Test (No-Launch)

## Goal
Execute a single VMXON+VMXOFF cycle on a pinned CPU inside an IOCTL handler,
with no VMLAUNCH, VMRESUME, or INVEPT. Validate that CR4 is saved/restored,
the VMXON region is properly allocated and freed, and no residual VMXON state
remains after the call.

## Summary
- **IOCTL:** `IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH` (0x002220F0, `METHOD_BUFFERED`)
- **Output struct:** `APPEX_VMXON_SMOKE_TEST_RESULT` (176 bytes)
- **VMXON lifecycle:** Pin CPU → Save CR4 → Set VMXE → Allocate 4 KB‑aligned VMXON region → Read IA32_VMX_BASIC → `__vmx_on` → `__vmx_off` → CR4 restore → Free region → Unpin
- **VMXON result:** `VmxonExecuted=1 VmxonSucceeded=1 VmxoffExecuted=1 VmxoffSucceeded=1 VmxonStatus=0` — full success
- **CR4:** Saved `Cr4Original=0xB50EF8`, VMXE set `Cr4WithVmxe=0xB52EF8`, restored `Cr4Restored=0xB50EF8`
- **VMCS revision ID:** 0x13 (IA32_VMX_BASIC[31:0])
- **No** VMLAUNCH / VMRESUME / INVEPT executed
- **No** residual VMXON state after test (`AnyVmxOnAfter=0`)
- **No** launched vCPUs after test (`AnyLaunchedAfter=0`)
- **Failure mask:** 0x0 (no failures)
- **Flags:** 0x1F (NO_RUNTIME | NO_LAUNCH | NO_RESUME | NO_INVEPT | VMXON_PASS)

## Files Changed (4.7A)

| File | Change |
|------|--------|
| `driver/appexhyper/inc/appex_vmxon.h` | **NEW** — declares `AppexVmxonSmokeTestNoLaunch` |
| `driver/appexhyper/appex_vmxon.c` | **NEW** — VMXON smoke implementation (pinned CPU, CR4 save/restore, VMXON region alloc/free, `__vmx_on`/`__vmx_off`, result struct fill) |
| `driver/appexhyper/inc/appexhyper.h` | Added IOCTL 0x83C, `APPEX_VMXON_SMOKE_TEST_RESULT` struct (176 bytes), 11 failure‑mask defines, 5 flag defines |
| `driver/appexhyper/driver.c` | Added `#include "inc/appex_vmxon.h"`, wrapper `AppexVmxonSmokeNoLaunchWrapper`, IOCTL handler case for 0x83C |
| `driver/appexhyper/build_driver.bat` | Added `appex_vmxon.c` compilation + linking |
| `tests/native-backend/vmxon_smoke_no_launch_test.cpp` | **NEW** — dedicated VMXON smoke test executable |
| `tests/native-backend/ioctl_buffer_audit_test.cpp` | Added tiny/zero buffer failure tests for 0x83C (no actual VMXON call in audit) |

## New Struct: `APPEX_VMXON_SMOKE_TEST_RESULT` (176 bytes)

```c
typedef struct _APPEX_VMXON_SMOKE_TEST_RESULT {
    UINT32 Size;                // 0
    UINT32 Version;             // 4

    UINT64 RuntimeExecuted;     // 8
    UINT64 VmxonExecuted;       // 16
    UINT64 VmxonSucceeded;      // 24
    UINT64 VmxoffExecuted;      // 32
    UINT64 VmxoffSucceeded;     // 40
    UINT64 VmlaunchExecuted;    // 48
    UINT64 VmresumeExecuted;    // 56
    UINT64 InveptExecuted;      // 64

    UINT64 TargetCpu;           // 72
    UINT64 Cr4Original;        // 80
    UINT64 Cr4WithVmxe;        // 88
    UINT64 Cr4Restored;        // 96
    UINT64 Ia32VmxBasic;       // 104
    UINT64 VmxRevisionId;      // 112

    UINT64 VmxonRegionVa;      // 120
    UINT64 VmxonRegionPa;      // 128
    UINT64 VmxonStatus;        // 136

    UINT64 AnyVmxOnAfter;      // 144
    UINT64 AnyLaunchedAfter;   // 152
    UINT64 FailureMask;        // 160
    UINT64 Flags;              // 168
} APPEX_VMXON_SMOKE_TEST_RESULT; // total = 176
```

### New Flag Defines

| Define | Value | Description |
|--------|-------|-------------|
| `APPEX_VMXON_SMOKE_FLAG_NO_RUNTIME` | 0x0000000000000001 | No runtime executed |
| `APPEX_VMXON_SMOKE_FLAG_NO_LAUNCH` | 0x0000000000000002 | No VMLAUNCH executed |
| `APPEX_VMXON_SMOKE_FLAG_NO_RESUME` | 0x0000000000000004 | No VMRESUME executed |
| `APPEX_VMXON_SMOKE_FLAG_NO_INVEPT` | 0x0000000000000008 | No INVEPT executed |
| `APPEX_VMXON_SMOKE_FLAG_VMXON_PASS` | 0x0000000000000010 | VMXON smoke test passed |

### Failure Mask Bits

| Bit | Value | Meaning |
|-----|-------|---------|
| 0 | 0x001 | CR4 invalid on entry |
| 1 | 0x002 | Failed to set VMXE in CR4 |
| 2 | 0x004 | VMXON region allocation failed |
| 3 | 0x008 | VMXON region PA invalid |
| 4 | 0x010 | VMCS revision ID mismatch |
| 5 | 0x020 | `__vmx_on` failed |
| 6 | 0x040 | `__vmx_off` failed |
| 7 | 0x080 | CR4 not restored after VMXOFF |
| 8 | 0x100 | VMXON still active after test |
| 9 | 0x200 | vCPU still launched after test |
| 10 | 0x400 | Accidental VMLAUNCH detected |
| 11 | 0x800 | Exception during VMXON/VMXOFF |

## Test Results

### `vmxon_smoke_no_launch_test.exe` — 8 tests

| Test | Result | Notes |
|------|--------|-------|
| GET_VERSION | PASS | |
| GET_CAPABILITIES | PASS | |
| QUERY_VCPU_STATE (before) | PASS | `AnyVmxOn=0 AnyLaunched=0` |
| VMXON_SMOKE_TEST | PASS | `VmxonEx=1 VmxonOk=1 VmxoffEx=1 VmxoffOk=1 VmxSt=0 FailMask=0x0` |
| QUERY_VCPU_STATE (after) | PASS | `AnyVmxOn=0 AnyLaunched=0` |
| VMXON_BUFFER_SMALL | PASS | err=122 (STATUS_BUFFER_TOO_SMALL) |
| VMXON_BUFFER_ZERO | PASS | err=122 (STATUS_BUFFER_TOO_SMALL) |
| No VMLAUNCH/VMRESUME/INVEPT in test | PASS | |

### `ioctl_buffer_audit_test.exe` — Pre-existing + 2 new cases for IOCTL 0x83C

All 49 subtests PASS.

### Regression — all 9 no-launch tests PASS

| Executable | IOCTL | Status |
|------------|-------|--------|
| `ioctl_buffer_audit_test.exe` | All IOCTLs | PASS (49 subtests) |
| `vmxon_smoke_no_launch_test.exe` | 0x83C | PASS |
| `vcpu_state_no_launch_test.exe` | 0x834 | PASS |
| `vmcs_plan_no_launch_test.exe` | 0x835 | PASS |
| `vmexit_path_no_launch_test.exe` | 0x836 | PASS |
| `stage0_clean_dry_run_no_launch_test.exe` | 0x837 | PASS |
| `aehd_import_model_no_launch_test.exe` | 0x838 | PASS |
| `cpuid_msr_model_no_launch_test.exe` | 0x839 | PASS |
| `guest_memory_ept_model_no_launch_test.exe` | 0x83A | PASS |
| `ept_build_dry_run_no_launch_test.exe` | 0x83B | PASS |

## Build Metadata (4.7A)

| Attribute | Value |
|-----------|-------|
| Build time | 2026-06-22 18:18 |
| Build size | 96,256 bytes |
| SHA256 (unsigned) | `34915BA2DEDD4089AFD36ABF5DC7EF2E190811B9AFFBF01FE855D6D6EC8B33EF` |
| SHA256 (signed) | `88DE221BCACA1DC039EA92C9FBB251B3D6C78B7EF0B933AD1C2410F4417D176A` |
| Service state | STOPPED |
| Start type | DEMAND_START |

## AEHD Attribution
VMXON/VMXOFF sequence inspired by AEHD's `vmxon()`/`vmxoff()` functions in `vmxon.c`.
Design adapted for self-contained smoke test with no global state and no runtime dependencies.
No AEHD source code was compiled or copied. AEHD is GPL v2.
Reference commit: `84d47bedf13301d7ed73a8e46ca2576a96f3c64e`.

## Files
- `driver/appexhyper/inc/appex_vmxon.h` — VMXON smoke function declaration
- `driver/appexhyper/appex_vmxon.c` — VMXON smoke implementation
- `driver/appexhyper/inc/appexhyper.h` — IOCTL 0x83C, `APPEX_VMXON_SMOKE_TEST_RESULT` struct, flag/failure defines
- `driver/appexhyper/driver.c` — IOCTL handler + wrapper for VMXON smoke
- `tests/native-backend/vmxon_smoke_no_launch_test.cpp` — VMXON smoke test executable
- `tests/native-backend/ioctl_buffer_audit_test.cpp` — Updated with 0x83C buffer tests
