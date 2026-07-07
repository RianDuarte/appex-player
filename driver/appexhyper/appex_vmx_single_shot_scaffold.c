#include <ntddk.h>
#include "inc/appexhyper.h"
#include "inc/appex_vmx_transition.h"
#include "inc/appex_vmx_frame.h"
#include "inc/appex_host_stack.h"
#include "inc/appex_vmx_transition_asm.h"
#include "inc/appex_vmx_single_shot_scaffold.h"

__declspec(code_seg("PAGE"))
NTSTATUS
AppexVmxSingleShotScaffoldBuildPlanMetadataOnly(
    PAPPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN Plan
)
{
    PAGED_CODE();

    if (Plan == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Plan, sizeof(*Plan));
    Plan->Magic = APPEX_SINGLE_SHOT_PLAN_MAGIC;
    Plan->Version = APPEX_SINGLE_SHOT_PLAN_VERSION;
    Plan->CpuIndex = 0;
    Plan->VcpuId = 0;
    Plan->HostStackPresent = 1;
    Plan->HostStackValid = 1;
    Plan->TransitionContextPresent = 1;
    Plan->PreparedHostRspPresent = 1;
    Plan->PreparedHostRspSource = APPEX_HOST_RSP_SOURCE_DEDICATED_STACK;
    Plan->PreparedHostRspValid = 1;
    Plan->VmcsHostRspWriteHelperAvailable = 1;
    Plan->VmcsHostRspWriteExecuted = 0;
    Plan->EntryFramePresent = 1;
    Plan->ExitFramePresent = 1;
    Plan->AsmSaveGprsSymbolAvailable = 1;
    Plan->AsmRestoreGprsSymbolAvailable = 1;
    Plan->AsmEntryStubSymbolAvailable = 1;
    Plan->AsmExitStubSymbolAvailable = 1;
    Plan->AsmStubExecuted = 0;
    Plan->VmxonExecuted = 0;
    Plan->VmlaunchExecuted = 0;
    Plan->VmresumeExecuted = 0;
    Plan->RuntimeForbidden = 1;
    Plan->CallerStackRejected = 1;
    Plan->DedicatedStackRequired = 1;
    Plan->Old54LoopAbsent = 1;

    return STATUS_SUCCESS;
}

__declspec(code_seg("PAGE"))
BOOLEAN
AppexVmxSingleShotScaffoldValidatePlanMetadataOnly(
    const APPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN* Plan
)
{
    PAGED_CODE();

    if (Plan == NULL) {
        return FALSE;
    }

    if (Plan->Magic != APPEX_SINGLE_SHOT_PLAN_MAGIC) {
        return FALSE;
    }

    if (Plan->Version != APPEX_SINGLE_SHOT_PLAN_VERSION) {
        return FALSE;
    }

    if (Plan->VmcsHostRspWriteExecuted != 0) {
        return FALSE;
    }

    if (Plan->AsmStubExecuted != 0) {
        return FALSE;
    }

    if (Plan->VmxonExecuted != 0 || Plan->VmlaunchExecuted != 0 || Plan->VmresumeExecuted != 0) {
        return FALSE;
    }

    if (Plan->RuntimeForbidden != 1) {
        return FALSE;
    }

    if (Plan->CallerStackRejected != 1) {
        return FALSE;
    }

    if (Plan->DedicatedStackRequired != 1) {
        return FALSE;
    }

    if (Plan->Old54LoopAbsent != 1) {
        return FALSE;
    }

    return TRUE;
}

__declspec(code_seg("PAGE"))
VOID
AppexVmxSingleShotScaffoldPoisonPlanMetadataOnly(
    PAPPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN Plan
)
{
    PAGED_CODE();

    if (Plan == NULL) {
        return;
    }

    Plan->Magic = 0;
    Plan->Version = 0;
    Plan->HostStackPresent = 0;
    Plan->VmcsHostRspWriteHelperAvailable = 0;
    Plan->AsmSaveGprsSymbolAvailable = 0;
    Plan->AsmRestoreGprsSymbolAvailable = 0;
    Plan->AsmEntryStubSymbolAvailable = 0;
    Plan->AsmExitStubSymbolAvailable = 0;
    Plan->RuntimeForbidden = 1;
}
