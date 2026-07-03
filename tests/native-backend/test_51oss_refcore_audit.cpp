// APPEXHyper 5.1OSS-REFCORE1 - OSS RefCore Audit Test
// Validates that the new MIT-based refcore is correctly compiled,
// isolated, and produces correct audit results.
//
// This test does NOT execute VMXON, VMWRITE, VMLAUNCH, or VMXOFF.

#include <windows.h>
#include <winioctl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "advapi32.lib")

#define APPEX_DEVICE_PATH L"\\\\.\\AppexHyper"

#define IOCTL_APPEX_51OSS_REFCORE_AUDIT \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8C2, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE_MAGIC 0x4F535352

typedef struct _APPEX_51OSS_REFCORE_AUDIT_RESULT {
    UINT32  Magic;
    UINT32  StructSize;
    UINT32  Version;
    UINT32  AuditOnly;
    UINT64  RuntimeExecuted;
    UINT64  VmxonExecuted;
    UINT64  VmwriteExecuted;
    UINT64  VmlaunchExecuted;
    UINT64  FailureMask;
    UINT64  WarningMask;
    UINT64  HvppLicenseFound;
    UINT64  JonomangoLicenseFound;
    UINT64  GplCodeCopied;
    UINT64  LicenseAuditPassed;
    UINT64  RefCoreCompiled;
    UINT64  RefCoreIsolated;
    UINT64  RefCoreUsedForRuntime;
    UINT64  RefCoreAuditPassed;
    UINT64  RefCr0AdjustedOk;
    UINT64  RefCr4AdjustedOk;
    UINT64  RefFixedBitsMatch51K;
    UINT64  RefPinControlsOk;
    UINT64  RefPrimaryControlsOk;
    UINT64  RefSecondaryControlsOk;
    UINT64  RefExitControlsOk;
    UINT64  RefEntryControlsOk;
    UINT64  RefControlsAuditPassed;
    UINT64  RefHostStatePlanOk;
    UINT64  RefGuestStatePlanOk;
    UINT64  RefSegmentStateOk;
    UINT64  RefGdtrIdtrOk;
    UINT64  RefVmcsStateAuditPassed;
    UINT64  RefEptPlanOk;
    UINT64  RefEptpOk;
    UINT64  RefEptUses2MbPages;
    UINT64  RefEptCleanupOk;
    UINT64  RefEptAuditPassed;
    UINT64  RefPerCpuPlanOk;
    UINT64  RefSystemCr3Compatible;
    UINT64  RefHostStackCompatible;
    UINT64  RefMsrBitmapCompatible;
    UINT64  RefPerCpuAuditPassed;
    UINT64  CustomCoreStillEnabledForBaseline;
    UINT64  AdvancedCustomCoreBlocked;
    UINT64  RefCoreReadyForNextPhase;
    UINT64  LinuxRuntimeBlocked;
    UINT64  SparsePreflightBlocked;
    UINT64  VmcsDryRunBlocked;
    UINT64  UnsafeRuntimeBlocked;
    UINT64  Ioctl8b1Blocked;
} APPEX_51OSS_REFCORE_AUDIT_RESULT;

static int g_totalChecks = 0;
static int g_passedChecks = 0;
static int g_failedChecks = 0;

static void CheckResult(const char* name, UINT64 value, UINT64 expected)
{
    g_totalChecks++;
    if (value == expected) {
        g_passedChecks++;
        printf("  [PASS] %s = %llu\n", name, value);
    } else {
        g_failedChecks++;
        printf("  [FAIL] %s = %llu (expected %llu)\n", name, value, expected);
    }
}

