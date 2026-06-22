# FASE 4.6J — EPT Page Table Builder Dry-Run No-Launch

## Goal
Implement a real EPT page-table builder that allocates physical pages,
constructs a 4-level identity map for 2 MB of guest physical address space,
validates the full table structure, and then frees all memory — all inside a
single IOCTL with no VMX execution.

## Summary
- **IOCTL:** `IOCTL_APPEX_EPT_BUILD_DRY_RUN_NO_LAUNCH` (0x002220EC, `METHOD_BUFFERED`)
- **Output struct:** `APPEX_EPT_BUILD_DRY_RUN` (312 bytes)
- **EPT tables allocated:** PML4, PDPT, PD, PT (4 pages, NonPagedPoolNx, pool tag `'TPEA'`)
- **Mapping:** 512 × 4 KB PT entries = 2 MB identity map (GPA 0 → HPA = PdPa + offset)
- **Build pass/fail:** `EptBuildPass = 1`, `EptValidatePass = 1`, `FailureMask = 0`
- **EPTP computed:** address bits = Pml4Pa & 0x000FFFFFFFFFF000, memory type = WB (6), page-walk length = 4, AD bits enabled
- **Validation checks performed:**
  - PML4[0] has R/W/X and its PFN matches PDPT PA
  - PDPT[0] has R/W/X and its PFN matches PD PA
  - PD[0] has R/W/X and its PFN matches PT PA
  - All 512 PTEs have Readable + Executable
  - EPTP address matches Pml4Pa, memory type is WB (6)
- **Cleanup:** All 4 pages freed (`EptTablesFreed = 1`); no memory leaked
- **No** VMXON / VMLAUNCH / VMRESUME / INVEPT executed
- **No** EPTP loaded into VMCS; `EptpLoadedInVmcs = 0`

## Files Changed (4.6J)

| File | Change |
|------|--------|
| `driver/appexhyper/inc/appex_ept.h` | Added EPT table structs (`APPEX_EPT_TABLES`), entry bit helpers, declarations for `AppexEptAllocateDryRun`, `AppexEptBuildIdentityMapDryRun`, `AppexEptValidateDryRun`, `AppexEptFreeDryRun` |
| `driver/appexhyper/appex_ept.c` | Grew from 49→221 lines: added `AppexEptConstructEntry`, `AppexEptAllocateDryRun`, `AppexEptBuildIdentityMapDryRun`, `AppexEptValidateDryRun`, `AppexEptFreeDryRun` |
| `driver/appexhyper/inc/appexhyper.h` | Added IOCTL 0x83B, `APPEX_EPT_BUILD_DRY_RUN` struct (312 bytes), 12 flag defines |
| `driver/appexhyper/driver.c` | Added `#include "inc/appex_ept.h"`, wrapper `AppexEptBuildDryRunNoLaunch`, handler case for IOCTL 0x83B |
| `tests/native-backend/ept_build_dry_run_no_launch_test.cpp` | **NEW** — 10 test cases |
| `tests/native-backend/ioctl_buffer_audit_test.cpp` | Added success + failure buffer tests for IOCTL 0x83B |

## New Struct: `APPEX_EPT_BUILD_DRY_RUN` (312 bytes)

```c
typedef struct _APPEX_EPT_BUILD_DRY_RUN {
    UINT32 Size;                  // 0
    UINT32 Version;               // 4
    UINT64 Flags;                 // 8
    UINT64 RuntimeExecuted;       // 16
    UINT64 VmxonExecuted;         // 24
    UINT64 VmlaunchExecuted;      // 32
    UINT64 InveptExecuted;        // 40
    UINT64 EptpLoadedInVmcs;      // 48
    UINT64 EptTablesAllocated;    // 56
    UINT64 EptTablesFreed;        // 64
    UINT64 EptBuildPass;          // 72
    UINT64 EptValidatePass;       // 80
    UINT64 EptTableCount;         // 88
    UINT64 MappedPages;           // 96
    UINT64 MappedBytes;           // 104
    UINT64 Pml4Pa;                // 112
    UINT64 Eptp;                  // 120
    UINT64 FailureMask;           // 128
    CHAR   ReferenceCommit[64];   // 136
    CHAR   License[32];           // 200
    CHAR   Origin[80];            // 232
} APPEX_EPT_BUILD_DRY_RUN;       // total = 312
```

### New Flag Defines

