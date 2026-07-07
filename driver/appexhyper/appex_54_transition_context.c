// APPEXPlayer - VMX Transition Context Implementation
// Offline contract: no VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#include <ntddk.h>
#include "inc/appex_54_transition_context.h"

static
UINT64
Appex54TransitionContextGenerateGeneration(VOID)
{
    LARGE_INTEGER li;
    KeQuerySystemTime(&li);
    return (UINT64)li.QuadPart ^ (UINT64)(ULONG_PTR)&li;
}

NTSTATUS
Appex54TransitionContextInitialize(
    _Out_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ UINT32 OwnerCpu,
    _In_ UINT32 MaxExits,
    _In_ UINT32 MaxResumes
)
{
    if (!Ctx) return STATUS_INVALID_PARAMETER;
    if (MaxExits == 0 || MaxExits > APPEX_54_TRANSITION_MAX_EXITS)
        return STATUS_INVALID_PARAMETER;
    if (MaxResumes > APPEX_54_TRANSITION_MAX_RESUMES)
        return STATUS_INVALID_PARAMETER;
    if (MaxResumes != MaxExits - 1)
        return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Ctx, sizeof(*Ctx));

    Ctx->Magic = APPEX_54_TRANSITION_MAGIC;
    Ctx->Version = APPEX_54_TRANSITION_VERSION;
    Ctx->State = APPEX_54_TRANSITION_STATE_INITIALIZED;
    Ctx->OwnerCpu = OwnerCpu;
    Ctx->OwnerActive = TRUE;
    Ctx->OwnerGeneration = Appex54TransitionContextGenerateGeneration();
    Ctx->MaxExits = MaxExits;
    Ctx->MaxResumes = MaxResumes;
    Ctx->AbortReason = APPEX_54_TRANSITION_ABORT_NONE;
    Ctx->LastStatus = STATUS_SUCCESS;

    return STATUS_SUCCESS;
}

BOOLEAN
Appex54TransitionContextValidate(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
)
{
    if (!Ctx) return FALSE;
    if (Ctx->Magic != APPEX_54_TRANSITION_MAGIC) return FALSE;
    if (Ctx->Version != APPEX_54_TRANSITION_VERSION) return FALSE;
    if (Ctx->State < APPEX_54_TRANSITION_STATE_EMPTY ||
        Ctx->State > APPEX_54_TRANSITION_STATE_CLEANED) return FALSE;
    if (Ctx->OwnerGeneration == 0) return FALSE;
    if (Ctx->MaxExits == 0 || Ctx->MaxExits > APPEX_54_TRANSITION_MAX_EXITS)
        return FALSE;
    if (Ctx->MaxResumes > APPEX_54_TRANSITION_MAX_RESUMES) return FALSE;
    if (Ctx->MaxResumes != Ctx->MaxExits - 1) return FALSE;
    if (Ctx->ExitCount > Ctx->MaxExits) return FALSE;
    if (Ctx->ResumeCount > Ctx->MaxResumes) return FALSE;
    return TRUE;
}

BOOLEAN
Appex54TransitionContextCanLaunch(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
)
{
    if (!Ctx) return FALSE;
    if (Ctx->State != APPEX_54_TRANSITION_STATE_INITIALIZED &&
        Ctx->State != APPEX_54_TRANSITION_STATE_PREPARED)
        return FALSE;
    if (Ctx->ExitCount != 0) return FALSE;
    if (Ctx->ResumeCount != 0) return FALSE;
    if (Ctx->AbortReason != APPEX_54_TRANSITION_ABORT_NONE) return FALSE;
    return TRUE;
}

BOOLEAN
Appex54TransitionContextCanResume(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
)
{
    if (!Ctx) return FALSE;
    if (Ctx->State != APPEX_54_TRANSITION_STATE_EXITED) return FALSE;
    if (Ctx->ExitCount >= Ctx->MaxExits) return FALSE;
    if (Ctx->ResumeCount >= Ctx->MaxResumes) return FALSE;
    if (Ctx->FinalExitSeen) return FALSE;
    if (Ctx->AbortReason != APPEX_54_TRANSITION_ABORT_NONE) return FALSE;
    return TRUE;
}

