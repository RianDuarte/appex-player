# BOOTFAST-5E: VMCS Region Allocation Plan

## Objective
Allocate and initialize a VMCS region with correct revision ID. No VMPTRLD, no VMWRITE, no VMREAD, no VMLAUNCH.

## Prerequisites
- 5A, 5B, 5C completed ✅
- Test signing enabled ✅
- Hyper-V/VBS off ✅

## Scope
- Allocate a 4KB aligned region from nonpaged contiguous memory
- Write revision ID from IA32_VMX_BASIC MSR (bits 30:0)
- Report success/failure
- Free region before VMXOFF
- **Do NOT issue VMPTRLD**
- **Do NOT write VMCS fields**
- **Do NOT read VMCS fields**

## Implementation
- New files: `inc/appex_5e_vmcs_alloc.h`, `appex_5e_vmcs_alloc.c`
- New IOCTL: `0x903`
- Pattern: Same blocked-first → enabled-once as 5A/5B/5C
- VMXON → allocate VMCS region → set revision → report → free → VMXOFF

## Validation
| Check | Expected |
|---|---|
| Region allocated | 4KB, aligned, nonpaged |
| Revision ID matches IA32_VMX_BASIC | ✅ |
| No VMPTRLD issued | 0 |
| No VMWRITE issued | 0 |
| No VMREAD issued | 0 |
| Region freed before VMXOFF | 1 |
| FinalHardBlock | 1 |

## After 5E
- BOOTFAST-5F: VMPTRLD + VMCLEAR only (no VMWRITE/VMREAD)
- BOOTFAST-5G: VMCS field blueprint (offline)
- BOOTFAST-5H: First VMWRITE (controlled, no VMLAUNCH)
