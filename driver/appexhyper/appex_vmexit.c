#include <ntddk.h>
#include "inc/appex_vmexit.h"

// Legacy global variables referenced by old ASM stubs
// (Defined in driver.c, not declared in any header)
extern volatile UINT64 g_VmlaunchResultPtr;
extern volatile UINT64 g_VmlaunchOrigRsp;
extern volatile UINT64 g_VmlaunchContRip;

NTSTATUS AppexQueryVmexitPathPlanNoLaunch(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMEXIT_PATH_PLAN Plan
)
{
    UINT32 stacksFound = 0;
    ULONG i;

    if (!DevExt || !Plan) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Plan, sizeof(*Plan));

    // Struct sizes
    Plan->ContextStructSize = sizeof(APPEX_VMEXIT_CONTEXT);
    Plan->PlanStructSize = sizeof(APPEX_VMEXIT_PATH_PLAN);
    Plan->MaxDispatchHandlers = APPEX_MAX_VMEXIT_DISPATCH;

    // Legacy ASM stub addresses (always available once linked)
    Plan->LegacyExitStubAddr = (UINT64)AppexVmexitStubAsm;
    Plan->LegacySafeStubAddr = (UINT64)AppexVmexitSafeStubAsm;
    Plan->LegacyStage0StubAddr = (UINT64)AppexVmexitStage0StubAsm;
    Plan->LegacyStage0AStubAddr = (UINT64)AppexVmexitStage0ANoVmxoffStubAsm;
    Plan->LegacyStage0BStubAddr = (UINT64)AppexVmexitStage0BVmxoffStubAsm;
    Plan->LegacyStage0CStubAddr = (UINT64)AppexVmexitStage0CRestoreStateStubAsm;
    Plan->LegacyStage1StubAddr = (UINT64)AppexVmexitStage1ExitReasonStubAsm;
    Plan->LegacyStage2StubAddr = (UINT64)AppexVmexitStage2AdvanceRipStubAsm;
    Plan->LegacyLaunchEnterAddr = (UINT64)AppexVmlaunchSafeEnterAsm;
    Plan->GuestCpuidCodeAddr = (UINT64)AppexGuestCpuidCodeAsm;

    // New clean path stubs — all 0 in this no-launch phase (not yet written)
    Plan->LaunchEnterAsmAddr = 0;
    Plan->LaunchReturnAsmAddr = 0;
    Plan->NewExitStubAsmAddr = 0;
    Plan->ExitDispatchAddr = 0;
    Plan->PlannedNewStubAddr = 0;
    Plan->PlannedNewDispatchAddr = 0;
    Plan->PlannedTeardownAddr = 0;

    // Host stack audit — count processors with allocated host stack
    for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].HostStackAllocation) {
            if (stacksFound == 0) {
                Plan->PerCpuHostStackBase =
                    (UINT64)DevExt->VmxState[i].HostStackAllocation;
            }
            stacksFound++;
        }
    }
    Plan->PerCpuHostStackCount = stacksFound;
    Plan->AvailableProcessorCount =
        KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);

    // Legacy globals addresses
    Plan->LegacyResultPtrAddr = (UINT64)&g_VmlaunchResultPtr;
    Plan->LegacyOrigRspAddr = (UINT64)&g_VmlaunchOrigRsp;
    Plan->LegacyContRipAddr = (UINT64)&g_VmlaunchContRip;

    // Flags
    Plan->Flags = 0;

    // No new exit path prepared in this phase (design only)
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_NEW_STUB_NEEDED;
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_NEW_DISPATCH_NEEDED;
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_NEW_TEARDOWN_NEEDED;

    // Uses per-CPU vCPU state (from 4.6C)
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_USES_PER_CPU_VCPU_STATE;

    // Uses VMCS build plan (from 4.6D)
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_USES_VMCS_PLAN;

    // Global breadcrumb still exists for diagnostic use
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_USES_GLOBAL_BREADCRUMB;

    // No runtime executed in this phase
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_NO_RUNTIME_EXECUTED;

    // Stage0A and Stage0B are blocked
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0A_BLOCKED;
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0B_BLOCKED;

    // Legacy VMLAUNCH_TEST (0x828) is blocked
    Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_LEGACY_VMLAUNCH_BLOCKED;

    // Per-CPU host stack exists
    if (stacksFound > 0) {
        Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_HAS_PER_CPU_HOST_STACK;
    }

    // Guest code region exists (at least one processor has a guest code alloc)
    for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].GuestCodeAllocation) {
            Plan->Flags |= APPEX_VMEXIT_PLAN_FLAG_HAS_GUEST_CODE_REGION;
            break;
        }
    }

    return STATUS_SUCCESS;
}
