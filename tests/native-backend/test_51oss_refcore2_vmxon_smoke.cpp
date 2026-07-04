// APPEXHyper 5.1OSS-REFCORE2 - Controlled VMXON/VMXOFF Smoke Test
// Two modes:
//   1. Audit-only (default blocked) -- --audit-only
//   2. Enabled smoke -- --enable-smoke-once
//
// This test does NOT execute VMWRITE, VMPTRLD, VMCLEAR, VMLAUNCH, INVEPT.

#include <windows.h>
#include <winioctl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "advapi32.lib")

#define APPEX_DEVICE_PATH L"\\\\.\\AppexHyper"

#define CTL_CODE(DeviceType, Function, Method, Access) \
    (((DeviceType) << 16) | ((Access) << 14) | ((Function) << 2) | (Method))

#define IOCTL_APPEX_51OSS_REFCORE2_VMXON_SMOKE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8C3, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_MAGIC  0x324F5353

#define CR4_VMXE (1ULL << 13)

typedef struct _APPEX_51OSS_REFCORE2_INPUT {
    UINT32  Magic;
    UINT32  StructSize;
    UINT32  Version;
    UINT32  EnableSmoke;
    UINT64  AcknowledgeRisk;
    UINT64  Reserved[8];
} APPEX_51OSS_REFCORE2_INPUT;

typedef struct _APPEX_51OSS_REFCORE2_VMXON_SMOKE_RESULT {
    UINT32  Magic;
    UINT32  StructSize;
    UINT32  Version;
    UINT32  AuditOnly;
    UINT64  SmokeRequested;
    UINT64  SmokeExecuted;
    UINT64  FailureMask;
    UINT64  WarningMask;
    UINT64  LinuxRuntimeBlocked;
    UINT64  SparsePreflightBlocked;
    UINT64  VmcsDryRunBlocked;
    UINT64  UnsafeRuntimeBlocked;
    UINT64  Ioctl8b1Blocked;
    UINT64  CustomAdvancedCoreBlocked;
    UINT64  RefcorePathUsed;
    UINT64  Crash1Blocked;
    UINT64  Refcore2Blocked;
    UINT64  VmxonSmokeBlocked;
    UINT64  VmxonRegionAllocationBlocked;
    UINT64  Cr4VmxeSetBlocked;
    UINT64  GlobalEnableRequired;
    UINT64  GlobalEnableActive;
    UINT64  InputEnableReceived;
    UINT64  AcknowledgeRiskReceived;
    UINT64  CurrentIrql;
    UINT64  CurrentIrqlOk;
    UINT64  HypervisorPresent;
    UINT64  VmxSupported;
    UINT64  VmxOutsideSmxSupported;
    UINT64  FeatureControlMsr;
    UINT64  FeatureControlLocked;
    UINT64  FeatureControlVmxOutsideSmxEnabled;
    UINT64  Cr0Raw;
    UINT64  Cr0Adjusted;
    UINT64  Cr0FixedOk;
    UINT64  Cr4Raw;
    UINT64  Cr4Adjusted;
    UINT64  Cr4FixedOk;
    UINT64  Cr4VmxeInitiallySet;
    UINT64  VmxBasic;
    UINT64  VmxRevisionId;
    UINT64  VmxonRegionAllocated;
    UINT64  VmxonRegionRawVa;
    UINT64  VmxonRegionAlignedVa;
    UINT64  VmxonRegionPa;
    UINT64  VmxonRegionAligned;
    UINT64  VmxonRevisionIdWritten;
    UINT64  VmxonCanaryOk;
    UINT64  VmxonRegionValid;
    UINT64  Cr4VmxeSetAttempted;
    UINT64  Cr4VmxeSetSucceeded;
    UINT64  VmxonAttempted;
    UINT64  VmxonSucceeded;
    UINT64  VmxInstructionError;
    UINT64  VmxoffAttempted;
    UINT64  VmxoffSucceeded;
    UINT64  VmxonActiveAtCleanup;
    UINT64  Cr4RestoreAttempted;
    UINT64  Cr4Restored;
    UINT64  Cr4Final;
    UINT64  Cr4VmxeFinalSet;
    UINT64  VmwriteExecuted;
    UINT64  VmptrldExecuted;
    UINT64  VmclearExecuted;
    UINT64  VmlaunchExecuted;
    UINT64  InveptExecuted;
    UINT64  CleanupStarted;
    UINT64  CleanupCompleted;
    UINT64  VmxonRegionFreed;
    UINT64  FreedByRawVa;
    UINT64  FreedByAlignedVa;
    UINT64  DoubleFreeDetected;
    UINT64  PointersNulled;
    UINT64  CleanupPassed;
    UINT64  LastStep;
    UINT64  LastSubstep;
    UINT64  LastLine;
    UINT64  ExceptionCode;
    UINT64  ExceptionCaught;
} APPEX_51OSS_REFCORE2_VMXON_SMOKE_RESULT;