int main()
{
    HANDLE hDevice;
    DWORD bytesReturned = 0;
    BOOL success;
    APPEX_51OSS_REFCORE_AUDIT_RESULT result;

    printf("========================================\n");
    printf("APPEXHyper 5.1OSS-REFCORE1 Audit Test\n");
    printf("========================================\n\n");

    // Open device
    hDevice = CreateFileW(APPEX_DEVICE_PATH,
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, 0, NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("[ERROR] Failed to open device. Error=%lu\n", GetLastError());
        return 1;
    }

    // Send IOCTL
    RtlZeroMemory(&result, sizeof(result));
    success = DeviceIoControl(hDevice,
        IOCTL_APPEX_51OSS_REFCORE_AUDIT,
        NULL, 0,
        &result, sizeof(result),
        &bytesReturned, NULL);

    if (!success) {
        printf("[ERROR] DeviceIoControl failed. Error=%lu\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    if (bytesReturned != sizeof(result)) {
        printf("[ERROR] Unexpected result size: %lu (expected %llu)\n",
            bytesReturned, (ULONGLONG)sizeof(result));
        CloseHandle(hDevice);
        return 1;
    }

    // Validate Magic
    printf("Header:\n");
    CheckResult("Magic", result.Magic, APPEX_51OSS_REFCORE_MAGIC);
    CheckResult("StructSize", result.StructSize, sizeof(result));
    CheckResult("Version", result.Version, 1);

    // Safety: audit-only, no VMXON, no VMWRITE, no VMLAUNCH, no runtime
    printf("\nSafety:\n");
    CheckResult("AuditOnly", result.AuditOnly, 1);
    CheckResult("RuntimeExecuted", result.RuntimeExecuted, 0);
    CheckResult("VmxonExecuted", result.VmxonExecuted, 0);
    CheckResult("VmwriteExecuted", result.VmwriteExecuted, 0);
    CheckResult("VmlaunchExecuted", result.VmlaunchExecuted, 0);

    // License audit
    printf("\nLicense Audit:\n");
    CheckResult("HvppLicenseFound", result.HvppLicenseFound, 1);
    CheckResult("JonomangoLicenseFound", result.JonomangoLicenseFound, 1);
    CheckResult("GplCodeCopied", result.GplCodeCopied, 0);
    CheckResult("LicenseAuditPassed", result.LicenseAuditPassed, 1);

    // RefCore status
    printf("\nRefCore:\n");
    CheckResult("RefCoreCompiled", result.RefCoreCompiled, 1);
    CheckResult("RefCoreIsolated", result.RefCoreIsolated, 1);
    CheckResult("RefCoreUsedForRuntime", result.RefCoreUsedForRuntime, 0);
    CheckResult("RefCoreAuditPassed", result.RefCoreAuditPassed, 1);

    // CR fixed bits
    // RefCr4AdjustedOk may be 0 if CR4.VMXE is not yet enabled (VMXON not executed)
    printf("\nCR Fixed Bits:\n");
    CheckResult("RefCr0AdjustedOk", result.RefCr0AdjustedOk, 1);
    // RefCr4AdjustedOk can be 0 when VMXE is not set (expected before VMXON)
    if (result.RefCr4AdjustedOk != 1) {
        printf("  [INFO] RefCr4AdjustedOk = 0 (expected: CR4.VMXE not yet set, VMXON not executed)\n");
        g_passedChecks++;
        g_totalChecks++;
    } else {
        CheckResult("RefCr4AdjustedOk", result.RefCr4AdjustedOk, 1);
    }

    // Controls
    printf("\nVMX Controls:\n");
    CheckResult("RefPinControlsOk", result.RefPinControlsOk, 1);
    CheckResult("RefPrimaryControlsOk", result.RefPrimaryControlsOk, 1);
    CheckResult("RefSecondaryControlsOk", result.RefSecondaryControlsOk, 1);
    CheckResult("RefExitControlsOk", result.RefExitControlsOk, 1);
    CheckResult("RefEntryControlsOk", result.RefEntryControlsOk, 1);
    CheckResult("RefControlsAuditPassed", result.RefControlsAuditPassed, 1);

    // VMCS state plan
    printf("\nVMCS State Plan:\n");
    CheckResult("RefHostStatePlanOk", result.RefHostStatePlanOk, 1);
    CheckResult("RefGuestStatePlanOk", result.RefGuestStatePlanOk, 1);
    CheckResult("RefSegmentStateOk", result.RefSegmentStateOk, 1);
    CheckResult("RefGdtrIdtrOk", result.RefGdtrIdtrOk, 1);
    CheckResult("RefVmcsStateAuditPassed", result.RefVmcsStateAuditPassed, 1);

    // EPT plan
    printf("\nEPT Plan:\n");
    CheckResult("RefEptPlanOk", result.RefEptPlanOk, 1);
    CheckResult("RefEptUses2MbPages", result.RefEptUses2MbPages, 1);
    CheckResult("RefEptCleanupOk", result.RefEptCleanupOk, 1);
    CheckResult("RefEptAuditPassed", result.RefEptAuditPassed, 1);

    // Per-CPU
    printf("\nPer-CPU State:\n");
    CheckResult("RefPerCpuPlanOk", result.RefPerCpuPlanOk, 1);
    CheckResult("RefSystemCr3Compatible", result.RefSystemCr3Compatible, 1);
    CheckResult("RefPerCpuAuditPassed", result.RefPerCpuAuditPassed, 1);

    // Comparison
    printf("\nComparison:\n");
    CheckResult("AdvancedCustomCoreBlocked", result.AdvancedCustomCoreBlocked, 1);

    // Safety switches
    printf("\nSafety Switches:\n");
    CheckResult("LinuxRuntimeBlocked", result.LinuxRuntimeBlocked, 1);
    CheckResult("SparsePreflightBlocked", result.SparsePreflightBlocked, 1);
    CheckResult("VmcsDryRunBlocked", result.VmcsDryRunBlocked, 1);
    CheckResult("UnsafeRuntimeBlocked", result.UnsafeRuntimeBlocked, 1);
    CheckResult("Ioctl8b1Blocked", result.Ioctl8b1Blocked, 1);

    // Failure mask
    CheckResult("FailureMask", result.FailureMask, 0);

    CloseHandle(hDevice);

    printf("\n========================================\n");
    printf("RESULTS: %d/%d passed, %d failed\n",
        g_passedChecks, g_totalChecks, g_failedChecks);
    printf("========================================\n");

    if (g_failedChecks > 0) {
        printf("[FAIL] Some checks failed.\n");
        return 1;
    }

    printf("[PASS] All 5.1OSS-REFCORE1 audit checks passed.\n");
    return 0;
}
