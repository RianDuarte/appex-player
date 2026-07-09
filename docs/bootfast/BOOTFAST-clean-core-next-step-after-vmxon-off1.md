# BOOTFAST-CLEAN-CORE-NEXT-STEP-AFTER-VMXON-OFF1 — Next Step After VMXON/OFF

## Current State

- VMXON/OFF working on single CPU
- No VMCS, no VMLAUNCH
- No runtime, no Android, no QEMU, no legacy driver
- ABI v3 with 0x90B (BLOCKED_CHECK) and 0x90C (ENABLED_ONCE)
- Phase D of critical path PASS

## Next Phase: E. VMX-CLEAN-MSR-CAPS1

**Goal:** Expose VMX capability MSRs via IOCTL (VMX_TRUE_CTRL MSRs, pin/proc/exit/entry controls).

**Required deliverables:**
- New IOCTL `0x90D` (e.g., `GET_VMX_MSR_CAPS`)
- Read IA32_VMX_TRUE_PINBASED_CTLS, IA32_VMX_TRUE_PROCBASED_CTLS, IA32_VMX_TRUE_EXIT_CTLS, IA32_VMX_TRUE_ENTRY_CTLS
- Also read IA32_VMX_PINBASED_CTLS, IA32_VMX_PROCBASED_CTLS, IA32_VMX_EXIT_CTLS, IA32_VMX_ENTRY_CTLS
- Return all MSR values in a single struct
- No VMXON required (MSRs are readable without VMXON)
- No VMCS, no VMLAUNCH

**Prohibited:**
- 0x903, 0x904, 0x905, 0x8F2, 0x8F3, 0x8F4, 0x8F5
- No VMXON execution
- No VMCS allocation
- No VMLAUNCH/VMRESUME
- No guest state
- No Android boot
- No QEMU
- No legacy driver (appexhyper_main, legado)

**Pre-conditions before starting:**
- Confirm no appexhyper.sys active in C:\APPEXTest
- Confirm APPEXHyper service = 1060
- Confirm TestSigning ON, SecureBoot OFF, HVCI/VBS OFF
- Confirm working tree clean on branch `safety/5.4-redesign-baseline`
- Re-read BOOTFAST-VMX-clean-vmxon-off1.md and BOOTFAST-appexhyper-vmxon-off-contract.md
- No driver loaded, no IOCTL calls allowed during planning
