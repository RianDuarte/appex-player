// APPEXPlayer - Offline Integration Plan for Safe vCPU Loop
// No VMXON, no VMLAUNCH, no VMRESUME, no VMCS access.
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <ntddk.h>
#include "inc/appex_host_stack.h"
#include "inc/appex_54_stub4.h"
#include "inc/appex_54_transition_context.h"
#include "inc/appex_54_asm_contract.h"

#define APPEX_54_INTEGRATION_MAGIC              0x4150504558544947ULL
#define APPEX_54_INTEGRATION_VERSION            1
#define APPEX_54_INTEGRATION_MAX_STEPS          16
#define APPEX_54_INTEGRATION_EXPECTED_EXITS     4
#define APPEX_54_INTEGRATION_EXPECTED_RESUMES   3
#define APPEX_54_INTEGRATION_STATE_EMPTY        0
#define APPEX_54_INTEGRATION_STATE_INITIALIZED  1
#define APPEX_54_INTEGRATION_STATE_CONTRACTS_OK 2
#define APPEX_54_INTEGRATION_STATE_BLOCKED      3
#define APPEX_54_INTEGRATION_STATE_FAILED       4

#define APPEX_54_INTEGRATION_ABORT_NONE         0
#define APPEX_54_INTEGRATION_ABORT_BAD_INPUT    1
#define APPEX_54_INTEGRATION_ABORT_BAD_CONTEXT  2
#define APPEX_54_INTEGRATION_ABORT_BAD_STACK    3
#define APPEX_54_INTEGRATION_ABORT_BAD_STUB     4
#define APPEX_54_INTEGRATION_ABORT_BAD_ASM      5
#define APPEX_54_INTEGRATION_ABORT_GATE_CLOSED  6
#define APPEX_54_INTEGRATION_ABORT_HARDBLOCK    7
#define APPEX_54_INTEGRATION_ABORT_VMX_FORBIDDEN 8

#define APPEX_54_INTEGRATION_STEP_IRQL_GUARD      1
#define APPEX_54_INTEGRATION_STEP_CPU_GUARD       2
#define APPEX_54_INTEGRATION_STEP_CONTEXT_INIT    3
#define APPEX_54_INTEGRATION_STEP_HOSTSTACK       4
#define APPEX_54_INTEGRATION_STEP_STUB4           5
#define APPEX_54_INTEGRATION_STEP_ASM_CONTRACT    6
#define APPEX_54_INTEGRATION_STEP_GATE_CHECK      7
#define APPEX_54_INTEGRATION_STEP_HARDBLOCK       8
#define APPEX_54_INTEGRATION_STEP_VMX_FORBIDDEN   9

extern volatile UINT64 g_54fAllowRuntimeGateScaffold;
extern volatile UINT64 g_54fHardBlockRuntimeAfterBsod;

typedef struct _APPEX_54_INTEGRATION_PREFLIGHT {
    UINT64 Magic;
    UINT32 Version;
    UINT32 State;
    UINT32 OwnerCpu;
    UINT32 MaxExits;
    UINT32 MaxResumes;
    UINT32 IrqlGuardPassed;
    UINT32 CpuGuardPassed;
    UINT32 TransitionContextOk;
    UINT32 HostStackOk;
    UINT32 Stub4Ok;
    UINT32 AsmContractOk;
    UINT32 RuntimeGateOk;
    UINT32 HardBlockActive;
    UINT32 RuntimeBlocked;
    UINT32 StepCount;
    UINT32 Steps[APPEX_54_INTEGRATION_MAX_STEPS];
    UINT32 VmxonAttempted;
    UINT32 VmcsWriteAttempted;
    UINT32 VmlaunchAttempted;
    UINT32 VmresumeAttempted;
    UINT32 AbortReason;
    NTSTATUS LastStatus;
    UINT64 BuildMarker;
} APPEX_54_INTEGRATION_PREFLIGHT;

typedef APPEX_54_INTEGRATION_PREFLIGHT *PAPPEX_54_INTEGRATION_PREFLIGHT;

NTSTATUS
Appex54IntegrationPreflightInitialize(
    _Out_ PAPPEX_54_INTEGRATION_PREFLIGHT Pf,
    _In_ UINT32 OwnerCpu,
    _In_ UINT32 MaxExits,
    _In_ UINT32 MaxResumes
);

BOOLEAN
Appex54IntegrationPreflightValidate(
    _In_ const APPEX_54_INTEGRATION_PREFLIGHT *Pf
);

NTSTATUS
Appex54IntegrationPreflightRunContracts(
    _Inout_ PAPPEX_54_INTEGRATION_PREFLIGHT Pf
);

NTSTATUS
Appex54IntegrationPreflightRecordStep(
    _Inout_ PAPPEX_54_INTEGRATION_PREFLIGHT Pf,
    _In_ UINT32 Step
);

VOID
Appex54IntegrationPreflightAbort(
    _Inout_ PAPPEX_54_INTEGRATION_PREFLIGHT Pf,
    _In_ UINT32 AbortReason,
    _In_ NTSTATUS Status
);

BOOLEAN
Appex54IntegrationPreflightNoVmxAttempted(
    _In_ const APPEX_54_INTEGRATION_PREFLIGHT *Pf
);

BOOLEAN
Appex54IntegrationPreflightValidateStepOrder(
    _In_ const APPEX_54_INTEGRATION_PREFLIGHT *Pf
);

#define APPEX_54_INTEGRATION_BUILD_MARKER 0x54F0000000000002ULL

#ifdef __cplusplus
}
#endif
