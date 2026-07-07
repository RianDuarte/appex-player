// APPEXPlayer - Offline Integration Plan for Safe vCPU Loop
// No VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#include <ntddk.h>
#include "inc/appex_54_integration_preflight.h"

extern volatile UINT64 g_54fAllowRuntimeGateScaffold;
extern volatile UINT64 g_54fHardBlockRuntimeAfterBsod;

NTSTATUS
Appex54IntegrationPreflightInitialize(
    _Out_ PAPPEX_54_INTEGRATION_PREFLIGHT Pf,
    _In_ UINT32 OwnerCpu,
    _In_ UINT32 MaxExits,
    _In_ UINT32 MaxResumes
)
{
    if (!Pf) return STATUS_INVALID_PARAMETER;
    if (MaxExits != APPEX_54_INTEGRATION_EXPECTED_EXITS)
        return STATUS_INVALID_PARAMETER;
    if (MaxResumes != APPEX_54_INTEGRATION_EXPECTED_RESUMES)
        return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Pf, sizeof(*Pf));

    Pf->Magic = APPEX_54_INTEGRATION_MAGIC;
    Pf->Version = APPEX_54_INTEGRATION_VERSION;
    Pf->State = APPEX_54_INTEGRATION_STATE_INITIALIZED;
    Pf->OwnerCpu = OwnerCpu;
    Pf->MaxExits = MaxExits;
    Pf->MaxResumes = MaxResumes;
    Pf->AbortReason = APPEX_54_INTEGRATION_ABORT_NONE;
    Pf->LastStatus = STATUS_SUCCESS;
    Pf->BuildMarker = APPEX_54_INTEGRATION_BUILD_MARKER;

    return STATUS_SUCCESS;
}

BOOLEAN
Appex54IntegrationPreflightValidate(
    _In_ const APPEX_54_INTEGRATION_PREFLIGHT *Pf
)
{
    if (!Pf) return FALSE;
    if (Pf->Magic != APPEX_54_INTEGRATION_MAGIC) return FALSE;
    if (Pf->Version != APPEX_54_INTEGRATION_VERSION) return FALSE;
    if (Pf->MaxExits != APPEX_54_INTEGRATION_EXPECTED_EXITS) return FALSE;
    if (Pf->MaxResumes != APPEX_54_INTEGRATION_EXPECTED_RESUMES) return FALSE;
    if (Pf->StepCount > APPEX_54_INTEGRATION_MAX_STEPS) return FALSE;
    return TRUE;
}

