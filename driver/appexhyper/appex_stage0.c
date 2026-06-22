#include <ntddk.h>
#include "inc/appex_stage0.h"
#include "inc/appex_vmcs.h"
#include "inc/appex_vmexit.h"

// Constants (defined in driver.c for legacy allocators)
#define APPEX_HOST_STACK_PAGE_COUNT 4
#define APPEX_GUEST_STACK_PAGE_COUNT 2
#define APPEX_HOST_STACK_SIZE (PAGE_SIZE * APPEX_HOST_STACK_PAGE_COUNT)
#define APPEX_GUEST_STACK_SIZE (PAGE_SIZE * APPEX_GUEST_STACK_PAGE_COUNT)

// ASM stub for address validation (declared in appexhyper.h already)
extern void AppexVmexitStubAsm(void);

NTSTATUS AppexStage0CleanDryRunNoLaunch(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_STAGE0_CLEAN_DRY_RUN_RESULT Result
)
{
    APPEX_VMCS_PLAN_QUERY vmcsPlan;
    APPEX_VMEXIT_PATH_PLAN vmexitPlan;
    ULONG i;
    ULONG activeProcs;

    if (!DevExt || !Result) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Result, sizeof(*Result));

    Result->Size = sizeof(*Result);
    Result->Version = 1;
    Result->RuntimeExecuted = 0;
    Result->WouldExecuteVmlaunch = 0;
    Result->WouldExecuteVmxon = 0;

    // Ensure vCPU core is synced from legacy state
    if (!DevExt->VmxCore.Initialized) {
        AppexVmxCoreInitialize(&DevExt->VmxCore);
    }

    // Sync from legacy VmxState
    {
        ULONG limit = DevExt->VmxCore.CpuCount;
        if (limit > APPEX_MAX_PROCESSORS) {
            limit = APPEX_MAX_PROCESSORS;
        }
        if (limit > APPEX_VCPU_MAXIMUM) {
            limit = APPEX_VCPU_MAXIMUM;
        }

        for (i = 0; i < limit; ++i) {
            APPEX_VMX_PROC_STATE* legacy = &DevExt->VmxState[i];
            PAPPEX_VCPU vcpu = &DevExt->VmxCore.Vcpus[i];
            vcpu->CpuIndex = i;
            vcpu->VmxOn = legacy->VmxOn;
            vcpu->VmcsLoaded = legacy->VmcsLoaded;
            vcpu->Launched = legacy->SafeLaunched || legacy->Stage0Executed;
            vcpu->VmxonRegionVa = legacy->VmxonRegion;
            vcpu->VmxonRegionPa.QuadPart = legacy->VmxonRegionPa;
            vcpu->VmcsRegionVa = legacy->VmcsRegion;
            vcpu->VmcsRegionPa.QuadPart = legacy->VmcsRegionPa;
            vcpu->HostStackVa = legacy->HostStackAllocation;
            vcpu->HostStackSize = legacy->HostStackAllocation ? APPEX_HOST_STACK_SIZE : 0;
            vcpu->GuestRip = (UINT64)legacy->GuestCodeAllocation;
            vcpu->GuestRsp = legacy->GuestStackAllocation
                ? (((UINT64)legacy->GuestStackAllocation + APPEX_GUEST_STACK_SIZE) & ~(UINT64)0xFULL)
                : 0;
        }
    }

    Result->VcpuCount = DevExt->VmxCore.CpuCount;
    Result->VmxCoreInitialized = DevExt->VmxCore.Initialized ? 1 : 0;

    // Find target CPU — pick current processor
    {
        ULONG currentCpu = KeGetCurrentProcessorNumber();
        Result->TargetCpu = currentCpu;
    }

    // Validate vCPU ready
    {
        BOOLEAN vcpuReady = FALSE;
        PAPPEX_VCPU vcpu = NULL;

        if (Result->TargetCpu < DevExt->VmxCore.CpuCount) {
            vcpu = &DevExt->VmxCore.Vcpus[Result->TargetCpu];
        }

        if (vcpu) {
            vcpuReady = (vcpu->HostStackVa != NULL);
        }

        if (vcpuReady) {
            Result->Flags |= APPEX_STAGE0_DRY_RUN_FLAG_VCPU_READY;
        } else {
            Result->FailureMask |= 0x1;
        }

        if (vcpu) {
            Result->HostStackVa = (UINT64)vcpu->HostStackVa;
            Result->HostStackSize = vcpu->HostStackSize;
            Result->GuestCodeVa = vcpu->GuestRip;
        }
    }

    // Run VMCS plan validation (no-launch)
    RtlZeroMemory(&vmcsPlan, sizeof(vmcsPlan));
    AppexVmcsQueryPlanNoLaunch(DevExt, &vmcsPlan);

    Result->VmcsPlanControlsPass = vmcsPlan.Plan.ControlsPass ? 1 : 0;
    Result->VmcsPlanHostStatePass = vmcsPlan.Plan.HostStatePass ? 1 : 0;
    Result->VmcsPlanGuestStatePass = vmcsPlan.Plan.GuestStatePass ? 1 : 0;
    Result->VmcsPlanFailureMask = vmcsPlan.Plan.FailureMask;

    if (NT_SUCCESS(vmcsPlan.DriverStatus) &&
        vmcsPlan.Plan.ControlsPass &&
        vmcsPlan.Plan.HostStatePass &&
        vmcsPlan.Plan.GuestStatePass) {
        Result->Flags |= APPEX_STAGE0_DRY_RUN_FLAG_VMCS_PLAN_READY;
    } else {
        Result->FailureMask |= 0x2;
    }

    // Run VM-exit path plan validation (no-launch)
    RtlZeroMemory(&vmexitPlan, sizeof(vmexitPlan));
    AppexQueryVmexitPathPlanNoLaunch(DevExt, &vmexitPlan);

    Result->VmexitContextSize = vmexitPlan.ContextStructSize;
    Result->VmexitStubVa = vmexitPlan.LegacyExitStubAddr;
    Result->LaunchEnterStubVa = (UINT64)AppexVmlaunchSafeEnterAsm;
    Result->LaunchReturnStubVa = 0; // not yet written

    if ((vmexitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_NO_RUNTIME_EXECUTED) &&
        (vmexitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0A_BLOCKED) &&
        (vmexitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0B_BLOCKED) &&
        (vmexitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_LEGACY_VMLAUNCH_BLOCKED) &&
        vmexitPlan.LegacyExitStubAddr != 0 &&
        vmexitPlan.ContextStructSize > 0) {
        Result->Flags |= APPEX_STAGE0_DRY_RUN_FLAG_VMEXIT_PATH_READY;
    }

    // Validate legacy stubs are blocked
    if ((vmexitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0A_BLOCKED) &&
        (vmexitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0B_BLOCKED)) {
        Result->Flags |= APPEX_STAGE0_DRY_RUN_FLAG_LEGACY_BLOCKED;
    }

    // Validate host stack
    activeProcs = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].HostStackAllocation) {
            if (Result->HostStackVa == 0) {
                Result->HostStackVa = (UINT64)DevExt->VmxState[i].HostStackAllocation;
                Result->HostStackSize = APPEX_HOST_STACK_SIZE;
            }
            Result->Flags |= APPEX_STAGE0_DRY_RUN_FLAG_HOST_STACK_READY;
            break;
        }
    }

    // Validate guest code
    for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].GuestCodeAllocation) {
            Result->GuestCodeVa = (UINT64)DevExt->VmxState[i].GuestCodeAllocation;
            Result->GuestCodePa = (UINT64)DevExt->VmxState[i].VmlaunchResult
                ? 0 : 0;
            Result->Flags |= APPEX_STAGE0_DRY_RUN_FLAG_GUEST_CODE_READY;
            break;
        }
    }

    // No-launch flag
    Result->Flags |= APPEX_STAGE0_DRY_RUN_FLAG_NO_LAUNCH_EXECUTED;

    // Validation mask
    Result->ValidationMask =
        APPEX_STAGE0_DRY_RUN_FLAG_VCPU_READY |
        APPEX_STAGE0_DRY_RUN_FLAG_VMCS_PLAN_READY |
        APPEX_STAGE0_DRY_RUN_FLAG_VMEXIT_PATH_READY |
        APPEX_STAGE0_DRY_RUN_FLAG_HOST_STACK_READY |
        APPEX_STAGE0_DRY_RUN_FLAG_GUEST_CODE_READY |
        APPEX_STAGE0_DRY_RUN_FLAG_LEGACY_BLOCKED |
        APPEX_STAGE0_DRY_RUN_FLAG_NO_LAUNCH_EXECUTED;

    // Dry-run pass condition
    if ((Result->Flags & Result->ValidationMask) == Result->ValidationMask &&
        Result->FailureMask == 0) {
        Result->Flags |= APPEX_STAGE0_DRY_RUN_FLAG_DRY_RUN_PASS;
    }

    return STATUS_SUCCESS;
}
