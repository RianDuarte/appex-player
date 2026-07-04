// test_51oss_refcore2_fix8_first_vmxon_cpu0.cpp
// 5.1OSS-REFCORE2-FIX8: First real VMXON/VMXOFF CPU0 smoke
// Run with --blocked (default) or --enable-first-vmxon-cpu0-once

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"

#define IOCTL_APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0 \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8CA, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_FIX8_MAGIC  0x38525346ULL
#define APPEX_51OSS_FIX8_INPUT_MAGIC     0x3858494EULL

typedef struct _APPEX_51OSS_FIX8_FIRST_VMXON_INPUT {
    UINT64 Magic;
    UINT64 StructSize;
    UINT64 EnableFirstVmxonCpu0Once;
    UINT64 AcknowledgeRisk;
    UINT64 RequireCpu0Only;
} APPEX_51OSS_FIX8_FIRST_VMXON_INPUT;

typedef struct _APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0_RESULT {
    UINT32 Magic; UINT32 StructSize; UINT32 Version; UINT32 AuditOnly;
    UINT64 RuntimeExecuted; UINT64 FirstVmxonCpu0Requested; UINT64 FirstVmxonCpu0Executed;
    UINT64 FailureMask; UINT64 WarningMask;
    UINT64 HardBlockActive; UINT64 AllowPreflightActive; UINT64 AllowVmxonRealActive;
    UINT64 FirstVmxonCpu0GateActive; UINT64 InputEnableReceived; UINT64 AcknowledgeRiskReceived;
    UINT64 RequireCpu0OnlyReceived; UINT64 RealVmxonBlockedByHardGate;
    UINT64 RealVmxonBlockedByAllowGate; UINT64 RealVmxonBlockedByInputGate;
    UINT64 TargetCpu; UINT64 CurrentCpuBeforeAffinity; UINT64 CurrentCpuDuringVmxon;
    UINT64 CurrentCpuDuringVmxoff; UINT64 Cpu0OnlyEnforced; UINT64 SameCpuVmxonVmxoff;
    UINT64 AffinitySetAttempted; UINT64 AffinitySetSucceeded; UINT64 AffinityRestored;
    UINT64 FeatureControlLocked; UINT64 FeatureControlVmxOutsideSmxEnabled;
    UINT64 FeatureControlAllowsVmxOutsideSmx; UINT64 Cr0FixedOk; UINT64 Cr4FixedOk;
    UINT64 PreflightPassed;
    UINT64 VmxBasic; UINT64 VmxRevisionId; UINT64 VmxonRegionAllocated;
    UINT64 VmxonRegionPrepared; UINT64 VmxonRegionValidated;
    UINT64 VmxonRegionRawVaNonZero; UINT64 VmxonRegionAlignedVaNonZero;
    UINT64 VmxonRegionPaNonZero; UINT64 VmxonRegionAligned4K; UINT64 VmxonRegionPaAligned4K;
    UINT64 VmxonRegionRevisionWrittenOk; UINT64 VmxonRegionFreed;
    UINT64 VmxonRegionRawVaUsedForFree; UINT64 VmxonRegionAlignedVaNotFreed;
    UINT64 VmxonRegionLeakDetected; UINT64 VmxonRegionDoubleFreeDetected;
    UINT64 Cr4Original; UINT64 Cr4Target; UINT64 Cr4AfterSet; UINT64 Cr4Final;
    UINT64 Cr4VmxeInitiallySet; UINT64 Cr4VmxeSetAttempted; UINT64 Cr4VmxeSetSucceeded;
    UINT64 Cr4RestoreAttempted; UINT64 Cr4Restored; UINT64 Cr4FinalMatchesOriginal;
    UINT64 Cr4ExceptionCaught;
    UINT64 VmxonAttempted; UINT64 VmxonSucceeded; UINT64 VmxonInstructionError;
    UINT64 VmxonActiveAfterVmxon; UINT64 VmxoffAttempted; UINT64 VmxoffSucceeded;
    UINT64 VmxoffInstructionError; UINT64 VmxonActiveAfterVmxoff; UINT64 VmxonActiveFinal;
    UINT64 VmwriteExecuted; UINT64 VmptrldExecuted; UINT64 VmclearExecuted;
    UINT64 VmlaunchExecuted; UINT64 VmresumeExecuted; UINT64 InveptExecuted;
    UINT64 CleanupStarted; UINT64 CleanupCompleted; UINT64 CleanupAfterFailure;
    UINT64 VmxoffAttemptedDuringCleanup; UINT64 Cr4RestoreDuringCleanup;
    UINT64 RegionFreeDuringCleanup; UINT64 CleanupPassed;
    UINT32 LastStep; UINT32 LastFailureStep; UINT32 ExceptionCaught; UINT32 ExceptionCode;
    UINT64 Ioctl8b1Blocked;
} APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0_RESULT;

