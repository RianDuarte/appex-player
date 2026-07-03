/*
 * APPEXHyper OSS RefCore
 * Portions adapted from:
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 *
 * Per-CPU state planning.
 * Adapted from hvpp vcpu.h and jonomango/hv vcpu.h (MIT).
 */
#include <ntddk.h>
#include "inc/appex_ref_cpu.h"
#include "inc/appex_ref_vmx.h"

_Use_decl_annotations_
NTSTATUS
NTAPI
AppexRefCpuStatePlan(
    ULONG ProcessorNumber,
    PAPPEX_REF_PER_CPU_PLAN Plan
)
{
    UINT64 vmxBasic;

    RtlZeroMemory(Plan, sizeof(*Plan));

    Plan->ProcessorNumber = ProcessorNumber;
    Plan->SystemCr3 = __readcr3();

    vmxBasic = __readmsr(0x480);
    Plan->VmxBasicMsr = (UINT32)vmxBasic;
    Plan->VmcsRevisionId = vmxBasic & 0x7FFFFFFF;

    Plan->HostStackVa = 0;
    Plan->HostStackPa = 0;
    Plan->VmxonRegionVa = 0;
    Plan->VmxonRegionPa = 0;
    Plan->VmcsRegionVa = 0;
    Plan->VmcsRegionPa = 0;
    Plan->MsrBitmapVa = 0;
    Plan->MsrBitmapPa = 0;
    Plan->EptPml4Pa = 0;

    Plan->VmxonRegionAllocated = FALSE;
    Plan->VmcsRegionAllocated = FALSE;
    Plan->HostStackAllocated = FALSE;
    Plan->MsrBitmapAllocated = FALSE;

    return STATUS_SUCCESS;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidatePerCpuState(
    PAPPEX_REF_PER_CPU_PLAN Plan
)
{
    if (Plan->VmcsRevisionId == 0) {
        return FALSE;
    }

    if (Plan->SystemCr3 == 0) {
        return FALSE;
    }

    return TRUE;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateSystemCr3(
    UINT64 SystemCr3
)
{
    if (SystemCr3 == 0) {
        return FALSE;
    }

    if ((SystemCr3 & 0x1F) != 0) {
        return FALSE;
    }

    return TRUE;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateHostStack(
    UINT64 HostStackVa,
    UINT64 HostStackPa
)
{
    if (HostStackVa == 0 || HostStackPa == 0) {
        return FALSE;
    }

    if ((HostStackPa & 0xF) != 0) {
        return FALSE;
    }

    return TRUE;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateMsrBitmap(
    UINT64 MsrBitmapVa,
    UINT64 MsrBitmapPa
)
{
    if (MsrBitmapVa == 0 || MsrBitmapPa == 0) {
        return FALSE;
    }

    return TRUE;
}
