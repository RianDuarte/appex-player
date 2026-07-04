// test_51oss_refcore2_fix2_lifecycle_audit.cpp
// 5.1OSS-REFCORE2-FIX2: SimpleVisor-style per-CPU VMX lifecycle audit
// Validates that the new IOCTL 0x8C4 reports correct audit-only results
// without executing any VMX instructions.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"

#define IOCTL_APPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8C4, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_FIX2_MAGIC  0x32465352ULL
#define APPEX_51OSS_REFCORE2_FIX2_VERSION 1

typedef struct _APPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT_RESULT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 Version;
    UINT32 AuditOnly;
    UINT64 RuntimeExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxoffExecuted;
    UINT64 FailureMask;
    UINT64 WarningMask;

    UINT64 SimpleVisorLicenseFound;
    UINT64 SimpleVisorLicenseTypeKnown;
    UINT64 SimpleVisorCodeCopyAllowed;
    UINT64 SimpleVisorCodeCopied;
    UINT64 NoticeUpdated;

    UINT64 Crash2DumpAnalyzed;
    UINT64 Crash2BugCheck;
    UINT64 Crash2AppearsInStack;
    UINT64 Crash2LikelyPerCpuIssue;
    UINT64 Crash2LikelyCr4Issue;
    UINT64 Crash2LikelyCleanupIssue;
    UINT64 Crash2LikelyPoolIssue;

    UINT64 PerCpuVmxonRequired;
    UINT64 PerCpuVmxoffRequired;
    UINT64 SameCpuVmxonVmxoffRequired;
    UINT64 CpuMigrationMustBeBlocked;
    UINT64 AffinityPlanAvailable;
    UINT64 KeIpiGenericCallPlanAvailable;
    UINT64 PerCpuStateAvailable;
    UINT64 PerCpuVmxonRegionAvailable;
    UINT64 PerCpuCr4TrackingAvailable;
    UINT64 PerCpuCleanupAvailable;

    UINT64 Refcore2HardBlocked;
    UINT64 VmxonSmokeBlocked;
    UINT64 VmxonRegionAllocationBlocked;
    UINT64 Cr4VmxeSetBlocked;
    UINT64 VmwriteBlocked;
    UINT64 VmptrldBlocked;
    UINT64 VmclearBlocked;
    UINT64 VmlaunchBlocked;
    UINT64 InveptBlocked;
    UINT64 Ioctl8b1Blocked;
    UINT64 LinuxRuntimeBlocked;

    UINT64 SimpleVisorLifecycleReviewed;
    UINT64 HvppLifecycleReviewed;
    UINT64 JonomangoLifecycleReviewed;
    UINT64 HyperPlatformLifecycleReviewed;
    UINT64 CurrentAppexLifecycleMismatchFound;
    UINT64 FixPlanReady;
} APPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT_RESULT;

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

