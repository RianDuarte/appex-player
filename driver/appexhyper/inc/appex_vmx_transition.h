#pragma once

#include <ntddk.h>
#include "appexhyper.h"

#define APPEX_HOST_STACK_SIZE              (16 * 1024)
#define APPEX_HOST_STACK_ALIGNMENT         16
#define APPEX_HOST_STACK_CANARY_LOW        0x4150504558535441ULL
#define APPEX_HOST_STACK_CANARY_HIGH       0x4150504558535442ULL

#define APPEX_VMX_CONTEXT_VERSION          0x0005000400020001ULL

#define APPEX_HOST_STACK_MAGIC             0x4B4354534F484058ULL
#define APPEX_VMX_TRANSITION_CONTEXT_MAGIC 0x4E4952544D565058ULL
#define APPEX_VCPU_RUN_CONTEXT_MAGIC       0x4E55524350565850ULL

#define APPEX_HOST_STACK_MIN_SIZE          16384
#define APPEX_HOST_STACK_MAX_SIZE          65536
#define APPEX_HOST_STACK_DEFAULT_SIZE      16384
#define APPEX_MAX_TRANSITION_COUNT         0xFFFFFFFF

#define APPEX_HOST_STACK_TAG               'kSXA'
#define APPEX_HOST_STACK_GUARD_PATTERN     0xCC
#define APPEX_HOST_STACK_POISON_PATTERN    0xDD

#define APPEX_HOST_STACK_POOL_TAG          'kSXA'

#define APPEX_HOST_RSP_SOURCE_INVALID            0
#define APPEX_HOST_RSP_SOURCE_DEDICATED_STACK    1
#define APPEX_HOST_RSP_SOURCE_CALLER_STACK       2

#define APPEX_VMCS_HOST_RSP_FIELD                0x00006C14

typedef struct _APPEX_HOST_STACK {
    UINT64 Magic;
    UINT64 Version;
    UINT64 StackVa;
    UINT64 AllocationSize;
    UINT64 StackTop;
    UINT64 StackBottom;
    UINT64 CanaryLow;
    UINT64 CanaryHigh;
    UINT64 CanaryOffsetLow;
    UINT64 CanaryOffsetHigh;
    UINT32 OwnerCpu;
    UINT32 OwnerVcpuId;
    UINT32 Allocated;
    UINT32 Armed;
    UINT32 InUse;
    UINT32 Poisoned;
    UINT32 Freed;
    UINT32 LastValidationStatus;
    UINT32 AllocationTag;
    UINT64 LastHostRspBeforeEntry;
    UINT64 LastHostRspAfterExit;
    UINT64 LastHostRip;
    UINT64 LastExitReason;
    UINT64 TransitionCount;
    UINT64 Reserved[8];
} APPEX_HOST_STACK;

typedef APPEX_HOST_STACK *PAPPEX_HOST_STACK;

typedef struct _APPEX_VMX_TRANSITION_FLAGS {
    UINT32 HasDedicatedHostStack : 1;
    UINT32 HostStackArmed : 1;
    UINT32 HostStackCanaryValid : 1;
    UINT32 VmcsHostRspPrepared : 1;
    UINT32 VmcsHostRspWriteForbidden : 1;
    UINT32 VmcsHostRspWriteAttempted : 1;
    UINT32 VmcsHostRspWriteSucceeded : 1;
    UINT32 VmcsHostRspWriteFailed : 1;
    UINT32 VmcsHostRspWriteHelperIsolated : 1;
    UINT32 RuntimeCallerForbidden : 1;
    UINT32 CallerRspRejected : 1;
    UINT32 VmEntryInProgress : 1;
    UINT32 VmExitObserved : 1;
    UINT32 CleanupAllowed : 1;
    UINT32 RuntimeForbidden : 1;
    UINT32 Reserved : 17;
} APPEX_VMX_TRANSITION_FLAGS;

typedef struct _APPEX_VMX_TRANSITION_CONTEXT {
    UINT64 Magic;
    UINT64 Version;
    UINT32 CpuIndex;
    UINT32 VcpuId;
    UINT64 EntryAttemptCount;
    UINT64 ExitCount;
    UINT64 ResumeCount;
    UINT64 LastVmInstructionError;
    UINT64 LastExitReason;
    UINT64 LastGuestRip;
    UINT64 LastGuestRsp;
    UINT64 LastHostRsp;
    UINT64 LastHostRip;
    PAPPEX_HOST_STACK HostStack;
    APPEX_VMX_TRANSITION_FLAGS Flags;
    UINT64 PreparedHostRsp;
    UINT32 PreparedHostRspSource;
    UINT32 PreparedHostRspValid;
    UINT32 LastPrepareStatus;
    UINT32 ReservedFlags;
    UINT64 LastCallerRspAuditOnly;
    UINT32 LastVmcsHostRspWriteStatus;
    UINT64 LastVmcsHostRspWriteValue;
    UINT32 LastVmcsHostRspField;
    UINT32 Reserved2;
    UINT64 Reserved[4];
} APPEX_VMX_TRANSITION_CONTEXT;

typedef APPEX_VMX_TRANSITION_CONTEXT *PAPPEX_VMX_TRANSITION_CONTEXT;

#define APPEX_VCPU_MODE_AUDIT_ONLY      0
#define APPEX_VCPU_MODE_SINGLE_SHOT     1
#define APPEX_VCPU_MODE_LOOP_TWO_EXIT   2
#define APPEX_VCPU_MODE_LOOP_MULTI      3

typedef struct _APPEX_VCPU_RUN_FLAGS {
    UINT32 RuntimeEnabled : 1;
    UINT32 HardBlocked : 1;
    UINT32 AbortRequested : 1;
    UINT32 CleanupStarted : 1;
    UINT32 CleanupFinished : 1;
    UINT32 VmxonActive : 1;
    UINT32 VmcsActive : 1;
    UINT32 GuestEntered : 1;
    UINT32 Reserved : 24;
} APPEX_VCPU_RUN_FLAGS;

typedef struct _APPEX_VCPU_RUN_CONTEXT {
    UINT64 Magic;
    UINT64 Version;
    UINT32 CpuIndex;
    UINT32 VcpuId;
    UINT32 MaxExits;
    UINT32 MaxResumes;
    UINT32 RequestedMode;
    UINT32 Reserved1;
    APPEX_VCPU_RUN_FLAGS Flags;
    PAPPEX_HOST_STACK HostStack;
    APPEX_VMX_TRANSITION_CONTEXT TransitionContext;
    UINT64 Reserved[8];
} APPEX_VCPU_RUN_CONTEXT;

typedef APPEX_VCPU_RUN_CONTEXT *PAPPEX_VCPU_RUN_CONTEXT;

C_ASSERT(sizeof(APPEX_HOST_STACK) <= 512);
C_ASSERT(sizeof(APPEX_VMX_TRANSITION_CONTEXT) <= 256);
C_ASSERT(sizeof(APPEX_VCPU_RUN_CONTEXT) <= 1024);
