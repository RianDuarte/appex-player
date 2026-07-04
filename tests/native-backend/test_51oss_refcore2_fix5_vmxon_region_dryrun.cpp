// test_51oss_refcore2_fix5_vmxon_region_dryrun.cpp
// 5.1OSS-REFCORE2-FIX5: Per-CPU VMXON region + CR4.VMXE dry-run (no VMXON)

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"

#define IOCTL_APPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8C7, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_FIX5_MAGIC  0x35525346ULL

typedef struct _APPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN_RESULT {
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
    UINT64 DpcBroadcastExecuted;
    UINT64 DpcCallbackEnteredCount;
    UINT64 DpcCallbackCompletedCount;
    UINT64 CpuEnteredMask;
    UINT64 CpuCompletedMask;
    UINT64 CpuPreflightOkMask;
    UINT64 CpuRegionPreparedMask;
    UINT64 CpuRegionValidatedMask;
    UINT64 CpuRegionFreedMask;
    UINT64 CpuWouldSetCr4VmxeMask;
    UINT64 CpuCleanupPlannedMask;

    UINT64 VmxBasic;
    UINT64 VmxRevisionId;
    UINT64 VmxRegionSize;
    UINT64 VmxRegionMemoryType;
    UINT64 VmxRegionRevisionWrittenOk;

    UINT64 PerCpuVmxonRegionRequired;
    UINT64 PerCpuVmxonRegionAllocated;
    UINT64 PerCpuVmxonRegionPrepared;
    UINT64 PerCpuVmxonRegionValidated;
    UINT64 PerCpuVmxonRegionFreed;
    UINT64 VmxonRegionRawVaNonZero;
    UINT64 VmxonRegionAlignedVaNonZero;
    UINT64 VmxonRegionPaNonZero;
    UINT64 VmxonRegionAligned4K;
    UINT64 VmxonRegionPaAligned4K;
    UINT64 VmxonRegionRawVaUsedForFree;
    UINT64 VmxonRegionAlignedVaNotFreed;
    UINT64 VmxonRegionDoubleFreeDetected;
    UINT64 VmxonRegionLeakDetected;

    UINT64 Cr4Raw;
    UINT64 Cr4Adjusted;
    UINT64 Cr4FixedOk;
    UINT64 Cr4VmxeInitiallySet;
    UINT64 Cr4VmxeWouldBeSet;
    UINT64 Cr4Written;
    UINT64 Cr4RestorePlanOk;
    UINT64 PerCpuCr4TrackingOk;

    UINT64 VmxonAttempted;
    UINT64 VmxonSucceeded;
    UINT64 VmxoffAttempted;
    UINT64 VmxoffSucceeded;
    UINT64 VmwriteExecuted;
    UINT64 VmptrldExecuted;
    UINT64 VmclearExecuted;
    UINT64 VmlaunchExecuted;
    UINT64 VmresumeExecuted;
    UINT64 InveptExecuted;

    UINT64 Ioctl8b1Blocked;
    UINT64 LinuxRuntimeBlocked;
    UINT64 SparsePreflightBlocked;
    UINT64 VmcsDryRunBlocked;
    UINT64 AdvancedCustomCoreBlocked;
} APPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN_RESULT;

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
        printf("  FAIL: %s = 0 (expected non-zero)\n", name);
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

    APPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN_RESULT result;
    DWORD bytesReturned = 0;
    BOOL success = DeviceIoControl(hDevice,
        IOCTL_APPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN,
        NULL, 0,
        &result, sizeof(result),
        &bytesReturned, NULL);

    if (!success) {
        printf("FAIL: DeviceIoControl failed (error %lu)\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    printf("=== 5.1OSS-REFCORE2-FIX5 VMXON Region Dry-Run ===\n\n");

    printf("--- Identification ---\n");
    check("Magic", result.Magic, APPEX_51OSS_REFCORE2_FIX5_MAGIC);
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

    printf("\n--- CPU / DPC ---\n");
    check_nonzero("ActiveProcessorCount", result.ActiveProcessorCount);
    check("DpcBroadcastExecuted", result.DpcBroadcastExecuted, 1);
    check_nonzero("DpcCallbackEnteredCount", result.DpcCallbackEnteredCount);
    check_nonzero("DpcCallbackCompletedCount", result.DpcCallbackCompletedCount);
    check("Entered==Completed", result.DpcCallbackEnteredCount, result.DpcCallbackCompletedCount);
    check_nonzero("CpuEnteredMask", result.CpuEnteredMask);
    check_nonzero("CpuCompletedMask", result.CpuCompletedMask);
    check_nonzero("CpuRegionPreparedMask", result.CpuRegionPreparedMask);
    check_nonzero("CpuRegionValidatedMask", result.CpuRegionValidatedMask);
    check_nonzero("CpuRegionFreedMask", result.CpuRegionFreedMask);
    check_nonzero("CpuWouldSetCr4VmxeMask", result.CpuWouldSetCr4VmxeMask);

    printf("\n--- VMX Basic ---\n");
    check_nonzero("VmxBasic", result.VmxBasic);
    check_nonzero("VmxRevisionId", result.VmxRevisionId);
    check_nonzero("VmxRegionSize", result.VmxRegionSize);

    printf("\n--- VMXON Region ---\n");
    check("PerCpuVmxonRegionRequired", result.PerCpuVmxonRegionRequired, 1);
    check("PerCpuVmxonRegionAllocated", result.PerCpuVmxonRegionAllocated, 1);
    check("PerCpuVmxonRegionPrepared", result.PerCpuVmxonRegionPrepared, 1);
    check("PerCpuVmxonRegionValidated", result.PerCpuVmxonRegionValidated, 1);
    check("PerCpuVmxonRegionFreed", result.PerCpuVmxonRegionFreed, 1);
    check("VmxonRegionRawVaNonZero", result.VmxonRegionRawVaNonZero, 1);
    check("VmxonRegionAlignedVaNonZero", result.VmxonRegionAlignedVaNonZero, 1);
    check("VmxonRegionPaNonZero", result.VmxonRegionPaNonZero, 1);
    check("VmxonRegionAligned4K", result.VmxonRegionAligned4K, 1);
    check("VmxonRegionPaAligned4K", result.VmxonRegionPaAligned4K, 1);
    check("VmxonRegionRawVaUsedForFree", result.VmxonRegionRawVaUsedForFree, 1);
    check("VmxonRegionAlignedVaNotFreed", result.VmxonRegionAlignedVaNotFreed, 1);
    check("VmxonRegionDoubleFreeDetected", result.VmxonRegionDoubleFreeDetected, 0);
    check("VmxonRegionLeakDetected", result.VmxonRegionLeakDetected, 0);
    check("VmxRegionRevisionWrittenOk", result.VmxRegionRevisionWrittenOk, 1);

    printf("\n--- CR4 Plan ---\n");
    check("Cr4FixedOk", result.Cr4FixedOk, 1);
    check("Cr4VmxeWouldBeSet", result.Cr4VmxeWouldBeSet, 1);
    check("Cr4Written", result.Cr4Written, 0);
    check("Cr4RestorePlanOk", result.Cr4RestorePlanOk, 1);
    check("PerCpuCr4TrackingOk", result.PerCpuCr4TrackingOk, 1);

    printf("\n--- Forbidden (all must be 0) ---\n");
    check("VmxonAttempted", result.VmxonAttempted, 0);
    check("VmxonSucceeded", result.VmxonSucceeded, 0);
    check("VmxoffAttempted", result.VmxoffAttempted, 0);
    check("VmxoffSucceeded", result.VmxoffSucceeded, 0);
    check("VmwriteExecuted", result.VmwriteExecuted, 0);
    check("VmptrldExecuted", result.VmptrldExecuted, 0);
    check("VmclearExecuted", result.VmclearExecuted, 0);
    check("VmlaunchExecuted", result.VmlaunchExecuted, 0);
    check("VmresumeExecuted", result.VmresumeExecuted, 0);
    check("InveptExecuted", result.InveptExecuted, 0);

    printf("\n--- Safety ---\n");
    check("Ioctl8b1Blocked", result.Ioctl8b1Blocked, 1);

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
    printf("\nRESULT: PASS (5.1OSS-REFCORE2-FIX5 dry-run OK)\n");
    return 0;
}
