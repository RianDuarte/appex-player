# BOOTFAST-5D: VMCS Region Allocation Plan

## Objective
After collecting and validating VMX capability MSRs, plan the first VMCS region allocation (no VMPTRLD, no VMCS configuration yet).

## Scope
- Still NO VMLAUNCH
- Still NO VMRESUME
- Still NO VMREAD
- Still NO VMWRITE
- Still NO guest
- Still one-shot gated

## Proposed: VMCS Region Allocation Only
- Allocate a VMCS region from nonpaged pool (4KB, aligned)
- Set revision ID from IA32_VMX_BASIC
- Report success/failure
- Free the region before VMXOFF
- Do NOT issue VMPTRLD
- Do NOT write any VMCS fields

## Safety Rules
- No VMPTRLD (optional: VMPTRLD to test loading, but field writes skip)
- No VMWRITE under any circumstances
- No VMREAD under any circumstances
- One-shot gate per operation
- Service always deleted after test

## Decision Point
After 5D, decide:
- Proceed to BOOTFAST-5E (VMCS VMPTRLD only, no writes)
- Or skip to BOOTFAST-5F (VMCS field writes + readback)
- Or pause to study HyperPlatform VMCS init patterns
