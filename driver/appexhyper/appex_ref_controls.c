/*
 * APPEXHyper OSS RefCore
 * Portions adapted from:
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 *
 * VMX controls adjustment and building.
 * Pattern from hvpp ia32/vmx.h adjust<>() template (MIT):
 *   desired.flags |= true_ctls.allowed_0_settings;
 *   desired.flags &= true_ctls.allowed_1_settings;
 * Pattern from jonomango/hv vmcs.cpp (MIT):
 *   write_ctrl_*_safe() using TRUE MSRs.
 */
#include <ntddk.h>
#include "inc/appex_ref_controls.h"
#include "inc/appex_ref_vmcs.h"

_Use_decl_annotations_
UINT32
NTAPI
AppexRefAdjustVmxControls(
    UINT32 DesiredValue,
    UINT32 MsrId
)
{
    UINT64 trueMsr = __readmsr(MsrId);
    UINT32 allowed0 = (UINT32)(trueMsr & 0xFFFFFFFF);
    UINT32 allowed1 = (UINT32)(trueMsr >> 32);

    DesiredValue |= allowed0;
    DesiredValue &= allowed1;

    return DesiredValue;
}

_Use_decl_annotations_
UINT32
NTAPI
AppexRefBuildPinControls(
    VOID
)
{
    //
    // Minimal pin-based controls for basic hypervisor.
    // Adapted from jonomango/hv vmcs.cpp pattern.
    //
    UINT32 ctrl = 0;

    ctrl |= APPEX_REF_PIN_EXTINT_EXITING;
    ctrl |= APPEX_REF_PIN_NMI_EXITING;
    ctrl |= APPEX_REF_PIN_VIRTUAL_NMI;

    return AppexRefAdjustVmxControls(ctrl, IA32_VMX_TRUE_PINBASED_CTLS);
}

_Use_decl_annotations_
UINT32
NTAPI
AppexRefBuildPrimaryProcControls(
    VOID
)
{
    UINT32 ctrl = 0;

    ctrl |= APPEX_REF_PROC_USE_TSC_OFFSETTING;
    ctrl |= APPEX_REF_PROC_HLT_EXITING;
    ctrl |= APPEX_REF_PROC_USE_MSR_BITMAPS;
    ctrl |= APPEX_REF_PROC_ACTIVATE_SECONDARY;

    return AppexRefAdjustVmxControls(ctrl, IA32_VMX_TRUE_PROCBASED_CTLS);
}

_Use_decl_annotations_
UINT32
NTAPI
AppexRefBuildSecondaryProcControls(
    VOID
)
{
    UINT32 ctrl = 0;

    ctrl |= APPEX_REF_SEC_ENABLE_EPT;
    ctrl |= APPEX_REF_SEC_ENABLE_RDTSCP;
    ctrl |= APPEX_REF_SEC_ENABLE_VPID;
    ctrl |= APPEX_REF_SEC_ENABLE_INVPCID;
    ctrl |= APPEX_REF_SEC_CONCEAL_VMX_FROM_PT;

    return AppexRefAdjustVmxControls(ctrl, IA32_VMX_PROCBASED_CTLS2);
}

_Use_decl_annotations_
UINT32
NTAPI
AppexRefBuildExitControls(
    VOID
)
{
    UINT32 ctrl = 0;

    ctrl |= APPEX_REF_EXIT_SAVE_DEBUG_CTLS;
    ctrl |= APPEX_REF_EXIT_HOST_ADDR_SPACE_SIZE;
    ctrl |= APPEX_REF_EXIT_ACKNOWLEDGE_INTERRUPT;

    return AppexRefAdjustVmxControls(ctrl, IA32_VMX_TRUE_EXIT_CTLS);
}

_Use_decl_annotations_
UINT32
NTAPI
AppexRefBuildEntryControls(
    VOID
)
{
    UINT32 ctrl = 0;

    ctrl |= APPEX_REF_ENTRY_LOAD_DEBUG_CTLS;
    ctrl |= APPEX_REF_ENTRY_IA32E_MODE_GUEST;

    return AppexRefAdjustVmxControls(ctrl, IA32_VMX_TRUE_ENTRY_CTLS);
}

_Use_decl_annotations_
VOID
NTAPI
AppexRefBuildAllControls(
    PAPPEX_REF_VMX_CONTROLS Controls
)
{
    Controls->PinBased = AppexRefBuildPinControls();
    Controls->PrimaryProc = AppexRefBuildPrimaryProcControls();
    Controls->SecondaryProc = AppexRefBuildSecondaryProcControls();
    Controls->ExitControls = AppexRefBuildExitControls();
    Controls->EntryControls = AppexRefBuildEntryControls();
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateControls(
    PAPPEX_REF_VMX_CONTROLS Controls
)
{
    UINT32 adjusted;

    adjusted = AppexRefAdjustVmxControls(Controls->PinBased, IA32_VMX_TRUE_PINBASED_CTLS);
    if (adjusted != Controls->PinBased) return FALSE;

    adjusted = AppexRefAdjustVmxControls(Controls->PrimaryProc, IA32_VMX_TRUE_PROCBASED_CTLS);
    if (adjusted != Controls->PrimaryProc) return FALSE;

    adjusted = AppexRefAdjustVmxControls(Controls->SecondaryProc, IA32_VMX_PROCBASED_CTLS2);
    if (adjusted != Controls->SecondaryProc) return FALSE;

    adjusted = AppexRefAdjustVmxControls(Controls->ExitControls, IA32_VMX_TRUE_EXIT_CTLS);
    if (adjusted != Controls->ExitControls) return FALSE;

    adjusted = AppexRefAdjustVmxControls(Controls->EntryControls, IA32_VMX_TRUE_ENTRY_CTLS);
    if (adjusted != Controls->EntryControls) return FALSE;

    return TRUE;
}
