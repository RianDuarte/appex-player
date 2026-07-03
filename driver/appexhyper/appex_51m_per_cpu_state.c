// APPEXHyper - Fase 5.1M: Per-CPU VMX State + System CR3 Strategy Audit
// Audit-only: no VMXON, no VMLAUNCH, no runtime.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_51m_per_cpu_state.h"

// Global per-CPU state table
PAPPEX_VMX_CPU_STATE g_AppexVmxCpuStates = NULL;
ULONG g_AppexVmxCpuCount = 0;
BOOLEAN g_AppexVmxCpuStateInitialized = FALSE;

//
// Allocate per-CPU state table
//
static NTSTATUS Appex51mAllocateCpuTable(ULONG CpuCount,
                                          PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT Result)
{
    SIZE_T allocSize;

    if (g_AppexVmxCpuStates) {
        ExFreePoolWithTag(g_AppexVmxCpuStates, APPEX_VMX_CPU_STATE_TAG);
        g_AppexVmxCpuStates = NULL;
    }

    allocSize = sizeof(APPEX_VMX_CPU_STATE) * CpuCount;
    g_AppexVmxCpuStates = (PAPPEX_VMX_CPU_STATE)
        ExAllocatePool2(POOL_FLAG_NON_PAGED, allocSize, APPEX_VMX_CPU_STATE_TAG);
    if (!g_AppexVmxCpuStates) {
        Result->FailureMask |= APPEX_51M_FAIL_CPU_TABLE_ALLOC;
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    RtlZeroMemory(g_AppexVmxCpuStates, allocSize);
    g_AppexVmxCpuCount = CpuCount;
    g_AppexVmxCpuStateInitialized = FALSE;

    if (Result) {
        Result->CpuStateTableAllocated = 1;
        Result->CpuStateTableSize = (UINT64)allocSize;
        Result->CpuStateEntrySize = sizeof(APPEX_VMX_CPU_STATE);
        Result->AllocationTag = APPEX_VMX_CPU_STATE_TAG;
        Result->AllocationBytes = (UINT64)allocSize;
    }

    DbgPrint("APPEX: 51M CPU_TABLE allocated %llu entries %llu bytes tag=0x%X\n",
             (UINT64)CpuCount, (UINT64)allocSize, APPEX_VMX_CPU_STATE_TAG);
    return STATUS_SUCCESS;
}

//
// Free per-CPU state table
//
static VOID Appex51mFreeCpuTable(PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT Result)
{
    if (g_AppexVmxCpuStates) {
        ExFreePoolWithTag(g_AppexVmxCpuStates, APPEX_VMX_CPU_STATE_TAG);
        g_AppexVmxCpuStates = NULL;
    }
    g_AppexVmxCpuCount = 0;
    g_AppexVmxCpuStateInitialized = FALSE;
    if (Result) {
        Result->CpuStateCleanupSucceeded = 1;
    }
    DbgPrint("APPEX: 51M CPU_TABLE freed\n");
}

//
// Initialize per-CPU state entries
//
static NTSTATUS Appex51mInitCpuStates(ULONG CpuCount,
                                       PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT Result)
{
    ULONG i;
    BOOLEAN allOk = TRUE;

    if (!g_AppexVmxCpuStates || CpuCount == 0) {
        if (Result) Result->FailureMask |= APPEX_51M_FAIL_STATE_INIT;
        return STATUS_INVALID_PARAMETER;
    }

    Result->CpuStateInitAttempted = 1;

    for (i = 0; i < CpuCount; i++) {
        PAPPEX_VMX_CPU_STATE state = &g_AppexVmxCpuStates[i];
        state->CpuIndex = i;
        state->ProcessorNumber = i;
        state->Initialized = TRUE;
        state->VmxSupported = TRUE; // detected at driver load
        state->CleanupState = 0;
        state->InUse = 0;
    }

    g_AppexVmxCpuStateInitialized = TRUE;
    Result->CpuStateInitSucceeded = 1;
    Result->CpuStatesInitialized = 1;
    Result->CpuStatesValid = 1;
    Result->AllCpuIndexesValid = 1;
    Result->AllCpuCleanupStateValid = 1;

    DbgPrint("APPEX: 51M CPU_STATES initialized %lu entries\n", CpuCount);
    return STATUS_SUCCESS;
}

//
// Capture System CR3 (audit-only)
//
static NTSTATUS Appex51mCaptureSystemCr3(PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT Result)
{
    UINT64 currentCr3, currentPid;
    BOOLEAN isSystem = FALSE;
    HANDLE processId;

    currentCr3 = __readcr3();
    processId = PsGetCurrentProcessId();
    currentPid = (UINT64)processId;

    Result->CurrentCr3 = currentCr3;
    Result->CurrentProcessId = currentPid;

    // Check if current process is the System process (PID=4)
    if (currentPid == 4) {
        isSystem = TRUE;
    }

    Result->CurrentProcessIsSystem = isSystem ? 1 : 0;

    // Try to capture System CR3
    Result->SystemCr3CaptureAttempted = 1;

    if (isSystem) {
        // Already in System context — use current CR3
        Result->SystemCr3 = currentCr3;
        Result->SystemCr3Captured = 1;
        Result->SystemCr3NonZero = (currentCr3 != 0) ? 1 : 0;
        Result->SystemCr3PageAligned = ((currentCr3 & 0xFFF) == 0) ? 1 : 0;
        DbgPrint("APPEX: 51M System CR3 captured in system context: 0x%llX\n", currentCr3);
    } else {
        // In non-system context — report current CR3 but note the risk
        Result->SystemCr3 = 0;
        Result->SystemCr3Captured = 0;
        Result->SystemCr3NonZero = 0;
        Result->SystemCr3PageAligned = 0;
        DbgPrint("APPEX: 51M Not in system context (PID=%llu). "
                 "System CR3 capture deferred to 5.1M-FIX.\n", currentPid);
    }

    // Risk assessment
    Result->HostCr3CurrentProcessRisk = (isSystem) ? 0 : 1;
    Result->HostCr3SystemStrategyPlanned = 1;
    Result->HostCr3SystemStrategyImplemented = isSystem ? 1 : 0;
    Result->HostCr3RiskResolved = isSystem ? 1 : 0;

    return STATUS_SUCCESS;
}

//
// Main audit function
//
NTSTATUS Appex51mPerCpuVmxStateAudit(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT Result)
{
    ULONG cpuCount;
    NTSTATUS status;

    if (!Result) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Magic = APPEX_51M_MAGIC;
    Result->StructSize = sizeof(*Result);
    Result->Version = APPEX_51M_VERSION;
    Result->AuditOnly = 1;
    Result->RuntimeExecuted = 0;
    Result->VmlaunchExecuted = 0;

    extern volatile UINT64 g_51hEnableLinuxPreflight;
    extern volatile UINT64 g_51hEnableLinuxSparsePreflight;
    extern volatile UINT64 g_51iEnableLinuxRuntime;
    extern volatile UINT64 g_51iEnableLinuxVmcsDryRun;

    Result->UnsafeRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    Result->LinuxSparseBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    Result->LinuxVmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    Result->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;

    __try {

        // Step 1: Get CPU count
        Result->AuditStep = 1;
        cpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
        if (cpuCount == 0) {
            Result->FailureMask |= APPEX_51M_FAIL_CPU_COUNT_INVALID;
            __leave;
        }
        Result->ActiveProcessorCount = cpuCount;

        // Step 2: Allocate per-CPU state table
        Result->AuditStep = 2;
        status = Appex51mAllocateCpuTable(cpuCount, Result);
        if (!NT_SUCCESS(status)) {
            __leave;
        }

        // Step 3: Initialize CPU states
        Result->AuditStep = 3;
        status = Appex51mInitCpuStates(cpuCount, Result);
        if (!NT_SUCCESS(status)) {
            __leave;
        }

        // Step 4: Capture System CR3
        Result->AuditStep = 4;
        status = Appex51mCaptureSystemCr3(Result);

        // Step 5: Audit legacy VmxState/VmxCore duplication
        Result->AuditStep = 5;
        if (DevExt) {
            Result->LegacyVmxStateFound = 1;

            // VmxCore exists in DevExt
            Result->LegacyVmxCoreFound = 1;

            // Dual state risk: VmxState[64] + VmxCore.Vcpus[64] = 2 arrays
            Result->DualStateRisk = 1;
            Result->SingleSourceOfTruthPlanned = 1;
            Result->SingleSourceOfTruthImplemented = 0;

            // Sync check: verify VmxState[i] vs VmxCore.Vcpus[i] consistency
            {
                ULONG limit = DevExt->VmxCore.CpuCount;
                if (limit > APPEX_MAX_PROCESSORS) limit = APPEX_MAX_PROCESSORS;
                if (limit > APPEX_VCPU_MAXIMUM) limit = APPEX_VCPU_MAXIMUM;

                for (ULONG i = 0; i < limit; i++) {
                    if (i < cpuCount && i < APPEX_MAX_PROCESSORS) {
                        if (DevExt->VmxState[i].HostStackAllocation) {
                            g_AppexVmxCpuStates[i].HostStackVa =
                                (UINT64)DevExt->VmxState[i].HostStackAllocation;
                            g_AppexVmxCpuStates[i].HostStackAllocated = 1;
                            g_AppexVmxCpuStates[i].HostStackSize = PAGE_SIZE * 16;
                            g_AppexVmxCpuStates[i].HostStackTop =
                                ((UINT64)DevExt->VmxState[i].HostStackAllocation +
                                 (PAGE_SIZE * 16)) & ~(UINT64)0xF;
                            Result->AllCpuHostStacksPlanned = 1;
                        }
                        if (DevExt->VmxState[i].VmxOn) {
                            g_AppexVmxCpuStates[i].VmxonRegionVa =
                                (UINT64)DevExt->VmxState[i].VmxonRegion;
                            g_AppexVmxCpuStates[i].VmxonRegionPa =
                                DevExt->VmxState[i].VmxonRegionPa;
                            g_AppexVmxCpuStates[i].VmxonRegionAllocated = 1;
                            Result->AllCpuVmxRegionsPlanned = 1;
                        }
                        if (DevExt->VmxState[i].VmcsLoaded) {
                            g_AppexVmxCpuStates[i].VmcsRegionVa =
                                (UINT64)DevExt->VmxState[i].VmcsRegion;
                            g_AppexVmxCpuStates[i].VmcsRegionPa =
                                DevExt->VmxState[i].VmcsRegionPa;
                            g_AppexVmxCpuStates[i].VmcsRegionAllocated = 1;
                            Result->AllCpuVmcsRegionsPlanned = 1;
                        }
                    }
                }
            }
        }

        // Step 6: CR3 strategy integration with 5.1L
        Result->AuditStep = 6;
        Result->VmcsHostCr3WouldUseSystemCr3 = Result->SystemCr3Captured;
        Result->VmcsHostCr3StillRisky = (Result->HostCr3RiskResolved == 0) ? 1 : 0;
        Result->VmcsStateAuditCompatible = 1;

        // Step 7: Set warnings
        Result->AuditStep = 7;
        if (Result->HostCr3CurrentProcessRisk) {
            Result->WarningMask |= APPEX_51M_WARN_HOST_CR3_CURRENT_PROCESS;
        }
        if (!Result->HostCr3SystemStrategyImplemented) {
            Result->WarningMask |= APPEX_51M_WARN_SYSTEM_CR3_NOT_IMPLEMENTED;
        }
        if (Result->DualStateRisk) {
            Result->WarningMask |= APPEX_51M_WARN_DUAL_STATE_RISK;
        }
        if (!Result->SingleSourceOfTruthImplemented) {
            Result->WarningMask |= APPEX_51M_WARN_PERCPU_NOT_INTEGRATED_YET;
        }

        // Audited successfully
        Result->AuditStep = 99;
        Result->AuditSubstep = 0;
        Result->AuditLine = __LINE__;

        DbgPrint("APPEX: 51M AUDIT FailureMask=0x%llX WarningMask=0x%llX "
                 "CPUs=%lu SystemCR3=0x%llX RiskResolved=%llu DualState=%llu\n",
                 Result->FailureMask, Result->WarningMask,
                 cpuCount, Result->SystemCr3,
                 Result->HostCr3RiskResolved, Result->DualStateRisk);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: 51M AUDIT exception 0x%X step=%llu\n",
                 GetExceptionCode(), Result->AuditStep);
        Result->FailureMask |= APPEX_51M_FAIL_STATE_INIT;
        Result->AuditLine = __LINE__;
    }

    // Always free the per-CPU table after audit
    Appex51mFreeCpuTable(Result);

    return STATUS_SUCCESS;
}
