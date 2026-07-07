// test_51w_entry1_hardened_context.cpp
// 5.1W-ENTRY1: hardened VMLAUNCH restore context, CPU0 only.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51W_ENTRY1_HARDENED_CONTEXT CTL_CODE(FILE_DEVICE_UNKNOWN,0x8D3,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51W_ENTRY1_MAGIC 0x57314551
#define APPEX_51W_STATUS_BLOCKED 0
#define APPEX_51W_STATUS_PASS 1
#define APPEX_51W_STATUS_AUDIT_ONLY 3
#define APPEX_51W_EXIT_REASON_HLT 12

typedef struct _APPEX_51W_ENTRY1_INPUT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 EnableEntry1SingleShot;
    UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only;
    UINT32 RequireHardenedContext;
    UINT32 RequireNoVmresume;
    UINT32 RequireCleanup;
    UINT32 RequireHltExit;
    UINT32 RequireNoLinux;
    UINT32 RequireNoAndroid;
    UINT32 Reserved;
} APPEX_51W_ENTRY1_INPUT;

typedef struct _APPEX_51W_ENTRY1_RESULT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 StatusCode;
    UINT32 Version;
    UINT32 CpuCount;
    UINT32 TargetCpu;
    UINT32 TargetCpuCount;
    UINT32 GateAllowed;
    UINT32 BlockedByGate;
    UINT32 InvalidInput;
    UINT32 AuditOnlyMode;
    UINT32 Reserved0;
    UINT32 HardenedContextAllocated;
    UINT32 HardenedContextNonPaged;
    UINT32 HardenedContextOwnerValid;
    UINT32 HardenedContextActiveSet;
    UINT32 HardenedContextActiveCleared;
    UINT32 HardenedContextCpuMatches;
    UINT32 ConcurrentAttemptBlocked;
    UINT32 HardenedContextPointerValid;
    UINT32 OrigRspSaved;
    UINT32 ContRipSaved;
    UINT32 Cr8Saved;
    UINT32 RflagsSaved;
    UINT32 OrigRspRestored;
    UINT32 Cr8Restored;
    UINT32 RflagsRestored;
    UINT32 ContinuationRipUsed;
    UINT32 HostRipValid;
    UINT32 HostRspValid;
    UINT32 HostRspAlignmentValid;
    UINT32 NoCBeforeStateRestore;
    UINT32 NoPageableCallInExitPath;
    UINT32 VmxonSucceededCount;
    UINT32 VmclearSucceededCount;
    UINT32 VmptrldSucceededCount;
    UINT32 GuestReadinessSucceededCount;
    UINT32 VmcsSetupSucceededCount;
    UINT32 VmcsReadbackSucceededCount;
    UINT32 EntryPreflightSucceededCount;
    UINT32 ReadyForVmlaunchCount;
    UINT32 VmlaunchAttemptedCount;
    UINT32 VmlaunchSucceededCount;
    UINT32 GuestEnteredCount;
    UINT32 VmexitObservedCount;
    UINT32 HltExitObservedCount;
    UINT32 UnexpectedExitObservedCount;
    UINT32 VmresumeAttemptedCount;
    UINT32 CompletionIrql;
    UINT32 CompletionIrqlValid;
    UINT32 CompletionIrqlSafeForIoComplete;
    UINT32 VmxoffSucceededCount;
    UINT32 Cr4RestoredCount;
    UINT32 CleanupSucceededCount;
    UINT32 EnteredCount;
    UINT32 CompletedCount;
    UINT64 EnteredMask;
    UINT64 CompletedMask;
    UINT64 TargetCpuMask;
    UINT64 ExitReason;
    UINT64 ExitQualification;
    UINT64 GuestRipOnExit;
    UINT64 GuestRspOnExit;
    UINT64 GuestRflagsOnExit;
    UINT64 VmxInstructionError;
    UINT64 HostExitRip;
    UINT64 HostExitRsp;
    UINT64 VmcsHostRip;
    UINT64 VmcsHostRsp;
    UINT64 VmcsGuestRip;
    UINT64 VmcsGuestRsp;
    UINT64 FailureMask;
    UINT64 CleanupFailureMask;
} APPEX_51W_ENTRY1_RESULT;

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

