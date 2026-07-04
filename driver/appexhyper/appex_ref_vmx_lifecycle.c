/*
 * APPEXHyper OSS RefCore — VMX Per-CPU Lifecycle Plan
 * Portions adapted from:
 *   SimpleVisor by ionescu007 — BSD 2-Clause (conceptual reference)
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 *
 * 5.1OSS-REFCORE2-FIX2: SimpleVisor-style per-CPU VMX lifecycle audit
 * Audit-only helpers — NO VMXON, NO VMWRITE, NO VMX INSTRUCTIONS.
 */
#include <ntddk.h>
#include "inc/appexhyper.h"
#include "inc/appex_ref_vmx.h"

__declspec(noinline)
BOOLEAN
NTAPI
AppexRefPlanPerCpuVmxLifecycle(
    _In_ UINT32 CpuIndex,
    _Out_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
)
{
    if (!Lifecycle) return FALSE;

    Lifecycle->CpuIndex = CpuIndex;
    Lifecycle->VmxonRegionRawVa = 0;
    Lifecycle->VmxonRegionAlignedVa = 0;
    Lifecycle->VmxonRegionPa = 0;
    Lifecycle->VmxonRevisionId = 0;
    Lifecycle->Cr4Before = 0;
    Lifecycle->Cr4WithVmxe = 0;
    Lifecycle->Cr4After = 0;
    Lifecycle->VmxonActive = 0;
    Lifecycle->VmxoffRequired = 0;
    Lifecycle->CleanupRequired = 0;
    Lifecycle->SameCpuRequired = 1;

    return TRUE;
}

__declspec(noinline)
BOOLEAN
NTAPI
AppexRefValidatePerCpuVmxLifecycle(
    _In_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
)
{
    if (!Lifecycle) return FALSE;

    if (Lifecycle->SameCpuRequired == 0) return FALSE;

    if (Lifecycle->VmxonActive == 0 && Lifecycle->VmxoffRequired != 0) return FALSE;

    if (Lifecycle->VmxonActive != 0 && Lifecycle->CleanupRequired == 0) return FALSE;

    return TRUE;
}

__declspec(noinline)
BOOLEAN
NTAPI
AppexRefValidateSameCpuRequirement(
    _In_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
)
{
    if (!Lifecycle) return FALSE;
    return (Lifecycle->SameCpuRequired != 0) ? TRUE : FALSE;
}

__declspec(noinline)
BOOLEAN
NTAPI
AppexRefValidateCr4LifecyclePlan(
    _In_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
)
{
    if (!Lifecycle) return FALSE;

    if (Lifecycle->Cr4Before == 0) return FALSE;

    if (Lifecycle->Cr4Before != Lifecycle->Cr4After) return FALSE;

    return TRUE;
}

__declspec(noinline)
BOOLEAN
NTAPI
AppexRefValidateVmxonRegionPerCpuPlan(
    _In_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
)
{
    if (!Lifecycle) return FALSE;

    if (Lifecycle->VmxonRegionAlignedVa == 0 && Lifecycle->VmxonActive != 0) return FALSE;

    if (Lifecycle->VmxonRegionPa == 0 && Lifecycle->VmxonActive != 0) return FALSE;

    return TRUE;
}
