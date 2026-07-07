// APPEXPlayer - Safe ASM Continuation Contract Implementation
// Offline contract: no VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#include <ntddk.h>
#include "inc/appex_54_asm_contract.h"

static
UINT64
Appex54AsmContractGenerateGeneration(VOID)
{
    LARGE_INTEGER li;
    KeQuerySystemTime(&li);
    return (UINT64)li.QuadPart ^ (UINT64)(ULONG_PTR)&li;
}

NTSTATUS
Appex54AsmContractInitialize(
    _Out_ PAPPEX_54_ASM_CONTRACT Contract,
    _In_ UINT32 OwnerCpu,
    _In_ UINT32 MaxEntries
)
{
    if (!Contract) return STATUS_INVALID_PARAMETER;
    if (MaxEntries < 1 || MaxEntries > APPEX_54_ASM_MAX_ENTRIES)
        return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Contract, sizeof(*Contract));

    Contract->Magic = APPEX_54_ASM_CONTRACT_MAGIC;
    Contract->Version = APPEX_54_ASM_CONTRACT_VERSION;
    Contract->OwnerCpu = OwnerCpu;
    Contract->OwnerGeneration = Appex54AsmContractGenerateGeneration();
    Contract->Active = TRUE;
    Contract->MaxEntries = MaxEntries;
    Contract->AbortReason = APPEX_54_ASM_ABORT_NONE;

    return STATUS_SUCCESS;
}

BOOLEAN
Appex54AsmContractValidate(
    _In_ const APPEX_54_ASM_CONTRACT *Contract
)
{
    if (!Contract) return FALSE;
    if (Contract->Magic != APPEX_54_ASM_CONTRACT_MAGIC) return FALSE;
    if (Contract->Version != APPEX_54_ASM_CONTRACT_VERSION) return FALSE;
    if (Contract->OwnerGeneration == 0) return FALSE;
    if (Contract->MaxEntries < 1 || Contract->MaxEntries > APPEX_54_ASM_MAX_ENTRIES)
        return FALSE;
    if (Contract->EntryCount > Contract->MaxEntries) return FALSE;
    return TRUE;
}

NTSTATUS
Appex54AsmContractPrepareEntry(
    _Inout_ PAPPEX_54_ASM_CONTRACT Contract,
    _In_ UINT64 EntryKind,
    _In_ UINT64 SavedRsp,
    _In_ UINT64 ContinuationRip,
    _In_ UINT64 HostRsp,
    _In_ UINT64 HostStackBase,
    _In_ UINT64 HostStackTop,
    _Out_ PAPPEX_54_ASM_FRAME *Frame
)
{
    UINT32 idx;

    if (!Contract || !Frame) return STATUS_INVALID_PARAMETER;
    if (EntryKind != APPEX_54_ASM_ENTRY_LAUNCH && EntryKind != APPEX_54_ASM_ENTRY_RESUME)
        return STATUS_INVALID_PARAMETER;
    if (SavedRsp == 0) return STATUS_INVALID_PARAMETER;
    if (ContinuationRip == 0) return STATUS_INVALID_PARAMETER;
    if (HostStackBase == 0 || HostStackTop == 0) return STATUS_INVALID_PARAMETER;
    if (HostStackBase >= HostStackTop) return STATUS_INVALID_PARAMETER;
    if (HostRsp < HostStackBase || HostRsp >= HostStackTop) return STATUS_INVALID_PARAMETER;
    if ((HostRsp & 0xF) != 0) return STATUS_INVALID_PARAMETER;
    if (!Appex54AsmContractValidate(Contract)) return STATUS_INVALID_PARAMETER;
    if (Contract->AbortReason != APPEX_54_ASM_ABORT_NONE)
        return STATUS_ACCESS_DENIED;
    if (Contract->EntryCount >= Contract->MaxEntries)
        return STATUS_UNSUCCESSFUL;
    if (!Appex54AsmContractValidateNoStaleFrame(Contract))
        return STATUS_UNSUCCESSFUL;

    idx = Contract->EntryCount;

    RtlZeroMemory(&Contract->Frames[idx], sizeof(APPEX_54_ASM_FRAME));

    Contract->Frames[idx].Magic = APPEX_54_ASM_FRAME_MAGIC;
    Contract->Frames[idx].Generation = Contract->OwnerGeneration;
    Contract->Frames[idx].OwnerCpu = Contract->OwnerCpu;
    Contract->Frames[idx].EntryIndex = idx;
    Contract->Frames[idx].State = APPEX_54_ASM_STATE_ENTRY_PREPARED;
    Contract->Frames[idx].AbortReason = APPEX_54_ASM_ABORT_NONE;
    Contract->Frames[idx].SavedRsp = SavedRsp;
    Contract->Frames[idx].ContinuationRip = ContinuationRip;
    Contract->Frames[idx].HostRsp = HostRsp;
    Contract->Frames[idx].HostStackBase = HostStackBase;
    Contract->Frames[idx].HostStackTop = HostStackTop;
    Contract->Frames[idx].CanaryLow = APPEX_54_ASM_FRAME_CANARY_LOW;
    Contract->Frames[idx].CanaryHigh = APPEX_54_ASM_FRAME_CANARY_HIGH;
    Contract->Frames[idx].EntryKind = EntryKind;

    Contract->EntryCount++;

    *Frame = &Contract->Frames[idx];
    return STATUS_SUCCESS;
}