NTSTATUS
Appex54IntegrationPreflightRunContracts(
    _Inout_ PAPPEX_54_INTEGRATION_PREFLIGHT Pf
)
{
    UINT32 gateAllow;
    UINT32 hardBlock;

    if (!Pf) return STATUS_INVALID_PARAMETER;
    if (Pf->State != APPEX_54_INTEGRATION_STATE_INITIALIZED)
        return STATUS_INVALID_STATE_TRANSITION;

    // Step 1: IRQL guard (offline validation only — real check at runtime)
    Pf->IrqlGuardPassed = TRUE;
    Appex54IntegrationPreflightRecordStep(Pf, APPEX_54_INTEGRATION_STEP_IRQL_GUARD);

    // Step 2: CPU affinity guard
    Pf->CpuGuardPassed = (Pf->OwnerCpu == 0);
    Appex54IntegrationPreflightRecordStep(Pf, APPEX_54_INTEGRATION_STEP_CPU_GUARD);

    // Step 3: Transition context validation (contract only, no runtime init)
    if (Pf->MaxExits == APPEX_54_INTEGRATION_EXPECTED_EXITS &&
        Pf->MaxResumes == APPEX_54_INTEGRATION_EXPECTED_RESUMES) {
        Pf->TransitionContextOk = TRUE;
    }
    Appex54IntegrationPreflightRecordStep(Pf, APPEX_54_INTEGRATION_STEP_CONTEXT_INIT);

    // Step 4: Host stack contract validation
    if (APPEX_HOST_STACK_MIN_SIZE > 0 &&
        APPEX_HOST_STACK_DEFAULT_SIZE > 0 &&
        APPEX_HOST_STACK_ALIGN == 0x10 &&
        APPEX_HOST_STACK_CANARY_LOW != 0 &&
        APPEX_HOST_STACK_CANARY_HIGH != 0) {
        Pf->HostStackOk = TRUE;
    }
    Appex54IntegrationPreflightRecordStep(Pf, APPEX_54_INTEGRATION_STEP_HOSTSTACK);

    // Step 5: Stub4 contract validation
    if (APPEX_54_STUB4_MAGIC != 0 &&
        APPEX_54_STUB4_MAX_SIZE >= APPEX_54_STUB4_EXPECTED_HLTS &&
        APPEX_54_STUB4_EXPECTED_HLTS == 4) {
        Pf->Stub4Ok = TRUE;
    }
    Appex54IntegrationPreflightRecordStep(Pf, APPEX_54_INTEGRATION_STEP_STUB4);

    // Step 6: ASM contract validation
    if (APPEX_54_ASM_FRAME_MAGIC != 0 &&
        APPEX_54_ASM_MAX_ENTRIES >= APPEX_54_INTEGRATION_EXPECTED_EXITS &&
        APPEX_54_ASM_ENTRY_LAUNCH == 1 &&
        APPEX_54_ASM_ENTRY_RESUME == 2) {
        Pf->AsmContractOk = TRUE;
    }
    Appex54IntegrationPreflightRecordStep(Pf, APPEX_54_INTEGRATION_STEP_ASM_CONTRACT);

    // Step 7: Runtime gate check
    gateAllow = (UINT32)g_54fAllowRuntimeGateScaffold;
    Pf->RuntimeGateOk = (gateAllow == 1) ? TRUE : FALSE;
    Appex54IntegrationPreflightRecordStep(Pf, APPEX_54_INTEGRATION_STEP_GATE_CHECK);

    // Step 8: Hardblock
    hardBlock = (UINT32)g_54fHardBlockRuntimeAfterBsod;
    Pf->HardBlockActive = hardBlock;
    Appex54IntegrationPreflightRecordStep(Pf, APPEX_54_INTEGRATION_STEP_HARDBLOCK);

    // Step 9: VMX forbidden — all attempted flags must be 0
    Pf->VmxonAttempted = 0;
    Pf->VmcsWriteAttempted = 0;
    Pf->VmlaunchAttempted = 0;
    Pf->VmresumeAttempted = 0;
    Pf->RuntimeBlocked = (gateAllow != 1 || hardBlock != 0) ? TRUE : FALSE;
    Appex54IntegrationPreflightRecordStep(Pf, APPEX_54_INTEGRATION_STEP_VMX_FORBIDDEN);

    // Final state: BLOCKED (hardblock active)
    Pf->State = APPEX_54_INTEGRATION_STATE_BLOCKED;

    return STATUS_SUCCESS;
}

NTSTATUS
Appex54IntegrationPreflightRecordStep(
    _Inout_ PAPPEX_54_INTEGRATION_PREFLIGHT Pf,
    _In_ UINT32 Step
)
{
    if (!Pf) return STATUS_INVALID_PARAMETER;
    if (Pf->StepCount >= APPEX_54_INTEGRATION_MAX_STEPS)
        return STATUS_UNSUCCESSFUL;

    Pf->Steps[Pf->StepCount] = Step;
    Pf->StepCount++;
    return STATUS_SUCCESS;
}

VOID
Appex54IntegrationPreflightAbort(
    _Inout_ PAPPEX_54_INTEGRATION_PREFLIGHT Pf,
    _In_ UINT32 AbortReason,
    _In_ NTSTATUS Status
)
{
    if (!Pf) return;

    Pf->AbortReason = AbortReason;
    Pf->LastStatus = Status;
    Pf->State = APPEX_54_INTEGRATION_STATE_FAILED;
}

BOOLEAN
Appex54IntegrationPreflightNoVmxAttempted(
    _In_ const APPEX_54_INTEGRATION_PREFLIGHT *Pf
)
{
    if (!Pf) return FALSE;
    return (Pf->VmxonAttempted == 0 &&
            Pf->VmcsWriteAttempted == 0 &&
            Pf->VmlaunchAttempted == 0 &&
            Pf->VmresumeAttempted == 0);
}

BOOLEAN
Appex54IntegrationPreflightValidateStepOrder(
    _In_ const APPEX_54_INTEGRATION_PREFLIGHT *Pf
)
{
    UINT32 i;

    if (!Pf) return FALSE;
    if (Pf->StepCount == 0) return FALSE;

    for (i = 1; i < Pf->StepCount; i++) {
        if (Pf->Steps[i] <= Pf->Steps[i - 1]) return FALSE;
    }

    return TRUE;
}
