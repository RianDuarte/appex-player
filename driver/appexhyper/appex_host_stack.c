// APPEXPlayer - Dedicated Host Stack Implementation
// Offline contract: no VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#include <ntddk.h>
#include "inc/appex_host_stack.h"

static
BOOLEAN
AppexHostStackIsCanaryLowAtOffset(
    _In_ const APPEX_HOST_STACK *Stack,
    _In_ UINT64 Offset
)
{
    if (!Stack || Offset >= Stack->Size) return FALSE;
    return (*(volatile UINT64*)((UINT64)Stack->BaseVa + Offset) == Stack->CanaryLowValue);
}

static
BOOLEAN
AppexHostStackIsCanaryHighAtOffset(
    _In_ const APPEX_HOST_STACK *Stack,
    _In_ UINT64 Offset
)
{
    if (!Stack || Offset >= Stack->Size) return FALSE;
    return (*(volatile UINT64*)((UINT64)Stack->BaseVa + Offset) == Stack->CanaryHighValue);
}

NTSTATUS
AppexHostStackInitialize(
    _Out_ PAPPEX_HOST_STACK Stack,
    _In_ UINT32 RequestedSize
)
{
    UINT32 allocSize;
    UINT64 hostRsp;

    if (!Stack) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Stack, sizeof(*Stack));

    if (RequestedSize < APPEX_HOST_STACK_MIN_SIZE) {
        allocSize = APPEX_HOST_STACK_DEFAULT_SIZE;
    } else {
        allocSize = RequestedSize;
    }

    Stack->BaseVa = ExAllocatePool2(POOL_FLAG_NON_PAGED, allocSize, 'KTSH');
    if (!Stack->BaseVa) return STATUS_INSUFFICIENT_RESOURCES;

    RtlZeroMemory(Stack->BaseVa, allocSize);

    Stack->Magic = APPEX_HOST_STACK_MAGIC;
    Stack->Version = APPEX_HOST_STACK_VERSION;
    Stack->Size = allocSize;
    Stack->TopVa = (PVOID)((UINT64)Stack->BaseVa + allocSize);
    Stack->CanaryLowValue = APPEX_HOST_STACK_CANARY_LOW;
    Stack->CanaryHighValue = APPEX_HOST_STACK_CANARY_HIGH;
    Stack->Allocated = TRUE;

    hostRsp = (UINT64)Stack->TopVa - APPEX_HOST_STACK_TOP_RESERVE;
    hostRsp &= ~(UINT64)(APPEX_HOST_STACK_ALIGN - 1);
    Stack->HostRsp = hostRsp;

    *(volatile UINT64*)((UINT64)Stack->BaseVa) = Stack->CanaryLowValue;
    *(volatile UINT64*)(hostRsp - sizeof(UINT64)) = Stack->CanaryHighValue;

    Stack->Valid = AppexHostStackValidate(Stack);
    if (!Stack->Valid) {
        ExFreePoolWithTag(Stack->BaseVa, 'KTSH');
        RtlZeroMemory(Stack, sizeof(*Stack));
        return STATUS_UNSUCCESSFUL;
    }

    return STATUS_SUCCESS;
}

VOID
AppexHostStackCleanup(
    _Inout_ PAPPEX_HOST_STACK Stack
)
{
    if (!Stack) return;

    if (Stack->Allocated && Stack->BaseVa) {
        RtlZeroMemory(Stack->BaseVa, Stack->Size);
        ExFreePoolWithTag(Stack->BaseVa, 'KTSH');
    }

    RtlZeroMemory(Stack, sizeof(*Stack));
}

BOOLEAN
AppexHostStackValidate(
    _In_ const APPEX_HOST_STACK *Stack
)
{
    if (!Stack) return FALSE;

    if (Stack->Magic != APPEX_HOST_STACK_MAGIC) return FALSE;
    if (Stack->Version != APPEX_HOST_STACK_VERSION) return FALSE;

    if (Stack->Allocated && !Stack->BaseVa) return FALSE;
    if (!Stack->Allocated) return FALSE;

    if (Stack->Size < APPEX_HOST_STACK_MIN_SIZE) return FALSE;

    if (Stack->TopVa != (PVOID)((UINT64)Stack->BaseVa + Stack->Size)) return FALSE;

    if (Stack->HostRsp < (UINT64)Stack->BaseVa) return FALSE;
    if (Stack->HostRsp >= (UINT64)Stack->TopVa) return FALSE;

    if ((Stack->HostRsp & (APPEX_HOST_STACK_ALIGN - 1)) != 0) return FALSE;

    if (Stack->CanaryLowValue != APPEX_HOST_STACK_CANARY_LOW) return FALSE;
    if (Stack->CanaryHighValue != APPEX_HOST_STACK_CANARY_HIGH) return FALSE;

    if (!AppexHostStackValidateCanaries(Stack)) return FALSE;

    if (!Stack->Valid && Stack->Allocated) {
        return TRUE;
    }

    return TRUE;
}

BOOLEAN
AppexHostStackValidateCanaries(
    _In_ const APPEX_HOST_STACK *Stack
)
{
    UINT64 canaryHighOffset;
    UINT64 canaryLowOk;
    UINT64 canaryHighOk;

    if (!Stack) return FALSE;
    if (!Stack->Allocated || !Stack->BaseVa) return FALSE;
    if (Stack->Size < 2 * sizeof(UINT64)) return FALSE;

    canaryHighOffset = Stack->HostRsp - (UINT64)Stack->BaseVa - sizeof(UINT64);
    if (canaryHighOffset >= Stack->Size) return FALSE;

    canaryLowOk = AppexHostStackIsCanaryLowAtOffset(Stack, 0);
    canaryHighOk = AppexHostStackIsCanaryHighAtOffset(Stack, canaryHighOffset);

    return (canaryLowOk && canaryHighOk);
}

UINT64
AppexHostStackGetHostRsp(
    _In_ const APPEX_HOST_STACK *Stack
)
{
    if (!Stack) return 0;
    if (!Stack->Allocated) return 0;
    return Stack->HostRsp;
}

BOOLEAN
AppexHostStackIsAlignedHostRsp(
    _In_ UINT64 HostRsp
)
{
    return ((HostRsp & (APPEX_HOST_STACK_ALIGN - 1)) == 0);
}
