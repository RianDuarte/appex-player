# BOOTFAST-5D: Strategic Recovery Analysis — Old APPEX Runtime to HyperPlatform Route

## Objective
Analyze old APPEX VMCS runtime failures (3B2/3C/5.4), compare with HyperPlatform approach, and define a safe route to recover VMCS/VMLAUNCH capability.

## Historical Context

### Old Runtime Achievements
- **5.3-PACK2-FIX1**: Last stable baseline. Reached two-HLT VMRESUME using old custom VMX code.
- **BOOTFAST-3B2**: Attempted refactored VMCS + 1HLT through new IOCTL path. Hit VM-entry error 7 (invalid guest state). Readback investigation caused system freeze.
- **BOOTFAST-3C**: Replaced VMCS with "known-good minimal" plan (75 fields). Runtime caused freeze.
- **5.4 runtime**: Full runtime loop caused BSOD and system freeze.

### Old Failures Summary

| Failure | Phase | Root Cause Hypothesis | Status |
|---|---|---|---|
| VM-entry error 0x7 | 3B2 | CR0.PG=1 with CR3=0 (no page tables) — most likely. Guest needed identity paging or unrestricted guest | ⚠️ Confirmed high probability |
| Readback freeze | 3B2 | Large VMREAD loop caused system instability. Quarantined. | 🔒 Permanently blocked |
| 3C freeze | 3C | Insufficient cleanup, concurrency, or invalid VM-entry state on second attempt | 🔒 Blocked |
| 5.4 BSOD/freeze | 5.4 | Runtime loop with VM-exit handling bugs, stack issues | 🔒 Blocked |

## New Route Achievements (BOOTFAST-5A/5B/5C)

| Phase | What | Status |
|---|---|---|
| 5A | VMXON/VMXOFF via gated IOCTL | ✅ PASS |
| 5B | State validation (CPUID/MSR) during VMXON window | ✅ PASS |
| 5C | VMX capability MSR collection + control candidates | ✅ PASS |

## Key Difference: Old APPEX vs HyperPlatform Approach

| Aspect | Old APPEX (3B2/3C) | HyperPlatform | Recommended |
|---|---|---|---|
| VMCS region allocation | Custom alloc | PAGE_SIZE, aligned, revision from MSR | Follow HyperPlatform |
| Revision ID | Hardcoded? | Read from IA32_VMX_BASIC | Follow HyperPlatform ✅ |
| Control mask formula | `AppexRefAdjust*` custom | `(desired & allowed1) \| allowed0` | Follow HyperPlatform ✅ (already in metadata helpers) |
| Guest mode | Protected32Paging | x64 long mode | Use host-native (x64) |
| Unrestricted guest | Not used in 3C | YES (bit 7 of secondary) | **Must use if available** (available on modern CPUs) |
| EPT | Not used | YES (4-level identity) | **Must use** for modern guest paging |
| VM-entry ASM | Custom `_emit` stubs | Full x64.asm (MASM) | Keep APPEX own ASM (vmx_helpers.asm) |
| VM-exit handler | Custom C | Full VmmVmExitHandler in vmm.cpp | Build APPEX-owned minimal handler |
| Guest page tables | Manual identity paging | EPT identity (no guest PT needed) | EPT identity (guest runs without paging) |
| Host stack | Custom alloc (host_stack.c) | Allocated per processor | Use APPEX host stack |
| Cleanup | Partial | Full Vmclear + Vmxoff + free | Follow HyperPlatform |
