# BOOTFAST-clean-core-next-step-after-vmcs-alloc1

## Next Phase: BOOTFAST-VMCS-CLEAN-WRITE-CONTROLS1

### Objective
Write minimal VMCS fields (host state, guest state, control fields) without VMLAUNCH.

### Prerequisites
- VMCS-CLEAN-ALLOC1 PASS (this phase)
- VMCLEAR and VMPTRLD verified working

### Scope
- VMWRITE of minimal host state: RIP, RSP, CR0, CR3, CR4, segment selectors
- VMWRITE of minimal guest state: RIP (HLT stub), RSP, CR0, CR3, CR4
- VMWRITE of VM-execution controls (pin-based, primary, secondary, exit, entry)
- VMREAD to verify written fields (read-only once)
- NO VMLAUNCH, NO VMRESUME
- Single CPU / current thread
- Cleanup with VMCLEAR + VMXOFF after test

### IOCTL
- Existing 0x90E can be extended or a new IOCTL created
- Recommend new IOCTL 0x90F: VMCS_WRITE_CONTROLS_ONCE

### Dependency
This phase must PASS before any VMLAUNCH attempt.
