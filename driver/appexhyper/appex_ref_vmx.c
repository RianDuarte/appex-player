/*
 * APPEXHyper OSS RefCore
 * Portions adapted from:
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 *
 * CR0/CR4 fixed bits helpers.
 * Pattern from hvpp ia32/vmx.h adjust<>() template (MIT):
 *   desired.flags |= cr_fixed0.flags;
 *   desired.flags &= cr_fixed1.flags;
 */
#include <ntddk.h>
#include "inc/appex_ref_vmx.h"

_Use_decl_annotations_
UINT64
NTAPI
AppexRefAdjustCr0(
    UINT64 DesiredCr0
)
{
    UINT64 cr0Fixed0 = __readmsr(IA32_VMX_CR0_FIXED0);
    UINT64 cr0Fixed1 = __readmsr(IA32_VMX_CR0_FIXED1);

    DesiredCr0 |= cr0Fixed0;
    DesiredCr0 &= cr0Fixed1;

    return DesiredCr0;
}

_Use_decl_annotations_
UINT64
NTAPI
AppexRefAdjustCr4(
    UINT64 DesiredCr4
)
{
    UINT64 cr4Fixed0 = __readmsr(IA32_VMX_CR4_FIXED0);
    UINT64 cr4Fixed1 = __readmsr(IA32_VMX_CR4_FIXED1);

    DesiredCr4 |= cr4Fixed0;
    DesiredCr4 &= cr4Fixed1;

    return DesiredCr4;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateCr0(
    UINT64 CurrentCr0
)
{
    UINT64 cr0Fixed0 = __readmsr(IA32_VMX_CR0_FIXED0);
    UINT64 cr0Fixed1 = __readmsr(IA32_VMX_CR0_FIXED1);

    if ((CurrentCr0 & cr0Fixed0) != cr0Fixed0) {
        return FALSE;
    }

    if ((CurrentCr0 & ~cr0Fixed1) != 0) {
        return FALSE;
    }

    return TRUE;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateCr4(
    UINT64 CurrentCr4
)
{
    UINT64 cr4Fixed0 = __readmsr(IA32_VMX_CR4_FIXED0);
    UINT64 cr4Fixed1 = __readmsr(IA32_VMX_CR4_FIXED1);

    if ((CurrentCr4 & cr4Fixed0) != cr4Fixed0) {
        return FALSE;
    }

    if ((CurrentCr4 & ~cr4Fixed1) != 0) {
        return FALSE;
    }

    return TRUE;
}

_Use_decl_annotations_
VOID
NTAPI
AppexRefReadCrFixedBits(
    PAPPEX_REF_CR0_FIXED Cr0,
    PAPPEX_REF_CR4_FIXED Cr4
)
{
    Cr0->MustBe1 = __readmsr(IA32_VMX_CR0_FIXED0);
    Cr0->MustBe0 = ~__readmsr(IA32_VMX_CR0_FIXED1);
    Cr4->MustBe1 = __readmsr(IA32_VMX_CR4_FIXED0);
    Cr4->MustBe0 = ~__readmsr(IA32_VMX_CR4_FIXED1);
}

_Use_decl_annotations_
NTSTATUS
NTAPI
AppexRefAllocateVmxonRegion(
    PAPPEX_REF_VMXON_REGION Region
)
{
    UINT64 vmxBasic;

    RtlZeroMemory(Region, sizeof(*Region));

    Region->RawAllocation = ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                            APPEX_REF_VMXON_ALLOC_SIZE,
                                            APPEX_REF_VMXON_REGION_TAG);
    if (!Region->RawAllocation) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    Region->AlignedRegion = (PVOID)(((ULONG_PTR)Region->RawAllocation +
                                      PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));

    vmxBasic = __readmsr(IA32_VMX_BASIC);
    Region->RevisionId = (UINT32)vmxBasic & 0x7FFFFFFF;
    Region->Canary = APPEX_REF_VMXON_CANARY;

    RtlZeroMemory(Region->AlignedRegion, PAGE_SIZE);
    *(volatile UINT32*)Region->AlignedRegion = Region->RevisionId;

    Region->PhysicalAddress = MmGetPhysicalAddress(Region->AlignedRegion).QuadPart;

    Region->Initialized = TRUE;
    Region->Freed = FALSE;

    return STATUS_SUCCESS;
}

_Use_decl_annotations_
VOID
NTAPI
AppexRefFreeVmxonRegion(
    PAPPEX_REF_VMXON_REGION Region
)
{
    if (!Region || !Region->RawAllocation || Region->Freed) {
        return;
    }

    ExFreePoolWithTag(Region->RawAllocation, APPEX_REF_VMXON_REGION_TAG);
    Region->Freed = TRUE;
    Region->AlignedRegion = NULL;
    Region->PhysicalAddress = 0;
    Region->Initialized = FALSE;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefPrepareVmxonRegion(
    PAPPEX_REF_VMXON_REGION Region
)
{
    UINT64 vmxBasic;

    if (!Region || !Region->RawAllocation) {
        return FALSE;
    }

    vmxBasic = __readmsr(IA32_VMX_BASIC);
    Region->RevisionId = (UINT32)vmxBasic & 0x7FFFFFFF;
    Region->Canary = APPEX_REF_VMXON_CANARY;

    RtlZeroMemory(Region->AlignedRegion, PAGE_SIZE);
    *(volatile UINT32*)Region->AlignedRegion = Region->RevisionId;

    Region->PhysicalAddress = MmGetPhysicalAddress(Region->AlignedRegion).QuadPart;
    Region->Initialized = TRUE;

    return TRUE;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateVmxonRegion(
    PAPPEX_REF_VMXON_REGION Region
)
{
    if (!Region || !Region->Initialized || Region->Freed) {
        return FALSE;
    }

    if (!Region->AlignedRegion) {
        return FALSE;
    }

    if ((ULONG_PTR)Region->AlignedRegion & (PAGE_SIZE - 1)) {
        return FALSE;
    }

    if (Region->PhysicalAddress == 0) {
        return FALSE;
    }

    if (Region->PhysicalAddress & (PAGE_SIZE - 1)) {
        return FALSE;
    }

    if (*(volatile UINT32*)Region->AlignedRegion != Region->RevisionId) {
        return FALSE;
    }

    return TRUE;
}

// ===========================================================================
// 5.1OSS-REFCORE2-FIX7: VMXON/VMXOFF wrappers (not called until explicitly allowed)
// ===========================================================================
__declspec(noinline)
UINT8
NTAPI
AppexRefVmxon(
    _In_ UINT64 VmxonRegionPa,
    _Out_opt_ UINT64* InstructionError
)
{
    UINT8 status;

    __try {
        status = __vmx_on(&VmxonRegionPa);
        if (InstructionError) {
            *InstructionError = (status != 0) ? (UINT64)status : 0;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        status = 0xFF;
        if (InstructionError) {
            *InstructionError = (UINT64)GetExceptionCode();
        }
    }

    return status;
}

__declspec(noinline)
UINT8
NTAPI
AppexRefVmxoff(
    _Out_opt_ UINT64* InstructionError
)
{
    UINT8 status;

    __try {
        __vmx_off();
        status = 0;
        if (InstructionError) {
            *InstructionError = 0;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        status = 0xFF;
        if (InstructionError) {
            *InstructionError = (UINT64)GetExceptionCode();
        }
    }

    return status;
}

// ===========================================================================
// 5.1Q-VMCS2: VMWRITE/VMREAD wrappers (noinline, SEH)
// ===========================================================================
__declspec(noinline)
UINT8
NTAPI
AppexRefVmwrite(
    _In_ UINT64 Field,
    _In_ UINT64 Value,
    _Out_opt_ UINT64* InstructionError
)
{
    UINT8 status;
    __try {
        status = __vmx_vmwrite(Field, Value);
        if (InstructionError) *InstructionError = (status != 0) ? (UINT64)status : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        status = 0xFF;
        if (InstructionError) *InstructionError = (UINT64)GetExceptionCode();
    }
    return status;
}

__declspec(noinline)
UINT8
NTAPI
AppexRefVmread(
    _In_ UINT64 Field,
    _Out_ UINT64* Value,
    _Out_opt_ UINT64* InstructionError
)
{
    UINT8 status;
    __try {
        status = __vmx_vmread(Field, Value);
        if (InstructionError) *InstructionError = (status != 0) ? (UINT64)status : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        status = 0xFF;
        if (InstructionError) *InstructionError = (UINT64)GetExceptionCode();
    }
    return status;
}
// ===========================================================================
__declspec(noinline)
UINT8
NTAPI
AppexRefVmclear(
    _In_ UINT64 VmcsRegionPa,
    _Out_opt_ UINT64* InstructionError
)
{
    UINT8 status;
    __try {
        status = __vmx_vmclear(&VmcsRegionPa);
        if (InstructionError) *InstructionError = (status != 0) ? (UINT64)status : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        status = 0xFF;
        if (InstructionError) *InstructionError = (UINT64)GetExceptionCode();
    }
    return status;
}

__declspec(noinline)
UINT8
NTAPI
AppexRefVmptrld(
    _In_ UINT64 VmcsRegionPa,
    _Out_opt_ UINT64* InstructionError
)
{
    UINT8 status;
    __try {
        status = __vmx_vmptrld(&VmcsRegionPa);
        if (InstructionError) *InstructionError = (status != 0) ? (UINT64)status : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        status = 0xFF;
        if (InstructionError) *InstructionError = (UINT64)GetExceptionCode();
    }
    return status;
}
