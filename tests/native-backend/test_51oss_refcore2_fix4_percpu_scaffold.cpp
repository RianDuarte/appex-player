// test_51oss_refcore2_fix4_percpu_scaffold.cpp
// 5.1OSS-REFCORE2-FIX4: Per-CPU VMXON execution scaffold (dry-run DPC, no VMXON)

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"

#define IOCTL_APPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8C6, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_FIX4_MAGIC  0x34525346ULL

typedef struct _APPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD_RESULT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 Version;
    UINT32 AuditOnly;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxoffExecuted;
    UINT64 FailureMask;
    UINT64 WarningMask;

    UINT64 HardBlockActive;
    UINT64 AllowPreflightActive;
    UINT64 AllowVmxonRealActive;
    UINT64 RealExecutionBlockedByHardGate;
    UINT64 RealExecutionBlockedByGlobalGate;
    UINT64 RealExecutionBlockedByInputGate;

    UINT64 ActiveProcessorCount;
    UINT64 MaxProcessorCount;
    UINT64 CurrentProcessor;
    UINT64 DpcBroadcastAvailable;
    UINT64 DpcBroadcastExecuted;
    UINT64 DpcCallbackEnteredCount;
    UINT64 DpcCallbackCompletedCount;
    UINT64 SameCpuRequirementEnforced;
    UINT64 CpuMigrationBlockedByDesign;

    UINT64 PerCpuContextAllocated;
    UINT64 PerCpuContextFreed;
    UINT64 PerCpuContextCount;
    UINT64 PerCpuContextSize;
    UINT64 PerCpuStatePlanOk;
    UINT64 PerCpuCr4TrackingPlanOk;
    UINT64 PerCpuVmxonRegionPlanOk;
    UINT64 PerCpuCleanupPlanOk;

    UINT64 CpuEnteredMask;
    UINT64 CpuCompletedMask;
    UINT64 CpuPreflightOkMask;
    UINT64 CpuWouldVmxonMask;
    UINT64 CpuWouldVmxoffMask;
    UINT64 CpuCleanupPlannedMask;

    UINT64 FeatureControlLocked;
    UINT64 FeatureControlVmxOutsideSmxEnabled;
    UINT64 FeatureControlAllowsVmxOutsideSmx;
    UINT64 Cr0FixedOk;
    UINT64 Cr4FixedOk;
    UINT64 Cr4VmxeWouldBeSet;
    UINT64 Cr4RestorePlanOk;

    UINT64 Cr4Written;
    UINT64 VmxonAttempted;
    UINT64 VmxonSucceeded;
    UINT64 VmxoffAttempted;
    UINT64 VmxoffSucceeded;
    UINT64 VmwriteExecuted;
    UINT64 VmptrldExecuted;
    UINT64 VmclearExecuted;
    UINT64 VmlaunchExecuted;
    UINT64 VmresumeExecuted;
    UINT64 InvectExecuted;

    UINT64 Ioctl8b1Blocked;
    UINT64 LinuxRuntimeBlocked;
    UINT64 SparsePreflightBlocked;
    UINT64 VmcsDryRunBlocked;
    UINT64 AdvancedCustomCoreBlocked;
} APPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD_RESULT;

static int g_passed = 0;
static int g_failed = 0;

static void check(const char* name, UINT64 actual, UINT64 expected)
{
    if (actual == expected) {
        printf("  PASS: %s = %llu\n", name, actual);
        g_passed++;
    } else {
        printf("  FAIL: %s = %llu (expected %llu)\n", name, actual, expected);
        g_failed++;
    }
}

static void check_nonzero(const char* name, UINT64 actual)
{
    if (actual != 0) {
        printf("  PASS: %s = %llu (non-zero)\n", name, actual);
        g_passed++;
    } else {
        printf("  FAIL: %s = %llu (expected non-zero)\n", name, actual);
        g_failed++;
    }
}

