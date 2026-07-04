// test_51oss_refcore2_fix6_cr4_vmxe_smoke.cpp
// 5.1OSS-REFCORE2-FIX6: Per-CPU CR4.VMXE set/restore smoke
// Run with --blocked (default) or --enable-cr4-smoke-once

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"

#define IOCTL_APPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8C8, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_FIX6_MAGIC  0x36525346ULL
#define APPEX_51OSS_FIX6_INPUT_MAGIC     0x3658494EULL

typedef struct _APPEX_51OSS_FIX6_CR4_SMOKE_INPUT {
    UINT64 Magic;
    UINT64 StructSize;
    UINT64 EnableCr4SmokeOnce;
    UINT64 AcknowledgeRisk;
} APPEX_51OSS_FIX6_CR4_SMOKE_INPUT;

typedef struct _APPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE_RESULT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 Version;
    UINT32 AuditOnly;
    UINT64 RuntimeExecuted;
    UINT64 Cr4WriteExecuted;
    UINT64 VmxonExecuted;
    UINT64 VmxoffExecuted;
    UINT64 FailureMask;
    UINT64 WarningMask;

    UINT64 HardBlockActive;
    UINT64 AllowPreflightActive;
    UINT64 AllowVmxonRealActive;
    UINT64 Cr4SmokeExplicitlyAllowed;
    UINT64 RealVmxonStillBlocked;

    UINT64 ActiveProcessorCount;
    UINT64 DpcBroadcastExecuted;
    UINT64 DpcCallbackEnteredCount;
    UINT64 DpcCallbackCompletedCount;
    UINT64 CpuEnteredMask;
    UINT64 CpuCompletedMask;
    UINT64 CpuCr4WriteAttemptedMask;
    UINT64 CpuCr4WriteSucceededMask;
    UINT64 CpuCr4RestoreAttemptedMask;
    UINT64 CpuCr4RestoreSucceededMask;
    UINT64 CpuCr4FinalMatchesOriginalMask;
    UINT64 CpuFailureMask;

    UINT64 FeatureControlLocked;
    UINT64 FeatureControlVmxOutsideSmxEnabled;
    UINT64 FeatureControlAllowsVmxOutsideSmx;

    UINT64 Cr4FixedOk;
    UINT64 Cr4VmxeInitiallySetMask;
    UINT64 Cr4VmxeSetMask;
    UINT64 Cr4VmxeRestoredMask;
    UINT64 Cr4AllFinalMatchOriginal;
    UINT64 Cr4AnyMismatch;
    UINT64 Cr4WriteExceptionCaught;
    UINT64 Cr4RestoreExceptionCaught;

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
} APPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE_RESULT;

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

int main(int argc, char* argv[])
{
    BOOL enableCr4Smoke = FALSE;
    BOOL acknowledgeRisk = FALSE;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--enable-cr4-smoke-once") == 0) {
            enableCr4Smoke = TRUE;
            acknowledgeRisk = TRUE;
        }
    }

    printf("=== 5.1OSS-REFCORE2-FIX6 CR4.VMXE Smoke ===\n");
    printf("Mode: %s\n\n", enableCr4Smoke ? "ENABLED" : "BLOCKED");

    HANDLE hDevice = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("FAIL: Cannot open device (error %lu)\n", GetLastError());
        return 1;
    }

    APPEX_51OSS_FIX6_CR4_SMOKE_INPUT input;
    RtlZeroMemory(&input, sizeof(input));
    if (enableCr4Smoke) {
        input.Magic = APPEX_51OSS_FIX6_INPUT_MAGIC;
        input.StructSize = sizeof(input);
        input.EnableCr4SmokeOnce = 1;
        input.AcknowledgeRisk = 1;
    }

    APPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE_RESULT result;
    DWORD bytesReturned = 0;
    BOOL success = DeviceIoControl(hDevice,
        IOCTL_APPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE,
        &input, enableCr4Smoke ? sizeof(input) : 0,
        &result, sizeof(result),
        &bytesReturned, NULL);

    if (!success) {
        printf("FAIL: DeviceIoControl failed (error %lu)\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    printf("--- Identification ---\n");
    check("Magic", result.Magic, APPEX_51OSS_REFCORE2_FIX6_MAGIC);
    check("StructSize", result.StructSize, sizeof(result));
    check("Version", result.Version, 1);

    printf("\n--- Audit Mode ---\n");
    check("AuditOnly", result.AuditOnly, 1);
    check("RuntimeExecuted", result.RuntimeExecuted, 0);
    check("VmxonExecuted", result.VmxonExecuted, 0);
    check("VmxoffExecuted", result.VmxoffExecuted, 0);
    check("VmxonAttempted", result.VmxonAttempted, 0);
    check("VmxoffAttempted", result.VmxoffAttempted, 0);

    printf("\n--- Gates ---\n");
    check("HardBlockActive", result.HardBlockActive, 1);
    check("AllowVmxonRealActive", result.AllowVmxonRealActive, 0);
    check("RealVmxonStillBlocked", result.RealVmxonStillBlocked, 1);

    if (enableCr4Smoke) {
        printf("\n--- ENABLED CR4 Smoke ---\n");
        check("Cr4SmokeExplicitlyAllowed", result.Cr4SmokeExplicitlyAllowed, 1);
        check("Cr4WriteExecuted", result.Cr4WriteExecuted, 1);
        check("DpcBroadcastExecuted", result.DpcBroadcastExecuted, 1);
        check_nonzero("DpcCallbackEnteredCount", result.DpcCallbackEnteredCount);
        check_nonzero("DpcCallbackCompletedCount", result.DpcCallbackCompletedCount);
        check("Entered==Completed", result.DpcCallbackEnteredCount, result.DpcCallbackCompletedCount);
        check_nonzero("CpuEnteredMask", result.CpuEnteredMask);
        check_nonzero("CpuCompletedMask", result.CpuCompletedMask);
        check_nonzero("CpuCr4WriteAttemptedMask", result.CpuCr4WriteAttemptedMask);
        check_nonzero("CpuCr4WriteSucceededMask", result.CpuCr4WriteSucceededMask);
        check_nonzero("CpuCr4RestoreAttemptedMask", result.CpuCr4RestoreAttemptedMask);
        check_nonzero("CpuCr4RestoreSucceededMask", result.CpuCr4RestoreSucceededMask);
        check_nonzero("CpuCr4FinalMatchesOriginalMask", result.CpuCr4FinalMatchesOriginalMask);

        printf("\n--- FeatureControl ---\n");
        check("FeatureControlLocked", result.FeatureControlLocked, 1);

        printf("\n--- CR4 Validation ---\n");
        check("Cr4FixedOk", result.Cr4FixedOk, 1);
        check("Cr4AllFinalMatchOriginal", result.Cr4AllFinalMatchOriginal, 1);
        check("Cr4AnyMismatch", result.Cr4AnyMismatch, 0);
        check("Cr4WriteExceptionCaught", result.Cr4WriteExceptionCaught, 0);
        check("Cr4RestoreExceptionCaught", result.Cr4RestoreExceptionCaught, 0);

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

    } else {
        printf("\n--- BLOCKED Mode ---\n");
        check("Cr4SmokeExplicitlyAllowed", result.Cr4SmokeExplicitlyAllowed, 0);
        check("Cr4WriteExecuted", result.Cr4WriteExecuted, 0);
    }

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
    printf("\nRESULT: PASS\n");
    return 0;
}
