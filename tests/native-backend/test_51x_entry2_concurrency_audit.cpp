// test_51x_entry2_concurrency_audit.cpp
// 5.1X-ENTRY2: concurrency guard audit for CPU0-only VMLAUNCH path.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51X_ENTRY2_CONCURRENCY_AUDIT CTL_CODE(FILE_DEVICE_UNKNOWN,0x8D4,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51X_ENTRY2_MAGIC 0x58324551
#define APPEX_51X_STATUS_BLOCKED 0
#define APPEX_51X_STATUS_PASS 1
#define APPEX_51X_STATUS_AUDIT_ONLY 3
#define APPEX_51X_EXIT_REASON_HLT 12

typedef struct _APPEX_51X_ENTRY2_INPUT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 EnableEntry2SingleShot;
    UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only;
    UINT32 RequireConcurrencyGuard;
    UINT32 RequireNoVmresume;
    UINT32 RequireCleanup;
    UINT32 RequireHltExit;
    UINT32 RequireNoLinux;
    UINT32 RequireNoAndroid;
    UINT32 RequireNoAllCpu;
    UINT32 RequireNoContextOverwrite;
    UINT32 RequireOwnerCpuMatch;
    UINT32 Reserved0;
    UINT32 Reserved1;
} APPEX_51X_ENTRY2_INPUT;

typedef struct _APPEX_51X_ENTRY2_RESULT {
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
    UINT32 ConcurrencyGuardPresent;
    UINT32 LaunchActiveInitial;
    UINT32 LaunchActiveSetSucceeded;
    UINT32 LaunchActiveAlreadySetBlocked;
    UINT32 LaunchActiveCleared;
    UINT32 OwnerCpuSet;
    UINT32 OwnerCpuMatches;
    UINT32 WrongCpuBlocked;
    UINT32 ContextOverwritePrevented;
    UINT32 ContextNonPaged;
    UINT32 ContextActiveSet;
    UINT32 ContextActiveCleared;
    UINT32 ReentrancyBlocked;
    UINT32 ConcurrentIoctlBlocked;
    UINT32 PartialFailureCleanupSafe;
    UINT32 AuditOnlySucceeded;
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
    UINT64 ExitReason;
    UINT64 ExitQualification;
    UINT64 GuestRipOnExit;
    UINT64 GuestRspOnExit;
    UINT64 GuestRflagsOnExit;
    UINT64 VmxInstructionError;
    UINT64 FailureMask;
    UINT64 CleanupFailureMask;
} APPEX_51X_ENTRY2_RESULT;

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

static void print_detail(const APPEX_51X_ENTRY2_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("Status=%u Gate=%u Blocked=%u Invalid=%u CPU=%u/%u\n",
           r.StatusCode, r.GateAllowed, r.BlockedByGate, r.InvalidInput,
           r.TargetCpu, r.TargetCpuCount);
    printf("Guard present=%u initial=%u set=%u alreadyBlocked=%u cleared=%u ownerSet=%u ownerMatch=%u wrongCpuBlocked=%u\n",
           r.ConcurrencyGuardPresent, r.LaunchActiveInitial, r.LaunchActiveSetSucceeded,
           r.LaunchActiveAlreadySetBlocked, r.LaunchActiveCleared,
           r.OwnerCpuSet, r.OwnerCpuMatches, r.WrongCpuBlocked);
    printf("Context overwritePrevented=%u nonpaged=%u active=%u cleared=%u reentry=%u concurrent=%u partialSafe=%u audit=%u\n",
           r.ContextOverwritePrevented, r.ContextNonPaged, r.ContextActiveSet,
           r.ContextActiveCleared, r.ReentrancyBlocked, r.ConcurrentIoctlBlocked,
           r.PartialFailureCleanupSafe, r.AuditOnlySucceeded);
    printf("VMXON=%u VMCLEAR=%u VMPTRLD=%u VMCS=%u/%u Preflight=%u Ready=%u\n",
           r.VmxonSucceededCount, r.VmclearSucceededCount, r.VmptrldSucceededCount,
           r.VmcsSetupSucceededCount, r.VmcsReadbackSucceededCount,
           r.EntryPreflightSucceededCount, r.ReadyForVmlaunchCount);
    printf("VMLAUNCH=%u/%u Guest=%u VMEXIT=%u HLT=%u Unexpected=%u VMRESUME=%u\n",
           r.VmlaunchAttemptedCount, r.VmlaunchSucceededCount, r.GuestEnteredCount,
           r.VmexitObservedCount, r.HltExitObservedCount, r.UnexpectedExitObservedCount,
           r.VmresumeAttemptedCount);
    printf("ExitReason=0x%llX ExitQualification=0x%llX Guest=0x%llX/0x%llX/0x%llX\n",
           r.ExitReason, r.ExitQualification, r.GuestRipOnExit,
           r.GuestRspOnExit, r.GuestRflagsOnExit);
    printf("IRQL=%u valid=%u safe=%u VMXOFF=%u CR4=%u Cleanup=%u Failure=0x%llX CleanupFailure=0x%llX VmxErr=0x%llX\n",
           r.CompletionIrql, r.CompletionIrqlValid, r.CompletionIrqlSafeForIoComplete,
           r.VmxoffSucceededCount, r.Cr4RestoredCount, r.CleanupSucceededCount,
           r.FailureMask, r.CleanupFailureMask, r.VmxInstructionError);
}

