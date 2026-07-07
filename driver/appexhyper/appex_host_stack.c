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
    Stack->AllocationSize = APPEX_HOST_STACK_SIZE;
    Stack->StackTop = 0;
    Stack->StackBottom = 0;
    Stack->CanaryLow = APPEX_HOST_STACK_CANARY_LOW;
    Stack->CanaryHigh = APPEX_HOST_STACK_CANARY_HIGH;
    Stack->OwnerCpu = CpuIndex;
    Stack->OwnerVcpuId = VcpuId;
    Stack->Allocated = 0;
    Stack->Armed = 0;
    Stack->InUse = 0;
    Stack->CanaryOffsetLow = 0;
    Stack->CanaryOffsetHigh = 0;
    Stack->Poisoned = 0;
    Stack->Freed = 0;
    Stack->LastValidationStatus = 0;
    Stack->AllocationTag = APPEX_HOST_STACK_TAG;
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

    if (Stack->AllocationSize != APPEX_HOST_STACK_SIZE) {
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
    Context->Flags.VmcsHostRspWriteForbidden = 1;
    Context->Flags.CallerRspRejected = 0;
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

__declspec(code_seg("PAGE"))
NTSTATUS
AppexHostStackAllocateDedicated(
    PAPPEX_HOST_STACK Stack,
    UINT32 CpuIndex,
    UINT32 VcpuId,
    SIZE_T RequestedSize
)
{
    SIZE_T allocSize;
    UINT8* rawVa;
    UINT64 alignedStackTop;
    UINT64 alignedStackBottom;

    PAGED_CODE();

    if (Stack == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    if (RequestedSize < APPEX_HOST_STACK_MIN_SIZE) {
        RequestedSize = APPEX_HOST_STACK_DEFAULT_SIZE;
    }

    if (RequestedSize > APPEX_HOST_STACK_MAX_SIZE) {
        return STATUS_INVALID_PARAMETER_3;
    }

    allocSize = RequestedSize;

    rawVa = (UINT8*)ExAllocatePool2(POOL_FLAG_NON_PAGED, allocSize, APPEX_HOST_STACK_POOL_TAG);
    if (rawVa == NULL) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    RtlZeroMemory(rawVa, allocSize);

    RtlZeroMemory(Stack, sizeof(*Stack));
    Stack->Magic = APPEX_HOST_STACK_MAGIC;
    Stack->Version = APPEX_VMX_CONTEXT_VERSION;
    Stack->StackVa = (UINT64)rawVa;
    Stack->AllocationSize = allocSize;
    Stack->AllocationTag = APPEX_HOST_STACK_TAG;

    alignedStackBottom = ((UINT64)rawVa + 15) & ~(UINT64)15;
    alignedStackTop = alignedStackBottom + (allocSize & ~(UINT64)15) - 16;

    Stack->StackBottom = alignedStackBottom;
    Stack->StackTop = alignedStackTop;

    Stack->CanaryLow = APPEX_HOST_STACK_CANARY_LOW;
    Stack->CanaryHigh = APPEX_HOST_STACK_CANARY_HIGH;
    Stack->CanaryOffsetLow = alignedStackBottom;
    Stack->CanaryOffsetHigh = alignedStackTop;

    *(volatile UINT64*)Stack->CanaryOffsetLow = APPEX_HOST_STACK_CANARY_LOW;
    *(volatile UINT64*)Stack->CanaryOffsetHigh = APPEX_HOST_STACK_CANARY_HIGH;

    Stack->OwnerCpu = CpuIndex;
    Stack->OwnerVcpuId = VcpuId;
    Stack->Allocated = 1;
    Stack->Armed = 0;
    Stack->InUse = 0;
    Stack->Poisoned = 0;
    Stack->Freed = 0;
    Stack->LastValidationStatus = 0;
    Stack->LastHostRspBeforeEntry = 0;
    Stack->LastHostRspAfterExit = 0;
    Stack->LastHostRip = 0;
    Stack->LastExitReason = 0;
    Stack->TransitionCount = 0;

    return STATUS_SUCCESS;
}

__declspec(code_seg("PAGE"))
BOOLEAN
AppexHostStackValidateDedicated(
    const APPEX_HOST_STACK* Stack
)
{
    BOOLEAN valid;

    PAGED_CODE();

    if (Stack == NULL) {
        return FALSE;
    }

    valid = TRUE;

    if (Stack->Magic != APPEX_HOST_STACK_MAGIC) {
        valid = FALSE;
    }

    if (Stack->Version != APPEX_VMX_CONTEXT_VERSION) {
        valid = FALSE;
    }

    if (Stack->Allocated != 1) {
        valid = FALSE;
    }

    if (Stack->StackVa == 0) {
        valid = FALSE;
    }

    if (Stack->AllocationSize < APPEX_HOST_STACK_MIN_SIZE ||
        Stack->AllocationSize > APPEX_HOST_STACK_MAX_SIZE) {
        valid = FALSE;
    }

    if (Stack->StackBottom >= Stack->StackTop) {
        valid = FALSE;
    }

    if ((Stack->StackTop & 0xF) != 0) {
        valid = FALSE;
    }

    if (Stack->CanaryLow != APPEX_HOST_STACK_CANARY_LOW) {
        valid = FALSE;
    }

    if (Stack->CanaryHigh != APPEX_HOST_STACK_CANARY_HIGH) {
        valid = FALSE;
    }

    if (Stack->CanaryOffsetLow != Stack->StackBottom) {
        valid = FALSE;
    }

    if (Stack->CanaryOffsetHigh != Stack->StackTop) {
        valid = FALSE;
    }

    if (Stack->OwnerCpu > 64) {
        valid = FALSE;
    }

    if (*(volatile UINT64*)Stack->CanaryOffsetLow != APPEX_HOST_STACK_CANARY_LOW) {
        valid = FALSE;
    }

    if (*(volatile UINT64*)Stack->CanaryOffsetHigh != APPEX_HOST_STACK_CANARY_HIGH) {
        valid = FALSE;
    }

    ((PAPPEX_HOST_STACK)Stack)->LastValidationStatus = valid ? 1 : 0;
    return valid;
}

__declspec(code_seg("PAGE"))
VOID
AppexHostStackFreeDedicated(
    PAPPEX_HOST_STACK Stack
)
{
    UINT8* rawVa;
    SIZE_T size;

    PAGED_CODE();

    if (Stack == NULL) {
        return;
    }

    if (Stack->Freed != 0) {
        return;
    }

    if (Stack->Allocated == 0) {
        return;
    }

    if (Stack->StackVa == 0) {
        return;
    }

    rawVa = (UINT8*)Stack->StackVa;
    size = Stack->AllocationSize;

    if (size > 0 && rawVa != NULL) {
        RtlFillMemory(rawVa, size, APPEX_HOST_STACK_POISON_PATTERN);
    }

    Stack->Magic = 0;
    Stack->Version = 0;
    Stack->StackVa = 0;
    Stack->AllocationSize = 0;
    Stack->StackTop = 0;
    Stack->StackBottom = 0;
    Stack->CanaryLow = 0;
    Stack->CanaryHigh = 0;
    Stack->CanaryOffsetLow = 0;
    Stack->CanaryOffsetHigh = 0;
    Stack->OwnerCpu = 0xFFFFFFFF;
    Stack->OwnerVcpuId = 0xFFFFFFFF;
    Stack->Allocated = 0;
    Stack->Armed = 0;
    Stack->InUse = 0;
    Stack->Poisoned = 1;
    Stack->Freed = 1;
    Stack->LastValidationStatus = 0;
    Stack->AllocationTag = 0;

    ExFreePoolWithTag(rawVa, APPEX_HOST_STACK_POOL_TAG);
}

__declspec(code_seg("PAGE"))
UINT64
AppexHostStackGetVmcsHostRspCandidate(
    const APPEX_HOST_STACK* Stack
)
{
    PAGED_CODE();

    if (Stack == NULL) {
        return 0;
    }

    if (Stack->Allocated != 1) {
        return 0;
    }

    if (Stack->StackTop == 0) {
        return 0;
    }

    return Stack->StackTop;
}

__declspec(code_seg("PAGE"))
BOOLEAN
AppexHostStackValidateRspCandidate(
    const APPEX_HOST_STACK* Stack,
    UINT64 CandidateRsp
)
{
    PAGED_CODE();

    if (Stack == NULL) {
        return FALSE;
    }

    if (CandidateRsp == 0) {
        return FALSE;
    }

    if (CandidateRsp < Stack->StackBottom) {
        return FALSE;
    }

    if (CandidateRsp > Stack->StackTop + 8) {
        return FALSE;
    }

    if ((CandidateRsp & 0xF) != 0) {
        return FALSE;
    }

    if (CandidateRsp != Stack->StackTop) {
        return FALSE;
    }

    return TRUE;
}

__declspec(code_seg("PAGE"))
NTSTATUS
AppexPrepareVmcsHostRspMetadataOnly(
    PAPPEX_VMX_TRANSITION_CONTEXT Context,
    PAPPEX_HOST_STACK Stack
)
{
    UINT64 candidateRsp;
    NTSTATUS status;

    PAGED_CODE();

    if (Context == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    if (Stack == NULL) {
        Context->PreparedHostRspValid = 0;
        Context->PreparedHostRspSource = APPEX_HOST_RSP_SOURCE_INVALID;
        Context->LastPrepareStatus = (UINT32)STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }

    if (!AppexHostStackValidateDedicated(Stack)) {
        Context->PreparedHostRspValid = 0;
        Context->PreparedHostRspSource = APPEX_HOST_RSP_SOURCE_INVALID;
        Context->LastPrepareStatus = (UINT32)STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }

    candidateRsp = AppexHostStackGetVmcsHostRspCandidate(Stack);
    if (candidateRsp == 0) {
        Context->PreparedHostRspValid = 0;
        Context->PreparedHostRspSource = APPEX_HOST_RSP_SOURCE_INVALID;
        Context->LastPrepareStatus = (UINT32)STATUS_UNSUCCESSFUL;
        return STATUS_UNSUCCESSFUL;
    }

    if (!AppexHostStackValidateRspCandidate(Stack, candidateRsp)) {
        Context->PreparedHostRspValid = 0;
        Context->PreparedHostRspSource = APPEX_HOST_RSP_SOURCE_INVALID;
        Context->LastPrepareStatus = (UINT32)STATUS_UNSUCCESSFUL;
        return STATUS_UNSUCCESSFUL;
    }

    Context->PreparedHostRsp = candidateRsp;
    Context->PreparedHostRspSource = APPEX_HOST_RSP_SOURCE_DEDICATED_STACK;
    Context->PreparedHostRspValid = 1;
    Context->LastPrepareStatus = (UINT32)STATUS_SUCCESS;

    Context->Flags.HasDedicatedHostStack = 1;
    Context->Flags.HostStackArmed = 1;
    Context->Flags.HostStackCanaryValid = 1;
    Context->Flags.VmcsHostRspPrepared = 1;
    Context->Flags.VmcsHostRspWriteForbidden = 1;
    Context->Flags.CallerRspRejected = 1;
    Context->Flags.RuntimeForbidden = 1;

    Context->LastHostRsp = candidateRsp;
    Context->LastCallerRspAuditOnly = 0;

    status = STATUS_SUCCESS;
    return status;
}

__declspec(code_seg("PAGE"))
NTSTATUS
AppexWriteVmcsHostRspPreparedValueIsolated(
    PAPPEX_VMX_TRANSITION_CONTEXT Context
)
{
    UINT64 hostRspValue;
    unsigned char vmwriteStatus;

    PAGED_CODE();

    if (Context == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    if (Context->PreparedHostRspValid != 1) {
        Context->Flags.VmcsHostRspWriteAttempted = 1;
        Context->Flags.VmcsHostRspWriteFailed = 1;
        Context->LastVmcsHostRspWriteStatus = (UINT32)STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }

    if (Context->PreparedHostRsp == 0) {
        Context->Flags.VmcsHostRspWriteAttempted = 1;
        Context->Flags.VmcsHostRspWriteFailed = 1;
        Context->LastVmcsHostRspWriteStatus = (UINT32)STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }

    if (Context->PreparedHostRspSource != APPEX_HOST_RSP_SOURCE_DEDICATED_STACK) {
        Context->Flags.VmcsHostRspWriteAttempted = 1;
        Context->Flags.VmcsHostRspWriteFailed = 1;
        Context->LastVmcsHostRspWriteStatus = (UINT32)STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }

    if (Context->Flags.CallerRspRejected != 1) {
        Context->Flags.VmcsHostRspWriteAttempted = 1;
        Context->Flags.VmcsHostRspWriteFailed = 1;
        Context->LastVmcsHostRspWriteStatus = (UINT32)STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }

    if (Context->Flags.VmcsHostRspPrepared != 1) {
        Context->Flags.VmcsHostRspWriteAttempted = 1;
        Context->Flags.VmcsHostRspWriteFailed = 1;
        Context->LastVmcsHostRspWriteStatus = (UINT32)STATUS_INVALID_PARAMETER;
        return STATUS_INVALID_PARAMETER;
    }

    if (Context->Flags.RuntimeForbidden != 0) {
        Context->Flags.VmcsHostRspWriteAttempted = 1;
        Context->Flags.VmcsHostRspWriteFailed = 1;
        Context->LastVmcsHostRspWriteStatus = (UINT32)STATUS_ACCESS_DENIED;
        return STATUS_ACCESS_DENIED;
    }

    hostRspValue = Context->PreparedHostRsp;

    Context->Flags.VmcsHostRspWriteAttempted = 1;
    Context->Flags.VmcsHostRspWriteHelperIsolated = 1;
    Context->LastVmcsHostRspField = APPEX_VMCS_HOST_RSP_FIELD;
    Context->LastVmcsHostRspWriteValue = hostRspValue;

    vmwriteStatus = __vmx_vmwrite(APPEX_VMCS_HOST_RSP_FIELD, hostRspValue);

    if (vmwriteStatus != 0) {
        Context->Flags.VmcsHostRspWriteFailed = 1;
        Context->Flags.VmcsHostRspWriteSucceeded = 0;
        Context->LastVmcsHostRspWriteStatus = (UINT32)STATUS_UNSUCCESSFUL;
        return STATUS_UNSUCCESSFUL;
    }

    Context->Flags.VmcsHostRspWriteSucceeded = 1;
    Context->Flags.VmcsHostRspWriteFailed = 0;
    Context->Flags.VmcsHostRspWriteForbidden = 0;
    Context->LastVmcsHostRspWriteStatus = (UINT32)STATUS_SUCCESS;
    return STATUS_SUCCESS;
}
