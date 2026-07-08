# BOOTFAST-5C: VMXON Control Validation Plan

## Objective
After successful VMXON state validation, read VMX capability MSRs (pin-based, primary proc-based, secondary proc-based, exit, entry controls) to understand what controls are available. Still NO VMCS, NO VMLAUNCH.

## Scope
- Still NO VMLAUNCH
- Still NO VMRESUME
- Still NO VMPTRLD
- Still NO VMCLEAR
- Still NO VMREAD
- Still NO VMCS allocation
- Still one-shot gated

## Proposed Validations

### Option 1: Read VMX Capability MSRs
- IA32_VMX_PINBASED_CTLS (0x481)
- IA32_VMX_PROCBASED_CTLS (0x482)
- IA32_VMX_EXIT_CTLS (0x483)
- IA32_VMX_ENTRY_CTLS (0x484)
- IA32_VMX_PROCBASED_CTLS2 (0x48B)
- IA32_VMX_TRUE_PINBASED_CTLS (0x48D)
- IA32_VMX_TRUE_PROCBASED_CTLS (0x48E)
- IA32_VMX_TRUE_EXIT_CTLS (0x48F)
- IA32_VMX_TRUE_ENTRY_CTLS (0x490)

These are read-only MSRs that can be accessed at any time (no VMCS needed).

### Option 2: Apply Allowed-0/Allowed-1 Mask Formula
Using `AppexVmxApplyAllowedMask()` from the metadata helpers:
- Compute actual allowed control values from the capability MSRs
- No VMCS write needed

### Option 3: VPID/EPT Capability
- IA32_VMX_EPT_VPID_CAP (0x48C)
- IA32_VMX_MISC (0x485)
- IA32_VMX_VMFUNC (0x491)

## Recommendation
**Option 1 + Option 2** — Safe, no VMCS needed. These MSRs can be read outside VMX operation too (before VMXON). The validation is to collect and log them for future reference.

### Safety Rules
- No VMREAD under any circumstances
- No VMPTRLD under any circumstances
- No VMCS region allocation
- No VMLAUNCH
- One-shot gate per operation
- Service always deleted after test
