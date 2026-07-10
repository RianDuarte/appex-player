# BOOTFAST-CLEAN-CORE-NEXT-STEP-AFTER-MSR-CAPS1 — Next Step After MSR Caps

## Current State

- VMX MSR control values read: legacy and true controls
- Allowed0/Allowed1 decoded for all control pairs
- Planned controls validated and ready
- ABI v4 with 0x90D (GET_VMX_MSR_CAPS)
- Phase E of critical path PASS

## Next Phase: F. VMCS-CLEAN-ALLOC1

**Goal:** Allocate a VMCS region (aligned, non-paged) and prepare for VMPTRLD/VMCLEAR.

**Required deliverables:**
- New IOCTL `0x90E` (e.g., `VMCS_ALLOC`)
- VMCS region allocation with proper alignment (4KB boundary)
- Per-CPU tracking of VMCS region
- Return physical address of VMCS region
- No VMPTRLD, no VMCLEAR in this phase (separate phase G)

**Key data from this phase:**
- True controls confirmed supported → use true controls for VMCS setup
- Allowed0/Allowed1 for all controls → use for VMCS field validation
- Planned controls: Pin=0x16, Primary=0x04006172, Secondary=0x0, Exit=0x00036FFB, Entry=0x000011FB
- CR0 fixed0 = 0x80000021, CR4 fixed0 = 0x2000
- Secondary controls available (bit 31 of primary allowed1)

**Prohibited:**
- No VMLAUNCH/VMRESUME
- No guest state
- No Android boot
- No QEMU
- No legacy driver

**Pre-conditions before starting:**
- Confirm no appexhyper.sys active in C:\APPEXTest
- Confirm APPEXHyper service = 1060
- Confirm TestSigning ON, SecureBoot OFF, HVCI/VBS OFF
- Confirm working tree clean on branch `safety/5.4-redesign-baseline`
- No driver loaded, no IOCTL calls allowed during planning
