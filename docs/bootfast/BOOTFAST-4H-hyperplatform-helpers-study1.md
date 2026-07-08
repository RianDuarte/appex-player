# BOOTFAST-4H: HyperPlatform Helpers Study 1

## Objective
Audit safe HyperPlatform util.cpp and common helpers to decide if any can be safely copied/adapted into APPEX without pulling in asm.h or VMX runtime.

## Key Finding
**`util.cpp:11` includes `asm.h`** — This single include brings all VMX inline assembly (`__vmx_vmlaunch`, `__vmx_on`, `__vmx_off`, `__vmx_vmread`, `__vmx_vmwrite`) into the translation unit. This makes `util.cpp` unsuitable for copying into APPEX in its current form.

## Helper Classification

### Category A — Safe (8 helpers)
Trivial math/comparison helpers, already covered by subset or trivially implementable:
- `UtilIsInBounds<T>()`, `UtilPfnFromPa()`, `UtilPaFromPfn()`, `UtilMemMem()`
- Struct definitions already in `hp_ia32_type_subset.h`

### Category B — Cautious (12 helpers)
Kernel API wrappers, no VMX. Safe but APPEX has equivalents:
- `UtilReadMsr()` / `UtilWriteMsr()` — `__readmsr`/`__writemsr`
- `UtilPaFromVa()` / `UtilVaFromPa()` — `MmGetPhysicalAddress` / `MmGetVirtualForPhysical`
- `UtilSleep()`, `UtilForEachProcessor()`, memory allocation wrappers

### Category C — Prohibited (17 functions)
All use VMX instructions or call into asm.h:
- `UtilVmRead`, `UtilVmWrite`, `UtilVmRead64`, `UtilVmWrite64`
- `UtilInveptGlobal`, `UtilInvvpid*` (4 variants)
- `UtilVmCall`, `UtilLoadPdptes`
- `UtilInitialization`, `UtilTermination`
- Page table walk helpers

## Decision
**NO util.cpp code will be copied** at this phase. The risk of pulling asm.h into the APPEX build is too high, and the benefit of Category A/B helpers is minimal (APPEX already has equivalent facilities).

## Build/Test Results

| Test | Result |
|---|---|
| APPEX driver build | PASS |
| Subset test `--full` | PASS (4/4) |
| Bridge test `--full` | PASS (4/4) |
| Adapter test `--full` | PASS (5/5) |
| Engine selection test `--full` | PASS (4/4) |

## Source Audit
- No VMX instructions in subset/adapter/bridge files
- Upstream untouched (zero diff)
- 0x8F3/0x8F5 only in test source-audit strings

## Risk
- None from this phase (no code was copied, only docs created)

## Next Phase
See `BOOTFAST-4I-appex-owned-helper-plan.md`
