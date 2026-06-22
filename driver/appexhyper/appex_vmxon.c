// APPEXPlayer - VMXON Smoke Test No-Launch
// Fase 4.7A: controlled VMXON smoke test.
// Executes only: CR4.VMXE ON -> VMXON -> VMXOFF -> CR4.VMXE restore.
// No VMLAUNCH, no VMRESUME, no INVEPT, no VMCS, no EPTP, no guest code.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_vmxon.h"

#define IA32_VMX_BASIC          0x00000480
#define CR4_VMXE                (1ULL << 13)
#define POOL_TAG_VMXON          'XMVN'

NTSTATUS AppexVmxonSmokeTestNoLaunch(PAPPEX_VMXON_SMOKE_TEST_RESULT Result)
{
    ULONG_PTR prevAff = 0;
    PVOID allocation = NULL, vmxonRegion = NULL;
    PHYSICAL_ADDRESS pa;
    NTSTATUS status = STATUS_SUCCESS;

    if (!Result) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;

    // Pin to current processor
    Result->TargetCpu = KeGetCurrentProcessorNumber();
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << Result->TargetCpu));

    __try {
        // Save original CR4
        Result->Cr4Original = __readcr4();

        // Read IA32_VMX_BASIC MSR
        Result->Ia32VmxBasic = __readmsr(IA32_VMX_BASIC);
        Result->VmxRevisionId = (UINT64)((UINT32)(Result->Ia32VmxBasic & 0x7FFFFFFFULL));

        // Allocate VMXON region (2 pages for safe 4KB alignment)
        allocation = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, POOL_TAG_VMXON);
        if (!allocation) {
            Result->FailureMask |= APPEX_VMXON_SMOKE_FAIL_ALLOCATE;
            goto cleanup;
        }

        // Align to 4KB boundary
        vmxonRegion = (PVOID)(((ULONG_PTR)allocation + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        RtlZeroMemory(vmxonRegion, PAGE_SIZE);
        *(volatile UINT32*)vmxonRegion = (UINT32)Result->VmxRevisionId;

        Result->VmxonRegionVa = (UINT64)vmxonRegion;
        pa = MmGetPhysicalAddress(vmxonRegion);
        Result->VmxonRegionPa = pa.QuadPart;

        if (Result->VmxonRegionPa == 0 || (Result->VmxonRegionPa & 0xFFFULL) != 0) {
            Result->FailureMask |= APPEX_VMXON_SMOKE_FAIL_PA_INVALID;
            goto cleanup;
        }

        // Enable CR4.VMXE
        Result->Cr4WithVmxe = Result->Cr4Original | CR4_VMXE;
        __writecr4(Result->Cr4WithVmxe);

        // Execute VMXON
        Result->VmxonExecuted = 1;
        {
            UINT64 vmxonPa = Result->VmxonRegionPa;
            unsigned char st = __vmx_on(&vmxonPa);
            Result->VmxonStatus = st;
            if (st == 0) {
                Result->VmxonSucceeded = 1;
            } else {
                Result->FailureMask |= APPEX_VMXON_SMOKE_FAIL_VMXON_FAILED;
            }
        }

        // Execute VMXOFF if VMXON succeeded
        if (Result->VmxonSucceeded) {
            __try {
                __vmx_off();
                Result->VmxoffExecuted = 1;
                Result->VmxoffSucceeded = 1;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                Result->VmxoffExecuted = 1;
                Result->VmxoffSucceeded = 0;
                Result->FailureMask |= APPEX_VMXON_SMOKE_FAIL_VMXOFF_FAILED;
            }
        }

        // Restore CR4
        __writecr4(Result->Cr4Original);
        Result->Cr4Restored = __readcr4();
        if (Result->Cr4Restored != Result->Cr4Original) {
            Result->FailureMask |= APPEX_VMXON_SMOKE_FAIL_CR4_NOT_RESTORED;
        }

cleanup:
        // Free allocation unconditionally
        if (allocation) {
            ExFreePoolWithTag(allocation, POOL_TAG_VMXON);
            allocation = NULL;
        }

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        // Exception handler: try to restore CR4 and free
        if (Result) {
            Result->FailureMask |= APPEX_VMXON_SMOKE_FAIL_EXCEPTION;
            Result->Cr4Restored = __readcr4();
        }
        if (allocation) {
            ExFreePoolWithTag(allocation, POOL_TAG_VMXON);
        }
        status = STATUS_SUCCESS; // return success to deliver result struct
    }

    // Restore affinity
    KeRevertToUserAffinityThreadEx(prevAff);

    // Set flags
    Result->Flags = APPEX_VMXON_SMOKE_FLAG_NO_RUNTIME |
                    APPEX_VMXON_SMOKE_FLAG_NO_LAUNCH |
                    APPEX_VMXON_SMOKE_FLAG_NO_RESUME |
                    APPEX_VMXON_SMOKE_FLAG_NO_INVEPT;
    if (Result->VmxonSucceeded && Result->VmxoffSucceeded) {
        Result->Flags |= APPEX_VMXON_SMOKE_FLAG_VMXON_PASS;
    }

    return status;
}
