// APPEXPlayer - Dedicated Host Stack for VMX Transitions
// Offline contract: no VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <ntddk.h>

#define APPEX_HOST_STACK_MAGIC          0x4150504558584853ULL
#define APPEX_HOST_STACK_VERSION        1
#define APPEX_HOST_STACK_MIN_SIZE       0x4000
#define APPEX_HOST_STACK_DEFAULT_SIZE   0x8000
#define APPEX_HOST_STACK_ALIGN          0x10
#define APPEX_HOST_STACK_TOP_RESERVE    0x20
#define APPEX_HOST_STACK_CANARY_LOW     0x484F535453544B31ULL
#define APPEX_HOST_STACK_CANARY_HIGH    0x484F535453544B32ULL

typedef struct _APPEX_HOST_STACK {
    UINT64  Magic;
    UINT32  Version;
    UINT32  Size;
    PVOID   BaseVa;
    PVOID   TopVa;
    UINT64  HostRsp;
    UINT64  CanaryLowValue;
    UINT64  CanaryHighValue;
    BOOLEAN Allocated;
    BOOLEAN Valid;
} APPEX_HOST_STACK;

typedef APPEX_HOST_STACK *PAPPEX_HOST_STACK;

NTSTATUS
AppexHostStackInitialize(
    _Out_ PAPPEX_HOST_STACK Stack,
    _In_ UINT32 RequestedSize
);

VOID
AppexHostStackCleanup(
    _Inout_ PAPPEX_HOST_STACK Stack
);

BOOLEAN
AppexHostStackValidate(
    _In_ const APPEX_HOST_STACK *Stack
);

BOOLEAN
AppexHostStackValidateCanaries(
    _In_ const APPEX_HOST_STACK *Stack
);

UINT64
AppexHostStackGetHostRsp(
    _In_ const APPEX_HOST_STACK *Stack
);

BOOLEAN
AppexHostStackIsAlignedHostRsp(
    _In_ UINT64 HostRsp
);

#ifdef __cplusplus
}
#endif
