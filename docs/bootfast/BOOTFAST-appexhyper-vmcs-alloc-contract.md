# BOOTFAST-appexhyper-vmcs-alloc-contract

## APPEXHYPER_VMCS_ALLOC_LOAD_RESULT
| Field | Type | Description |
|-------|------|-------------|
| Size | ULONG | sizeof struct |
| Version | ULONG | Contract version |
| Magic | ULONG | 'HCPA' |
| RuntimeAllowed | ULONG | Always 0 |
| FinalHardBlock | ULONG | Always 1 |
| VmxAllowedForNextPhase | ULONG | Capability check result |
| MsrCapsValid | ULONG | MSR controls validation result |
| VmxRevisionId | ULONG | From IA32_VMX_BASIC |
| VmxRegionSize | ULONG | From IA32_VMX_BASIC[32:44] |
| VmxMemoryType | ULONG | From IA32_VMX_BASIC[50:53] |
| VmxonRegionAllocated | ULONG | 1 if VMXON region allocated |
| VmxonRevisionWritten | ULONG | 1 if revision ID written |
| VmxonAttempted | ULONG | 1 if VMXON attempted |
| VmxonSucceeded | ULONG | 1 if VMXON succeeded |
| VmcsRegionAllocated | ULONG | 1 if VMCS region allocated |
| VmcsRevisionWritten | ULONG | 1 if revision ID written |
| VmcsClearAttempted | ULONG | 1 if VMCLEAR attempted |
| VmcsClearSucceeded | ULONG | 1 if VMCLEAR succeeded |
| VmcsLoadAttempted | ULONG | 1 if VMPTRLD attempted |
| VmcsLoadSucceeded | ULONG | 1 if VMPTRLD succeeded |
| VmxoffAttempted | ULONG | 1 if VMXOFF attempted |
| VmxoffSucceeded | ULONG | 1 if VMXOFF succeeded |
| Cr4VmxeSetAttempted | ULONG | 1 if CR4.VMXE set attempted |
| Cr4VmxeSetSucceeded | ULONG | 1 if CR4.VMXE set succeeded |
| Cr4Restored | ULONG | 1 if CR4 restored |
| VmxonRegionFreed | ULONG | 1 if VMXON region freed |
| VmcsRegionFreed | ULONG | 1 if VMCS region freed |
| VmxEnabledFinal | ULONG | Always 0 |
| VmcsAllocatedFinal | ULONG | Always 0 |
| VmcsLoadedFinal | ULONG | Always 0 |
| VmlaunchAllowed | ULONG | Always 0 |
| AndroidBootAllowed | ULONG | Always 0 |
| ErrorStage | ULONG | Error stage if failure |
| NtStatus | ULONG | NTSTATUS if failure |
| Cr4Before | ULONGLONG | CR4 value before modify |
| Cr4AfterSet | ULONGLONG | CR4 after setting VMXE |
| Cr4AfterRestore | ULONGLONG | CR4 after restoring |
| VmxonPhysicalAddress | ULONGLONG | Physical address of VMXON region |
| VmcsPhysicalAddress | ULONGLONG | Physical address of VMCS region |

## IOCTL 0x90E
- Function: `IOCTL_APPEXHYPER_VMCS_ALLOC_LOAD_ONCE`
- Method: `METHOD_BUFFERED`
- Access: `FILE_ANY_ACCESS`
- Input: None
- Output: `APPEXHYPER_VMCS_ALLOC_LOAD_RESULT`

## Error Stages
| Value | Name | Description |
|-------|------|-------------|
| 0 | NONE | No error |
| 1 | CAPABILITY | VMX capability check failed |
| 2 | MSR_CAPS | MSR control caps check failed |
| 3 | VMXON_ALLOC | VMXON region allocation failed |
| 4 | VMCS_ALLOC | VMCS region allocation failed |
| 5 | REVISION | Revision ID write failed |
| 6 | CR4_SET | CR4.VMXE set failed |
| 7 | VMXON | VMXON instruction failed |
| 8 | VMCLEAR | VMCLEAR instruction failed |
| 9 | VMPTRLD | VMPTRLD instruction failed |
| 10 | VMXOFF | VMXOFF instruction failed |
| 11 | CR4_RESTORE | CR4 restore failed |
| 12 | CLEANUP | Cleanup phase |

## Guards
- `g_AppexHyperVmcsAllocLoadOnceUsed`: one execution per driver load
- `g_AppexHyperVmcsOperationActive`: one operation at a time
- Second call returns `STATUS_ACCESS_DENIED`

## Prohibitions
- No VMREAD
- No VMWRITE
- No VMLAUNCH
- No VMRESUME
- No 0x90C during this phase
