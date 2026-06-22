// APPEXPlayer - EPTP/INVEPT Smoke Test No-Launch
// Fase 4.7D: Write EPTP to VMCS, read back, execute INVEPT.
// Executes:
//   CR4.VMXE ON -> VMXON -> VMCLEAR -> VMPTRLD ->
//   VMWRITE EPTP -> VMREAD EPTP (validate) ->
//   INVEPT single-context -> VMCLEAR -> VMXOFF -> CR4 restore
// No VMLAUNCH, no VMRESUME, no guest code.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_eptp_invept_smoke.h"
#include "inc/appexhyper.h"

#define IA32_VMX_BASIC              0x00000480
#define IA32_VMX_EPT_VPID_CAP       0x0000048C
#define CR4_VMXE                    (1ULL << 13)
#define POOL_TAG_VMXON              'XMVN'
#define POOL_TAG_VMCS               'SMVC'
#define POOL_TAG_PML4               '4LMP'
#define PAGE_SIZE                   0x1000

#define VMCS_VM_INSTRUCTION_ERROR   0x00004400
#define VMCS_EPTP                   0x00002C00

#define INVEPT_SINGLE_CONTEXT       0
#define INVEPT_ALL_CONTEXTS         1

static UINT64 AppexReadMsr(ULONG Msr)
{
    return __readmsr(Msr);
}