| Define | Value | Description |
|--------|-------|-------------|
| `APPEX_EPT_DRY_RUN_FLAG_NONE` | 0x0000000000000000 | No flags |
| `APPEX_EPT_DRY_RUN_FLAG_ALLOCATE` | 0x0000000000000001 | Allocate pages |
| `APPEX_EPT_DRY_RUN_FLAG_BUILD` | 0x0000000000000002 | Build identity map |
| `APPEX_EPT_DRY_RUN_FLAG_VALIDATE` | 0x0000000000000004 | Validate table structure |
| `APPEX_EPT_DRY_RUN_FLAG_FREE` | 0x0000000000000008 | Free all pages |
| `APPEX_EPT_DRY_RUN_FLAG_COMPLETE` | 0x000000000000000F | Full dry-run (all flags) |
| `APPEX_EPT_DRY_RUN_FLAG_WIPE_ON_FREE` | 0x0000000000000010 | Zero pages before free |
| `APPEX_EPT_DRY_RUN_FLAG_VERBOSE` | 0x0000000000000020 | Verbose output |
| `APPEX_EPT_DRY_RUN_FLAG_EXTENDED_MAPPING` | 0x0000000000000040 | Map beyond 2 MB |
| `APPEX_EPT_DRY_RUN_FLAG_USE_LARGE_PAGES` | 0x0000000000000080 | Use 2 MB large pages |
| `APPEX_EPT_DRY_RUN_FLAG_RECORD_STATS` | 0x0000000000000100 | Record timing stats |
| `APPEX_EPT_DRY_RUN_FLAG_ALL` | 0x00000000000001FF | All supported flags |

## Failure Mask Bits

| Bit | Value | Meaning |
|-----|-------|---------|
| 0 | 0x01 | PML4[0] missing R/W/X |
| 1 | 0x02 | PML4[0] PFN ≠ PDPT PA |
| 2 | 0x04 | PDPT[0] missing R/W/X |
| 3 | 0x08 | PDPT[0] PFN ≠ PD PA |
| 4 | 0x10 | PD[0] missing R/W/X |
| 5 | 0x20 | PD[0] PFN ≠ PT PA |
| 6 | 0x40 | PT entry missing Readable |
| 7 | 0x80 | PT entry missing Executable |
| 8 | 0x100 | EPTP address ≠ Pml4Pa |
| 9 | 0x200 | EPTP memory type not WB (6) |

## Test Results

### `ept_build_dry_run_no_launch_test.exe` — 10 tests (3 IOCTL + 7 prerequisite)

| Test | Result | Notes |
|------|--------|-------|
| GET_VERSION | PASS | |
| GET_CAPABILITIES | PASS | |
| QUERY_VCPU_STATE | PASS | |
| QUERY_VMCS_PLAN | PASS | |
| QUERY_VMEXIT_PATH_PLAN | PASS | |
| QUERY_AEHD_IMPORT_MODEL | PASS | |
| QUERY_CPUID_MSR_MODEL | PASS | |
| QUERY_GUEST_MEMORY_EPT_MODEL | PASS | |
| EPT_BUILD_DRY_RUN | PASS | Size=312, Eptp valid, Build=1, Valid=1, Fail=0 |
| EPT_BUILD_SMALL_BUFFER | PASS | err=122 (STATUS_BUFFER_TOO_SMALL) |
| EPT_BUILD_ZERO_BUFFER | PASS | err=122 (STATUS_BUFFER_TOO_SMALL) |

### `ioctl_buffer_audit_test.exe` — Pre-existing + 2 new cases for IOCTL 0x83B

All 47 subtests PASS.

### Regression — all other no-launch tests PASS

- `vcpu_state_no_launch_test.exe`
- `vmcs_plan_no_launch_test.exe`
- `vmexit_path_no_launch_test.exe`
- `stage0_clean_dry_run_no_launch_test.exe`
- `aehd_import_model_no_launch_test.exe`
- `cpuid_msr_model_no_launch_test.exe`
- `guest_memory_ept_model_no_launch_test.exe`

## Build Metadata (4.6J)

| Attribute | Value |
|-----------|-------|
| Build time | 2026-06-22 18:12 |
| Build size | 95,232 bytes |
| SHA256 (unsigned) | `4DF569B64897D984E591B324021B7D0E97BECAA0EBA3F6E4ED11DA5749DE9572` |
| SHA256 (signed) | `63BE0BC5EF8D3637D6F1C500F17F53143F1C5A06AFC1134A4DAACF11E2F08921` |
| Service state | STOPPED |
| Start type | DEMAND_START |

## AEHD Attribution
EPT page-table structures based on Intel SDM Vol. 3C §28.2 (paging structure format).
Design inspired by AEHD's `construct_eptp()` and page-table building helpers.
No AEHD source code was compiled or copied. AEHD is GPL v2.
Reference commit: `84d47bedf13301d7ed73a8e46ca2576a96f3c64e`.

## Files
- `driver/appexhyper/inc/appex_ept.h` — EPT table structs, entry bit helpers, function declarations
- `driver/appexhyper/appex_ept.c` — EPT plan, entry constructor, allocator, builder, validator, freer
- `driver/appexhyper/inc/appexhyper.h` — IOCTL 0x83B, `APPEX_EPT_BUILD_DRY_RUN` struct, flag defines
- `driver/appexhyper/driver.c` — IOCTL handler + wrapper for EPT dry-run
- `tests/native-backend/ept_build_dry_run_no_launch_test.cpp` — Test executable
- `tests/native-backend/ioctl_buffer_audit_test.cpp` — Updated with 0x83B buffer tests
