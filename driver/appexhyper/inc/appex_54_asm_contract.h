// APPEXPlayer - Safe ASM Continuation Contract for VMX Transitions
// Offline contract: no VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <ntddk.h>

#define APPEX_54_ASM_CONTRACT_MAGIC          0x4150504558544153ULL
#define APPEX_54_ASM_CONTRACT_VERSION        1
#define APPEX_54_ASM_FRAME_MAGIC             0x415050455846524DULL
#define APPEX_54_ASM_FRAME_CANARY_LOW        0x41534D4C4F573534ULL
#define APPEX_54_ASM_FRAME_CANARY_HIGH       0x41534D4849474834ULL
#define APPEX_54_ASM_MAX_ENTRIES             4
#define APPEX_54_ASM_OWNER_NONE              0
#define APPEX_54_ASM_STATE_EMPTY             0
#define APPEX_54_ASM_STATE_INITIALIZED       1
#define APPEX_54_ASM_STATE_ENTRY_PREPARED    2
#define APPEX_54_ASM_STATE_IN_VMX            3
#define APPEX_54_ASM_STATE_EXITED            4
#define APPEX_54_ASM_STATE_RETURNED          5
#define APPEX_54_ASM_STATE_ABORTED           6
#define APPEX_54_ASM_ABORT_NONE              0
#define APPEX_54_ASM_ABORT_BAD_STATE         1
#define APPEX_54_ASM_ABORT_BAD_OWNER         2
#define APPEX_54_ASM_ABORT_BAD_GENERATION    3
#define APPEX_54_ASM_ABORT_BAD_RSP           4
#define APPEX_54_ASM_ABORT_BAD_CONTINUATION  5
#define APPEX_54_ASM_ABORT_BAD_CANARY        6
#define APPEX_54_ASM_ABORT_ENTRY_LIMIT       7
#define APPEX_54_ASM_ENTRY_LAUNCH            1
#define APPEX_54_ASM_ENTRY_RESUME            2

typedef struct _APPEX_54_ASM_FRAME {
    UINT64 Magic;
    UINT64 Generation;
    UINT32 OwnerCpu;
    UINT32 EntryIndex;
    UINT32 State;
    UINT32 AbortReason;
    UINT64 SavedRsp;
    UINT64 ContinuationRip;
    UINT64 HostRsp;
    UINT64 HostStackBase;
    UINT64 HostStackTop;
    UINT64 CanaryLow;
    UINT64 CanaryHigh;
    UINT64 EntryKind;
    UINT64 ExitSeen;
    UINT64 ReturnedToC;
} APPEX_54_ASM_FRAME;

typedef APPEX_54_ASM_FRAME *PAPPEX_54_ASM_FRAME;

typedef struct _APPEX_54_ASM_CONTRACT {
    UINT64 Magic;
    UINT32 Version;
    UINT32 OwnerCpu;
    UINT64 OwnerGeneration;
    UINT32 Active;
    UINT32 EntryCount;
    UINT32 MaxEntries;
    UINT32 AbortReason;
    APPEX_54_ASM_FRAME Frames[APPEX_54_ASM_MAX_ENTRIES];
} APPEX_54_ASM_CONTRACT;

typedef APPEX_54_ASM_CONTRACT *PAPPEX_54_ASM_CONTRACT;

NTSTATUS
Appex54AsmContractInitialize(
    _Out_ PAPPEX_54_ASM_CONTRACT Contract,
    _In_ UINT32 OwnerCpu,
    _In_ UINT32 MaxEntries
);

BOOLEAN
Appex54AsmContractValidate(
    _In_ const APPEX_54_ASM_CONTRACT *Contract
);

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
);

BOOLEAN
Appex54AsmFrameValidate(
    _In_ const APPEX_54_ASM_FRAME *Frame
);

BOOLEAN
Appex54AsmFrameValidateRsp(
    _In_ const APPEX_54_ASM_FRAME *Frame
);

BOOLEAN
Appex54AsmFrameValidateContinuation(
    _In_ const APPEX_54_ASM_FRAME *Frame
);

NTSTATUS
Appex54AsmContractMarkInVmx(
    _Inout_ PAPPEX_54_ASM_FRAME Frame
);

NTSTATUS
Appex54AsmContractMarkExited(
    _Inout_ PAPPEX_54_ASM_FRAME Frame
);

NTSTATUS
Appex54AsmContractMarkReturnedToC(
    _Inout_ PAPPEX_54_ASM_FRAME Frame
);

VOID
Appex54AsmContractAbort(
    _Inout_ PAPPEX_54_ASM_CONTRACT Contract,
    _In_ UINT32 AbortReason
);

BOOLEAN
Appex54AsmContractValidateNoStaleFrame(
    _In_ const APPEX_54_ASM_CONTRACT *Contract
);

#ifdef __cplusplus
}
#endif
