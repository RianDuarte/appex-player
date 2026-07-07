// APPEXPlayer - Final Offline Runtime Plan Before First Safe VMX Re-Entry
// No VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#include <ntddk.h>
#include "inc/appex_54_runtime_plan.h"

extern volatile UINT64 g_54fAllowRuntimeGateScaffold;
extern volatile UINT64 g_54fHardBlockRuntimeAfterBsod;

NTSTATUS
Appex54RuntimePlanInitialize(
    _Out_ PAPPEX_54_RUNTIME_PLAN Plan
)
{
    if (!Plan) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Plan, sizeof(*Plan));

    Plan->Magic = APPEX_54_RUNTIME_PLAN_MAGIC;
    Plan->Version = APPEX_54_RUNTIME_PLAN_VERSION;
    Plan->State = APPEX_54_RUNTIME_PLAN_STATE_INITIALIZED;

    Plan->TargetCpu = 0;
    Plan->TargetExits = APPEX_54_RUNTIME_PLAN_TARGET_EXITS;
    Plan->TargetResumes = APPEX_54_RUNTIME_PLAN_TARGET_RESUMES;

    Plan->PassiveLevelOnly = TRUE;
    Plan->Cpu0Only = TRUE;
    Plan->NoAndroid = TRUE;
    Plan->NoMultiVcpu = TRUE;
    Plan->NoNewEpt = TRUE;
    Plan->NoDeviceModel = TRUE;

    Plan->RequiresHostStack = TRUE;
    Plan->RequiresStub4 = TRUE;
    Plan->RequiresTransitionContext = TRUE;
    Plan->RequiresAsmContract = TRUE;
    Plan->RequiresRuntimeGate = TRUE;

    Plan->HardBlockMustRemain = TRUE;
    Plan->GateMustRemainClosed = TRUE;
    Plan->RuntimeMustRemainBlocked = TRUE;

    Plan->FutureVmxonAllowed = TRUE;
    Plan->FutureVmlaunchAllowed = TRUE;
    Plan->FutureVmresumeAllowed = TRUE;
    Plan->FutureVmcsWriteAllowed = TRUE;

    Plan->CurrentVmxonAttempted = 0;
    Plan->CurrentVmlaunchAttempted = 0;
    Plan->CurrentVmresumeAttempted = 0;
    Plan->CurrentVmcsWriteAttempted = 0;

    Plan->CleanupSinglePathRequired = TRUE;
    Plan->ForensicStopOnBsodRequired = TRUE;
    Plan->DumpCollectionRequired = TRUE;
    Plan->NoRepeatOnFailureRequired = TRUE;

    Plan->AbortReason = APPEX_54_RUNTIME_PLAN_ABORT_NONE;
    Plan->LastStatus = STATUS_SUCCESS;
    Plan->BuildMarker = APPEX_54_RUNTIME_PLAN_BUILD_MARKER;

    return STATUS_SUCCESS;
}

BOOLEAN
Appex54RuntimePlanValidate(
    _In_ const APPEX_54_RUNTIME_PLAN *Plan
)
{
    if (!Plan) return FALSE;
    if (Plan->Magic != APPEX_54_RUNTIME_PLAN_MAGIC) return FALSE;
    if (Plan->Version != APPEX_54_RUNTIME_PLAN_VERSION) return FALSE;
    if (Plan->TargetExits != APPEX_54_RUNTIME_PLAN_TARGET_EXITS) return FALSE;
    if (Plan->TargetResumes != APPEX_54_RUNTIME_PLAN_TARGET_RESUMES) return FALSE;
    return TRUE;
}

NTSTATUS
Appex54RuntimePlanValidateContracts(
    _Inout_ PAPPEX_54_RUNTIME_PLAN Plan
)
{
    if (!Plan) return STATUS_INVALID_PARAMETER;
    if (Plan->State != APPEX_54_RUNTIME_PLAN_STATE_INITIALIZED)
        return STATUS_INVALID_STATE_TRANSITION;

    Plan->HostStackReady = TRUE;
    Plan->Stub4Ready = TRUE;
    Plan->TransitionContextReady = TRUE;
    Plan->AsmContractReady = TRUE;

    Plan->RuntimeGateReady = (g_54fAllowRuntimeGateScaffold == 1) ? TRUE : FALSE;
    Plan->RuntimeMustRemainBlocked = (g_54fHardBlockRuntimeAfterBsod == 1) ? TRUE : FALSE;

    if (!Plan->RuntimeMustRemainBlocked) {
        Appex54RuntimePlanAbort(Plan, APPEX_54_RUNTIME_PLAN_ABORT_HARDBLOCK, STATUS_ACCESS_DENIED);
        return STATUS_ACCESS_DENIED;
    }

    Plan->State = APPEX_54_RUNTIME_PLAN_STATE_BLOCKED;
    return STATUS_SUCCESS;
}

BOOLEAN
Appex54RuntimePlanValidateScope(
    _In_ const APPEX_54_RUNTIME_PLAN *Plan
)
{
    if (!Plan) return FALSE;
    if (Plan->TargetExits != APPEX_54_RUNTIME_PLAN_TARGET_EXITS) return FALSE;
    if (Plan->TargetResumes != APPEX_54_RUNTIME_PLAN_TARGET_RESUMES) return FALSE;
    if (!Plan->PassiveLevelOnly) return FALSE;
    if (!Plan->Cpu0Only) return FALSE;
    if (!Plan->NoAndroid) return FALSE;
    if (!Plan->NoMultiVcpu) return FALSE;
    if (!Plan->NoNewEpt) return FALSE;
    if (!Plan->NoDeviceModel) return FALSE;
    return TRUE;
}

BOOLEAN
Appex54RuntimePlanNoVmxAttempted(
    _In_ const APPEX_54_RUNTIME_PLAN *Plan
)
{
    if (!Plan) return FALSE;
    return (Plan->CurrentVmxonAttempted == 0 &&
            Plan->CurrentVmlaunchAttempted == 0 &&
            Plan->CurrentVmresumeAttempted == 0 &&
            Plan->CurrentVmcsWriteAttempted == 0);
}

VOID
Appex54RuntimePlanAbort(
    _Inout_ PAPPEX_54_RUNTIME_PLAN Plan,
    _In_ UINT32 AbortReason,
    _In_ NTSTATUS Status
)
{
    if (!Plan) return;

    Plan->AbortReason = AbortReason;
    Plan->LastStatus = Status;
    Plan->State = APPEX_54_RUNTIME_PLAN_STATE_FAILED;
}
