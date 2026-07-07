// APPEXPlayer - VMX Transition Context Contract
// Offline contract: no VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <ntddk.h>
#include "inc/appex_host_stack.h"
#include "inc/appex_54_stub4.h"

#define APPEX_54_TRANSITION_MAGIC             0x4150504558544354ULL
#define APPEX_54_TRANSITION_VERSION           1
#define APPEX_54_TRANSITION_MAX_EXITS         4
#define APPEX_54_TRANSITION_MAX_RESUMES       3
#define APPEX_54_TRANSITION_OWNER_NONE        0
#define APPEX_54_TRANSITION_STATE_EMPTY       0
#define APPEX_54_TRANSITION_STATE_INITIALIZED 1
#define APPEX_54_TRANSITION_STATE_PREPARED    2
#define APPEX_54_TRANSITION_STATE_LAUNCHED    3
#define APPEX_54_TRANSITION_STATE_EXITED      4
#define APPEX_54_TRANSITION_STATE_RESUMED     5
#define APPEX_54_TRANSITION_STATE_FINAL_EXIT  6
#define APPEX_54_TRANSITION_STATE_CLEANING    7
#define APPEX_54_TRANSITION_STATE_CLEANED     8
#define APPEX_54_TRANSITION_ABORT_NONE        0
#define APPEX_54_TRANSITION_ABORT_BAD_STATE   1
#define APPEX_54_TRANSITION_ABORT_BAD_OWNER   2
#define APPEX_54_TRANSITION_ABORT_BAD_COUNT   3
#define APPEX_54_TRANSITION_ABORT_BAD_STACK   4
#define APPEX_54_TRANSITION_ABORT_BAD_STUB    5
#define APPEX_54_TRANSITION_ABORT_BAD_CPU     6
#define APPEX_54_TRANSITION_ABORT_BAD_IRQL    7

typedef struct _APPEX_54_TRANSITION_CONTEXT {
    UINT64 Magic;
    UINT32 Version;
    UINT32 State;

    UINT32 OwnerCpu;
    UINT32 OwnerActive;
    UINT64 OwnerGeneration;

    UINT32 MaxExits;
    UINT32 MaxResumes;
    UINT32 ExitCount;
    UINT32 ResumeCount;

    UINT64 ExitReasons[APPEX_54_TRANSITION_MAX_EXITS];
    UINT64 GuestRips[APPEX_54_TRANSITION_MAX_EXITS];
    UINT64 GuestRipAfterAdvance[APPEX_54_TRANSITION_MAX_EXITS];
    UINT64 ExitInstructionLengths[APPEX_54_TRANSITION_MAX_EXITS];

    UINT64 ExpectedSequence;
    UINT64 SharedSequences[APPEX_54_TRANSITION_MAX_EXITS];
    UINT64 SharedMarkers[APPEX_54_TRANSITION_MAX_EXITS];
    UINT64 LoopCompleted;

    UINT64 HostStackBase;
    UINT64 HostStackTop;
    UINT64 HostRsp;
    UINT32 HostStackSize;
    UINT32 HostStackValid;

    UINT64 StubGuestRip;
    UINT32 StubSize;
    UINT32 StubValid;

    UINT32 VmxonActive;
    UINT32 VmcsCurrent;
    UINT32 LaunchDone;
    UINT32 FinalExitSeen;

    UINT32 AbortReason;
    NTSTATUS LastStatus;
} APPEX_54_TRANSITION_CONTEXT;

typedef APPEX_54_TRANSITION_CONTEXT *PAPPEX_54_TRANSITION_CONTEXT;

NTSTATUS
Appex54TransitionContextInitialize(
    _Out_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ UINT32 OwnerCpu,
    _In_ UINT32 MaxExits,
    _In_ UINT32 MaxResumes
);

BOOLEAN
Appex54TransitionContextValidate(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
);

BOOLEAN
Appex54TransitionContextCanLaunch(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
);

BOOLEAN
Appex54TransitionContextCanResume(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
);

NTSTATUS
Appex54TransitionContextRecordExit(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ UINT64 ExitReason,
    _In_ UINT64 GuestRip,
    _In_ UINT64 InstructionLength,
    _In_ UINT64 Sequence,
    _In_ UINT64 Marker
);

NTSTATUS
Appex54TransitionContextRecordResume(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx
);

NTSTATUS
Appex54TransitionContextMarkFinalExit(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx
);

NTSTATUS
Appex54TransitionContextBeginCleanup(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx
);

NTSTATUS
Appex54TransitionContextFinishCleanup(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx
);

VOID
Appex54TransitionContextAbort(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ UINT32 AbortReason,
    _In_ NTSTATUS Status
);

BOOLEAN
Appex54TransitionContextValidateCounts(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
);

BOOLEAN
Appex54TransitionContextValidateOwner(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx,
    _In_ UINT32 CurrentCpu
);

BOOLEAN
Appex54TransitionContextValidateHostStackContract(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
);

BOOLEAN
Appex54TransitionContextValidateStubContract(
    _In_ const APPEX_54_TRANSITION_CONTEXT *Ctx
);

NTSTATUS
Appex54TransitionContextAttachHostStack(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ const APPEX_HOST_STACK *Stack
);

NTSTATUS
Appex54TransitionContextAttachStub4(
    _Inout_ PAPPEX_54_TRANSITION_CONTEXT Ctx,
    _In_ UINT64 GuestRip,
    _In_ const APPEX_54_STUB4_LAYOUT *Layout
);

#ifdef __cplusplus
}
#endif
