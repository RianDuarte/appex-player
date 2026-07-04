// test_51oss_refcore2_fix7_vmxon_staging.cpp
// 5.1OSS-REFCORE2-FIX7: VMXON real execution staging (still blocked, no VMXON)

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"

#define IOCTL_APPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8C9, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_FIX7_MAGIC  0x37525346ULL

typedef struct _APPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING_RESULT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 Version;
    UINT32 AuditOnly;
    UINT64 StagingOnly;
    UINT64 RuntimeExecuted;
    UINT64 Cr4WriteExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxoffExecuted;
    UINT64 FailureMask;
    UINT64 WarningMask;

    UINT64 HardBlockActive;
    UINT64 AllowPreflightActive;
    UINT64 AllowVmxonRealActive;
    UINT64 RealVmxonBlockedByHardGate;
    UINT64 RealVmxonBlockedByAllowGate;
    UINT64 RealVmxonBlockedByInputGate;
    UINT64 StagingAllowed;

    UINT64 ActiveProcessorCount;
    UINT64 DpcBroadcastExecuted;
    UINT64 DpcCallbackEnteredCount;
    UINT64 DpcCallbackCompletedCount;
    UINT64 CpuEnteredMask;
    UINT64 CpuCompletedMask;
    UINT64 CpuPreflightOkMask;
    UINT64 CpuStageReadyMask;
    UINT64 CpuCleanupPlannedMask;
    UINT64 CpuFailureMask;

    UINT64 VmxBasic;
    UINT64 VmxRevisionId;
    UINT64 VmxonRegionAllocatedMask;
    UINT64 VmxonRegionPreparedMask;
    UINT64 VmxonRegionValidatedMask;
    UINT64 VmxonRegionFreedMask;
    UINT64 VmxonRegionRawFreeOk;
    UINT64 VmxonRegionAlignedNotFreed;
    UINT64 VmxonRegionLeakDetected;
    UINT64 VmxonRegionDoubleFreeDetected;

    UINT64 Cr4WouldWriteMask;
    UINT64 Cr4WouldRestoreMask;
    UINT64 Cr4WriteActuallyExecuted;
    UINT64 Cr4FinalWouldMatchOriginal;
    UINT64 Cr4TrackingOk;

    UINT64 VmxonWrapperAvailable;
    UINT64 VmxoffWrapperAvailable;
    UINT64 VmxonPaReadyMask;
    UINT64 VmxonWouldExecuteMask;
    UINT64 VmxoffWouldExecuteMask;
    UINT64 VmxonActiveTrackingAvailable;
    UINT64 VmxonActiveInitialMask;
    UINT64 VmxonActiveFinalMask;
    UINT64 VmxoffRequiredIfVmxonSucceeds;
    UINT64 CleanupAfterVmxonFailureReady;
    UINT64 CleanupAfterVmxoffFailureReady;

    UINT32 LastStep;
    UINT32 LastFailureStep;
    UINT32 LastCpuIndex;
    UINT32 FailureCount;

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
} APPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING_RESULT;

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

    APPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING_RESULT result;
    DWORD bytesReturned = 0;
    BOOL success = DeviceIoControl(hDevice,
        IOCTL_APPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING,
        NULL, 0,
        &result, sizeof(result),
        &bytesReturned, NULL);

    if (!success) {
        printf("FAIL: DeviceIoControl failed (error %lu)\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    printf("=== 5.1OSS-REFCORE2-FIX7 VMXON Staging ===\n\n");

    printf("--- Identification ---\n");
    check("Magic", result.Magic, APPEX_51OSS_REFCORE2_FIX7_MAGIC);
    check("StructSize", result.StructSize, sizeof(result));
    check("Version", result.Version, 1);

    printf("\n--- Audit / Staging Mode ---\n");
    check("AuditOnly", result.AuditOnly, 1);
    check("StagingOnly", result.StagingOnly, 1);
    check("RuntimeExecuted", result.RuntimeExecuted, 0);
    check("Cr4WriteExecuted", result.Cr4WriteExecuted, 0);
    check("VmxonExecuted", result.VmxonExecuted, 0);
    check("VmxoffExecuted", result.VmxoffExecuted, 0);

    printf("\n--- Gates ---\n");
    check("HardBlockActive", result.HardBlockActive, 1);
    check("AllowPreflightActive", result.AllowPreflightActive, 1);
    check("AllowVmxonRealActive", result.AllowVmxonRealActive, 0);
    check("RealVmxonBlockedByHardGate", result.RealVmxonBlockedByHardGate, 1);
    check("StagingAllowed", result.StagingAllowed, 1);

    printf("\n--- CPU / DPC ---\n");
    check_nonzero("ActiveProcessorCount", result.ActiveProcessorCount);
    check("DpcBroadcastExecuted", result.DpcBroadcastExecuted, 1);
    check_nonzero("DpcCallbackEnteredCount", result.DpcCallbackEnteredCount);
    check_nonzero("DpcCallbackCompletedCount", result.DpcCallbackCompletedCount);
    check("Entered==Completed", result.DpcCallbackEnteredCount, result.DpcCallbackCompletedCount);
    check_nonzero("CpuEnteredMask", result.CpuEnteredMask);
    check_nonzero("CpuCompletedMask", result.CpuCompletedMask);
    check_nonzero("CpuPreflightOkMask", result.CpuPreflightOkMask);
    check_nonzero("CpuStageReadyMask", result.CpuStageReadyMask);
    check_nonzero("CpuCleanupPlannedMask", result.CpuCleanupPlannedMask);
    check("CpuFailureMask", result.CpuFailureMask, 0);

    printf("\n--- VMXON Region ---\n");
    check_nonzero("VmxonRegionAllocatedMask", result.VmxonRegionAllocatedMask);
    check_nonzero("VmxonRegionPreparedMask", result.VmxonRegionPreparedMask);
    check_nonzero("VmxonRegionValidatedMask", result.VmxonRegionValidatedMask);
    check_nonzero("VmxonRegionFreedMask", result.VmxonRegionFreedMask);
    check_nonzero("VmxonRegionRawFreeOk", result.VmxonRegionRawFreeOk);
    check_nonzero("VmxonRegionAlignedNotFreed", result.VmxonRegionAlignedNotFreed);
    check("VmxonRegionLeakDetected", result.VmxonRegionLeakDetected, 0);
    check("VmxonRegionDoubleFreeDetected", result.VmxonRegionDoubleFreeDetected, 0);

    printf("\n--- CR4 Plan ---\n");
    check_nonzero("Cr4WouldWriteMask", result.Cr4WouldWriteMask);
    check_nonzero("Cr4WouldRestoreMask", result.Cr4WouldRestoreMask);
    check("Cr4WriteActuallyExecuted", result.Cr4WriteActuallyExecuted, 0);
    check("Cr4TrackingOk", result.Cr4TrackingOk, 1);

    printf("\n--- VMX Instruction Staging ---\n");
    check("VmxonWrapperAvailable", result.VmxonWrapperAvailable, 1);
    check("VmxoffWrapperAvailable", result.VmxoffWrapperAvailable, 1);
    check_nonzero("VmxonPaReadyMask", result.VmxonPaReadyMask);
    check_nonzero("VmxonWouldExecuteMask", result.VmxonWouldExecuteMask);
    check_nonzero("VmxoffWouldExecuteMask", result.VmxoffWouldExecuteMask);
    check("VmxonActiveTrackingAvailable", result.VmxonActiveTrackingAvailable, 1);
    check("VmxonActiveInitialMask", result.VmxonActiveInitialMask, 0);
    check("VmxonActiveFinalMask", result.VmxonActiveFinalMask, 0);
    check("VmxoffRequiredIfVmxonSucceeds", result.VmxoffRequiredIfVmxonSucceeds, 1);
    check("CleanupAfterVmxonFailureReady", result.CleanupAfterVmxonFailureReady, 1);
    check("CleanupAfterVmxoffFailureReady", result.CleanupAfterVmxoffFailureReady, 1);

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
    printf("\nRESULT: PASS (5.1OSS-REFCORE2-FIX7 staging OK)\n");
    return 0;
}
