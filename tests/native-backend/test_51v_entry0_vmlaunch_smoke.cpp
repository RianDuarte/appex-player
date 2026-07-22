// test_51v_entry0_vmlaunch_smoke.cpp
// 5.1V-ENTRY0: first controlled VMLAUNCH smoke, CPU0 only.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51V_ENTRY0_VMLAUNCH_SMOKE CTL_CODE(FILE_DEVICE_UNKNOWN,0x8D2,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51V_ENTRY0_MAGIC 0x56304551
#define APPEX_51V_STATUS_BLOCKED 0
#define APPEX_51V_STATUS_PASS 1
#define APPEX_51V_STATUS_AUDIT_ONLY 3
#define APPEX_51V_EXIT_REASON_HLT 12
#define APPEX_51V_GUEST_MODE_PROTECTED 1

typedef struct _APPEX_51V_ENTRY0_INPUT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 EnableVmlaunchSmokeOnce;
    UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only;
    UINT32 RequireGuestReady;
    UINT32 RequireHltExit;
    UINT32 RequireNoVmresume;
    UINT32 RequireNoLinux;
    UINT32 RequireNoAndroid;
    UINT32 RequireCleanup;
    UINT32 Reserved;
} APPEX_51V_ENTRY0_INPUT;

typedef struct _APPEX_51V_ENTRY0_RESULT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 StatusCode;
    UINT32 Version;
    UINT32 CpuCount;
    UINT32 TargetCpu;
    UINT32 TargetCpuCount;
    UINT32 EnteredCount;
    UINT32 CompletedCount;
    UINT32 BlockedByGate;
    UINT32 InvalidInput;
    UINT32 GateAllowed;
    UINT32 AuditOnlyMode;
    UINT32 VmlaunchBlockedByForensics;
    UINT32 AuditOnlyVmcsCapturedCount;
    UINT32 AuditOnlyNoVmlaunch;
    UINT32 HostRipValid;
    UINT32 HostRspValid;
    UINT32 HostRspAlignmentValid;
    UINT32 HostStackNonPaged;
    UINT32 VmexitStubPresent;
    UINT32 VmexitStubStateRestorePlanned;
    UINT32 VmexitStubStateRestoreValid;
    UINT32 Cr8SaveRestoreAudited;
    UINT32 RflagsSaveRestoreAudited;
    UINT32 NoPageableCallInExitPath;
    UINT32 NoCBeforeStateRestore;
    UINT32 NoPageableBufferAtHighIrql;
    UINT32 SavedCr8AddressValid;
    UINT32 SavedRflagsAddressValid;
    UINT32 OrigRspAddressValid;
    UINT32 ContRipAddressValid;
    UINT32 VmexitStubNoCBeforeRestore;
    UINT32 VmexitStubUsesJmpNotRet;
    UINT32 CompletionIrqlAuditAvailable;
    UINT32 CompletionIrqlValid;
    UINT32 CompletionIrqlSafeForIoComplete;
    UINT32 GateFinalExpectedZero;
    UINT32 CompletionIrql;
    UINT32 ReservedFix2;
    UINT64 EnteredMask;
    UINT64 CompletedMask;
    UINT64 TargetCpuMask;
    UINT32 TargetCpuModeReceived;
    UINT32 RequestedGuestModeReceived;
    UINT32 SelectedGuestMode;
    UINT32 GuestModeDecisionValid;
    UINT32 VmxonAttemptedCount;
    UINT32 VmxonSucceededCount;
    UINT32 VmclearSucceededCount;
    UINT32 VmptrldSucceededCount;
    UINT32 GuestCodeAllocatedCount;
    UINT32 GuestCodePreparedCount;
    UINT32 GuestCodeFreedCount;
    UINT32 GuestStackAllocatedCount;
    UINT32 GuestStackPreparedCount;
    UINT32 GuestStackFreedCount;
    UINT32 GuestGdtAllocatedCount;
    UINT32 GuestGdtPreparedCount;
    UINT32 GuestGdtFreedCount;
    UINT32 GuestIdtAllocatedCount;
    UINT32 GuestIdtPreparedCount;
    UINT32 GuestIdtFreedCount;
    UINT32 GuestTssAllocatedCount;
    UINT32 GuestTssPreparedCount;
    UINT32 GuestTssFreedCount;
    UINT32 GuestPagingAllocatedCount;
    UINT32 GuestPagingPreparedCount;
    UINT32 GuestPagingFreedCount;
    UINT32 HostExitStackAllocatedCount;
    UINT32 HostExitStackPreparedCount;
    UINT32 HostExitStackFreedCount;
    UINT32 HostExitRipValidCount;
    UINT32 HostExitRspValidCount;
    UINT32 GuestCr0ValidCount;
    UINT32 GuestCr3ValidCount;
    UINT32 GuestCr4ValidCount;
    UINT32 GuestEferValidCount;
    UINT32 GuestPagingIdentityMapValidCount;
    UINT32 GuestRipMappedCount;
    UINT32 GuestRspMappedCount;
    UINT32 GuestTablesMappedCount;
    UINT32 GuestRipValidCount;
    UINT32 GuestRspValidCount;
    UINT32 GuestGdtrValidCount;
    UINT32 GuestIdtrValidCount;
    UINT32 GuestTrValidCount;
    UINT32 VmcsSetupSucceededCount;
    UINT32 VmcsReadbackSucceededCount;
    UINT32 EntryPreflightSucceededCount;
    UINT32 ReadyForFirstVmlaunchSmokeCount;
    UINT32 VmlaunchAttemptedCount;
    UINT32 VmlaunchSucceededCount;
    UINT32 GuestEnteredCount;
    UINT32 VmexitObservedCount;
    UINT32 HltExitObservedCount;
    UINT32 UnexpectedExitObservedCount;
    UINT32 VmresumeAttemptedCount;
    UINT32 VmresumeSucceededCount;
    UINT32 VmxoffSucceededCount;
    UINT32 Cr4SetSucceededCount;
    UINT32 Cr4RestoredCount;
    UINT32 CleanupSucceededCount;
    UINT32 SharedMemoryCaptured;
    UINT32 SharedMemoryValid;
    UINT64 ExitReason;
    UINT64 ExitQualification;
    UINT64 GuestRipOnExit;
    UINT64 GuestRspOnExit;
    UINT64 GuestRflagsOnExit;
    UINT64 VmxInstructionError;
    UINT64 SharedMemoryMagic;
    UINT64 SharedMemoryVersion;
    UINT64 SharedMemorySequence;
    UINT64 SharedMemoryGuestState;
    UINT64 SharedMemoryVaCaptured;
    UINT64 SharedMemoryPaCaptured;
    UINT32 SharedMemoryPreparedBeforeCleanup;
    UINT32 SharedMemoryReservedFix4;
    UINT64 PinControls;
    UINT64 ProcControls;
    UINT64 SecondaryProcControls;
    UINT64 ExitControls;
    UINT64 EntryControls;
    UINT64 HostCr0;
    UINT64 HostCr3;
    UINT64 HostCr4;
    UINT64 VmcsHostRip;
    UINT64 VmcsHostRsp;
    UINT64 VmcsGuestRip;
    UINT64 VmcsGuestRsp;
    UINT64 GuestCr0;
    UINT64 GuestCr3;
    UINT64 GuestCr4;
    UINT64 GuestEfer;
    UINT64 GuestRipPa;
    UINT64 GuestRspPa;
    UINT64 GuestPagingRootPa;
    UINT64 GuestCodeVa;
    UINT64 GuestCodePa;
    UINT64 GuestStackVa;
    UINT64 GuestStackPa;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 GuestGdtPa;
    UINT64 GuestIdtPa;
    UINT64 GuestTssPa;
    UINT64 HostExitRip;
    UINT64 HostExitRsp;
    UINT64 FailureMask;
    UINT64 ValidationFailureMask;
    UINT64 CleanupFailureMask;
    UINT64 FirstFailureStep;
    UINT64 FirstFailureStatus;
    UINT64 FirstFailureCpu;
    UINT64 FirstVmInstructionError;
} APPEX_51V_ENTRY0_RESULT;