static void print_detail(const APPEX_51W_ENTRY1_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("Status=%u GateAllowed=%u Blocked=%u Invalid=%u AuditOnly=%u\n",
           r.StatusCode, r.GateAllowed, r.BlockedByGate, r.InvalidInput, r.AuditOnlyMode);
    printf("CPU count=%u target=%u targetCount=%u entered=%u completed=%u masks E=0x%llX C=0x%llX T=0x%llX\n",
           r.CpuCount, r.TargetCpu, r.TargetCpuCount, r.EnteredCount, r.CompletedCount,
           r.EnteredMask, r.CompletedMask, r.TargetCpuMask);
    printf("Context alloc=%u nonpaged=%u owner=%u active=%u cleared=%u cpu=%u ptr=%u concurrentBlocked=%u\n",
           r.HardenedContextAllocated, r.HardenedContextNonPaged, r.HardenedContextOwnerValid,
           r.HardenedContextActiveSet, r.HardenedContextActiveCleared,
           r.HardenedContextCpuMatches, r.HardenedContextPointerValid,
           r.ConcurrentAttemptBlocked);
    printf("Save OrigRsp=%u ContRip=%u CR8=%u RFLAGS=%u Restore OrigRsp=%u CR8=%u RFLAGS=%u ContRipUse=%u\n",
           r.OrigRspSaved, r.ContRipSaved, r.Cr8Saved, r.RflagsSaved,
           r.OrigRspRestored, r.Cr8Restored, r.RflagsRestored, r.ContinuationRipUsed);
    printf("Host RIP=0x%llX RSP=0x%llX valid=%u/%u align=%u VMCS host=0x%llX/0x%llX guest=0x%llX/0x%llX\n",
           r.HostExitRip, r.HostExitRsp, r.HostRipValid, r.HostRspValid,
           r.HostRspAlignmentValid, r.VmcsHostRip, r.VmcsHostRsp,
           r.VmcsGuestRip, r.VmcsGuestRsp);
    printf("VMLAUNCH=%u/%u Guest=%u VMEXIT=%u HLT=%u Unexpected=%u VMRESUME=%u\n",
           r.VmlaunchAttemptedCount, r.VmlaunchSucceededCount, r.GuestEnteredCount,
           r.VmexitObservedCount, r.HltExitObservedCount, r.UnexpectedExitObservedCount,
           r.VmresumeAttemptedCount);
    printf("ExitReason=0x%llX ExitQualification=0x%llX Guest RIP/RSP/RFLAGS=0x%llX/0x%llX/0x%llX\n",
           r.ExitReason, r.ExitQualification, r.GuestRipOnExit, r.GuestRspOnExit,
           r.GuestRflagsOnExit);
    printf("CompletionIrql=%u valid=%u safe=%u VMXOFF=%u CR4=%u Cleanup=%u Failure=0x%llX CleanupFailure=0x%llX VmxErr=0x%llX\n",
           r.CompletionIrql, r.CompletionIrqlValid, r.CompletionIrqlSafeForIoComplete,
           r.VmxoffSucceededCount, r.Cr4RestoredCount, r.CleanupSucceededCount,
           r.FailureMask, r.CleanupFailureMask, r.VmxInstructionError);
}

