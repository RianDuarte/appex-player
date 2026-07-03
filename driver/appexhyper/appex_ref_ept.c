/*
 * APPEXHyper OSS RefCore
 * Portions adapted from:
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 *
 * EPT plan builder for 2MB large page identity mapping.
 * Adapted from hvpp ept.cpp and ia32/ept.h (MIT).
 * Adapted from jonomango/hv ept.cpp (MIT).
 */
#include <ntddk.h>
#include "inc/appex_ref_ept.h"

_Use_decl_annotations_
VOID
NTAPI
AppexRefBuildEpt2MbPlan(
    UINT64 MaxPhysicalAddress,
    PAPPEX_REF_EPT_2MB_PLAN Plan
)
{
    UINT64 eptVpidCap;

    RtlZeroMemory(Plan, sizeof(*Plan));

    Plan->MaxPhysicalAddress = MaxPhysicalAddress;
    Plan->PageWalkLevel = 4;
    Plan->Use2MbPages = TRUE;
    Plan->Use1GbPages = FALSE;
    Plan->EnableAccessDirty = FALSE;
    Plan->EptMemoryType = APPEX_REF_EPT_MT_WB;
    Plan->EptAccessFlags = APPEX_REF_EPT_ALL;

    {
        UINT64 totalMemory = MaxPhysicalAddress;
        UINT64 gbCount = (totalMemory + ((UINT64)1 << 30) - 1) >> 30;

        Plan->PdptCount = (UINT32)((gbCount + 511) / 512);
        if (Plan->PdptCount == 0) Plan->PdptCount = 1;

        Plan->PdCount = 512;
    }

    Plan->Pml4Pa = 0;
    Plan->PdptPa = 0;
    Plan->PdPa = 0;

    eptVpidCap = __readmsr(0x48C);
    if (!(eptVpidCap & (1ULL << 6))) {
        Plan->Use2MbPages = FALSE;
    }
}

_Use_decl_annotations_
APPEX_REF_EPTP
NTAPI
AppexRefBuildEptp(
    PAPPEX_REF_EPT_2MB_PLAN Plan,
    UINT64 Pml4PhysicalAddress
)
{
    APPEX_REF_EPTP eptp;

    eptp.Flags = 0;
    eptp.MemoryType = Plan->EptMemoryType;
    eptp.PageWalkLength = Plan->PageWalkLevel - 1;
    eptp.EnableAccessDirty = Plan->EnableAccessDirty ? 1 : 0;
    eptp.PageFrameNumber = Pml4PhysicalAddress >> 12;

    return eptp;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateEptPlan(
    PAPPEX_REF_EPT_2MB_PLAN Plan
)
{
    if (Plan->PageWalkLevel < 3 || Plan->PageWalkLevel > 4) {
        return FALSE;
    }

    if (Plan->EptMemoryType != APPEX_REF_EPT_MT_WB &&
        Plan->EptMemoryType != APPEX_REF_EPT_MT_UC) {
        return FALSE;
    }

    if (Plan->PdptCount == 0 || Plan->PdCount == 0) {
        return FALSE;
    }

    return TRUE;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateEptp(
    APPEX_REF_EPTP Eptp
)
{
    if (Eptp.PageWalkLength != 3) {
        return FALSE;
    }

    if (Eptp.PageFrameNumber == 0) {
        return FALSE;
    }

    return TRUE;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefCleanupEptPlan(
    PAPPEX_REF_EPT_2MB_PLAN Plan
)
{
    UNREFERENCED_PARAMETER(Plan);

    return TRUE;
}