BOOLEAN
Appex54AsmFrameValidate(
    _In_ const APPEX_54_ASM_FRAME *Frame
)
{
    if (!Frame) return FALSE;
    if (Frame->Magic != APPEX_54_ASM_FRAME_MAGIC) return FALSE;
    if (Frame->Generation == 0) return FALSE;
    if (Frame->State < APPEX_54_ASM_STATE_EMPTY ||
        Frame->State > APPEX_54_ASM_STATE_ABORTED) return FALSE;
    if (Frame->SavedRsp == 0) return FALSE;
    if (Frame->ContinuationRip == 0) return FALSE;
    if (Frame->HostStackBase == 0 || Frame->HostStackTop == 0) return FALSE;
    if (Frame->HostStackBase >= Frame->HostStackTop) return FALSE;
    if (Frame->HostRsp < Frame->HostStackBase ||
        Frame->HostRsp >= Frame->HostStackTop) return FALSE;
    if ((Frame->HostRsp & 0xF) != 0) return FALSE;
    if (Frame->EntryKind != APPEX_54_ASM_ENTRY_LAUNCH &&
        Frame->EntryKind != APPEX_54_ASM_ENTRY_RESUME) return FALSE;
    return TRUE;
}

BOOLEAN
Appex54AsmFrameValidateRsp(
    _In_ const APPEX_54_ASM_FRAME *Frame
)
{
    if (!Frame) return FALSE;
    if (Frame->SavedRsp == 0) return FALSE;
    if ((Frame->SavedRsp & 0xF) != 0) return FALSE;
    return TRUE;
}

BOOLEAN
Appex54AsmFrameValidateContinuation(
    _In_ const APPEX_54_ASM_FRAME *Frame
)
{
    if (!Frame) return FALSE;
    if (Frame->ContinuationRip == 0) return FALSE;
    return TRUE;
}

NTSTATUS
Appex54AsmContractMarkInVmx(
    _Inout_ PAPPEX_54_ASM_FRAME Frame
)
{
    if (!Frame) return STATUS_INVALID_PARAMETER;
    if (Frame->State != APPEX_54_ASM_STATE_ENTRY_PREPARED)
        return STATUS_INVALID_STATE_TRANSITION;

    Frame->State = APPEX_54_ASM_STATE_IN_VMX;
    return STATUS_SUCCESS;
}

NTSTATUS
Appex54AsmContractMarkExited(
    _Inout_ PAPPEX_54_ASM_FRAME Frame
)
{
    if (!Frame) return STATUS_INVALID_PARAMETER;
    if (Frame->State != APPEX_54_ASM_STATE_IN_VMX)
        return STATUS_INVALID_STATE_TRANSITION;

    Frame->State = APPEX_54_ASM_STATE_EXITED;
    Frame->ExitSeen = TRUE;
    return STATUS_SUCCESS;
}

NTSTATUS
Appex54AsmContractMarkReturnedToC(
    _Inout_ PAPPEX_54_ASM_FRAME Frame
)
{
    if (!Frame) return STATUS_INVALID_PARAMETER;
    if (Frame->State != APPEX_54_ASM_STATE_EXITED)
        return STATUS_INVALID_STATE_TRANSITION;

    Frame->State = APPEX_54_ASM_STATE_RETURNED;
    Frame->ReturnedToC = TRUE;
    return STATUS_SUCCESS;
}

VOID
Appex54AsmContractAbort(
    _Inout_ PAPPEX_54_ASM_CONTRACT Contract,
    _In_ UINT32 AbortReason
)
{
    if (!Contract) return;

    Contract->AbortReason = AbortReason;

    if (Contract->EntryCount > 0 && Contract->EntryCount <= APPEX_54_ASM_MAX_ENTRIES) {
        UINT32 lastIdx = Contract->EntryCount - 1;
        Contract->Frames[lastIdx].State = APPEX_54_ASM_STATE_ABORTED;
        Contract->Frames[lastIdx].AbortReason = AbortReason;
    }
}

BOOLEAN
Appex54AsmContractValidateNoStaleFrame(
    _In_ const APPEX_54_ASM_CONTRACT *Contract
)
{
    UINT32 i;

    if (!Contract) return FALSE;
    if (Contract->EntryCount == 0) return TRUE;

    for (i = 0; i < Contract->EntryCount; i++) {
        const APPEX_54_ASM_FRAME *f = &Contract->Frames[i];

        if (f->State == APPEX_54_ASM_STATE_IN_VMX) return FALSE;
        if (f->State == APPEX_54_ASM_STATE_EXITED && !f->ReturnedToC) return FALSE;
        if (f->Generation != Contract->OwnerGeneration) return FALSE;
        if (f->Magic != APPEX_54_ASM_FRAME_MAGIC) return FALSE;
    }

    return TRUE;
}