int main(int argc, char* argv[])
{
    bool enabled = false;
    bool auditOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--enable-entry2-single-shot") == 0) enabled = true;
        if (strcmp(argv[i], "--audit-only") == 0) auditOnly = true;
        if (strcmp(argv[i], "--blocked") == 0) { enabled = false; auditOnly = false; }
    }

    printf("=== 5.1X-ENTRY2 Concurrency Guard Audit ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : (auditOnly ? "AUDIT-ONLY" : "BLOCKED"));

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_51X_ENTRY2_INPUT in;
    memset(&in, 0, sizeof(in));
    if (enabled || auditOnly) {
        in.Magic = APPEX_51X_ENTRY2_MAGIC;
        in.StructSize = sizeof(in);
        in.EnableEntry2SingleShot = 1;
        in.AcknowledgeRisk = 1;
        in.RequireCpu0Only = 1;
        in.RequireConcurrencyGuard = 1;
        in.RequireNoVmresume = 1;
        in.RequireCleanup = 1;
        in.RequireHltExit = 1;
        in.RequireNoLinux = 1;
        in.RequireNoAndroid = 1;
        in.RequireNoAllCpu = 1;
        in.RequireNoContextOverwrite = 1;
        in.RequireOwnerCpuMatch = 1;
    }

    APPEX_51X_ENTRY2_RESULT r;
    memset(&r, 0, sizeof(r));
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_51X_ENTRY2_CONCURRENCY_AUDIT,
                              (enabled || auditOnly) ? &in : NULL,
                              (enabled || auditOnly) ? sizeof(in) : 0,
                              &r, sizeof(r), &returned, NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_51X_ENTRY2_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Version", r.Version, 1);
    check_eq64("Returned", returned, sizeof(r));

    if (!enabled && !auditOnly) {
        check_eq64("StatusCode", r.StatusCode, APPEX_51X_STATUS_BLOCKED);
        check_nonzero("BlockedByGateOrInvalidInput", r.BlockedByGate || r.InvalidInput);
        check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, 0);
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
    check_eq64("ConcurrencyGuardPresent", r.ConcurrencyGuardPresent, 1);
    check_eq64("LaunchActiveInitial", r.LaunchActiveInitial, 0);
    check_eq64("LaunchActiveSetSucceeded", r.LaunchActiveSetSucceeded, 1);
    check_eq64("LaunchActiveCleared", r.LaunchActiveCleared, 1);
    check_eq64("OwnerCpuSet", r.OwnerCpuSet, 1);
    check_eq64("OwnerCpuMatches", r.OwnerCpuMatches, 1);
    check_eq64("WrongCpuBlocked", r.WrongCpuBlocked, 1);
    check_eq64("ContextOverwritePrevented", r.ContextOverwritePrevented, 1);
    check_eq64("ContextNonPaged", r.ContextNonPaged, 1);
    check_eq64("ContextActiveSet", r.ContextActiveSet, 1);
    check_eq64("ContextActiveCleared", r.ContextActiveCleared, 1);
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
        check_eq64("StatusCode", r.StatusCode, APPEX_51X_STATUS_AUDIT_ONLY);
        check_eq64("LaunchActiveAlreadySetBlocked", r.LaunchActiveAlreadySetBlocked, 1);
        check_eq64("ReentrancyBlocked", r.ReentrancyBlocked, 1);
        check_eq64("ConcurrentIoctlBlocked", r.ConcurrentIoctlBlocked, 1);
        check_eq64("PartialFailureCleanupSafe", r.PartialFailureCleanupSafe, 1);
        check_eq64("AuditOnlySucceeded", r.AuditOnlySucceeded, 1);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 0);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 0);
        printf("\nAudit-only simulated active already-set: blocked\n");
        printf("Audit-only VMLAUNCH attempted: no\n");
        printf("Audit-only VMRESUME attempted: no\n");
    } else {
        check_eq64("GateAllowed", r.GateAllowed, 1);
        check_eq64("BlockedByGate", r.BlockedByGate, 0);
        check_eq64("StatusCode", r.StatusCode, APPEX_51X_STATUS_PASS);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 1);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 1);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 1);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 1);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 1);
        check_eq64("UnexpectedExitObservedCount", r.UnexpectedExitObservedCount, 0);
        check_eq64("ExitReasonBasic", r.ExitReason & 0xFFFFULL, APPEX_51X_EXIT_REASON_HLT);
        check_eq64("ExitQualification", r.ExitQualification, 0);
        check_nonzero("GuestRipOnExit", r.GuestRipOnExit);
        check_nonzero("GuestRspOnExit", r.GuestRspOnExit);
        check_true("GuestRflagsOnExit reserved bit set", (r.GuestRflagsOnExit & 0x2ULL) == 0x2ULL);
        check_eq64("VmxInstructionError", r.VmxInstructionError, 0);
        printf("\nGuest stub entered: yes\n");
        printf("VM-exit reason: HLT (12)\n");
        printf("VMRESUME attempted: no\n");
        printf("5.1X enabled smoke count: exactly one\n");
    }

    if (failCount) {
        print_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