static int passCount = 0;
static int failCount = 0;

static void check_eq64(const char* name, unsigned long long actual, unsigned long long expected)
{
    if (actual == expected) {
        ++passCount;
        printf("  PASS: %s = 0x%llX\n", name, actual);
    } else {
        ++failCount;
        printf("  FAIL: %s = 0x%llX expected 0x%llX\n", name, actual, expected);
    }
}

static void check_nonzero(const char* name, unsigned long long actual)
{
    if (actual != 0) {
        ++passCount;
        printf("  PASS: %s = 0x%llX\n", name, actual);
    } else {
        ++failCount;
        printf("  FAIL: %s = 0\n", name);
    }
}

static void check_true(const char* name, bool value)
{
    if (value) {
        ++passCount;
        printf("  PASS: %s\n", name);
    } else {
        ++failCount;
        printf("  FAIL: %s\n", name);
    }
}

static void print_detail(const APPEX_51V_ENTRY0_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("CpuCount=%u TargetCpu=%u TargetCpuCount=%u Entered=%u Completed=%u\n",
           r.CpuCount, r.TargetCpu, r.TargetCpuCount, r.EnteredCount, r.CompletedCount);
    printf("EnteredMask=0x%llX CompletedMask=0x%llX TargetMask=0x%llX GateAllowed=%u\n",
           r.EnteredMask, r.CompletedMask, r.TargetCpuMask, r.GateAllowed);
    printf("AuditOnly=%u BlockedByForensics=%u VmcsCaptured=%u NoVmlaunch=%u\n",
           r.AuditOnlyMode, r.VmlaunchBlockedByForensics,
           r.AuditOnlyVmcsCapturedCount, r.AuditOnlyNoVmlaunch);
    printf("VMXON=%u/%u VMCLEAR=%u VMPTRLD=%u VMLAUNCH=%u/%u GuestEntered=%u\n",
           r.VmxonAttemptedCount, r.VmxonSucceededCount, r.VmclearSucceededCount,
           r.VmptrldSucceededCount, r.VmlaunchAttemptedCount,
           r.VmlaunchSucceededCount, r.GuestEnteredCount);
    printf("VMEXIT=%u HLT=%u UnexpectedExit=%u VMRESUME=%u/%u\n",
           r.VmexitObservedCount, r.HltExitObservedCount, r.UnexpectedExitObservedCount,
           r.VmresumeAttemptedCount, r.VmresumeSucceededCount);
    printf("ExitReason=0x%llX ExitQualification=0x%llX\n",
           r.ExitReason, r.ExitQualification);
    printf("GuestOnExit RIP=0x%llX RSP=0x%llX RFLAGS=0x%llX\n",
           r.GuestRipOnExit, r.GuestRspOnExit, r.GuestRflagsOnExit);
    printf("Guest CR0=0x%llX CR3=0x%llX CR4=0x%llX EFER=0x%llX\n",
           r.GuestCr0, r.GuestCr3, r.GuestCr4, r.GuestEfer);
    printf("GuestCode PA=0x%llX GuestRip=0x%llX GuestStack PA=0x%llX GuestRsp=0x%llX\n",
           r.GuestCodePa, r.GuestRip, r.GuestStackPa, r.GuestRsp);
    printf("PagingRoot=0x%llX GDT=0x%llX IDT=0x%llX TSS=0x%llX HostExit RIP=0x%llX RSP=0x%llX\n",
           r.GuestPagingRootPa, r.GuestGdtPa, r.GuestIdtPa, r.GuestTssPa,
           r.HostExitRip, r.HostExitRsp);
    printf("Controls pin=0x%llX proc=0x%llX secondary=0x%llX exit=0x%llX entry=0x%llX\n",
           r.PinControls, r.ProcControls, r.SecondaryProcControls,
           r.ExitControls, r.EntryControls);
    printf("Audit host/rsp: HostRipValid=%u HostRspValid=%u Align=%u NonPaged=%u Stub=%u Restore=%u/%u CR8=%u RFLAGS=%u NoPageable=%u NoCBeforeRestore=%u NoPageableBuffer=%u\n",
           r.HostRipValid, r.HostRspValid, r.HostRspAlignmentValid,
           r.HostStackNonPaged, r.VmexitStubPresent,
           r.VmexitStubStateRestorePlanned, r.VmexitStubStateRestoreValid,
           r.Cr8SaveRestoreAudited, r.RflagsSaveRestoreAudited,
           r.NoPageableCallInExitPath, r.NoCBeforeStateRestore,
           r.NoPageableBufferAtHighIrql);
    printf("Fix2 audit: SavedCr8Addr=%u SavedRflagsAddr=%u OrigRspAddr=%u ContRipAddr=%u JmpNotRet=%u CompletionIrql=%u Valid=%u Safe=%u GateZero=%u\n",
           r.SavedCr8AddressValid, r.SavedRflagsAddressValid,
           r.OrigRspAddressValid, r.ContRipAddressValid,
           r.VmexitStubUsesJmpNotRet, r.CompletionIrql,
           r.CompletionIrqlValid, r.CompletionIrqlSafeForIoComplete,
           r.GateFinalExpectedZero);
    printf("FailureMask=0x%llX ValidationFailureMask=0x%llX CleanupFailureMask=0x%llX\n",
           r.FailureMask, r.ValidationFailureMask, r.CleanupFailureMask);
    printf("FirstFailureCpu=%llu Step=%llu Status=0x%llX VmxInstructionError=0x%llX FirstVmInstructionError=0x%llX\n",
           r.FirstFailureCpu, r.FirstFailureStep, r.FirstFailureStatus,
           r.VmxInstructionError, r.FirstVmInstructionError);
}

