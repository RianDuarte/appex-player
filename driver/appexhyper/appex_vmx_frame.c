#include <ntddk.h>
#include "inc/appexhyper.h"
#include "inc/appex_vmx_transition.h"
#include "inc/appex_vmx_frame.h"

__declspec(code_seg("PAGE"))
NTSTATUS
AppexVmxFrameInitLayoutMetadataOnly(
    PAPPEX_VMX_TRANSITION_FRAME_LAYOUT Layout,
    const APPEX_HOST_STACK* Stack
)
{
    PAGED_CODE();

    if (Layout == NULL || Stack == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    if (Stack->Allocated != 1 || Stack->StackVa == 0) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Layout, sizeof(*Layout));
    Layout->Magic = APPEX_VMX_FRAME_MAGIC;
    Layout->Version = APPEX_VMX_FRAME_VERSION;
    Layout->HostStackVa = Stack->StackVa;
    Layout->HostStackTop = Stack->StackTop;
    Layout->HostStackBottom = Stack->StackBottom;

    Layout->EntryFrameOffset = 0;
    Layout->ExitFrameOffset = sizeof(APPEX_VMX_ENTRY_FRAME);
    Layout->GprFrameOffset = Layout->ExitFrameOffset + sizeof(APPEX_VMX_EXIT_FRAME);
    Layout->FrameTotalSize = Layout->GprFrameOffset + sizeof(APPEX_VMX_GPR_FRAME);
    Layout->Alignment = APPEX_VMX_FRAME_ALIGNMENT;
    Layout->LayoutValid = 1;

    return STATUS_SUCCESS;
}

__declspec(code_seg("PAGE"))
BOOLEAN
AppexVmxFrameValidateLayoutMetadataOnly(
    const APPEX_VMX_TRANSITION_FRAME_LAYOUT* Layout,
    const APPEX_HOST_STACK* Stack
)
{
    PAGED_CODE();

    if (Layout == NULL || Stack == NULL) {
        return FALSE;
    }

    if (Layout->Magic != APPEX_VMX_FRAME_MAGIC) {
        return FALSE;
    }

    if (Layout->Version != APPEX_VMX_FRAME_VERSION) {
        return FALSE;
    }

    if (Layout->LayoutValid != 1) {
        return FALSE;
    }

    if (Layout->HostStackVa != Stack->StackVa) {
        return FALSE;
    }

    if (Layout->Alignment != APPEX_VMX_FRAME_ALIGNMENT) {
        return FALSE;
    }

    if (Layout->FrameTotalSize > APPEX_VMX_FRAME_MAX_SIZE) {
        return FALSE;
    }

    if (Layout->GprFrameOffset <= Layout->ExitFrameOffset ||
        Layout->ExitFrameOffset <= Layout->EntryFrameOffset) {
        return FALSE;
    }

    return TRUE;
}

