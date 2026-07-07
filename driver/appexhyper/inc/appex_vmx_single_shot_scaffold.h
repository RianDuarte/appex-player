#pragma once

#include <ntddk.h>
#include "appexhyper.h"
#include "appex_vmx_transition.h"
#include "appex_vmx_frame.h"

#define APPEX_SINGLE_SHOT_PLAN_MAGIC          0x5053504E47534D56ULL
#define APPEX_SINGLE_SHOT_PLAN_VERSION        0x0005000400020001ULL

typedef struct _APPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN {
    UINT64 Magic;
    UINT64 Version;
    UINT32 CpuIndex;
    UINT32 VcpuId;
    UINT32 HostStackPresent;
    UINT32 HostStackValid;
    UINT32 TransitionContextPresent;
    UINT32 PreparedHostRspPresent;
    UINT32 PreparedHostRspSource;
    UINT32 PreparedHostRspValid;
    UINT32 VmcsHostRspWriteHelperAvailable;
    UINT32 VmcsHostRspWriteExecuted;
    UINT32 EntryFramePresent;
    UINT32 ExitFramePresent;
    UINT32 AsmSaveGprsSymbolAvailable;
    UINT32 AsmRestoreGprsSymbolAvailable;
    UINT32 AsmEntryStubSymbolAvailable;
    UINT32 AsmExitStubSymbolAvailable;
    UINT32 AsmStubExecuted;
    UINT32 VmxonExecuted;
    UINT32 VmlaunchExecuted;
    UINT32 VmresumeExecuted;
    UINT32 RuntimeForbidden;
    UINT32 CallerStackRejected;
    UINT32 DedicatedStackRequired;
    UINT32 Old54LoopAbsent;
    UINT32 Reserved[8];
} APPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN;

typedef APPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN *PAPPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN;

NTSTATUS
AppexVmxSingleShotScaffoldBuildPlanMetadataOnly(
    PAPPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN Plan
);

BOOLEAN
AppexVmxSingleShotScaffoldValidatePlanMetadataOnly(
    const APPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN* Plan
);

VOID
AppexVmxSingleShotScaffoldPoisonPlanMetadataOnly(
    PAPPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN Plan
);

C_ASSERT(sizeof(APPEX_VMX_SINGLE_SHOT_SCAFFOLD_PLAN) <= 512);
