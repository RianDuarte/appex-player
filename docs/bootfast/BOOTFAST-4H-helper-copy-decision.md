# BOOTFAST-4H: Helper Copy Decision

## Question
Should any HyperPlatform util.cpp/common helper code be copied into the APPEX driver?

## Decision
**NO — Do NOT copy any util.cpp code at this phase.**

## Justification

### 1. util.cpp includes asm.h (Line 11)
The single most important finding: `util.cpp` includes `asm.h`, which brings in ALL VMX inline assembly functions. Compiling any part of `util.cpp` means compiling `asm.h`, which means compiling `__vmx_vmlaunch`, `__vmx_on`, `__vmx_vmread`, `__vmx_vmwrite`, etc.

### 2. Category A helpers are already covered
- `UtilIsInBounds<T>()` — trivial template, APPEX can write its own in 2 lines
- `UtilPfnFromPa()` / `UtilPaFromPfn()` — trivial bit shifts
- `PhysicalMemoryRun` / `PhysicalMemoryDescriptor` structs — already defined in subset if needed
- `VmxStatus` / `HypercallNumber` enums — already covered by subset definitions

### 3. Category B helpers are not needed now
APPEX already has its own kernel wrappers for:
- Memory allocation (`ExAllocatePoolWithTag`, etc.)
- Processor iteration (APPEX's own per-CPU patterns)
- MSR access (APPEX's `__readmsr` / `__writemsr`)
- PA/VA conversion (`MmGetPhysicalAddress`)

### 4. Extracting safe subset from util.cpp would require heavy surgery
To extract just the Category A and B functions would require:
- Copying the file
- Removing the `#include "asm.h"` line
- Removing or ifdef'ing out 17 VMX functions
- Maintaining divergence from upstream

This is not worth the benefit for trivial helpers.

## Recommendation
If APPEX needs helper functions in the future:
1. **Write them from scratch** inspired by the HyperPlatform pattern (not copied)
2. **Keep them as APPEX-owned code** with appropriate copyright if inspired by MIT code
3. **Do NOT include asm.h** under any circumstances
4. **Do NOT reference upstream file paths** in APPEX source

## Plan for 4I
Create APPEX-owned small helpers under `driver/appexhyper/oss/appex_helpers/` if needed:
- Bit manipulation helpers (inspired by HyperPlatform patterns but written fresh)
- MSR constant wrappers (use the subset `Msr` enum + `__readmsr` intrinsic)
- VMCS field metadata table (constant-only, based on subset `VmcsField` enum)
