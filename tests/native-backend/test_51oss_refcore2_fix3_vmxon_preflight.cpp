// test_51oss_refcore2_fix3_vmxon_preflight.cpp
// 5.1OSS-REFCORE2-FIX3: VMXON preflight + hard gate contract (audit-only)
// Validates environment without executing any VMX instructions.

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"

#define IOCTL_APPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8C5, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_FIX3_MAGIC  0x33525346ULL
#define APPEX_51OSS_REFCORE2_FIX3_VERSION 1

typedef struct _APPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT_RESULT {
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
    UINT64 InputEnableRequired;
    UINT64 InputEnableReceived;
    UINT64 AcknowledgeRiskRequired;
    UINT64 AcknowledgeRiskReceived;
    UINT64 PreflightPassed;
    UINT64 RealExecutionBlockedByHardGate;
    UINT64 RealExecutionBlockedByGlobalGate;
    UINT64 RealExecutionBlockedByInputGate;

    UINT64 CurrentIrql;
    UINT64 CurrentIrqlOk;
    UINT64 CurrentProcessor;
    UINT64 ActiveProcessorCount;
    UINT64 PerCpuPlanAvailable;
    UINT64 SameCpuRequirementEnforced;
    UINT64 DpcBroadcastPlanAvailable;
    UINT64 AffinityFallbackPlanAvailable;

    UINT64 CpuidVmxSupported;
    UINT64 HypervisorPresent;
    UINT64 HyperVConflictDetected;
    UINT64 FeatureControlMsr;
    UINT64 FeatureControlLocked;
    UINT64 FeatureControlVmxInsideSmxEnabled;
    UINT64 FeatureControlVmxOutsideSmxEnabled;
    UINT64 FeatureControlBitMappingOk;
    UINT64 FeatureControlAllowsVmxOutsideSmx;
    UINT64 VmxBasic;
    UINT64 VmxRevisionId;

    UINT64 Cr0Raw;
    UINT64 Cr0Adjusted;
    UINT64 Cr0FixedOk;
    UINT64 Cr4Raw;
    UINT64 Cr4Adjusted;
    UINT64 Cr4FixedOk;
    UINT64 Cr4VmxeInitiallySet;
    UINT64 Cr4VmxeWouldBeSet;
    UINT64 Cr4RestorePlanOk;

    UINT64 VmxonRegionWouldAllocate;
    UINT64 VmxonRegionPerCpuRequired;
    UINT64 VmxonRegionAlignmentPlanOk;
    UINT64 VmxonRevisionPlanOk;
    UINT64 VmxonPaPlanOk;
    UINT64 VmxonFreeRawVaPlanOk;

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
} APPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT_RESULT;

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