int main()
{
    HANDLE hDevice = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("FAIL: Cannot open device (error %lu)\n", GetLastError());
        printf("Is APPEXHyper running? Run: sc.exe query APPEXHyper\n");
        return 1;
    }

    APPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT_RESULT result;
    DWORD bytesReturned = 0;
    BOOL success = DeviceIoControl(hDevice,
        IOCTL_APPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT,
        NULL, 0,
        &result, sizeof(result),
        &bytesReturned, NULL);

    if (!success) {
        printf("FAIL: DeviceIoControl failed (error %lu)\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    if (bytesReturned != sizeof(result)) {
        printf("FAIL: bytesReturned = %lu (expected %llu)\n",
            bytesReturned, (ULONGLONG)sizeof(result));
        g_failed++;
    } else {
        printf("PASS: bytesReturned matches struct size\n");
        g_passed++;
    }

    printf("\n=== Identification ===\n");
    check("Magic", result.Magic, APPEX_51OSS_REFCORE2_FIX2_MAGIC);
    check("StructSize", result.StructSize, sizeof(result));
    check("Version", result.Version, APPEX_51OSS_REFCORE2_FIX2_VERSION);

    printf("\n=== Audit Mode ===\n");
    check("AuditOnly", result.AuditOnly, 1);
    check("RuntimeExecuted", result.RuntimeExecuted, 0);
    check("VmxonExecuted", result.VmxonExecuted, 0);
    check("VmxoffExecuted", result.VmxoffExecuted, 0);
    check("FailureMask", result.FailureMask, 0);

    printf("\n=== License ===\n");
    check("SimpleVisorLicenseFound", result.SimpleVisorLicenseFound, 1);
    check("SimpleVisorLicenseTypeKnown", result.SimpleVisorLicenseTypeKnown, 1);
    check("SimpleVisorCodeCopyAllowed", result.SimpleVisorCodeCopyAllowed, 1);
    check("SimpleVisorCodeCopied", result.SimpleVisorCodeCopied, 0);
    check("NoticeUpdated", result.NoticeUpdated, 1);

    printf("\n=== Crash2 ===\n");
    check("Crash2DumpAnalyzed", result.Crash2DumpAnalyzed, 1);
    check("Crash2BugCheck", result.Crash2BugCheck, 0x50);

    printf("\n=== Per-CPU Lifecycle Design ===\n");
    check("PerCpuVmxonRequired", result.PerCpuVmxonRequired, 1);
    check("PerCpuVmxoffRequired", result.PerCpuVmxoffRequired, 1);
    check("SameCpuVmxonVmxoffRequired", result.SameCpuVmxonVmxoffRequired, 1);
    check("CpuMigrationMustBeBlocked", result.CpuMigrationMustBeBlocked, 1);
    check("AffinityPlanAvailable", result.AffinityPlanAvailable, 1);
    check("KeIpiGenericCallPlanAvailable", result.KeIpiGenericCallPlanAvailable, 1);
    check("PerCpuStateAvailable", result.PerCpuStateAvailable, 1);
    check("PerCpuVmxonRegionAvailable", result.PerCpuVmxonRegionAvailable, 1);
    check("PerCpuCr4TrackingAvailable", result.PerCpuCr4TrackingAvailable, 1);
    check("PerCpuCleanupAvailable", result.PerCpuCleanupAvailable, 1);

    printf("\n=== Safety Switches (Must all be 1 = BLOCKED) ===\n");
    check("Refcore2HardBlocked", result.Refcore2HardBlocked, 1);
    check("VmxonSmokeBlocked", result.VmxonSmokeBlocked, 1);
    check("VmxonRegionAllocationBlocked", result.VmxonRegionAllocationBlocked, 1);
    check("Cr4VmxeSetBlocked", result.Cr4VmxeSetBlocked, 1);
    check("VmwriteBlocked", result.VmwriteBlocked, 1);
    check("VmptrldBlocked", result.VmptrldBlocked, 1);
    check("VmclearBlocked", result.VmclearBlocked, 1);
    check("VmlaunchBlocked", result.VmlaunchBlocked, 1);
    check("InveptBlocked", result.InveptBlocked, 1);
    check("Ioctl8b1Blocked", result.Ioctl8b1Blocked, 1);
    check("LinuxRuntimeBlocked", result.LinuxRuntimeBlocked, 1);

    printf("\n=== Open-Source Comparison ===\n");
    check("SimpleVisorLifecycleReviewed", result.SimpleVisorLifecycleReviewed, 1);
    check("HvppLifecycleReviewed", result.HvppLifecycleReviewed, 1);
    check("JonomangoLifecycleReviewed", result.JonomangoLifecycleReviewed, 1);
    check("HyperPlatformLifecycleReviewed", result.HyperPlatformLifecycleReviewed, 1);
    check("CurrentAppexLifecycleMismatchFound", result.CurrentAppexLifecycleMismatchFound, 1);
    check("FixPlanReady", result.FixPlanReady, 1);

    printf("\n=== SUMMARY ===\n");
    printf("Passed: %d\n", g_passed);
    printf("Failed: %d\n", g_failed);

    CloseHandle(hDevice);

    if (g_failed > 0) {
        printf("\nRESULT: FAIL (some checks failed)\n");
        return 1;
    }
    printf("\nRESULT: PASS (5.1OSS-REFCORE2-FIX2 lifecycle audit OK)\n");
    return 0;
}