NTSTATUS AppexEptpInveptSmokeNoLaunch(PAPPEX_EPTP_INVEPT_SMOKE_RESULT Result)
{
    NTSTATUS status = STATUS_SUCCESS;
    UINT64 cr4Original = 0, cr4WithVmxe = 0, cr4Restored = 0;
    PVOID vmxonAlloc = NULL, vmcsAlloc = NULL, pml4Alloc = NULL;
    PVOID vmxonRegion = NULL, vmcsRegion = NULL, pml4Region = NULL;
    UINT64 vmxonRegionPa = 0, vmcsRegionPa = 0;
    UINT64 vmcsRevisionId = 0, ia32VmxBasic = 0;
    UINT64 vmInstructionError = 0;
    UINT64 eptpValue = 0;
    UINT64 eptVpidCap = 0;
    BOOLEAN eptSupported = FALSE;
    BOOLEAN inveptSupported = FALSE;

    if (!Result) return STATUS_INVALID_PARAMETER;

    Result->Size = sizeof(APPEX_EPTP_INVEPT_SMOKE_RESULT);
    Result->Version = 0;

    // Read EPT/VPID capability MSR before any VMX operations
    eptVpidCap = AppexReadMsr(IA32_VMX_EPT_VPID_CAP);
    eptSupported = (eptVpidCap & 0x1ULL) != 0;  // bit 0: EPT supported
    inveptSupported = (eptVpidCap & 0x2ULL) != 0;  // bit 1: INVEPT supported
    Result->Ia32VmxEptVpidCap = eptVpidCap;
    Result->EptSupported = eptSupported ? 1ULL : 0ULL;
    Result->InveptSupported = inveptSupported ? 1ULL : 0ULL;

    Result->TargetCpu = KeGetCurrentProcessorNumber();

    __try
    {
        ia32VmxBasic = AppexReadMsr(IA32_VMX_BASIC);
        vmcsRevisionId = ia32VmxBasic & 0x7FFFFFFFULL;
        Result->VmcsRevisionId = vmcsRevisionId;

        // Allocate VMXON region (2 pages, align to 4KB)
        vmxonAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, POOL_TAG_VMXON);
        if (!vmxonAlloc) {
            Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_VMXON_ALLOC;
            status = STATUS_INSUFFICIENT_RESOURCES;
            goto Cleanup;
        }
        RtlZeroMemory(vmxonAlloc, PAGE_SIZE * 2);
        vmxonRegion = (PVOID)(((ULONG_PTR)vmxonAlloc + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        RtlZeroMemory(vmxonRegion, PAGE_SIZE);
        *(volatile UINT32*)vmxonRegion = (UINT32)vmcsRevisionId;

        {
            PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(vmxonRegion);
            vmxonRegionPa = pa.QuadPart;
        }
        Result->VmxonRegionPa = vmxonRegionPa;

        // Allocate VMCS region (2 pages, align to 4KB)
        vmcsAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, POOL_TAG_VMCS);
        if (!vmcsAlloc) {
            Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_VMCS_ALLOC;
            status = STATUS_INSUFFICIENT_RESOURCES;
            goto Cleanup;
        }
        RtlZeroMemory(vmcsAlloc, PAGE_SIZE * 2);
        vmcsRegion = (PVOID)(((ULONG_PTR)vmcsAlloc + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        RtlZeroMemory(vmcsRegion, PAGE_SIZE);
        *(volatile UINT32*)vmcsRegion = (UINT32)vmcsRevisionId;

        {
            PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(vmcsRegion);
            vmcsRegionPa = pa.QuadPart;
        }
        Result->VmcsRegionPa = vmcsRegionPa;

        // Allocate PML4 page for EPTP identity-map (zero-filled, no entries)
        pml4Alloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, POOL_TAG_PML4);
        if (!pml4Alloc) {
            Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_VMXON_ALLOC;
            status = STATUS_INSUFFICIENT_RESOURCES;
            goto Cleanup;
        }
        RtlZeroMemory(pml4Alloc, PAGE_SIZE * 2);
        pml4Region = (PVOID)(((ULONG_PTR)pml4Alloc + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        RtlZeroMemory(pml4Region, PAGE_SIZE);

        UINT64 pml4Pa;
        {
            PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(pml4Region);
            pml4Pa = pa.QuadPart;
        }

        // EPTP = pml4Pa | (page_walk_len-1)<<3 | WB(6)<<0 | AD(1)<<6
        eptpValue = pml4Pa | (3ULL << 3) | (6ULL << 0) | (1ULL << 6);
        Result->EptpValue = eptpValue;

        // Save CR4
        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;

        // Enable CR4.VMXE
        cr4WithVmxe = cr4Original | CR4_VMXE;
        __writecr4(cr4WithVmxe);
        Result->Cr4WithVmxe = cr4WithVmxe;

        // VMXON
        Result->VmxonExecuted = 1;
        {
            UINT64 vmxonStatus = 0;
            __try
            {
                __vmx_on(&vmxonRegionPa);
                vmxonStatus = 0;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                vmxonStatus = 1;
            }
            if (vmxonStatus != 0) {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_VMXON;
                __writecr4(cr4Original);
                goto Cleanup;
            }
        }
        Result->VmxonSucceeded = 1;

        // VMCLEAR (VMCS region)
        Result->VmclearExecuted = 1;
        {
            UINT64 vmclearStatus = 0;
            __try
            {
                __vmx_vmclear(&vmcsRegionPa);
                vmclearStatus = 0;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                vmclearStatus = 1;
            }
            if (vmclearStatus != 0) {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_VMCLEAR;
            }
        }
        Result->VmclearSucceeded = 1;

        // VMPTRLD (VMCS region)
        Result->VmptrldExecuted = 1;
        {
            UINT64 vmptrldStatus = 0;
            __try
            {
                __vmx_vmptrld(&vmcsRegionPa);
                vmptrldStatus = 0;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                vmptrldStatus = 1;
            }
            if (vmptrldStatus != 0) {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_VMPTRLD;
            }
        }
        Result->VmptrldSucceeded = 1;

        // VMWRITE EPTP to VMCS (encoding 0x2C00)
        Result->EptpWritten = 1;
        {
            UINT64 vmwriteStatus = 0;
            __try
            {
                __vmx_vmwrite(VMCS_EPTP, eptpValue);
                vmwriteStatus = 0;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                vmwriteStatus = 1;
            }
            if (vmwriteStatus != 0) {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_VMWRITE;
            }
        }

        // VMREAD EPTP from VMCS to validate writeback
        {
            UINT64 eptpReadback = 0;
            UINT64 vmreadStatus = 0;
            __try
            {
                __vmx_vmread(VMCS_EPTP, &eptpReadback);
                vmreadStatus = 0;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                vmreadStatus = 1;
            }
            if (vmreadStatus != 0) {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_VMREAD;
            }
            Result->EptpReadback = eptpReadback;

            if (eptpReadback != eptpValue) {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_MISMATCH;
            }
            if (eptpReadback == 0 && vmreadStatus == 0) {
                // VMREAD returned zero without exception: likely a readback issue
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_MISMATCH;
            }
        }

        // INVEPT single-context (only if supported)
        if (inveptSupported) {
            struct {
                UINT64 Eptp;
                UINT64 Reserved;
            } inveptDescriptor;
            inveptDescriptor.Eptp = eptpValue;
            inveptDescriptor.Reserved = 0;

            Result->InveptExecuted = 1;
            UINT8 inveptResult = AppexAsmInvept(INVEPT_SINGLE_CONTEXT, &inveptDescriptor);
            if (inveptResult == 0) {
                Result->InveptSucceeded = 1;
            } else {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_INVEPT;
            }
        }

        // Read VM instruction error (diagnostic)
        {
            UINT64 errorValue = 0;
            __try
            {
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &errorValue);
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                errorValue = 0xFFFFFFFFFFFFFFFFULL;
            }
            vmInstructionError = errorValue;
            Result->VmInstructionError = vmInstructionError;
            if (vmInstructionError != 0) {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_VMERROR;
            }
        }

        // Final VMCLEAR
        Result->FinalVmclearExecuted = 1;
        {
            UINT64 vmclearStatus = 0;
            __try
            {
                __vmx_vmclear(&vmcsRegionPa);
                vmclearStatus = 0;
            }
            __except (EXCEPTION_EXECUTE_HANDLER)
            {
                vmclearStatus = 1;
            }
            if (vmclearStatus != 0) {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_FINAL_VMCLEAR;
            }
        }
        Result->FinalVmclearSucceeded = 1;

        // VMXOFF
        Result->VmxoffExecuted = 1;
        {
            UINT8 vmxoffResult = AppexAsmVmxOffStatus();
            if (vmxoffResult == 0) {
                Result->VmxoffSucceeded = 1;
            } else {
                Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_VMXOFF;
            }
        }

        // Restore CR4
        __writecr4(cr4Original);
        cr4Restored = __readcr4();
        Result->Cr4Restored = cr4Restored;
        if (cr4Restored != cr4Original) {
            Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_CR4_NOT_RESTORED;
        }

        // Set pass flags
        if ((Result->FailureMask & (APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_VMWRITE |
                                    APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_VMREAD |
                                    APPEX_EPTP_INVEPT_SMOKE_FAIL_EPTP_MISMATCH)) == 0) {
            Result->Flags |= APPEX_EPTP_INVEPT_SMOKE_FLAG_EPTP_LOAD_PASS;
        }
        if ((Result->FailureMask & APPEX_EPTP_INVEPT_SMOKE_FAIL_INVEPT) == 0 &&
            Result->InveptExecuted) {
            Result->Flags |= APPEX_EPTP_INVEPT_SMOKE_FLAG_INVEPT_PASS;
        }
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_EXCEPTION;
        status = STATUS_UNSUCCESSFUL;
    }

Cleanup:
    // Best-effort cleanup
    if (vmcsRegion && !Result->FinalVmclearSucceeded) {
        __try { __vmx_vmclear(&vmcsRegionPa); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    if (vmxonRegion && !Result->VmxoffSucceeded) {
        __try { __vmx_off(); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
    if (cr4Original != 0) {
        __writecr4(cr4Original);
    }
    if (vmxonAlloc) ExFreePoolWithTag(vmxonAlloc, POOL_TAG_VMXON);
    if (vmcsAlloc) ExFreePoolWithTag(vmcsAlloc, POOL_TAG_VMCS);
    if (pml4Alloc) ExFreePoolWithTag(pml4Alloc, POOL_TAG_PML4);

    // Set flags
    Result->Flags |= APPEX_EPTP_INVEPT_SMOKE_FLAG_NO_RUNTIME;
    Result->Flags |= APPEX_EPTP_INVEPT_SMOKE_FLAG_NO_LAUNCH;

    return status;
}