int main(int argc, char* argv[])
{
    bool enabled = false;
    bool auditOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--enable-vmlaunch-smoke-once") == 0) enabled = true;
        if (strcmp(argv[i], "--audit-only") == 0) auditOnly = true;
        if (strcmp(argv[i], "--blocked") == 0) { enabled = false; auditOnly = false; }
    }

    printf("=== 5.1V-ENTRY0 First Controlled VMLAUNCH Smoke ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : (auditOnly ? "AUDIT-ONLY" : "BLOCKED"));

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_51V_ENTRY0_INPUT in;
    memset(&in, 0, sizeof(in));
    if (enabled || auditOnly) {
        in.Magic = APPEX_51V_ENTRY0_MAGIC;
        in.StructSize = sizeof(in);
        in.EnableVmlaunchSmokeOnce = 1;
        in.AcknowledgeRisk = 1;
        in.RequireCpu0Only = 1;
        in.RequireGuestReady = 1;
        in.RequireHltExit = 1;
        in.RequireNoVmresume = 1;
        in.RequireNoLinux = 1;
        in.RequireNoAndroid = 1;
        in.RequireCleanup = 1;
    }

    APPEX_51V_ENTRY0_RESULT r;
    memset(&r, 0, sizeof(r));
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_51V_ENTRY0_VMLAUNCH_SMOKE,
                              (enabled || auditOnly) ? &in : NULL,
                              (enabled || auditOnly) ? sizeof(in) : 0,
                              &r, sizeof(r), &returned, NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_51V_ENTRY0_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Version", r.Version, 1);
    check_eq64("Returned", returned, sizeof(r));

    if (!enabled && !auditOnly) {
        check_eq64("StatusCode", r.StatusCode, APPEX_51V_STATUS_BLOCKED);
        check_nonzero("BlockedByGateOrInvalidInput", r.BlockedByGate || r.InvalidInput);
        check_eq64("VmxonAttemptedCount", r.VmxonAttemptedCount, 0);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 0);
        check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
        check_eq64("FailureMask", r.FailureMask, 0);
        check_eq64("CompletionIrqlAuditAvailable", r.CompletionIrqlAuditAvailable, 1);
        check_eq64("CompletionIrqlValid", r.CompletionIrqlValid, 1);
        check_eq64("CompletionIrqlSafeForIoComplete", r.CompletionIrqlSafeForIoComplete, 1);
        check_true("CompletionIrql <= DISPATCH_LEVEL", r.CompletionIrql <= 2);
        check_eq64("GateFinalExpectedZero", r.GateFinalExpectedZero, 1);
        printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
        return failCount ? 1 : 0;
    }

    if (auditOnly) {
        check_eq64("GateAllowed", r.GateAllowed, 0);
        check_eq64("BlockedByGate", r.BlockedByGate, 1);
        check_eq64("StatusCode", r.StatusCode, APPEX_51V_STATUS_AUDIT_ONLY);
        check_eq64("AuditOnlyMode", r.AuditOnlyMode, 1);
        check_eq64("VmlaunchBlockedByForensics", r.VmlaunchBlockedByForensics, 1);
        check_eq64("AuditOnlyVmcsCapturedCount", r.AuditOnlyVmcsCapturedCount, 1);
        check_eq64("AuditOnlyNoVmlaunch", r.AuditOnlyNoVmlaunch, 1);
        check_eq64("TargetCpu", r.TargetCpu, 0);
        check_eq64("TargetCpuCount", r.TargetCpuCount, 1);
        check_eq64("EnteredCount", r.EnteredCount, 1);
        check_eq64("CompletedCount", r.CompletedCount, 1);
        check_eq64("TargetCpuMask", r.TargetCpuMask, 1);
        check_eq64("EnteredMask", r.EnteredMask, r.TargetCpuMask);
        check_eq64("CompletedMask", r.CompletedMask, r.TargetCpuMask);

        check_eq64("SelectedGuestMode", r.SelectedGuestMode, APPEX_51V_GUEST_MODE_PROTECTED);
        check_eq64("GuestModeDecisionValid", r.GuestModeDecisionValid, 1);
        check_eq64("VmxonAttemptedCount", r.VmxonAttemptedCount, 1);
        check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, 1);
        check_eq64("VmclearSucceededCount", r.VmclearSucceededCount, 1);
        check_eq64("VmptrldSucceededCount", r.VmptrldSucceededCount, 1);

        check_eq64("HostExitStackPreparedCount", r.HostExitStackPreparedCount, 1);
        check_eq64("HostExitRipValidCount", r.HostExitRipValidCount, 1);
        check_eq64("HostExitRspValidCount", r.HostExitRspValidCount, 1);
        check_eq64("HostRipValid", r.HostRipValid, 1);
        check_eq64("HostRspValid", r.HostRspValid, 1);
        check_eq64("HostRspAlignmentValid", r.HostRspAlignmentValid, 1);
        check_eq64("HostStackNonPaged", r.HostStackNonPaged, 1);
        check_eq64("VmexitStubPresent", r.VmexitStubPresent, 1);
        check_eq64("VmexitStubStateRestorePlanned", r.VmexitStubStateRestorePlanned, 1);
        check_eq64("VmexitStubStateRestoreValid", r.VmexitStubStateRestoreValid, 1);
        check_eq64("Cr8SaveRestoreAudited", r.Cr8SaveRestoreAudited, 1);
        check_eq64("RflagsSaveRestoreAudited", r.RflagsSaveRestoreAudited, 1);
        check_eq64("NoPageableCallInExitPath", r.NoPageableCallInExitPath, 1);
        check_eq64("NoCBeforeStateRestore", r.NoCBeforeStateRestore, 1);
        check_eq64("NoPageableBufferAtHighIrql", r.NoPageableBufferAtHighIrql, 1);
        check_eq64("SavedCr8AddressValid", r.SavedCr8AddressValid, 1);
        check_eq64("SavedRflagsAddressValid", r.SavedRflagsAddressValid, 1);
        check_eq64("OrigRspAddressValid", r.OrigRspAddressValid, 1);
        check_eq64("ContRipAddressValid", r.ContRipAddressValid, 1);
        check_eq64("VmexitStubNoCBeforeRestore", r.VmexitStubNoCBeforeRestore, 1);
        check_eq64("VmexitStubUsesJmpNotRet", r.VmexitStubUsesJmpNotRet, 1);
        check_eq64("CompletionIrqlAuditAvailable", r.CompletionIrqlAuditAvailable, 1);
        check_eq64("CompletionIrqlValid", r.CompletionIrqlValid, 1);
        check_eq64("CompletionIrqlSafeForIoComplete", r.CompletionIrqlSafeForIoComplete, 1);
        check_true("CompletionIrql <= DISPATCH_LEVEL", r.CompletionIrql <= 2);
        check_eq64("GateFinalExpectedZero", r.GateFinalExpectedZero, 1);

        check_eq64("VmcsSetupSucceededCount", r.VmcsSetupSucceededCount, 1);
        check_eq64("VmcsReadbackSucceededCount", r.VmcsReadbackSucceededCount, 1);
        check_eq64("EntryPreflightSucceededCount", r.EntryPreflightSucceededCount, 1);
        check_eq64("ReadyForFirstVmlaunchSmokeCount", r.ReadyForFirstVmlaunchSmokeCount, 1);
        check_nonzero("PinControls", r.PinControls);
        check_nonzero("ProcControls", r.ProcControls);
        check_eq64("VmcsHostRip", r.VmcsHostRip, r.HostExitRip);
        check_eq64("VmcsHostRsp", r.VmcsHostRsp, r.HostExitRsp);
        check_eq64("VmcsGuestRip", r.VmcsGuestRip, r.GuestRip);
        check_eq64("VmcsGuestRsp", r.VmcsGuestRsp, r.GuestRsp);

        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 0);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 0);
        check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
        check_eq64("VmresumeSucceededCount", r.VmresumeSucceededCount, 0);
        check_eq64("FailureMask", r.FailureMask, 0);
        check_eq64("ValidationFailureMask", r.ValidationFailureMask, 0);
        check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);

        if (failCount) {
            print_detail(r);
        }
        printf("\nAudit-only VMLAUNCH attempted: no\n");
        printf("Audit-only guest entered: no\n");
        printf("Audit-only VMRESUME attempted: no\n");
        printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
        return failCount ? 1 : 0;
    }

    check_eq64("GateAllowed", r.GateAllowed, 1);
    check_eq64("StatusCode", r.StatusCode, APPEX_51V_STATUS_PASS);
    check_eq64("TargetCpu", r.TargetCpu, 0);
    check_eq64("TargetCpuCount", r.TargetCpuCount, 1);
    check_eq64("EnteredCount", r.EnteredCount, 1);
    check_eq64("CompletedCount", r.CompletedCount, 1);
    check_eq64("TargetCpuMask", r.TargetCpuMask, 1);
    check_eq64("EnteredMask", r.EnteredMask, r.TargetCpuMask);
    check_eq64("CompletedMask", r.CompletedMask, r.TargetCpuMask);

    check_eq64("SelectedGuestMode", r.SelectedGuestMode, APPEX_51V_GUEST_MODE_PROTECTED);
    check_eq64("GuestModeDecisionValid", r.GuestModeDecisionValid, 1);
    check_eq64("VmxonAttemptedCount", r.VmxonAttemptedCount, 1);
    check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, 1);
    check_eq64("VmclearSucceededCount", r.VmclearSucceededCount, 1);
    check_eq64("VmptrldSucceededCount", r.VmptrldSucceededCount, 1);

    check_eq64("GuestCodePreparedCount", r.GuestCodePreparedCount, 1);
    check_eq64("GuestStackPreparedCount", r.GuestStackPreparedCount, 1);
    check_eq64("GuestGdtPreparedCount", r.GuestGdtPreparedCount, 1);
    check_eq64("GuestIdtPreparedCount", r.GuestIdtPreparedCount, 1);
    check_eq64("GuestTssPreparedCount", r.GuestTssPreparedCount, 1);
    check_eq64("GuestPagingAllocatedCount", r.GuestPagingAllocatedCount, 1);
    check_eq64("GuestPagingPreparedCount", r.GuestPagingPreparedCount, 1);
    check_eq64("GuestPagingFreedCount", r.GuestPagingFreedCount, 1);
    check_eq64("HostExitStackPreparedCount", r.HostExitStackPreparedCount, 1);
    check_eq64("HostExitRipValidCount", r.HostExitRipValidCount, 1);
    check_eq64("HostExitRspValidCount", r.HostExitRspValidCount, 1);
    check_eq64("GuestCr0ValidCount", r.GuestCr0ValidCount, 1);
    check_eq64("GuestCr3ValidCount", r.GuestCr3ValidCount, 1);
    check_eq64("GuestCr4ValidCount", r.GuestCr4ValidCount, 1);
    check_eq64("GuestEferValidCount", r.GuestEferValidCount, 1);
    check_eq64("GuestPagingIdentityMapValidCount", r.GuestPagingIdentityMapValidCount, 1);
    check_eq64("GuestRipMappedCount", r.GuestRipMappedCount, 1);
    check_eq64("GuestRspMappedCount", r.GuestRspMappedCount, 1);
    check_eq64("GuestTablesMappedCount", r.GuestTablesMappedCount, 1);

    check_nonzero("GuestCr0", r.GuestCr0);
    check_nonzero("GuestCr3", r.GuestCr3);
    check_nonzero("GuestCr4", r.GuestCr4);
    check_eq64("GuestEfer", r.GuestEfer, 0);
    check_nonzero("GuestRipPa", r.GuestRipPa);
    check_nonzero("GuestRspPa", r.GuestRspPa);
    check_nonzero("GuestPagingRootPa", r.GuestPagingRootPa);
    check_nonzero("GuestCodePa", r.GuestCodePa);
    check_nonzero("GuestStackPa", r.GuestStackPa);
    check_nonzero("GuestGdtPa", r.GuestGdtPa);
    check_nonzero("GuestIdtPa", r.GuestIdtPa);
    check_nonzero("GuestTssPa", r.GuestTssPa);
    check_nonzero("HostExitRip", r.HostExitRip);
    check_nonzero("HostExitRsp", r.HostExitRsp);

    check_eq64("VmcsSetupSucceededCount", r.VmcsSetupSucceededCount, 1);
    check_eq64("VmcsReadbackSucceededCount", r.VmcsReadbackSucceededCount, 1);
    check_eq64("EntryPreflightSucceededCount", r.EntryPreflightSucceededCount, 1);
    check_eq64("ReadyForFirstVmlaunchSmokeCount", r.ReadyForFirstVmlaunchSmokeCount, 1);

    check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 1);
    check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 1);
    check_eq64("GuestEnteredCount", r.GuestEnteredCount, 1);
    check_eq64("VmexitObservedCount", r.VmexitObservedCount, 1);
    check_eq64("HltExitObservedCount", r.HltExitObservedCount, 1);
    check_eq64("UnexpectedExitObservedCount", r.UnexpectedExitObservedCount, 0);
    check_eq64("ExitReasonBasic", r.ExitReason & 0xFFFFULL, APPEX_51V_EXIT_REASON_HLT);
    check_eq64("ExitQualification", r.ExitQualification, 0);
    check_nonzero("GuestRipOnExit", r.GuestRipOnExit);
    check_nonzero("GuestRspOnExit", r.GuestRspOnExit);
    check_true("GuestRflagsOnExit reserved bit set", (r.GuestRflagsOnExit & 0x2ULL) == 0x2ULL);

    check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
    check_eq64("VmresumeSucceededCount", r.VmresumeSucceededCount, 0);
    check_eq64("VmxoffSucceededCount", r.VmxoffSucceededCount, 1);
    check_eq64("Cr4SetSucceededCount", r.Cr4SetSucceededCount, 1);
    check_eq64("Cr4RestoredCount", r.Cr4RestoredCount, 1);
    check_eq64("CleanupSucceededCount", r.CleanupSucceededCount, 1);
    check_eq64("VmxInstructionError", r.VmxInstructionError, 0);
    check_eq64("CompletionIrqlAuditAvailable", r.CompletionIrqlAuditAvailable, 1);
    check_eq64("CompletionIrqlValid", r.CompletionIrqlValid, 1);
    check_eq64("CompletionIrqlSafeForIoComplete", r.CompletionIrqlSafeForIoComplete, 1);
    check_true("CompletionIrql <= DISPATCH_LEVEL", r.CompletionIrql <= 2);
    check_eq64("FailureMask", r.FailureMask, 0);
    check_eq64("ValidationFailureMask", r.ValidationFailureMask, 0);
    check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);

    printf("\nGuest stub entered: yes\n");
    printf("VM-exit reason: HLT (12)\n");
    printf("VMRESUME attempted: no\n");
    printf("VMLAUNCH smoke count: exactly one\n");

    if (failCount) {
        print_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