int main(int argc, char* argv[])
{
    bool enabled = false;
    bool auditOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--enable-entry1-single-shot") == 0) enabled = true;
        if (strcmp(argv[i], "--audit-only") == 0) auditOnly = true;
        if (strcmp(argv[i], "--blocked") == 0) { enabled = false; auditOnly = false; }
    }

    printf("=== 5.1W-ENTRY1 Hardened VMLAUNCH Restore Context ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : (auditOnly ? "AUDIT-ONLY" : "BLOCKED"));

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_51W_ENTRY1_INPUT in;
    memset(&in, 0, sizeof(in));
    if (enabled || auditOnly) {
        in.Magic = APPEX_51W_ENTRY1_MAGIC;
        in.StructSize = sizeof(in);
        in.EnableEntry1SingleShot = 1;
        in.AcknowledgeRisk = 1;
        in.RequireCpu0Only = 1;
        in.RequireHardenedContext = 1;
        in.RequireNoVmresume = 1;
        in.RequireCleanup = 1;
        in.RequireHltExit = 1;
        in.RequireNoLinux = 1;
        in.RequireNoAndroid = 1;
    }

    APPEX_51W_ENTRY1_RESULT r;
    memset(&r, 0, sizeof(r));
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_51W_ENTRY1_HARDENED_CONTEXT,
                              (enabled || auditOnly) ? &in : NULL,
                              (enabled || auditOnly) ? sizeof(in) : 0,
                              &r, sizeof(r), &returned, NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_51W_ENTRY1_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Version", r.Version, 1);
    check_eq64("Returned", returned, sizeof(r));

    if (!enabled && !auditOnly) {
        check_eq64("StatusCode", r.StatusCode, APPEX_51W_STATUS_BLOCKED);
        check_nonzero("BlockedByGateOrInvalidInput", r.BlockedByGate || r.InvalidInput);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
        check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
        check_eq64("CompletionIrqlValid", r.CompletionIrqlValid, 1);
        check_eq64("CompletionIrqlSafeForIoComplete", r.CompletionIrqlSafeForIoComplete, 1);
        check_true("CompletionIrql <= DISPATCH_LEVEL", r.CompletionIrql <= 2);
        printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
        return failCount ? 1 : 0;
    }

    check_eq64("TargetCpu", r.TargetCpu, 0);
    check_eq64("TargetCpuCount", r.TargetCpuCount, 1);
    check_eq64("TargetCpuMask", r.TargetCpuMask, 1);
    check_eq64("EnteredCount", r.EnteredCount, 1);
    check_eq64("CompletedCount", r.CompletedCount, 1);
    check_eq64("EnteredMask", r.EnteredMask, r.TargetCpuMask);
    check_eq64("CompletedMask", r.CompletedMask, r.TargetCpuMask);
    check_eq64("HardenedContextAllocated", r.HardenedContextAllocated, 1);
    check_eq64("HardenedContextNonPaged", r.HardenedContextNonPaged, 1);
    check_eq64("HardenedContextPointerValid", r.HardenedContextPointerValid, 1);
    check_eq64("HardenedContextOwnerValid", r.HardenedContextOwnerValid, 1);
    check_eq64("HardenedContextActiveSet", r.HardenedContextActiveSet, 1);
    check_eq64("HardenedContextActiveCleared", r.HardenedContextActiveCleared, 1);
    check_eq64("HardenedContextCpuMatches", r.HardenedContextCpuMatches, 1);
    check_eq64("ConcurrentAttemptBlocked", r.ConcurrentAttemptBlocked, 0);
    check_eq64("HostRipValid", r.HostRipValid, 1);
    check_eq64("HostRspValid", r.HostRspValid, 1);
    check_eq64("HostRspAlignmentValid", r.HostRspAlignmentValid, 1);
    check_eq64("NoCBeforeStateRestore", r.NoCBeforeStateRestore, 1);
    check_eq64("NoPageableCallInExitPath", r.NoPageableCallInExitPath, 1);
    check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, 1);
    check_eq64("VmclearSucceededCount", r.VmclearSucceededCount, 1);
    check_eq64("VmptrldSucceededCount", r.VmptrldSucceededCount, 1);
    check_eq64("GuestReadinessSucceededCount", r.GuestReadinessSucceededCount, 1);
    check_eq64("VmcsSetupSucceededCount", r.VmcsSetupSucceededCount, 1);
    check_eq64("VmcsReadbackSucceededCount", r.VmcsReadbackSucceededCount, 1);
    check_eq64("EntryPreflightSucceededCount", r.EntryPreflightSucceededCount, 1);
    check_eq64("ReadyForVmlaunchCount", r.ReadyForVmlaunchCount, 1);
    check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
    check_eq64("VmxoffSucceededCount", r.VmxoffSucceededCount, 1);
    check_eq64("Cr4RestoredCount", r.Cr4RestoredCount, 1);
    check_eq64("CleanupSucceededCount", r.CleanupSucceededCount, 1);
    check_eq64("CompletionIrqlValid", r.CompletionIrqlValid, 1);
    check_eq64("CompletionIrqlSafeForIoComplete", r.CompletionIrqlSafeForIoComplete, 1);
    check_true("CompletionIrql <= DISPATCH_LEVEL", r.CompletionIrql <= 2);
    check_eq64("FailureMask", r.FailureMask, 0);
    check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);

    if (auditOnly) {
        check_eq64("GateAllowed", r.GateAllowed, 0);
        check_eq64("BlockedByGate", r.BlockedByGate, 1);
        check_eq64("StatusCode", r.StatusCode, APPEX_51W_STATUS_AUDIT_ONLY);
        check_eq64("AuditOnlyMode", r.AuditOnlyMode, 1);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 0);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 0);
        printf("\nAudit-only VMLAUNCH attempted: no\n");
        printf("Audit-only guest entered: no\n");
        printf("Audit-only VMRESUME attempted: no\n");
    } else {
        check_eq64("GateAllowed", r.GateAllowed, 1);
        check_eq64("BlockedByGate", r.BlockedByGate, 0);
        check_eq64("StatusCode", r.StatusCode, APPEX_51W_STATUS_PASS);
        check_eq64("AuditOnlyMode", r.AuditOnlyMode, 0);
        check_eq64("OrigRspSaved", r.OrigRspSaved, 1);
        check_eq64("ContRipSaved", r.ContRipSaved, 1);
        check_eq64("Cr8Saved", r.Cr8Saved, 1);
        check_eq64("RflagsSaved", r.RflagsSaved, 1);
        check_eq64("OrigRspRestored", r.OrigRspRestored, 1);
        check_eq64("Cr8Restored", r.Cr8Restored, 1);
        check_eq64("RflagsRestored", r.RflagsRestored, 1);
        check_eq64("ContinuationRipUsed", r.ContinuationRipUsed, 1);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 1);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 1);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 1);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 1);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 1);
        check_eq64("UnexpectedExitObservedCount", r.UnexpectedExitObservedCount, 0);
        check_eq64("ExitReasonBasic", r.ExitReason & 0xFFFFULL, APPEX_51W_EXIT_REASON_HLT);
        check_eq64("ExitQualification", r.ExitQualification, 0);
        check_nonzero("GuestRipOnExit", r.GuestRipOnExit);
        check_nonzero("GuestRspOnExit", r.GuestRspOnExit);
        check_true("GuestRflagsOnExit reserved bit set", (r.GuestRflagsOnExit & 0x2ULL) == 0x2ULL);
        check_eq64("VmxInstructionError", r.VmxInstructionError, 0);
        printf("\nGuest stub entered: yes\n");
        printf("VM-exit reason: HLT (12)\n");
        printf("VMRESUME attempted: no\n");
        printf("5.1W enabled smoke count: exactly one\n");
    }

    if (failCount) {
        print_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