int main()
{
    HANDLE hDevice = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("FAIL: Cannot open device (error %lu)\n", GetLastError());
        return 1;
    }

    APPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD_RESULT result;
    DWORD bytesReturned = 0;
    BOOL success = DeviceIoControl(hDevice,
        IOCTL_APPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD,
        NULL, 0,
        &result, sizeof(result),
        &bytesReturned, NULL);

    if (!success) {
        printf("FAIL: DeviceIoControl failed (error %lu)\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    printf("=== 5.1OSS-REFCORE2-FIX4 Per-CPU Scaffold ===\n\n");

    printf("--- Identification ---\n");
    check("Magic", result.Magic, APPEX_51OSS_REFCORE2_FIX4_MAGIC);
    check("StructSize", result.StructSize, sizeof(result));
    check("Version", result.Version, 1);

    printf("\n--- Audit Mode ---\n");
    check("AuditOnly", result.AuditOnly, 1);
    check("RuntimeExecuted", result.RuntimeExecuted, 0);
    check("VmxonExecuted", result.VmxonExecuted, 0);
    check("VmxoffExecuted", result.VmxoffExecuted, 0);

    printf("\n--- Gates ---\n");
    check("HardBlockActive", result.HardBlockActive, 1);
    check("AllowPreflightActive", result.AllowPreflightActive, 1);
    check("AllowVmxonRealActive", result.AllowVmxonRealActive, 0);
    check("RealExecutionBlockedByHardGate", result.RealExecutionBlockedByHardGate, 1);

    printf("\n--- CPU ---\n");
    check_nonzero("ActiveProcessorCount", result.ActiveProcessorCount);
    check_nonzero("MaxProcessorCount", result.MaxProcessorCount);
    check("DpcBroadcastAvailable", result.DpcBroadcastAvailable, 1);
    check("DpcBroadcastExecuted", result.DpcBroadcastExecuted, 1);
    check_nonzero("DpcCallbackEnteredCount", result.DpcCallbackEnteredCount);
    check_nonzero("DpcCallbackCompletedCount", result.DpcCallbackCompletedCount);
    check("SameCpuRequirementEnforced", result.SameCpuRequirementEnforced, 1);
    check("CpuMigrationBlockedByDesign", result.CpuMigrationBlockedByDesign, 1);

    // EnteredCount should equal CompletedCount
    check("Entered==Completed", result.DpcCallbackEnteredCount, result.DpcCallbackCompletedCount);

    printf("\n--- Per-CPU Context ---\n");
    check("PerCpuContextAllocated", result.PerCpuContextAllocated, 1);
    check("PerCpuContextFreed", result.PerCpuContextFreed, 1);
    check_nonzero("PerCpuContextCount", result.PerCpuContextCount);
    check_nonzero("PerCpuContextSize", result.PerCpuContextSize);
    check("PerCpuStatePlanOk", result.PerCpuStatePlanOk, 1);
    check("PerCpuCr4TrackingPlanOk", result.PerCpuCr4TrackingPlanOk, 1);
    check("PerCpuVmxonRegionPlanOk", result.PerCpuVmxonRegionPlanOk, 1);
    check("PerCpuCleanupPlanOk", result.PerCpuCleanupPlanOk, 1);

    printf("\n--- Per-CPU Masks ---\n");
    check_nonzero("CpuEnteredMask", result.CpuEnteredMask);
    check_nonzero("CpuCompletedMask", result.CpuCompletedMask);
    check_nonzero("CpuPreflightOkMask", result.CpuPreflightOkMask);
    check_nonzero("CpuWouldVmxonMask", result.CpuWouldVmxonMask);
    check_nonzero("CpuWouldVmxoffMask", result.CpuWouldVmxoffMask);
    check_nonzero("CpuCleanupPlannedMask", result.CpuCleanupPlannedMask);

    printf("\n--- FeatureControl / CR ---\n");
    check("FeatureControlLocked", result.FeatureControlLocked, 1);
    check("FeatureControlAllowsVmxOutsideSmx", result.FeatureControlAllowsVmxOutsideSmx, 1);
    check("Cr0FixedOk", result.Cr0FixedOk, 1);
    check("Cr4FixedOk", result.Cr4FixedOk, 1);
    check("Cr4VmxeWouldBeSet", result.Cr4VmxeWouldBeSet, 1);
    check("Cr4RestorePlanOk", result.Cr4RestorePlanOk, 1);

    printf("\n--- Forbidden (all must be 0) ---\n");
    check("Cr4Written", result.Cr4Written, 0);
    check("VmxonAttempted", result.VmxonAttempted, 0);
    check("VmxonSucceeded", result.VmxonSucceeded, 0);
    check("VmxoffAttempted", result.VmxoffAttempted, 0);
    check("VmxoffSucceeded", result.VmxoffSucceeded, 0);
    check("VmwriteExecuted", result.VmwriteExecuted, 0);
    check("VmptrldExecuted", result.VmptrldExecuted, 0);
    check("VmclearExecuted", result.VmclearExecuted, 0);
    check("VmlaunchExecuted", result.VmlaunchExecuted, 0);
    check("VmresumeExecuted", result.VmresumeExecuted, 0);
    check("InvectExecuted", result.InvectExecuted, 0);

    printf("\n--- Safety ---\n");
    check("Ioctl8b1Blocked", result.Ioctl8b1Blocked, 1);
    check("AdvancedCustomCoreBlocked", result.AdvancedCustomCoreBlocked, 1);

    printf("\n--- Failure ---\n");
    check("FailureMask", result.FailureMask, 0);

    printf("\n=== Summary ===\n");
    printf("Passed: %d\n", g_passed);
    printf("Failed: %d\n", g_failed);

    CloseHandle(hDevice);

    if (g_failed > 0) {
        printf("\nRESULT: FAIL\n");
        return 1;
    }
    printf("\nRESULT: PASS (5.1OSS-REFCORE2-FIX4 scaffold OK)\n");
    return 0;
}
