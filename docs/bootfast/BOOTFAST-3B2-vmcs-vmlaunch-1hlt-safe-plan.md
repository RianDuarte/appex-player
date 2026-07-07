# BOOTFAST-3B2 — VMCS + VMLAUNCH 1-HLT Safe Plan

This document replaces the old BOOTFAST-3B plan. It defines a safe future
runtime that respects guest state separation.

## Scope (Future)

- VMXON (CPU0 only)
- VMCS setup with guest state from contract
- VMLAUNCH guest 1-HLT (protected mode flat 32-bit)
- HLT exit captured
- VMXOFF
- No VMRESUME
- No loop
- No Android/Linux/QEMU

## Preflight Checklist (Before Any Runtime)

### Stage 1: Guest Contract Validation

1. Build `APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT` via
   `AppexBootfastGuestBuild1HltMemoryContractOffline`.
2. Verify `Contract->Valid == 1`.
3. Call `AppexBootfastGuestValidateNoHostVaRipRsp()` — must return TRUE.
4. Build `APPEX_BOOTFAST_GUEST_STATE_CONTRACT` via
   `AppexBootfastGuestBuildFlatProtectedModeContractOffline`.
5. Call `AppexBootfastGuestValidateNoBlindHostStateReuse()` — must return TRUE.
6. Call `AppexBootfastGuestIsSafeForVmlaunchAttempt()` — must return TRUE.

### Stage 2: Capability Checks

7. Read IA32_VMX_BASIC to get revision ID.
8. Check IA32_VMX_PROCBASED_CTLS2 for unrestricted guest (optional for
   protected mode, but verify proc-based controls support HLT_EXITING).
9. Verify IA32_VMX_CR0_FIXED0/1 and IA32_VMX_CR4_FIXED0/1.
10. If entry controls require IA32E_MODE_GUEST, verify CPU supports it
    (for protected mode, entry IA32E = 0, no check needed).

### Stage 3: Guest Memory Setup

11. Allocate nonpaged executable guest memory (1 page min, 0x4000 recommended).
12. Place HLT byte at base.
13. Place guest GDT at base + 0x100 (or at a known offset within the page).
14. Write guest stack into the region (top-down from end).
15. Write the memory contract with GPA = PA of allocated region.
16. Verify the contract `AppexBootfastGuestIsSafeForVmlaunchAttempt`.

### Stage 4: VMXON + VMCS Setup

17. Allocate nonpaged 4KB-aligned VMXON region with revision ID.
18. Enable CR4.VMXE.
19. Execute VMXON. If fail, abort (no retry).
20. Allocate nonpaged 4KB-aligned VMCS region with revision ID.
21. VMCLEAR VMCS region.
22. VMPTRLD VMCS region.

### Stage 5: VMCS Writes (Guest State from Contract)

23. Write all guest state fields using values from the contract:
    - GUEST_CR0, GUEST_CR3, GUEST_CR4
    - GUEST_RIP (GPA from contract), GUEST_RSP (GPA from contract)
    - GUEST_RFLAGS = 0x2
    - GUEST_CS/SS/DS/ES selectors, base=0, limit=0xFFFFFFFF
    - GUEST_CS access = 0xC09B, SS/DS/ES access = 0xC093
    - GUEST_TR selector = custom, base = GPA of minimal TSS (or 0)
    - GUEST_TR access = 0x8B, limit = 0x67
    - GUEST_GDTR_BASE = GPA of guest GDT, GUEST_GDTR_LIMIT = 39
    - GUEST_IDTR_BASE = 0, GUEST_IDTR_LIMIT = 0xFFFF
    - GUEST_SYSENTER_CS/ESP/EIP = 0
    - GUEST_DEBUGCTL = 0, GUEST_DR7 = 0x400
    - GUEST_PAT = 0x7040600070406ULL
    - GUEST_EFER = 0 (protected mode)
    - GUEST_ACTIVITY = 0, GUEST_INTERRUPTIBILITY = 0
    - GUEST_PENDING_DBG = 0
    - GUEST_VMCS_LINK_PTR = ~0ULL

### Stage 6: VMCS Writes (Guest State NOT from host)

24. NONE of the following use host values:
    - GUEST_CR3 (must be 0, not host CR3)
    - GUEST_GDTR_BASE/IDTR_BASE (must be GPA-based, not host GDTR/IDTR)
    - GUEST_TR_SELECTOR/BASE (must be contract-defined, not host TR)
    - GUEST_RIP/RSP (must be GPA, NOT host virtual address)

### Stage 7: VMCS Writes (Host State from CPU)

25. Read and write host state from current CPU (standard VMX practice):
    - HOST_CR0, HOST_CR3, HOST_CR4 (from __readcr0/3/4, adjusted)
    - HOST_RSP = dedicated BOOTFAST3B2 stack
    - HOST_RIP = dedicated BOOTFAST3B2 VM-exit restore stub
    - HOST_CS/SS/DS/ES/FS/GS/TR selectors (from ASM reads)
    - HOST_FS_BASE, HOST_GS_BASE, HOST_TR_BASE
    - HOST_GDTR_BASE, HOST_IDTR_BASE
    - HOST_SYSENTER_CS/ESP/EIP

### Stage 8: VMLAUNCH

26. Set up VM-exit shared globals (exit reason, qualification, guest RIP/RSP).
27. Execute VMLAUNCH.
28. If VMFail, read VM_INSTRUCTION_ERROR, abort (no retry).
29. If VMExit, capture exit reason, qualification, guest RIP/RSP.
30. If exit reason != 12 (HLT), treat as unexpected, abort.

### Stage 9: Cleanup

31. VMCLEAR VMCS.
32. VMXOFF.
33. Restore CR4.VMXE if changed.
34. Free all allocations.

## Blocked Actions

- No VMRESUME in this phase.
- No loop.
- No --enabled-once in test — the IOCTL handler must require explicit
  acknowledge with per-invocation gate, not a persistent enable.
- No Linux/Android boot.
- No broadcast VMXON.
- No EPT (optional for identity mapping, but not required for HLT-only).

## Design Constraints

- Guest RIP/RSP MUST be GPA, never host VA.
- Guest CR3 MUST NOT be host CR3.
- Guest GDTR/IDTR/TR MUST NOT be host GDTR/IDTR/TR.
- Guest GDT MUST be built from scratch in guest memory.
- VMXON/VMCS regions must be separate from guest memory.
- All validation functions from `appex_bootfast_guest_contract.h` must pass
  before VMLAUNCH is attempted.