NTSTATUS
Appex54TransitionContextRecordExit(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ UINT64 ExitReason,
    _In_ UINT64 GuestRip,
    _In_ UINT64 InstructionLength,
    _In_ UINT64 Sequence,
    _In_ UINT64 Marker
)
{
    UINT32 idx;

    if (!Ctx) return STATUS_INVALID_PARAMETER;
    if (Ctx->State != APPEX_54_TRANSITION_STATE_LAUNCHED &&
        Ctx->State != APPEX_54_TRANSITION_STATE_RESUMED)
        return STATUS_INVALID_STATE_TRANSITION;
    if (Ctx->ExitCount >= Ctx->MaxExits)
        return STATUS_UNSUCCESSFUL;
    if (Ctx->AbortReason != APPEX_54_TRANSITION_ABORT_NONE)
        return STATUS_ACCESS_DENIED;

    idx = Ctx->ExitCount;
    Ctx->ExitReasons[idx] = ExitReason;
    Ctx->GuestRips[idx] = GuestRip;
    Ctx->ExitInstructionLengths[idx] = InstructionLength;
    Ctx->GuestRipAfterAdvance[idx] = GuestRip + InstructionLength;
    Ctx->SharedSequences[idx] = Sequence;
    Ctx->SharedMarkers[idx] = Marker;
    Ctx->ExpectedSequence = Sequence + 1;
    Ctx->ExitCount++;

    if (Ctx->ExitCount >= Ctx->MaxExits) {
        Ctx->State = APPEX_54_TRANSITION_STATE_FINAL_EXIT;
        Ctx->FinalExitSeen = TRUE;
    } else {
        Ctx->State = APPEX_54_TRANSITION_STATE_EXITED;
    }

    return STATUS_SUCCESS;
}

NTSTATUS
Appex54TransitionContextRecordResume(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx
)
{
    if (!Ctx) return STATUS_INVALID_PARAMETER;
    if (Ctx->State != APPEX_54_TRANSITION_STATE_EXITED)
        return STATUS_INVALID_STATE_TRANSITION;
    if (Ctx->ResumeCount >= Ctx->MaxResumes)
        return STATUS_UNSUCCESSFUL;
    if (Ctx->AbortReason != APPEX_54_TRANSITION_ABORT_NONE)
        return STATUS_ACCESS_DENIED;

    Ctx->ResumeCount++;
    Ctx->State = APPEX_54_TRANSITION_STATE_RESUMED;

    return STATUS_SUCCESS;
}

NTSTATUS
Appex54TransitionContextMarkFinalExit(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx
)
{
    if (!Ctx) return STATUS_INVALID_PARAMETER;
    if (Ctx->State != APPEX_54_TRANSITION_STATE_FINAL_EXIT)
        return STATUS_INVALID_STATE_TRANSITION;
    if (Ctx->ExitCount != Ctx->MaxExits)
        return STATUS_UNSUCCESSFUL;
    if (Ctx->AbortReason != APPEX_54_TRANSITION_ABORT_NONE)
        return STATUS_ACCESS_DENIED;

    return STATUS_SUCCESS;
}

NTSTATUS
Appex54TransitionContextBeginCleanup(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx
)
{
    if (!Ctx) return STATUS_INVALID_PARAMETER;
    if (Ctx->State != APPEX_54_TRANSITION_STATE_FINAL_EXIT &&
        Ctx->AbortReason == APPEX_54_TRANSITION_ABORT_NONE)
        return STATUS_INVALID_STATE_TRANSITION;

    Ctx->State = APPEX_54_TRANSITION_STATE_CLEANING;
    return STATUS_SUCCESS;
}

