# BOOTFAST-4H: HyperPlatform Helper Audit

## Objective
Audit HyperPlatform util.cpp and common helpers to classify safety for APPEX use.

## Key Finding: util.cpp includes asm.h
**`util.cpp:11` — `#include "asm.h"`** — This single inclusion pulls in all VMX inline assembly function declarations (`__vmx_vmlaunch`, `__vmx_on`, `__vmx_off`, `__vmx_vmread`, `__vmx_vmwrite`, etc.) and external ASM references (`AsmInvept`, `AsmVmxCall`, `AsmInvalidateInternalCaches`).

**Consequence:** util.cpp CANNOT be compiled as part of APPEX in its current form.
Any helper extraction requires either:
- Heavy ifdef surgery to exclude VMX functions
- Creating APPEX-owned implementations inspired by (not copied from) upstream

## Helper Classification (A/B/C)

### CATEGORY A — Safe for subset / trivially implementable
Pure definitions, math, comparisons — no kernel calls, no VMX, no asm.h.

| Helper | File | Line(s) | Dependencies | Notes |
|---|---|---|---|---|
| `UtilIsInBounds<T>()` | util.h | 302-305 | None | Template, pure comparison. Already conceptually available. |
| `UtilPfnFromPa()` | util.cpp | 631-633 | `PAGE_SHIFT` | Pure shift: `pa >> PAGE_SHIFT`. Trivial. |
| `UtilPaFromPfn()` | util.cpp | 643-645 | `PAGE_SHIFT` | Pure shift: `pfn << PAGE_SHIFT`. Trivial. |
| `UtilMemMem()` | util.cpp | 512-525 | `RtlCompareMemory` | Memory pattern search. Safe but APPEX likely has `memmem` equivalent. |
| `PhysicalMemoryRun` | util.h | 30-38 | None | Struct definition (already covered by subset). |
| `PhysicalMemoryDescriptor` | util.h | 40-50 | None | Struct definition (already covered by subset). |
| `VmxStatus` enum | util.h | 55-59 | None | Enum (already covered by subset). |
| `HypercallNumber` enum | util.h | 68-74 | None | Enum. Not needed without VMCALL. |

### CATEGORY B — Cautious / kernel wrappers
Use standard kernel API calls, no VMX. Could be wrapped by APPEX.

| Helper | File | Line(s) | Dependencies | Risk | Notes |
|---|---|---|---|---|---|
| `UtilReadMsr()` | util.cpp | 797-799 | `__readmsr` intrinsic | LOW | MSR read — APPEX may already have this. Safe but MSR-dependent. |
| `UtilWriteMsr()` | util.cpp | 807-809 | `__writemsr` intrinsic | LOW | MSR write — same. |
| `UtilPaFromVa()` | util.cpp | 620-623 | `MmGetPhysicalAddress` | LOW | Simple kernel wrapper. APPEX can write own. |
| `UtilVaFromPa()` | util.cpp | 636-639 | `MmGetVirtualForPhysical` | LOW | Simple kernel wrapper. |
| `UtilSleep()` | util.cpp | 503-509 | `KeDelayExecutionThread` | LOW | Standard delay. |
| `UtilGetSystemProcAddress()` | util.cpp | 528-535 | `MmGetSystemRoutineAddress` | LOW | Standard API. |
| `UtilForEachProcessor()` | util.cpp | 437-468 | affinity APIs | MEDIUM | Processor iteration. APPEX may already have this. |
| `UtilAllocateContiguousMemory()` | util.cpp | 653-671 | `MmAllocateContiguousMemory` | LOW | Standard allocation. |
| `UtilFreeContiguousMemory()` | util.cpp | 674-676 | `MmFreeContiguousMemory` | LOW | Standard free. |
| `UtilForceCopyMemory()` | util.cpp | 881-919 | MDL APIs | MEDIUM | Complex. Rarely needed. |
| `UtilPcToFileHeader()` | util.cpp | 343-346 | Internal module list | MEDIUM | Debugging utility. |
| `UtilIsX86Pae()` | util.cpp | 538-540 | `__readcr4()` | LOW | Simple CR4 check. |
| `UtilDumpGpRegisters()` | util.cpp | 697-732 | `KeGetCurrentIrql`, log | MEDIUM | Debug only. Not needed now. |

### CATEGORY C — Prohibited (VMX/ASM runtime)
Directly use VMX instructions or call into asm.h.

| Helper | File | Line(s) | Why Prohibited |
|---|---|---|---|
| `UtilVmRead()` | util.cpp | 735-744 | Calls `__vmx_vmread` — CATEGORY C |
| `UtilVmRead64()` | util.cpp | 748-763 | Calls `UtilVmRead` — CATEGORY C |
| `UtilVmWrite()` | util.cpp | 767-771 | Calls `__vmx_vmwrite` — CATEGORY C |
| `UtilVmWrite64()` | util.cpp | 774-793 | Calls `UtilVmWrite` — CATEGORY C |
| `UtilInveptGlobal()` | util.cpp | 817-821 | Calls `AsmInvept` from asm.h |
| `UtilInvvpidIndividualAddress()` | util.cpp | 824-831 | Calls `AsmInvvpid` from asm.h |
| `UtilInvvpidSingleContext()` | util.cpp | 834-839 | Calls `AsmInvvpid` from asm.h |
| `UtilInvvpidAllContext()` | util.cpp | 842-846 | Calls `AsmInvvpid` from asm.h |
| `UtilInvvpidSingleContextExceptGlobal()` | util.cpp | 849-855 | Calls `AsmInvvpid` from asm.h |
| `UtilVmCall()` | util.cpp | 679-694 | Calls `AsmVmxCall` from asm.h |
| `UtilLoadPdptes()` | util.cpp | 858-878 | Calls `__readcr3`, `__writecr3`, `UtilVmWrite64` |
| `UtilpAddressToPxe/Ppe/Pde/Pte()` | util.cpp | 583-617 | Uses page table internals; tightly coupled to util init |
| `UtilInitialization()` | util.cpp | 167-193 | Heavy initialization with logging |
| `UtilTermination()` | util.cpp | 196-203 | Cleanup with pool free |

## Summary
- **Category A: 8 helpers** — Most are trivial or already covered by subset.
- **Category B: 12 helpers** — Safe kernel wrappers, but APPEX likely has equivalents or doesn't need them now.
- **Category C: 17 functions** — All VMX/ASM related — **must not be copied**.

**Decision:** No util.cpp code should be copied at this phase.