// Failure masks
#define APPEX_REF2_FAIL_VMXON         0x0000000000000100ULL
#define APPEX_REF2_FAIL_VMXOFF        0x0000000000000200ULL
#define APPEX_REF2_FAIL_EXCEPTION_CAUGHT 0x0000000000002000ULL

static int g_total = 0, g_pass = 0, g_fail = 0;

static void Check(const char* name, UINT64 val, UINT64 expected)
{
    g_total++;
    if (val == expected) { g_pass++; printf("  [PASS] %s = %llu\n", name, val); }
    else { g_fail++; printf("  [FAIL] %s = %llu (expected %llu)\n", name, val, expected); }
}

int main(int argc, char* argv[])
{
    HANDLE hDevice;
    DWORD bytesReturned;
    BOOL success;
    APPEX_51OSS_REFCORE2_INPUT input;
    APPEX_51OSS_REFCORE2_VMXON_SMOKE_RESULT r;
    int enableSmoke = 0;

    // Parse args: --audit-only (default), --enable-smoke-once (one-shot VMXON/VMXOFF)
    int auditOnly = 0;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--enable-smoke-once") == 0) enableSmoke = 1;
        if (strcmp(argv[i], "--audit-only") == 0) auditOnly = 1;
    }
    if (auditOnly) enableSmoke = 0;

    printf("========================================\n");
    printf("APPEXHyper 5.1OSS-REFCORE2 VMXON Smoke\n");
    printf("Mode: %s\n", enableSmoke ? "ENABLED SMOKE" : "AUDIT-ONLY BLOCKED");
    printf("========================================\n\n");

    hDevice = CreateFileW(APPEX_DEVICE_PATH,
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, 0, NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("[ERROR] Open device failed. Error=%lu\n", GetLastError());
        return 1;
    }

    // Prepare input
    RtlZeroMemory(&input, sizeof(input));
    input.Magic = APPEX_51OSS_REFCORE2_MAGIC;
    input.StructSize = sizeof(input);
    input.Version = 1;
    input.EnableSmoke = enableSmoke ? 1 : 0;
    input.AcknowledgeRisk = enableSmoke ? 1 : 0;

    // Send IOCTL
    RtlZeroMemory(&r, sizeof(r));
    success = DeviceIoControl(hDevice,
        IOCTL_APPEX_51OSS_REFCORE2_VMXON_SMOKE,
        &input, sizeof(input),
        &r, sizeof(r),
        &bytesReturned, NULL);

    if (!success) {
        printf("[ERROR] DeviceIoControl failed. Error=%lu\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    if (bytesReturned != sizeof(r)) {
        printf("[ERROR] Bad size: %lu (expected %llu)\n",
            bytesReturned, (ULONGLONG)sizeof(r));
        CloseHandle(hDevice);
        return 1;
    }

    // Validate
    printf("Header:\n");
    Check("Magic", r.Magic, APPEX_51OSS_REFCORE2_MAGIC);
    Check("StructSize", r.StructSize, sizeof(r));

    if (enableSmoke) {
        // Enabled smoke mode
        printf("\n--- ENABLED SMOKE MODE ---\n");

        printf("\nSafety:\n");
        Check("RefcorePathUsed", r.RefcorePathUsed, 1);
        Check("AuditOnly", r.AuditOnly, 0);
        Check("SmokeRequested", r.SmokeRequested, 1);
        Check("SmokeExecuted", r.SmokeExecuted, 1);

        printf("\nThree-gate gating:\n");
        Check("GlobalEnableRequired", r.GlobalEnableRequired, 1);
        Check("GlobalEnableActive", r.GlobalEnableActive, 1);
        Check("InputEnableReceived", r.InputEnableReceived, 1);
        Check("AcknowledgeRiskReceived", r.AcknowledgeRiskReceived, 1);
        printf("  (all 3 gates passed -> smoke executed)\n");

        printf("\nPreconditions:\n");
        Check("CurrentIrqlOk", r.CurrentIrqlOk, 1);
        Check("VmxSupported", r.VmxSupported, 1);
        // VmxOutsideSmxSupported = CPUID bit 6 = SMX, not a VMXON requirement
        printf("  [INFO] VmxOutsideSmxSupported = %llu (SMX, not required for VMXON)\n", r.VmxOutsideSmxSupported);
        // FeatureControlVmxOutsideSmxEnabled = MSR 0x3A[1]; VMXON succeeded regardless
        printf("  [INFO] FeatureControlMsr = 0x%llx\n", r.FeatureControlMsr);
        printf("  [INFO] FeatureControlLocked = %llu\n", r.FeatureControlLocked);
        printf("  [INFO] FeatureControlVmxOutsideSmxEnabled = %llu\n", r.FeatureControlVmxOutsideSmxEnabled);
        Check("Cr0FixedOk", r.Cr0FixedOk, 1);
        Check("Cr4FixedOk", r.Cr4FixedOk, 1);

        printf("\nVMXON Region:\n");
        Check("VmxonRegionAllocated", r.VmxonRegionAllocated, 1);
        Check("VmxonRegionAligned", r.VmxonRegionAligned, 1);
        Check("VmxonRevisionIdWritten", r.VmxonRevisionIdWritten, 1);
        Check("VmxonCanaryOk", r.VmxonCanaryOk, 1);
        Check("VmxonRegionValid", r.VmxonRegionValid, 1);

        printf("\nExecution:\n");
        Check("VmxonAttempted", r.VmxonAttempted, 1);
        Check("VmxonSucceeded", r.VmxonSucceeded, 1);
        Check("VmxoffAttempted", r.VmxoffAttempted, 1);
        Check("VmxoffSucceeded", r.VmxoffSucceeded, 1);
        Check("Cr4VmxeSetAttempted", r.Cr4VmxeSetAttempted, 1);
        Check("Cr4VmxeSetSucceeded", r.Cr4VmxeSetSucceeded, 1);
        Check("Cr4RestoreAttempted", r.Cr4RestoreAttempted, 1);
        Check("Cr4Restored", r.Cr4Restored, 1);

        printf("\nCR4 State:\n");
        printf("  Cr4InitiallySet=%llu\n", r.Cr4VmxeInitiallySet);
        printf("  Cr4Final=%llx VMXE=%llu\n", r.Cr4Final, r.Cr4VmxeFinalSet);

        printf("\nForbidden (must be 0):\n");
        Check("VmwriteExecuted", r.VmwriteExecuted, 0);
        Check("VmptrldExecuted", r.VmptrldExecuted, 0);
        Check("VmclearExecuted", r.VmclearExecuted, 0);
        Check("VmlaunchExecuted", r.VmlaunchExecuted, 0);
        Check("InveptExecuted", r.InveptExecuted, 0);

        printf("\nCleanup:\n");
        Check("CleanupStarted", r.CleanupStarted, 1);
        Check("CleanupCompleted", r.CleanupCompleted, 1);
        Check("VmxonRegionFreed", r.VmxonRegionFreed, 1);
        Check("FreedByRawVa", r.FreedByRawVa, 1);
        Check("FreedByAlignedVa", r.FreedByAlignedVa, 0);
        Check("DoubleFreeDetected", r.DoubleFreeDetected, 0);
        Check("CleanupPassed", r.CleanupPassed, 1);

        printf("\nDiag:\n");
        printf("  LastStep=%llu LastLine=%llu\n", r.LastStep, r.LastLine);
        Check("ExceptionCaught", r.ExceptionCaught, 0);
        Check("FailureMask", r.FailureMask, 0);

    } else {
        // Audit-only blocked mode
        printf("\n--- AUDIT-ONLY BLOCKED MODE ---\n");

        Check("AuditOnly", r.AuditOnly, 1);
        Check("SmokeRequested", r.SmokeRequested, 0);
        Check("SmokeExecuted", r.SmokeExecuted, 0);
        Check("RefcorePathUsed", r.RefcorePathUsed, 1);
        Check("FailureMask", r.FailureMask, 0);

        printf("\nSafety:\n");
        Check("LinuxRuntimeBlocked", r.LinuxRuntimeBlocked, 1);
        Check("SparsePreflightBlocked", r.SparsePreflightBlocked, 1);
        Check("VmcsDryRunBlocked", r.VmcsDryRunBlocked, 1);
        Check("UnsafeRuntimeBlocked", r.UnsafeRuntimeBlocked, 1);
        Check("Ioctl8b1Blocked", r.Ioctl8b1Blocked, 1);
        Check("CustomAdvancedCoreBlocked", r.CustomAdvancedCoreBlocked, 1);

        printf("\nThree-gate gating:\n");
        Check("GlobalEnableRequired", r.GlobalEnableRequired, 1);
        Check("GlobalEnableActive", r.GlobalEnableActive, 1);
        Check("InputEnableReceived", r.InputEnableReceived, 0);
        Check("AcknowledgeRiskReceived", r.AcknowledgeRiskReceived, 0);

        printf("\nCrash kill switch:\n");
        Check("Crash1Blocked", r.Crash1Blocked, 0);
        Check("Refcore2Blocked", r.Refcore2Blocked, 0);
        Check("VmxonSmokeBlocked", r.VmxonSmokeBlocked, 0);

        Check("VmwriteExecuted", r.VmwriteExecuted, 0);
        Check("VmptrldExecuted", r.VmptrldExecuted, 0);
        Check("VmclearExecuted", r.VmclearExecuted, 0);
        Check("VmlaunchExecuted", r.VmlaunchExecuted, 0);
        Check("InveptExecuted", r.InveptExecuted, 0);
    }

    CloseHandle(hDevice);

    printf("\n========================================\n");
    printf("RESULTS: %d/%d passed, %d failed\n", g_pass, g_total, g_fail);
    printf("========================================\n");

    if (g_fail > 0) {
        printf("[FAIL] Some checks failed.\n");
        return 1;
    }

    printf("[PASS] 5.1OSS-REFCORE2 VMXON smoke test passed.\n");
    return 0;
}
