# BOOTFAST-4H: HyperPlatform Core Compile Plan

## Objective
Extend the subset compilation to include safe utility functions from HyperPlatform, still excluding asm.h, VMX runtime, and without loading driver.

## Scope
- Move from definitions-only to compiling safe utility source files
- Still NO `asm.h`, NO `vm.cpp`, NO `vmm.cpp`, NO `x64.asm`, NO `driver.cpp`
- Still NO `__vmx_*` instructions
- Still NO runtime

## Proposed Files for Phase 4H

### hp_util_subset (from util.h/util.cpp)
- `UtilPaFromVa()` — physical address from virtual address
- `UtilReadMsr()` / `UtilWriteMsr()` — MSR access (safe on any CPU)
- `UtilIsInBounds()` — range check
- Constants and inline helpers that don't require VMX

**Risk:** util.cpp includes `asm.h` for `UtilVmRead`/`UtilVmWrite` — those functions must NOT be compiled. Create a subset that excludes VMX-related functions.

### hp_kernel_stl_subset (from kernel_stl.cpp)
- `new`/`delete` operators for kernel C++17
- Only if APPEX needs C++ STL

### Approach
```c
// hp_util_subset.c — compiled as part of APPEX
// Includes only non-VMX functions from HyperPlatform util.cpp
// Does NOT include asm.h
// Does NOT include UtilVmRead/UtilVmWrite
```

## What NOT to Include in 4H
| File | Why |
|---|---|
| `asm.h` | Contains inline VMX assembly |
| `vm.cpp` | VMXON/VMLAUNCH/VMRESUME/VMXOFF |
| `vmm.cpp` | VM-exit handler |
| `x64.asm` | VM-entry/exit assembly |
| `driver.cpp` | Conflicts with APPEX DriverEntry |
| `log.cpp` | Not needed yet; may conflict |
| `performance.cpp` | Not needed |
| `ept.cpp` | EPT runtime setup |

## Build Integration
```
# In build_driver.bat — add selected source files:
cl.exe ... /Ioss\hyperplatform_subset\include oss\hyperplatform_subset\hp_util_subset.c
```

## Safety Checks
1. Source audit — verify no `__vmx_*` in compiled files
2. Build must pass
3. All 4 existing tests must still PASS
4. RuntimeLinked=0, RuntimeEnabled=0, CanCallVmxon=0

## Risk
- `util.cpp` is tightly coupled to `asm.h` through `UtilVmRead`/`UtilVmWrite`. Extracting non-VMX parts may require careful ifdefs or separate compilation.
- If extraction is too complex, **stay at definitions-only** until a wrapper layer is designed.

## Decision Point
After 4H, decide:
- Safe to compile more → proceed with helper functions
- Too coupled → stay at definitions-only, design wrapper interface
