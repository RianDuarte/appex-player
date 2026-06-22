// APPEXPlayer - VMCS Smoke Test No-Launch
// Fase 4.7B: controlled VMCS smoke test.
// Executes:
//   CR4.VMXE ON -> VMXON -> VMCLEAR -> VMPTRLD ->
//   VMWRITE/VMREAD safe fields -> VMCLEAR -> VMXOFF -> CR4 restore
// No VMLAUNCH, no VMRESUME, no INVEPT, no guest code.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_vmcs_smoke.h"

#define IA32_VMX_BASIC          0x00000480
#define CR4_VMXE                (1ULL << 13)
#define POOL_TAG_VMXON          'XMVN'
#define POOL_TAG_VMCS           'SMVC'

// VMCS field encodings
#define VMCS_GUEST_VMCS_LINK_PTR    0x00002800
#define VMCS_EXCEPTION_BITMAP       0x00004004
#define VMCS_VM_INSTRUCTION_ERROR   0x00004400
#define VMCS_PIN_BASED_CTLS         0x00004000
#define VMCS_CPU_BASED_CTLS         0x00004002
#define VMCS_GUEST_INTERRUPTIBILITY 0x00004824
#define VMCS_GUEST_ACTIVITY         0x00004826

static UINT64 VmcsSmokeTestFields[][2] = {
    {VMCS_GUEST_VMCS_LINK_PTR, 0xFFFFFFFFFFFFFFFFULL},
    {VMCS_EXCEPTION_BITMAP,    0ULL},
    {VMCS_VM_INSTRUCTION_ERROR, 0ULL},
    {VMCS_PIN_BASED_CTLS,      0ULL},
    {VMCS_CPU_BASED_CTLS,      0ULL},
    {VMCS_GUEST_INTERRUPTIBILITY, 0ULL},
    {VMCS_GUEST_ACTIVITY,      0ULL},
};
#define VMCS_SMOKE_FIELD_COUNT (sizeof(VmcsSmokeTestFields) / sizeof(VmcsSmokeTestFields[0]))