__declspec(code_seg("PAGE"))
NTSTATUS
AppexVmxFrameInitEntryFrameMetadataOnly(
    PAPPEX_VMX_ENTRY_FRAME EntryFrame,
    const APPEX_VMX_TRANSITION_CONTEXT* Context,
    const APPEX_HOST_STACK* Stack
)
{
    PAGED_CODE();

    if (EntryFrame == NULL || Context == NULL || Stack == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(EntryFrame, sizeof(*EntryFrame));
    EntryFrame->Magic = APPEX_VMX_FRAME_MAGIC;
    EntryFrame->Version = APPEX_VMX_FRAME_VERSION;
    EntryFrame->CpuIndex = Context->CpuIndex;
    EntryFrame->VcpuId = Context->VcpuId;
    EntryFrame->EntrySequence = Context->EntryAttemptCount + 1;
    EntryFrame->PreparedHostRsp = Context->PreparedHostRsp;
    EntryFrame->PreparedHostRip = 0;
    EntryFrame->HostRspSource = Context->PreparedHostRspSource;
    EntryFrame->HostRspFromDedicatedStack =
        (Context->PreparedHostRspSource == APPEX_HOST_RSP_SOURCE_DEDICATED_STACK) ? 1 : 0;
    EntryFrame->CallerRspRejected = Context->Flags.CallerRspRejected;
    EntryFrame->VmcsHostRspWriteObserved = Context->Flags.VmcsHostRspPrepared;
    EntryFrame->VmcsHostRipWriteObserved = 0;
    EntryFrame->EntryAttempted = 0;
    EntryFrame->EntrySucceeded = 0;
    EntryFrame->EntryFailed = 0;

    return STATUS_SUCCESS;
}

__declspec(code_seg("PAGE"))
BOOLEAN
AppexVmxFrameValidateEntryFrameMetadataOnly(
    const APPEX_VMX_ENTRY_FRAME* EntryFrame
)
{
    PAGED_CODE();

    if (EntryFrame == NULL) {
        return FALSE;
    }

    if (EntryFrame->Magic != APPEX_VMX_FRAME_MAGIC) {
        return FALSE;
    }

    if (EntryFrame->Version != APPEX_VMX_FRAME_VERSION) {
        return FALSE;
    }

    if (EntryFrame->CallerRspRejected != 1) {
        return FALSE;
    }

    if (EntryFrame->HostRspFromDedicatedStack != 1) {
        return FALSE;
    }

    if (EntryFrame->PreparedHostRsp == 0) {
        return FALSE;
    }

    return TRUE;
}

__declspec(code_seg("PAGE"))
NTSTATUS
AppexVmxFrameInitExitFrameMetadataOnly(
    PAPPEX_VMX_EXIT_FRAME ExitFrame,
    UINT32 CpuIndex,
    UINT32 VcpuId
)
{
    PAGED_CODE();

    if (ExitFrame == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(ExitFrame, sizeof(*ExitFrame));
    ExitFrame->Magic = APPEX_VMX_FRAME_MAGIC;
    ExitFrame->Version = APPEX_VMX_FRAME_VERSION;
    ExitFrame->CanaryLow = APPEX_VMX_FRAME_CANARY_LOW;
    ExitFrame->CanaryHigh = APPEX_VMX_FRAME_CANARY_HIGH;
    ExitFrame->CpuIndex = CpuIndex;
    ExitFrame->VcpuId = VcpuId;
    ExitFrame->ExitSequence = 0;
    ExitFrame->ExitReason = 0;
    ExitFrame->ExitQualification = 0;
    ExitFrame->GuestRip = 0;
    ExitFrame->GuestRsp = 0;
    ExitFrame->GuestRflags = 0;
    ExitFrame->GuestCr3 = 0;
    ExitFrame->HostRspAtExit = 0;
    ExitFrame->HostRipAtExit = 0;
    ExitFrame->VmInstructionError = 0;
    ExitFrame->FrameOnDedicatedStack = 1;
    ExitFrame->CallerStackRejected = 1;
    ExitFrame->DedicatedStackBase = 0;
    ExitFrame->DedicatedStackTop = 0;
    ExitFrame->FrameRsp = 0;
    ExitFrame->FrameSize = sizeof(APPEX_VMX_EXIT_FRAME) + sizeof(APPEX_VMX_GPR_FRAME);

    RtlZeroMemory(&ExitFrame->Gprs, sizeof(ExitFrame->Gprs));

    return STATUS_SUCCESS;
}

__declspec(code_seg("PAGE"))
BOOLEAN
AppexVmxFrameValidateExitFrameMetadataOnly(
    const APPEX_VMX_EXIT_FRAME* ExitFrame
)
{
    PAGED_CODE();

    if (ExitFrame == NULL) {
        return FALSE;
    }

    if (ExitFrame->Magic != APPEX_VMX_FRAME_MAGIC) {
        return FALSE;
    }

    if (ExitFrame->Version != APPEX_VMX_FRAME_VERSION) {
        return FALSE;
    }

    if (ExitFrame->CanaryLow != APPEX_VMX_FRAME_CANARY_LOW) {
        return FALSE;
    }

    if (ExitFrame->CanaryHigh != APPEX_VMX_FRAME_CANARY_HIGH) {
        return FALSE;
    }

    if (ExitFrame->FrameOnDedicatedStack != 1) {
        return FALSE;
    }

    if (ExitFrame->CallerStackRejected != 1) {
        return FALSE;
    }

    return TRUE;
}