NTSTATUS
Appex54TransitionContextFinishCleanup(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx
)
{
    if (!Ctx) return STATUS_INVALID_PARAMETER;
    if (Ctx->State != APPEX_54_TRANSITION_STATE_CLEANING)
        return STATUS_INVALID_STATE_TRANSITION;

    Ctx->State = APPEX_54_TRANSITION_STATE_CLEANED;
    Ctx->OwnerActive = FALSE;
    Ctx->VmxonActive = FALSE;
    Ctx->VmcsCurrent = FALSE;
    Ctx->LaunchDone = FALSE;
    return STATUS_SUCCESS;
}

VOID
Appex54TransitionContextAbort(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ UINT32 AbortReason,
    _In_ NTSTATUS Status
)
{
    if (!Ctx) return;

    Ctx->AbortReason = AbortReason;
    Ctx->LastStatus = Status;
}

BOOLEAN
Appex54TransitionContextValidateCounts(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
)
{
    if (!Ctx) return FALSE;
    if (Ctx->MaxExits == 0 || Ctx->MaxExits > APPEX_54_TRANSITION_MAX_EXITS)
        return FALSE;
    if (Ctx->MaxResumes > APPEX_54_TRANSITION_MAX_RESUMES)
        return FALSE;
    if (Ctx->MaxResumes != Ctx->MaxExits - 1)
        return FALSE;
    if (Ctx->ExitCount > Ctx->MaxExits)
        return FALSE;
    if (Ctx->ResumeCount > Ctx->MaxResumes)
        return FALSE;
    return TRUE;
}

BOOLEAN
Appex54TransitionContextValidateOwner(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx,
    _In_ UINT32 CurrentCpu
)
{
    if (!Ctx) return FALSE;
    if (!Ctx->OwnerActive) return FALSE;
    if (Ctx->OwnerGeneration == 0) return FALSE;
    if (Ctx->OwnerCpu != CurrentCpu) return FALSE;
    return TRUE;
}

BOOLEAN
Appex54TransitionContextValidateHostStackContract(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
)
{
    if (!Ctx) return FALSE;
    if (!Ctx->HostStackValid) return FALSE;
    if (Ctx->HostStackBase == 0) return FALSE;
    if (Ctx->HostStackTop == 0) return FALSE;
    if (Ctx->HostRsp == 0) return FALSE;
    if (Ctx->HostStackSize < APPEX_HOST_STACK_MIN_SIZE) return FALSE;
    if (Ctx->HostRsp < Ctx->HostStackBase) return FALSE;
    if (Ctx->HostRsp >= Ctx->HostStackTop) return FALSE;
    return TRUE;
}

BOOLEAN
Appex54TransitionContextValidateStubContract(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
)
{
    if (!Ctx) return FALSE;
    if (!Ctx->StubValid) return FALSE;
    if (Ctx->StubGuestRip == 0) return FALSE;
    if (Ctx->StubSize == 0 || Ctx->StubSize > APPEX_54_STUB4_MAX_SIZE)
        return FALSE;
    return TRUE;
}

NTSTATUS
Appex54TransitionContextAttachHostStack(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ const APPEX_HOST_STACK *Stack
)
{
    if (!Ctx || !Stack) return STATUS_INVALID_PARAMETER;
    if (!AppexHostStackValidate(Stack)) return STATUS_INVALID_PARAMETER;

    Ctx->HostStackBase = (UINT64)Stack->BaseVa;
    Ctx->HostStackTop = (UINT64)Stack->TopVa;
    Ctx->HostRsp = Stack->HostRsp;
    Ctx->HostStackSize = Stack->Size;
    Ctx->HostStackValid = TRUE;

    return STATUS_SUCCESS;
}

NTSTATUS
Appex54TransitionContextAttachStub4(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ UINT64 GuestRip,
    _In_ const APPEX_54_STUB4_LAYOUT *Layout
)
{
    if (!Ctx || !Layout) return STATUS_INVALID_PARAMETER;
    if (GuestRip == 0) return STATUS_INVALID_PARAMETER;
    if (!Appex54Stub4ValidateLayout(NULL, 0, Layout))
        return STATUS_INVALID_PARAMETER;

    Ctx->StubGuestRip = GuestRip;
    Ctx->StubSize = Layout->StubSize;
    Ctx->StubValid = TRUE;

    return STATUS_SUCCESS;
}
