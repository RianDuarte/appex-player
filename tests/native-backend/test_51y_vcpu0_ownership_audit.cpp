// test_51y_vcpu0_ownership_audit.cpp
// 5.1Y-VCPU0: explicit vCPU ownership audit for CPU0-only VM-entry path.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51Y_VCPU0_OWNERSHIP_AUDIT CTL_CODE(FILE_DEVICE_UNKNOWN,0x8D5,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51Y_VCPU0_MAGIC 0x59304551
#define APPEX_51Y_STATUS_BLOCKED 0
#define APPEX_51Y_STATUS_PASS 1
#define APPEX_51Y_STATUS_AUDIT_ONLY 3
#define APPEX_51Y_EXIT_REASON_HLT 12

typedef struct _APPEX_51Y_VCPU0_INPUT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 EnableVcpu0OwnershipSingleShot;
    UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only;
    UINT32 RequireOwnershipModel;
    UINT32 RequireNoVmresume;
    UINT32 RequireCleanup;
    UINT32 RequireNoLinux;
    UINT32 RequireNoAndroid;
    UINT32 RequireNoAllCpu;
    UINT32 RequireHltExit;
    UINT32 RequireNoContextLeak;
    UINT32 RequireNoDoubleCleanup;
    UINT32 Reserved0;
    UINT32 Reserved1;
} APPEX_51Y_VCPU0_INPUT;

typedef struct _APPEX_51Y_VCPU0_RESULT {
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
    UINT32 VcpuContextAllocated;
    UINT32 VcpuContextNonPaged;
    UINT32 VcpuContextMagicValid;
    UINT32 VcpuContextCpuMatches;
    UINT32 VcpuContextOwnerValid;
    UINT32 VmxonOwnedByVcpu;
    UINT32 VmcsOwnedByVcpu;
    UINT32 GuestCodeOwnedByVcpu;
    UINT32 GuestStackOwnedByVcpu;
    UINT32 GuestTablesOwnedByVcpu;
    UINT32 GuestPagingOwnedByVcpu;
    UINT32 HostExitStackOwnedByVcpu;
    UINT32 RestoreContextOwnedByVcpu;
    UINT32 ActiveSet;
    UINT32 ActiveAlreadySetBlocked;
    UINT32 ActiveCleared;
    UINT32 CleanupStarted;
    UINT32 CleanupFinished;
    UINT32 DoubleCleanupPrevented;
    UINT32 LeakCheckPassed;
    UINT32 OwnershipAuditSucceeded;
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
} APPEX_51Y_VCPU0_RESULT;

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

static void print_detail(const APPEX_51Y_VCPU0_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("Status=%u Gate=%u Blocked=%u Invalid=%u CPU=%u/%u\n",
           r.StatusCode, r.GateAllowed, r.BlockedByGate, r.InvalidInput,
           r.TargetCpu, r.TargetCpuCount);
    printf("Context alloc=%u nonpaged=%u magic=%u cpu=%u owner=%u\n",
           r.VcpuContextAllocated, r.VcpuContextNonPaged, r.VcpuContextMagicValid,
           r.VcpuContextCpuMatches, r.VcpuContextOwnerValid);
    printf("Ownership vmxon=%u vmcs=%u code=%u stack=%u tables=%u paging=%u hostStack=%u restore=%u\n",
           r.VmxonOwnedByVcpu, r.VmcsOwnedByVcpu, r.GuestCodeOwnedByVcpu,
           r.GuestStackOwnedByVcpu, r.GuestTablesOwnedByVcpu,
           r.GuestPagingOwnedByVcpu, r.HostExitStackOwnedByVcpu,
           r.RestoreContextOwnedByVcpu);
    printf("Active set=%u alreadyBlocked=%u cleared=%u cleanup=%u/%u double=%u leak=%u audit=%u\n",
           r.ActiveSet, r.ActiveAlreadySetBlocked, r.ActiveCleared,
           r.CleanupStarted, r.CleanupFinished, r.DoubleCleanupPrevented,
           r.LeakCheckPassed, r.OwnershipAuditSucceeded);
    printf("VMXON=%u VMCLEAR=%u VMPTRLD=%u ready=%u VMCS=%u/%u preflight=%u launch=%u/%u guest=%u exit=%u hlt=%u resume=%u\n",
           r.VmxonSucceededCount, r.VmclearSucceededCount, r.VmptrldSucceededCount,
           r.ReadyForVmlaunchCount, r.VmcsSetupSucceededCount, r.VmcsReadbackSucceededCount,
           r.EntryPreflightSucceededCount, r.VmlaunchAttemptedCount,
           r.VmlaunchSucceededCount, r.GuestEnteredCount, r.VmexitObservedCount,
           r.HltExitObservedCount, r.VmresumeAttemptedCount);
    printf("IRQL=%u valid=%u safe=%u VMXOFF=%u CR4=%u Cleanup=%u Failure=0x%llX CleanupFailure=0x%llX\n",
           r.CompletionIrql, r.CompletionIrqlValid, r.CompletionIrqlSafeForIoComplete,
           r.VmxoffSucceededCount, r.Cr4RestoredCount, r.CleanupSucceededCount,
           r.FailureMask, r.CleanupFailureMask);
}

