#include <ntddk.h>
#include "inc/appexhyper.h"
#include "inc/appex_vmx_transition.h"
#include "inc/appex_host_stack.h"

__declspec(code_seg("PAGE"))
NTSTATUS
AppexHostStackInitMetadataOnly(
    PAPPEX_HOST_STACK Stack,
    UINT32 CpuIndex,
    UINT32 VcpuId
)
{
    PAGED_CODE();

    if (Stack == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Stack, sizeof(*Stack));
    Stack->Magic = APPEX_HOST_STACK_MAGIC;
    Stack->Version = APPEX_VMX_CONTEXT_VERSION;
    Stack->StackSize = APPEX_HOST_STACK_SIZE;
    Stack->StackTop = 0;
    Stack->StackBottom = 0;
    Stack->CanaryLow = APPEX_HOST_STACK_CANARY_LOW;
    Stack->CanaryHigh = APPEX_HOST_STACK_CANARY_HIGH;
    Stack->OwnerCpu = CpuIndex;
    Stack->OwnerVcpuId = VcpuId;
    Stack->Allocated = 0;
    Stack->Armed = 0;
    Stack->InUse = 0;
    Stack->LastHostRspBeforeEntry = 0;
    Stack->LastHostRspAfterExit = 0;
    Stack->LastHostRip = 0;
    Stack->LastExitReason = 0;
    Stack->TransitionCount = 0;

    return STATUS_SUCCESS;
}

__declspec(code_seg("PAGE"))
BOOLEAN
AppexHostStackValidateMetadataOnly(
    const APPEX_HOST_STACK* Stack
)
{
    PAGED_CODE();

    if (Stack == NULL) {
        return FALSE;
    }

    if (Stack->Magic != APPEX_HOST_STACK_MAGIC) {
        return FALSE;
    }

    if (Stack->Version != APPEX_VMX_CONTEXT_VERSION) {
        return FALSE;
    }

    if (Stack->StackSize != APPEX_HOST_STACK_SIZE) {
        return FALSE;
    }

    if (Stack->CanaryLow != APPEX_HOST_STACK_CANARY_LOW) {
        return FALSE;
    }

    if (Stack->CanaryHigh != APPEX_HOST_STACK_CANARY_HIGH) {
        return FALSE;
    }

    return TRUE;
}

__declspec(code_seg("PAGE"))
VOID
AppexHostStackPoisonMetadataOnly(
    PAPPEX_HOST_STACK Stack
)
{
    PAGED_CODE();

    if (Stack == NULL) {
        return;
    }

    Stack->Magic = 0;
    Stack->Version = 0;
    Stack->CanaryLow = 0;
    Stack->CanaryHigh = 0;
    Stack->OwnerCpu = 0xFFFFFFFF;
    Stack->OwnerVcpuId = 0xFFFFFFFF;
    Stack->Allocated = 0;
    Stack->Armed = 0;
    Stack->InUse = 0;
}

__declspec(code_seg("PAGE"))
NTSTATUS
AppexVmxTransitionContextInitMetadataOnly(
    PAPPEX_VMX_TRANSITION_CONTEXT Context,
    PAPPEX_HOST_STACK Stack,
    UINT32 CpuIndex,
    UINT32 VcpuId
)
{
    PAGED_CODE();

    if (Context == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Context, sizeof(*Context));
    Context->Magic = APPEX_VMX_TRANSITION_CONTEXT_MAGIC;
    Context->Version = APPEX_VMX_CONTEXT_VERSION;
    Context->CpuIndex = CpuIndex;
    Context->VcpuId = VcpuId;
    Context->EntryAttemptCount = 0;
    Context->ExitCount = 0;
    Context->ResumeCount = 0;
    Context->LastVmInstructionError = 0;
    Context->LastExitReason = 0;
    Context->LastGuestRip = 0;
    Context->LastGuestRsp = 0;
    Context->LastHostRsp = 0;
    Context->LastHostRip = 0;
    Context->HostStack = Stack;
    Context->Flags.HasDedicatedHostStack = (Stack != NULL) ? 1 : 0;
    Context->Flags.HostStackArmed = 0;
    Context->Flags.HostStackCanaryValid = 0;
    Context->Flags.VmcsHostRspPrepared = 0;
    Context->Flags.VmEntryInProgress = 0;
    Context->Flags.VmExitObserved = 0;
    Context->Flags.CleanupAllowed = 0;
    Context->Flags.RuntimeForbidden = 1;

    return STATUS_SUCCESS;
}

__declspec(code_seg("PAGE"))
BOOLEAN
AppexVmxTransitionContextValidateMetadataOnly(
    const APPEX_VMX_TRANSITION_CONTEXT* Context
)
{
    PAGED_CODE();

    if (Context == NULL) {
        return FALSE;
    }

    if (Context->Magic != APPEX_VMX_TRANSITION_CONTEXT_MAGIC) {
        return FALSE;
    }

    if (Context->Version != APPEX_VMX_CONTEXT_VERSION) {
        return FALSE;
    }

    if (Context->Flags.RuntimeForbidden != 1) {
        return FALSE;
    }

    return TRUE;
}

__declspec(code_seg("PAGE"))
NTSTATUS
AppexVcpuRunContextInitMetadataOnly(
    PAPPEX_VCPU_RUN_CONTEXT Context,
    UINT32 CpuIndex,
    UINT32 VcpuId,
    UINT32 MaxExits,
    UINT32 MaxResumes,
    UINT32 RequestedMode
)
{
    PAGED_CODE();

    if (Context == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Context, sizeof(*Context));
    Context->Magic = APPEX_VCPU_RUN_CONTEXT_MAGIC;
    Context->Version = APPEX_VMX_CONTEXT_VERSION;
    Context->CpuIndex = CpuIndex;
    Context->VcpuId = VcpuId;
    Context->MaxExits = MaxExits;
    Context->MaxResumes = MaxResumes;
    Context->RequestedMode = RequestedMode;
    Context->HostStack = NULL;
    Context->Flags.RuntimeEnabled = 0;
    Context->Flags.HardBlocked = 1;
    Context->Flags.AbortRequested = 0;
    Context->Flags.CleanupStarted = 0;
    Context->Flags.CleanupFinished = 0;
    Context->Flags.VmxonActive = 0;
    Context->Flags.VmcsActive = 0;
    Context->Flags.GuestEntered = 0;

    AppexVmxTransitionContextInitMetadataOnly(
        &Context->TransitionContext,
        NULL,
        CpuIndex,
        VcpuId
    );

    return STATUS_SUCCESS;
}

__declspec(code_seg("PAGE"))
BOOLEAN
AppexVcpuRunContextValidateMetadataOnly(
    const APPEX_VCPU_RUN_CONTEXT* Context
)
{
    PAGED_CODE();

    if (Context == NULL) {
        return FALSE;
    }

    if (Context->Magic != APPEX_VCPU_RUN_CONTEXT_MAGIC) {
        return FALSE;
    }

    if (Context->Version != APPEX_VMX_CONTEXT_VERSION) {
        return FALSE;
    }

    if (Context->Flags.HardBlocked != 1) {
        return FALSE;
    }

    if (!AppexVmxTransitionContextValidateMetadataOnly(&Context->TransitionContext)) {
        return FALSE;
    }

    return TRUE;
}