static int g_passed = 0, g_failed = 0;
static void check(const char* n, UINT64 a, UINT64 e) {
    if (a == e) { g_passed++; printf("  PASS: %s = %llu\n", n, a); }
    else { g_failed++; printf("  FAIL: %s = %llu (expected %llu)\n", n, a, e); }
}
static void check_nz(const char* n, UINT64 a) {
    if (a != 0) { g_passed++; printf("  PASS: %s = %llu (non-zero)\n", n, a); }
    else { g_failed++; printf("  FAIL: %s = 0\n", n); }
}

int main(int argc, char* argv[])
{
    BOOL enabled = FALSE;
    for (int i = 1; i < argc; i++)
        if (strcmp(argv[i], "--enable-first-vmxon-cpu0-once") == 0) enabled = TRUE;

    printf("=== 5.1OSS-REFCORE2-FIX8 First VMXON CPU0 ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : "BLOCKED");

    HANDLE hDevice = CreateFileW(APPEX_DEVICE, GENERIC_READ|GENERIC_WRITE,
        0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (hDevice == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%lu\n", GetLastError()); return 1; }

    APPEX_51OSS_FIX8_FIRST_VMXON_INPUT inp;
    RtlZeroMemory(&inp, sizeof(inp));
    if (enabled) {
        inp.Magic = APPEX_51OSS_FIX8_INPUT_MAGIC;
        inp.StructSize = sizeof(inp);
        inp.EnableFirstVmxonCpu0Once = 1;
        inp.AcknowledgeRisk = 1;
        inp.RequireCpu0Only = 1;
    }

    unsigned char bigBuf[4096];
    RtlZeroMemory(bigBuf, sizeof(bigBuf));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(hDevice, IOCTL_APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0,
        &inp, enabled ? sizeof(inp) : 0, bigBuf, sizeof(bigBuf), &ret, NULL);
    if (!ok) { printf("FAIL: IOCTL err=%lu\n", GetLastError()); CloseHandle(hDevice); return 1; }

    APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0_RESULT* r = (APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0_RESULT*)bigBuf;

    printf("--- ID ---\n");
    check("Magic", r->Magic, APPEX_51OSS_REFCORE2_FIX8_MAGIC);
    check("StructSz", r->StructSize, ret);
    check("Version", r->Version, 1);

    if (enabled) {
        check("FirstVmxonCpu0Requested", r->FirstVmxonCpu0Requested, 1);
        check("FirstVmxonCpu0Executed", r->FirstVmxonCpu0Executed, 1);
        check("AuditOnly", r->AuditOnly, 0);
        check("RuntimeExecuted", r->RuntimeExecuted, 1);

        printf("\n--- GATES ---\n");
        check("HardBlockActive", r->HardBlockActive, 1);
        check("FirstVmxonCpu0GateActive", r->FirstVmxonCpu0GateActive, 1);
        check("InputEnableReceived", r->InputEnableReceived, 1);
        check("AcknowledgeRiskReceived", r->AcknowledgeRiskReceived, 1);

        printf("\n--- CPU ---\n");
        check("TargetCpu", r->TargetCpu, 0);
        check("CurrentCpuDuringVmxon", r->CurrentCpuDuringVmxon, 0);
        check("CurrentCpuDuringVmxoff", r->CurrentCpuDuringVmxoff, 0);
        check("SameCpuVmxonVmxoff", r->SameCpuVmxonVmxoff, 1);
        check("Cpu0OnlyEnforced", r->Cpu0OnlyEnforced, 1);

        printf("\n--- PREFLIGHT ---\n");
        check("FeatureControlLocked", r->FeatureControlLocked, 1);
        check("Cr0FixedOk", r->Cr0FixedOk, 1);
        check("Cr4FixedOk", r->Cr4FixedOk, 1);
        check("PreflightPassed", r->PreflightPassed, 1);

        printf("\n--- VMXON REGION ---\n");
        check("VmxonRegionAllocated", r->VmxonRegionAllocated, 1);
        check("VmxonRegionPrepared", r->VmxonRegionPrepared, 1);
        check("VmxonRegionValidated", r->VmxonRegionValidated, 1);
        check("VmxonRegionAligned4K", r->VmxonRegionAligned4K, 1);
        check("VmxonRegionPaAligned4K", r->VmxonRegionPaAligned4K, 1);
        check("VmxonRegionRevisionWrittenOk", r->VmxonRegionRevisionWrittenOk, 1);

        printf("\n--- CR4 ---\n");
        check("Cr4VmxeSetAttempted", r->Cr4VmxeSetAttempted, 1);
        check("Cr4VmxeSetSucceeded", r->Cr4VmxeSetSucceeded, 1);
        check("Cr4RestoreAttempted", r->Cr4RestoreAttempted, 1);
        check("Cr4Restored", r->Cr4Restored, 1);
        check("Cr4FinalMatchesOriginal", r->Cr4FinalMatchesOriginal, 1);
        check("Cr4ExceptionCaught", r->Cr4ExceptionCaught, 0);

        printf("\n--- VMXON/VMXOFF ---\n");
        check("VmxonAttempted", r->VmxonAttempted, 1);
        check("VmxonSucceeded", r->VmxonSucceeded, 1);
        check("VmxonActiveAfterVmxon", r->VmxonActiveAfterVmxon, 1);
        check("VmxoffAttempted", r->VmxoffAttempted, 1);
        check("VmxoffSucceeded", r->VmxoffSucceeded, 1);
        check("VmxonActiveAfterVmxoff", r->VmxonActiveAfterVmxoff, 0);
        check("VmxonActiveFinal", r->VmxonActiveFinal, 0);
        check("VmxonInstructionError", r->VmxonInstructionError, 0);
        check("VmxoffInstructionError", r->VmxoffInstructionError, 0);

        printf("\n--- FORBIDDEN ---\n");
        check("VmwriteExecuted", r->VmwriteExecuted, 0);
        check("VmptrldExecuted", r->VmptrldExecuted, 0);
        check("VmclearExecuted", r->VmclearExecuted, 0);
        check("VmlaunchExecuted", r->VmlaunchExecuted, 0);
        check("VmresumeExecuted", r->VmresumeExecuted, 0);
        check("InveptExecuted", r->InveptExecuted, 0);

        printf("\n--- CLEANUP ---\n");
        check("CleanupStarted", r->CleanupStarted, 1);
        check("CleanupCompleted", r->CleanupCompleted, 1);
        check("VmxonRegionFreed", r->VmxonRegionFreed, 1);
        check("CleanupPassed", r->CleanupPassed, 1);
        check("VmxonRegionRawVaUsedForFree", r->VmxonRegionRawVaUsedForFree, 1);
        check("VmxonRegionAlignedVaNotFreed", r->VmxonRegionAlignedVaNotFreed, 1);
        check("VmxonRegionLeakDetected", r->VmxonRegionLeakDetected, 0);
        check("VmxonRegionDoubleFreeDetected", r->VmxonRegionDoubleFreeDetected, 0);

        printf("\n--- SAFETY ---\n");
        check("Ioctl8b1Blocked", r->Ioctl8b1Blocked, 1);
        check("FailureMask", r->FailureMask, 0);
    } else {
        check("FirstVmxonCpu0Requested", r->FirstVmxonCpu0Requested, 0);
        check("FirstVmxonCpu0Executed", r->FirstVmxonCpu0Executed, 0);
        check("VmxonAttempted", r->VmxonAttempted, 0);
        check("VmxoffAttempted", r->VmxoffAttempted, 0);
        check("FailureMask", r->FailureMask, 0);
    }

    printf("\n=== SUMMARY ===\nPassed: %d  Failed: %d\n", g_passed, g_failed);
    CloseHandle(hDevice);
    if (g_failed > 0) { printf("\nRESULT: FAIL\n"); return 1; }
    printf("\nRESULT: PASS\n");
    return 0;
}