int main(int argc, char* argv[])
{
    bool enabled = false;
    bool auditOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--enable-vcpu0-single-shot") == 0) enabled = true;
        if (strcmp(argv[i], "--audit-only") == 0) auditOnly = true;
        if (strcmp(argv[i], "--blocked") == 0) { enabled = false; auditOnly = false; }
    }

    printf("=== 5.1Y-VCPU0 Ownership Model Audit ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : (auditOnly ? "AUDIT-ONLY" : "BLOCKED"));

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_51Y_VCPU0_INPUT in;
    memset(&in, 0, sizeof(in));
    if (enabled || auditOnly) {
        in.Magic = APPEX_51Y_VCPU0_MAGIC;
        in.StructSize = sizeof(in);
        in.EnableVcpu0OwnershipSingleShot = 1;
        in.AcknowledgeRisk = 1;
        in.RequireCpu0Only = 1;
        in.RequireOwnershipModel = 1;
        in.RequireNoVmresume = 1;
        in.RequireCleanup = 1;
        in.RequireNoLinux = 1;
        in.RequireNoAndroid = 1;
        in.RequireNoAllCpu = 1;
        in.RequireHltExit = 1;
        in.RequireNoContextLeak = 1;
        in.RequireNoDoubleCleanup = 1;
    }

    APPEX_51Y_VCPU0_RESULT r;
    memset(&r, 0, sizeof(r));
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_51Y_VCPU0_OWNERSHIP_AUDIT,
                              (enabled || auditOnly) ? &in : NULL,
                              (enabled || auditOnly) ? sizeof(in) : 0,
                              &r, sizeof(r), &returned, NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_51Y_VCPU0_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Version", r.Version, 1);
    check_eq64("Returned", returned, sizeof(r));

    if (!enabled && !auditOnly) {
        check_eq64("StatusCode", r.StatusCode, APPEX_51Y_STATUS_BLOCKED);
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
    check_eq64("VcpuContextAllocated", r.VcpuContextAllocated, 1);
    check_eq64("VcpuContextNonPaged", r.VcpuContextNonPaged, 1);
    check_eq64("VcpuContextMagicValid", r.VcpuContextMagicValid, 1);
    check_eq64("VcpuContextCpuMatches", r.VcpuContextCpuMatches, 1);
    check_eq64("VcpuContextOwnerValid", r.VcpuContextOwnerValid, 1);
    check_eq64("VmxonOwnedByVcpu", r.VmxonOwnedByVcpu, 1);
    check_eq64("VmcsOwnedByVcpu", r.VmcsOwnedByVcpu, 1);
    check_eq64("GuestCodeOwnedByVcpu", r.GuestCodeOwnedByVcpu, 1);
    check_eq64("GuestStackOwnedByVcpu", r.GuestStackOwnedByVcpu, 1);
    check_eq64("GuestTablesOwnedByVcpu", r.GuestTablesOwnedByVcpu, 1);
    check_eq64("GuestPagingOwnedByVcpu", r.GuestPagingOwnedByVcpu, 1);
    check_eq64("HostExitStackOwnedByVcpu", r.HostExitStackOwnedByVcpu, 1);
    check_eq64("RestoreContextOwnedByVcpu", r.RestoreContextOwnedByVcpu, 1);
    check_eq64("ActiveSet", r.ActiveSet, 1);
    check_eq64("ActiveCleared", r.ActiveCleared, 1);
    check_eq64("CleanupStarted", r.CleanupStarted, 1);
    check_eq64("CleanupFinished", r.CleanupFinished, 1);
    check_eq64("DoubleCleanupPrevented", r.DoubleCleanupPrevented, 1);
    check_eq64("LeakCheckPassed", r.LeakCheckPassed, 1);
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
        check_eq64("StatusCode", r.StatusCode, APPEX_51Y_STATUS_AUDIT_ONLY);
        check_eq64("ActiveAlreadySetBlocked", r.ActiveAlreadySetBlocked, 1);
        check_eq64("OwnershipAuditSucceeded", r.OwnershipAuditSucceeded, 1);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 0);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 0);
        printf("\nAudit-only VMLAUNCH attempted: no\n");
        printf("Audit-only VMRESUME attempted: no\n");
    } else {
        check_eq64("GateAllowed", r.GateAllowed, 1);
        check_eq64("BlockedByGate", r.BlockedByGate, 0);
        check_eq64("StatusCode", r.StatusCode, APPEX_51Y_STATUS_PASS);
        check_eq64("OwnershipAuditSucceeded", r.OwnershipAuditSucceeded, 1);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 1);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 1);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 1);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 1);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 1);
        check_eq64("UnexpectedExitObservedCount", r.UnexpectedExitObservedCount, 0);
        check_eq64("ExitReasonBasic", r.ExitReason & 0xFFFFULL, APPEX_51Y_EXIT_REASON_HLT);
        check_eq64("ExitQualification", r.ExitQualification, 0);
        check_nonzero("GuestRipOnExit", r.GuestRipOnExit);
        check_nonzero("GuestRspOnExit", r.GuestRspOnExit);
        check_true("GuestRflagsOnExit reserved bit set", (r.GuestRflagsOnExit & 0x2ULL) == 0x2ULL);
        check_eq64("VmxInstructionError", r.VmxInstructionError, 0);
        printf("\n5.1Y enabled smoke count: exactly one\n");
        printf("VM-exit reason: HLT (12)\n");
        printf("VMRESUME attempted: no\n");
    }

    if (failCount) {
        print_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