static void check_mask(const char* name, UINT64 actual, UINT64 expected)
{
    if ((actual & expected) == expected) {
        printf("  PASS: %s has bit(s) 0x%llX set\n", name, expected);
        g_passed++;
    } else {
        printf("  FAIL: %s = 0x%llX (expected bit(s) 0x%llX)\n", name, actual, expected);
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

    APPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT_RESULT result;
    DWORD bytesReturned = 0;
    BOOL success = DeviceIoControl(hDevice,
        IOCTL_APPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT,
        NULL, 0,
        &result, sizeof(result),
        &bytesReturned, NULL);

    if (!success) {
        printf("FAIL: DeviceIoControl failed (error %lu)\n", GetLastError());
        CloseHandle(hDevice);
        return 1;
    }

    printf("=== 5.1OSS-REFCORE2-FIX3 VMXON Preflight ===\n\n");

    printf("--- Identification ---\n");
    check("Magic", result.Magic, APPEX_51OSS_REFCORE2_FIX3_MAGIC);
    check("StructSize", result.StructSize, sizeof(result));
    check("Version", result.Version, APPEX_51OSS_REFCORE2_FIX3_VERSION);

    printf("\n--- Audit Mode ---\n");
    check("AuditOnly", result.AuditOnly, 1);
    check("RuntimeExecuted", result.RuntimeExecuted, 0);
    check("VmxonExecuted", result.VmxonExecuted, 0);
    check("VmxoffExecuted", result.VmxoffExecuted, 0);

    printf("\n--- Hard Gate Contract ---\n");
    check("HardBlockActive", result.HardBlockActive, 1);
    check("AllowPreflightActive", result.AllowPreflightActive, 1);
    check("AllowVmxonRealActive", result.AllowVmxonRealActive, 0);
    check("InputEnableRequired", result.InputEnableRequired, 1);
    check("InputEnableReceived", result.InputEnableReceived, 0);
    check("AcknowledgeRiskRequired", result.AcknowledgeRiskRequired, 1);
    check("AcknowledgeRiskReceived", result.AcknowledgeRiskReceived, 0);
    check("RealExecutionBlockedByHardGate", result.RealExecutionBlockedByHardGate, 1);
    check("RealExecutionBlockedByInputGate", result.RealExecutionBlockedByInputGate, 1);
    // PreflightPassed=0 when HardBlockActive=1 (expected at this phase)
    check("PreflightPassed (HardBlock)", result.PreflightPassed, 0);

    printf("\n--- CPU / IRQL ---\n");
    check("CurrentIrqlOk", result.CurrentIrqlOk, 1);
    check("PerCpuPlanAvailable", result.PerCpuPlanAvailable, 1);
    check("SameCpuRequirementEnforced", result.SameCpuRequirementEnforced, 1);
    check("DpcBroadcastPlanAvailable", result.DpcBroadcastPlanAvailable, 1);
    check("AffinityFallbackPlanAvailable", result.AffinityFallbackPlanAvailable, 1);

    printf("\n--- VMX Support ---\n");
    check("CpuidVmxSupported", result.CpuidVmxSupported, 1);

    printf("\n--- Feature Control ---\n");
    check("FeatureControlLocked", result.FeatureControlLocked, 1);
    check("FeatureControlBitMappingOk", result.FeatureControlBitMappingOk, 1);
    printf("    INFO: FeatureControlMsr = 0x%llX\n", result.FeatureControlMsr);
    printf("    INFO: FeatureControlVmxInsideSmxEnabled = %llu\n", result.FeatureControlVmxInsideSmxEnabled);
    printf("    INFO: FeatureControlVmxOutsideSmxEnabled = %llu\n", result.FeatureControlVmxOutsideSmxEnabled);
    printf("    INFO: FeatureControlAllowsVmxOutsideSmx = %llu\n", result.FeatureControlAllowsVmxOutsideSmx);
    // For MSR=0x5: locked=1, inside=0, outside=1, allows=1
    // For other MSR values: report actual value
    if (result.FeatureControlMsr == 5) {
        check("InsideSmx(bit1)==0", result.FeatureControlVmxInsideSmxEnabled, 0);
        check("OutsideSmx(bit2)==1", result.FeatureControlVmxOutsideSmxEnabled, 1);
        check("AllowsVmxOutsideSmx", result.FeatureControlAllowsVmxOutsideSmx, 1);
    }

    printf("\n--- CR State ---\n");
    check("Cr0FixedOk", result.Cr0FixedOk, 1);
    check("Cr4FixedOk", result.Cr4FixedOk, 1);
    check("Cr4RestorePlanOk", result.Cr4RestorePlanOk, 1);

    printf("\n--- VMXON Region Plan ---\n");
    check("VmxonRegionPerCpuRequired", result.VmxonRegionPerCpuRequired, 1);
    check("VmxonRegionAlignmentPlanOk", result.VmxonRegionAlignmentPlanOk, 1);
    check("VmxonRevisionPlanOk", result.VmxonRevisionPlanOk, 1);
    check("VmxonPaPlanOk", result.VmxonPaPlanOk, 1);
    check("VmxonFreeRawVaPlanOk", result.VmxonFreeRawVaPlanOk, 1);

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
    check("AdvancedCustomCoreBlocked", result.AdvancedCustomCoreBlocked, 1);

    printf("\n--- Summary ---\n");
    printf("Passed: %d\n", g_passed);
    printf("Failed: %d\n", g_failed);

    CloseHandle(hDevice);

    if (g_failed > 0) {
        printf("\nRESULT: FAIL\n");
        return 1;
    }
    printf("\nRESULT: PASS (5.1OSS-REFCORE2-FIX3 preflight OK)\n");
    return 0;
}
