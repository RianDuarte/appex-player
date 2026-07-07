// APPEXPlayer - Final Offline Runtime Plan Before First Safe VMX Re-Entry
// No VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <ntddk.h>

#define APPEX_54_RUNTIME_PLAN_MAGIC              0x4150504558545250ULL
#define APPEX_54_RUNTIME_PLAN_VERSION            1
#define APPEX_54_RUNTIME_PLAN_TARGET_EXITS       2
#define APPEX_54_RUNTIME_PLAN_TARGET_RESUMES     1
#define APPEX_54_RUNTIME_PLAN_CPU0_ONLY          1
#define APPEX_54_RUNTIME_PLAN_PASSIVE_ONLY       1
#define APPEX_54_RUNTIME_PLAN_NO_ANDROID         1
#define APPEX_54_RUNTIME_PLAN_NO_MULTIVCPU       1
#define APPEX_54_RUNTIME_PLAN_NO_EPT_NEW         1
#define APPEX_54_RUNTIME_PLAN_NO_DEVICE_MODEL    1
#define APPEX_54_RUNTIME_PLAN_STATE_EMPTY        0
#define APPEX_54_RUNTIME_PLAN_STATE_INITIALIZED  1
#define APPEX_54_RUNTIME_PLAN_STATE_VALIDATED    2
#define APPEX_54_RUNTIME_PLAN_STATE_BLOCKED      3
#define APPEX_54_RUNTIME_PLAN_STATE_FAILED       4
#define APPEX_54_RUNTIME_PLAN_ABORT_NONE         0
#define APPEX_54_RUNTIME_PLAN_ABORT_BAD_INPUT    1
#define APPEX_54_RUNTIME_PLAN_ABORT_BAD_COUNTS   2
#define APPEX_54_RUNTIME_PLAN_ABORT_BAD_SCOPE    3
#define APPEX_54_RUNTIME_PLAN_ABORT_BAD_CONTRACT 4
#define APPEX_54_RUNTIME_PLAN_ABORT_HARDBLOCK    5
#define APPEX_54_RUNTIME_PLAN_ABORT_VMX_FORBID   6
#define APPEX_54_RUNTIME_PLAN_BUILD_MARKER       0x54F0000000000004ULL

typedef struct _APPEX_54_RUNTIME_PLAN {
    UINT64 Magic;
    UINT32 Version;
    UINT32 State;
    UINT32 TargetCpu;
    UINT32 TargetExits;
    UINT32 TargetResumes;
    UINT32 PassiveLevelOnly;
    UINT32 Cpu0Only;
    UINT32 NoAndroid;
    UINT32 NoMultiVcpu;
    UINT32 NoNewEpt;
    UINT32 NoDeviceModel;
    UINT32 RequiresHostStack;
    UINT32 RequiresStub4;
    UINT32 RequiresTransitionContext;
    UINT32 RequiresAsmContract;
    UINT32 RequiresRuntimeGate;
    UINT32 HostStackReady;
    UINT32 Stub4Ready;
    UINT32 TransitionContextReady;
    UINT32 AsmContractReady;
    UINT32 RuntimeGateReady;
    UINT32 HardBlockMustRemain;
    UINT32 GateMustRemainClosed;
    UINT32 RuntimeMustRemainBlocked;
    UINT32 FutureVmxonAllowed;
    UINT32 FutureVmlaunchAllowed;
    UINT32 FutureVmresumeAllowed;
    UINT32 FutureVmcsWriteAllowed;
    UINT32 CurrentVmxonAttempted;
    UINT32 CurrentVmlaunchAttempted;
    UINT32 CurrentVmresumeAttempted;
    UINT32 CurrentVmcsWriteAttempted;
    UINT32 CleanupSinglePathRequired;
    UINT32 ForensicStopOnBsodRequired;
    UINT32 DumpCollectionRequired;
    UINT32 NoRepeatOnFailureRequired;
    UINT32 AbortReason;
    NTSTATUS LastStatus;
    UINT64 BuildMarker;
} APPEX_54_RUNTIME_PLAN;

typedef APPEX_54_RUNTIME_PLAN *PAPPEX_54_RUNTIME_PLAN;

NTSTATUS
Appex54RuntimePlanInitialize(
    _Out_ PAPPEX_54_RUNTIME_PLAN Plan
);

BOOLEAN
Appex54RuntimePlanValidate(
    _In_ const APPEX_54_RUNTIME_PLAN *Plan
);

NTSTATUS
Appex54RuntimePlanValidateContracts(
    _Inout_ PAPPEX_54_RUNTIME_PLAN Plan
);

BOOLEAN
Appex54RuntimePlanValidateScope(
    _In_ const APPEX_54_RUNTIME_PLAN *Plan
);

BOOLEAN
Appex54RuntimePlanNoVmxAttempted(
    _In_ const APPEX_54_RUNTIME_PLAN *Plan
);

VOID
Appex54RuntimePlanAbort(
    _Inout_ PAPPEX_54_RUNTIME_PLAN Plan,
    _In_ UINT32 AbortReason,
    _In_ NTSTATUS Status
);

#ifdef __cplusplus
}
#endif
