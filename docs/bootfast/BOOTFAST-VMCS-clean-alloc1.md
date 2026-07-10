# BOOTFAST-VMCS-CLEAN-ALLOC1 — Allocate/Clear/Load VMCS Once

## Objective
Validate VMCS region allocation and minimal VMCS lifecycle (VMCLEAR + VMPTRLD) without VMREAD, VMWRITE, or VMLAUNCH.

## IOCTL 0x90E — VMCS_ALLOC_LOAD_ONCE
Executes a single-cycle VMCS allocate/clear/load sequence:
1. Capability validation (CPUID, FEATURE_CONTROL, VMX_BASIC)
2. MSR caps validation (control MSRs readable)
3. VMXON region allocation (non-paged, 4KB-aligned, revision ID written)
4. VMCS region allocation (non-paged, 4KB-aligned, revision ID written)
5. CR4.VMXE set
6. VMXON
7. VMCLEAR on VMCS region
8. VMPTRLD on VMCS region
9. VMXOFF
10. CR4 restore
11. VMCS region freed
12. VMXON region freed

All state is cleaned up after completion. No VMX state persists.

## Constraints
- Single CPU / current thread only
- One call per driver load (guarded by InterlockedCompareExchange)
- No VMREAD, no VMWRITE, no VMLAUNCH, no VMRESUME
- RuntimeAllowed=0, FinalHardBlock=1
- All VMX-related flags reset to 0 after completion

## Runtime Result
```
PASS: 70/70 tests passed
- VMXON region allocated: 1
- VMX revision written: 1
- VMXON succeeded: 1
- VMCS region allocated: 1
- VMCS revision written: 1
- VMCLEAR succeeded: 1
- VMPTRLD succeeded: 1
- VMXOFF succeeded: 1
- CR4 restored: 1
- VMXON region freed: 1
- VMCS region freed: 1
- ErrorStage: NONE (0)
- NtStatus: 0
```
