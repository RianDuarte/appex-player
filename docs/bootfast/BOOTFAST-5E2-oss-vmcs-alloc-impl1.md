# BOOTFAST-5E2-OSS-VMCS-ALLOC-IMPL1

## Status: IMPLEMENTED — Scaffold created, blocked by default, no runtime

Date: 2026-07-08

---

## Summary

Implemented the 5E2 VMCS allocation scaffold following HyperPlatform's heap-context
pattern. Replaces the failed 5E (IOCTL 0x903) with a safe, blocked-by-default design
using IOCTL 0x905.

## Files Created

| File | Purpose |
|------|---------|
| `driver/appexhyper/inc/appex_5e2_vmcs_alloc.h` | IOCTL 0x905, input/result structs, region/context structs, function prototypes |
| `driver/appexhyper/appex_5e2_vmcs_alloc.c` | Implementation: blocked fill, context alloc, cleanup, offline shape, dispatch handler |

## Files Modified

| File | Change |
|------|--------|
| `driver/appexhyper/inc/appexhyper.h` | Added `IOCTL_APPEX_5E2_VMCS_ALLOC` (0x905) |
| `driver/appexhyper/driver.c` | Added `#include "inc/appex_5e2_vmcs_alloc.h"`, forward declaration, case 0x905 in dispatch |
| `driver/appexhyper/build_driver.bat` | Added compilation + link of `appex_5e2_vmcs_alloc.c` |

## Design Decisions

### IOCTL 0x905 (IOCTL_APPEX_5E2_VMCS_ALLOC)
- Function code: 0x905
- CTL code: 0x222414
- Method: METHOD_BUFFERED
- Blocked by default: returns blocked result with BlockedByGate=1, ErrorStage=0xFF

### Context Structs (Heap-Based)
- `APPEX_5E2_REGION` (32 bytes): Va, Pa, Size, RevisionId, Allocated, Freed
- `APPEX_5E2_CONTEXT` (80 bytes): Vmxon region, Vmcs region, cleanup flags, Owner
- Allocated via `ExAllocatePoolZero(NonPagedPool, sizeof(APPEX_5E2_CONTEXT), '25EA')`
- Never declared on stack

### VA/PA Separation
- `APPEX_5E2_REGION.Va` (void*) — virtual address for reads/writes
- `APPEX_5E2_REGION.Pa` (unsigned long long) — physical address for VMX instructions
- Never convert PA to VA pointer

### Cleanup Single-Owner
- `Appex5e2Cleanup()` frees VMCS, VMXON, sets CleanupCompleted=1
- Double-free prevented: `if (Ctx->CleanupCompleted) return;`
- NULL-safe: `if (Ctx->Vmcs.Va)` before free

### Forbidden Operations (Phase 1)
- VMPTRLD: NOT called
- VMCLEAR: NOT called
- VMREAD: NOT called
- VMWRITE: NOT called
- VMLAUNCH: NOT called
- VMRESUME: NOT called

### Blocked Dispatch Behavior
- `AppexHandle5e2VmcsAlloc` validates input/output, then calls `Appex5e2FillBlocked`
- Result shows: BlockedByGate=1, FinalHardBlock=1, ErrorStage=0xFF
- All VMX op counters = 0
- Structural flags (StackAuditPassed, UsesHeapContext, VaPaSeparated, CleanupSingleOwner) = 1

## Build Integration
- Build verified via `build_driver.bat` — 0 errors
- appexhyper.sys generated at `x64\Release\appexhyper.sys`
- NOT copied to C:\APPEXTest
- NOT loaded as driver