NTSTATUS AppexVmcsSmokeTestNoLaunch(PAPPEX_VMCS_SMOKE_TEST_RESULT Result)
{
    ULONG_PTR prevAff = 0;
    PVOID vmxonAlloc = NULL, vmxonRegion = NULL;
    PVOID vmcsAlloc = NULL, vmcsRegion = NULL;
    PHYSICAL_ADDRESS vmxonPa, vmcsPa;
    NTSTATUS status = STATUS_SUCCESS;
    UINT64 vmcsRegionPa = 0;
    BOOLEAN vmxonStarted = FALSE;
    BOOLEAN vmcsLoaded = FALSE;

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
        Result->VmcsRevisionId = (UINT64)((UINT32)(Result->Ia32VmxBasic & 0x7FFFFFFFULL));

        // Allocate VMXON region (2 pages for safe 4KB alignment)
        vmxonAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, POOL_TAG_VMXON);
        if (!vmxonAlloc) {
            Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_ALLOCATE_VMXON;
            goto cleanup;
        }
        vmxonRegion = (PVOID)(((ULONG_PTR)vmxonAlloc + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        RtlZeroMemory(vmxonRegion, PAGE_SIZE);
        *(volatile UINT32*)vmxonRegion = (UINT32)Result->VmcsRevisionId;

        vmxonPa = MmGetPhysicalAddress(vmxonRegion);
        Result->VmxonRegionPa = vmxonPa.QuadPart;
        if (Result->VmxonRegionPa == 0 || (Result->VmxonRegionPa & 0xFFFULL) != 0) {
            Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_PA_INVALID;
            goto cleanup;
        }

        // Allocate VMCS region (2 pages for safe 4KB alignment)
        vmcsAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, POOL_TAG_VMCS);
        if (!vmcsAlloc) {
            Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_ALLOCATE_VMCS;
            goto cleanup;
        }
        vmcsRegion = (PVOID)(((ULONG_PTR)vmcsAlloc + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        RtlZeroMemory(vmcsRegion, PAGE_SIZE);
        *(volatile UINT32*)vmcsRegion = (UINT32)Result->VmcsRevisionId;

        vmcsPa = MmGetPhysicalAddress(vmcsRegion);
        vmcsRegionPa = vmcsPa.QuadPart;
        Result->VmcsRegionPa = vmcsRegionPa;
        if (vmcsRegionPa == 0 || (vmcsRegionPa & 0xFFFULL) != 0) {
            Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_PA_INVALID;
            goto cleanup;
        }

        // Enable CR4.VMXE
        Result->Cr4WithVmxe = Result->Cr4Original | CR4_VMXE;
        __writecr4(Result->Cr4WithVmxe);

        // VMXON
        Result->VmxonExecuted = 1;
        {
            UINT64 pa = Result->VmxonRegionPa;
            unsigned char st = __vmx_on(&pa);
            if (st == 0) {
                Result->VmxonSucceeded = 1;
                vmxonStarted = TRUE;
            } else {
                Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_VMXON_FAILED;
                goto cleanup;
            }
        }

        // VMCLEAR (initial)
        Result->VmclearExecuted = 1;
        {
            UINT64 pa = vmcsRegionPa;
            unsigned char st = __vmx_vmclear(&pa);
            if (st == 0) {
                Result->VmclearSucceeded = 1;
            } else {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_INITIAL_VMCLEAR;
                goto cleanup;
            }
        }

        // VMPTRLD
        Result->VmptrldExecuted = 1;
        {
            UINT64 pa = vmcsRegionPa;
            unsigned char st = __vmx_vmptrld(&pa);
            if (st == 0) {
                Result->VmptrldSucceeded = 1;
                vmcsLoaded = TRUE;
            } else {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_VMPTRLD;
                goto cleanup;
            }
        }

        // VMWRITE/VMREAD loop for safe fields
        for (UINT32 i = 0; i < VMCS_SMOKE_FIELD_COUNT; i++) {
            UINT64 field = VmcsSmokeTestFields[i][0];
            UINT64 writeVal = VmcsSmokeTestFields[i][1];
            UINT64 readVal = 0;
            unsigned char st;

            // VMWRITE
            Result->VmwriteExecuted++;
            st = __vmx_vmwrite(field, writeVal);
            if (st != 0) {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_VMWRITE;
                DbgPrint("APPEX: VMCS_SMOKE VMWRITE field=0x%04X val=0x%llX failed st=%u err=%llu\n",
                         (UINT32)field, writeVal, st, err);
                continue;
            }
            Result->VmwriteSucceeded++;
            Result->TestField = field;
            Result->TestValueWritten = writeVal;

            // VMREAD
            Result->VmreadExecuted++;
            st = __vmx_vmread(field, &readVal);
            if (st != 0) {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_VMREAD;
                DbgPrint("APPEX: VMCS_SMOKE VMREAD field=0x%04X failed st=%u err=%llu\n",
                         (UINT32)field, st, err);
                continue;
            }
            Result->VmreadSucceeded++;
            Result->TestValueRead = readVal;

            if (readVal != writeVal) {
                Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_VALUE_MISMATCH;
                DbgPrint("APPEX: VMCS_SMOKE mismatch field=0x%04X wrote 0x%llX read 0x%llX\n",
                         (UINT32)field, writeVal, readVal);
            }
        }

        // VMCLEAR (final)
        Result->FinalVmclearExecuted = 1;
        {
            UINT64 pa = vmcsRegionPa;
            unsigned char st = __vmx_vmclear(&pa);
            if (st == 0) {
                Result->FinalVmclearSucceeded = 1;
                vmcsLoaded = FALSE;
            } else {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_FINAL_VMCLEAR;
            }
        }

        // VMXOFF
        if (vmxonStarted) {
            __try {
                __vmx_off();
                Result->VmxoffExecuted = 1;
                Result->VmxoffSucceeded = 1;
                vmxonStarted = FALSE;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                Result->VmxoffExecuted = 1;
                Result->VmxoffSucceeded = 0;
                Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_VMXOFF;
            }
        }

        // Restore CR4
        __writecr4(Result->Cr4Original);
        Result->Cr4Restored = __readcr4();
        if (Result->Cr4Restored != Result->Cr4Original) {
            Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_CR4_NOT_RESTORED;
        }

cleanup:
        // Free VMCS allocation
        if (vmcsAlloc) {
            ExFreePoolWithTag(vmcsAlloc, POOL_TAG_VMCS);
            vmcsAlloc = NULL;
        }
        // Free VMXON allocation
        if (vmxonAlloc) {
            ExFreePoolWithTag(vmxonAlloc, POOL_TAG_VMXON);
            vmxonAlloc = NULL;
        }

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (Result) {
            Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_EXCEPTION;
            Result->Cr4Restored = __readcr4();
        }
        // Emergency cleanup
        if (vmxonStarted) {
            __try { __vmx_off(); } __except (EXCEPTION_EXECUTE_HANDLER) {}
            vmxonStarted = FALSE;
        }
        __try { __writecr4(Result ? Result->Cr4Original : 0); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        if (vmcsAlloc) {
            ExFreePoolWithTag(vmcsAlloc, POOL_TAG_VMCS);
        }
        if (vmxonAlloc) {
            ExFreePoolWithTag(vmxonAlloc, POOL_TAG_VMXON);
        }
        status = STATUS_SUCCESS;
    }

    // Restore affinity
    KeRevertToUserAffinityThreadEx(prevAff);

    // Set flags
    Result->Flags =
        APPEX_VMCS_SMOKE_FLAG_NO_RUNTIME |
        APPEX_VMCS_SMOKE_FLAG_NO_LAUNCH |
        APPEX_VMCS_SMOKE_FLAG_NO_RESUME |
        APPEX_VMCS_SMOKE_FLAG_NO_INVEPT;
    if (Result->VmxonSucceeded && Result->VmxoffSucceeded &&
        Result->VmclearSucceeded && Result->VmptrldSucceeded) {
        Result->Flags |= APPEX_VMCS_SMOKE_FLAG_VMCS_PASS;
    }

    return status;
}
