#include <windows.h>
#include <winioctl.h>
#include <stdio.h>
#include <string.h>

#pragma comment(lib, "advapi32.lib")

#define APPEX_DEVICE_PATH L"\\\\.\\AppexHyper"

#define CTL_CODE(DeviceType, Function, Method, Access) \
    (((DeviceType) << 16) | ((Access) << 14) | ((Function) << 2) | (Method))

#define IOCTL_APPEX_51OSS_REFCORE2_VMXON_SMOKE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8C3, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_MAGIC  0x324F5353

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

    // 5.1OSS-REFCORE2-FIX3: Hard gate overrides all other gates
    UINT64  HardBlockActive;

    UINT64  VmxonSmokeBlocked;
    UINT64  VmxonRegionAllocationBlocked;
    UINT64  Cr4VmxeSetBlocked;

    // 5.1OSS-REFCORE2-FIX1: Three-gate gating fields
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

static int g_total = 0, g_pass = 0, g_fail = 0;

static void Check(const char* name, UINT64 val, UINT64 expected)
{
    g_total++;
    if (val == expected) { g_pass++; printf("  [PASS] %s = %llu\n", name, val); }
    else { g_fail++; printf("  [FAIL] %s = %llu (expected %llu)\n", name, val, expected); }
}

int main()
{
    HANDLE hDevice;
    DWORD bytesReturned;
    BOOL success;
    APPEX_51OSS_REFCORE2_INPUT input;
    APPEX_51OSS_REFCORE2_VMXON_SMOKE_RESULT r;

    printf("========================================\n");
    printf("APPEXHyper 5.1OSS-FIX1 Thin Dispatch Test\n");
    printf("========================================\n\n");

    hDevice = CreateFileW(APPEX_DEVICE_PATH,
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, 0, NULL);

    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("[ERROR] Open device failed. Error=%lu\n", GetLastError());
        return 1;
    }

    // Test 1: Audit-only (no smoke enabled — should work without BSOD)
    printf("[Test 1] Audit-only IOCTL 0x8C3 (no smoke)\n");
    {
        RtlZeroMemory(&input, sizeof(input));
        input.Magic = APPEX_51OSS_REFCORE2_MAGIC;
        input.StructSize = sizeof(input);
        input.Version = 1;
        input.EnableSmoke = 0;
        input.AcknowledgeRisk = 0;

        RtlZeroMemory(&r, sizeof(r));
        success = DeviceIoControl(hDevice,
            IOCTL_APPEX_51OSS_REFCORE2_VMXON_SMOKE,
            &input, sizeof(input),
            &r, sizeof(r),
            &bytesReturned, NULL);

        if (!success) {
            printf("[FAIL] DeviceIoControl failed. Error=%lu\n", GetLastError());
            g_fail++; g_total++;
            CloseHandle(hDevice);
            return 1;
        }

        printf("  Header:\n");
        Check("Magic", r.Magic, APPEX_51OSS_REFCORE2_MAGIC);
        Check("StructSize", r.StructSize, sizeof(r));
        Check("bytesReturned == sizeof(r)", bytesReturned, sizeof(r));

        printf("  Crash kill switch fields:\n");
        Check("Crash1Blocked", r.Crash1Blocked, 0);
        Check("Refcore2Blocked", r.Refcore2Blocked, 0);
        Check("HardBlockActive", r.HardBlockActive, 1);
        // VmxonSmokeBlocked reflects Gates 1&2 only. Gate 3 (input flags)
        // is the active block here, reflected by SmokeExecuted=0 / AuditOnly=1.
        Check("VmxonSmokeBlocked", r.VmxonSmokeBlocked, 1);
        Check("VmxonRegionAllocationBlocked", r.VmxonRegionAllocationBlocked, 1);
        Check("Cr4VmxeSetBlocked", r.Cr4VmxeSetBlocked, 1);

        printf("  FIX1 gating fields:\n");
        Check("GlobalEnableRequired", r.GlobalEnableRequired, 1);
        Check("GlobalEnableActive", r.GlobalEnableActive, 1);
        Check("InputEnableReceived", r.InputEnableReceived, 0);
        Check("AcknowledgeRiskReceived", r.AcknowledgeRiskReceived, 0);

        printf("  No VMX instructions executed:\n");
        Check("AuditOnly", r.AuditOnly, 1);
        Check("SmokeExecuted", r.SmokeExecuted, 0);
        Check("SmokeRequested", r.SmokeRequested, 0);
        Check("VmxonAttempted", r.VmxonAttempted, 0);
        Check("VmxonSucceeded", r.VmxonSucceeded, 0);
        Check("VmxoffAttempted", r.VmxoffAttempted, 0);
        Check("VmxoffSucceeded", r.VmxoffSucceeded, 0);
        Check("VmwriteExecuted", r.VmwriteExecuted, 0);
        Check("VmptrldExecuted", r.VmptrldExecuted, 0);
        Check("VmclearExecuted", r.VmclearExecuted, 0);
        Check("VmlaunchExecuted", r.VmlaunchExecuted, 0);
        Check("InveptExecuted", r.InveptExecuted, 0);
        Check("Cr4VmxeSetAttempted", r.Cr4VmxeSetAttempted, 0);
        Check("VmxonRegionAllocated", r.VmxonRegionAllocated, 0);
        Check("FailureMask", r.FailureMask, 0);
        Check("ExceptionCaught", r.ExceptionCaught, 0);

        printf("  No BSOD observed — system stable.\n\n");
    }

    // Test 2: Verify driver still RUNNING after the IOCTL
    printf("[Test 2] Driver still responsive after 0x8C3\n");
    {
        RtlZeroMemory(&input, sizeof(input));
        input.Magic = APPEX_51OSS_REFCORE2_MAGIC;
        input.StructSize = sizeof(input);
        input.Version = 1;
        input.EnableSmoke = 0;
        input.AcknowledgeRisk = 0;

        RtlZeroMemory(&r, sizeof(r));
        success = DeviceIoControl(hDevice,
            IOCTL_APPEX_51OSS_REFCORE2_VMXON_SMOKE,
            &input, sizeof(input),
            &r, sizeof(r),
            &bytesReturned, NULL);

        if (!success) {
            printf("[FAIL] Second IOCTL failed — driver may be unstable. Error=%lu\n", GetLastError());
            g_fail++; g_total++;
        } else {
            Check("SecondCall_Crash1Blocked", r.Crash1Blocked, 0);
            Check("SecondCall_ExceptionCaught", r.ExceptionCaught, 0);
        }
        printf("\n");
    }

    CloseHandle(hDevice);

    printf("========================================\n");
    printf("RESULTS: %d/%d passed, %d failed\n", g_pass, g_total, g_fail);
    printf("========================================\n");

    if (g_fail > 0) {
        printf("[FAIL] 5.1OSS-FIX1 thin dispatch test FAILED.\n");
        return 1;
    }
    printf("[PASS] 5.1OSS-FIX1 thin dispatch test PASSED.\n");
    printf("  Crash kill switch: active\n");
    printf("  VMX instructions:  none executed\n");
    printf("  System stable:     yes (no BSOD)\n");
    return 0;
}
