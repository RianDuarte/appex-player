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
