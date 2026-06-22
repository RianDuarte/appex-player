// APPEX MSR model — AEHD-inspired design, APPEX-native reimplementation
//
// Reference: https://github.com/google/android-emulator-hypervisor-driver
// Commit: 84d47bedf13301d7ed73a8e46ca2576a96f3c64e
// License: GPL v2 (inspiration only; no code copied)
//
// This file defines APPEX's planned MSR handling model including
// the MSR bitmap zone layout and pass-through/intercept policy.
// No VMXON, no VMLAUNCH, no VMRESUME, no runtime execution.

#include <ntddk.h>
#include "inc/appex_msr.h"

// ------------------------------------------------------------------
// Pass-through MSRs: would be set to 0 in the MSR bitmap (no VM exit)
// These are MSRs that the hardware automatically manages via VMCS fields.
// Inspired by AEHD's hardware_setup() in vmx.c.
// ------------------------------------------------------------------
static const UINT32 g_MsrPassThroughList[] = {
    APPEX_MSR_IA32_SYSENTER_CS,
    APPEX_MSR_IA32_SYSENTER_ESP,
    APPEX_MSR_IA32_SYSENTER_EIP,
    APPEX_MSR_IA32_FS_BASE,
    APPEX_MSR_IA32_GS_BASE,
    APPEX_MSR_IA32_KERNEL_GS_BASE,
};

static const UINT32 g_MsrPassThroughCount =
    sizeof(g_MsrPassThroughList) / sizeof(g_MsrPassThroughList[0]);

// ------------------------------------------------------------------
// Intercept MSRs: would be set to 1 in the MSR bitmap (VM exit -> emulate)
// These include MSRs that need software emulation (VMX control MSRs,
// feature control, MTRRs, etc.).
// ------------------------------------------------------------------
static const UINT32 g_MsrInterceptList[] = {
    APPEX_MSR_IA32_FEATURE_CONTROL,
    APPEX_MSR_IA32_APIC_BASE,
    APPEX_MSR_IA32_TSC_ADJUST,
    APPEX_MSR_IA32_EFER,
    APPEX_MSR_IA32_STAR,
    APPEX_MSR_IA32_LSTAR,
    APPEX_MSR_IA32_CSTAR,
    APPEX_MSR_IA32_SYSCALL_MASK,
    APPEX_MSR_IA32_TSC_AUX,
    APPEX_MSR_IA32_CR_PAT,
    APPEX_MSR_IA32_MISC_ENABLE,
    APPEX_MSR_IA32_DEBUGCTL,
    APPEX_MSR_IA32_SMBASE,
    APPEX_MSR_IA32_MTRR_DEF_TYPE,
    APPEX_MSR_IA32_VMX_BASIC,
    APPEX_MSR_IA32_VMX_PINBASED_CTLS,
    APPEX_MSR_IA32_VMX_PROCBASED_CTLS,
    APPEX_MSR_IA32_VMX_EXIT_CTLS,
    APPEX_MSR_IA32_VMX_ENTRY_CTLS,
    APPEX_MSR_IA32_VMX_MISC,
    APPEX_MSR_IA32_VMX_CR0_FIXED0,
    APPEX_MSR_IA32_VMX_CR0_FIXED1,
    APPEX_MSR_IA32_VMX_CR4_FIXED0,
    APPEX_MSR_IA32_VMX_CR4_FIXED1,
    APPEX_MSR_IA32_VMX_VMCS_ENUM,
    APPEX_MSR_IA32_VMX_PROCBASED_CTLS2,
    APPEX_MSR_IA32_VMX_EPT_VPID_CAP,
    APPEX_MSR_IA32_VMX_TRUE_PINBASED_CTLS,
    APPEX_MSR_IA32_VMX_TRUE_PROCBASED_CTLS,
    APPEX_MSR_IA32_VMX_TRUE_EXIT_CTLS,
    APPEX_MSR_IA32_VMX_TRUE_ENTRY_CTLS,
    APPEX_MSR_IA32_VMX_VMFUNC,
};

static const UINT32 g_MsrInterceptCount =
    sizeof(g_MsrInterceptList) / sizeof(g_MsrInterceptList[0]);

// Total MSRs modeled
#define APPEX_MSR_MODEL_COUNT \
    (g_MsrPassThroughCount + g_MsrInterceptCount)

UINT32 AppexGetMsrModelCount(void)
{
    return APPEX_MSR_MODEL_COUNT;
}

UINT32 AppexGetMsrPassThroughCount(void)
{
    return g_MsrPassThroughCount;
}

UINT32 AppexGetMsrInterceptCount(void)
{
    return g_MsrInterceptCount;
}

UINT32 AppexGetMsrBitmapPlanReady(void)
{
    return 1;  // Plan is ready (no actual bitmap allocated)
}

BOOLEAN AppexMsrIsInPassThroughList(UINT32 MsrIndex)
{
    UINT32 i;
    for (i = 0; i < g_MsrPassThroughCount; i++) {
        if (g_MsrPassThroughList[i] == MsrIndex) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN AppexMsrIsInInterceptList(UINT32 MsrIndex)
{
    UINT32 i;
    for (i = 0; i < g_MsrInterceptCount; i++) {
        if (g_MsrInterceptList[i] == MsrIndex) {
            return TRUE;
        }
    }
    return FALSE;
}
