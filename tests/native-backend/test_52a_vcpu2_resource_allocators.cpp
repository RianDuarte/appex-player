// test_52a_vcpu2_resource_allocators.cpp
// 5.2A-VCPU2: persistent CPU0 vCPU resource allocators, no VMRESUME.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_52A_VCPU2_RESOURCE_ALLOCATORS CTL_CODE(FILE_DEVICE_UNKNOWN,0x8D7,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_52A_VCPU2_MAGIC 0x32415651
#define APPEX_52A_STATUS_BLOCKED 0
#define APPEX_52A_STATUS_PASS 1
#define APPEX_52A_STATUS_AUDIT_ONLY 3
#define APPEX_52A_EXIT_REASON_HLT 12

typedef struct _APPEX_52A_VCPU2_INPUT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 EnableVcpu2SingleShot;
    UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only;
    UINT32 RequirePersistentAllocators;
    UINT32 RequireNoVmresume;
    UINT32 RequireCleanup;
    UINT32 RequireNoQemu;
    UINT32 RequireNoLinux;
    UINT32 RequireNoAndroid;
    UINT32 RequireNoAllCpu;
    UINT32 RequireLeakCheck;
    UINT32 RequireNoDoubleCleanup;
    UINT32 RequireLegacyCompatibility;
    UINT32 Reserved;
} APPEX_52A_VCPU2_INPUT;

typedef struct _APPEX_52A_VCPU2_RESULT {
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
    UINT32 QemuBlockedConfirmed;
    UINT32 AndroidNotAttempted;
    UINT32 LinuxNotAttempted;
    UINT32 PersistentContextAllocated;
    UINT32 PersistentContextNonPaged;
    UINT32 PersistentContextInitialized;
    UINT32 PersistentAllocatorsPresent;
    UINT32 VmxonAllocatedByContext;
    UINT32 VmcsAllocatedByContext;
    UINT32 GuestCodeAllocatedByContext;
    UINT32 GuestStackAllocatedByContext;
    UINT32 GuestGdtAllocatedByContext;
    UINT32 GuestIdtAllocatedByContext;
    UINT32 GuestTssAllocatedByContext;
    UINT32 GuestPagingAllocatedByContext;
    UINT32 HostExitStackAllocatedByContext;
    UINT32 RestoreContextAllocatedByContext;
    UINT32 VmxonFreedByContext;
    UINT32 VmcsFreedByContext;
    UINT32 GuestCodeFreedByContext;
    UINT32 GuestStackFreedByContext;
    UINT32 GuestGdtFreedByContext;
    UINT32 GuestIdtFreedByContext;
    UINT32 GuestTssFreedByContext;
    UINT32 GuestPagingFreedByContext;
    UINT32 HostExitStackFreedByContext;
    UINT32 RestoreContextFreedByContext;
    UINT32 FutureSharedMemoryReserved;
    UINT32 FutureFramebufferReserved;
    UINT32 ActiveSet;
    UINT32 ActiveAlreadySetBlocked;
    UINT32 ActiveCleared;
    UINT32 CleanupStarted;
    UINT32 CleanupFinished;
    UINT32 DoubleCleanupPrevented;
    UINT32 LeakCheckPassed;
    UINT32 LegacyCompatibilityPassed;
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
} APPEX_52A_VCPU2_RESULT;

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

static void print_detail(const APPEX_52A_VCPU2_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("Status=%u Gate=%u Blocked=%u Invalid=%u CPU=%u/%u\n",
           r.StatusCode, r.GateAllowed, r.BlockedByGate, r.InvalidInput,
           r.TargetCpu, r.TargetCpuCount);
    printf("Context alloc=%u nonpaged=%u init=%u allocators=%u legacy=%u\n",
           r.PersistentContextAllocated, r.PersistentContextNonPaged,
           r.PersistentContextInitialized, r.PersistentAllocatorsPresent,
           r.LegacyCompatibilityPassed);
    printf("Allocated vmxon=%u vmcs=%u code=%u stack=%u gdt=%u idt=%u tss=%u paging=%u host=%u restore=%u\n",
           r.VmxonAllocatedByContext, r.VmcsAllocatedByContext,
           r.GuestCodeAllocatedByContext, r.GuestStackAllocatedByContext,
           r.GuestGdtAllocatedByContext, r.GuestIdtAllocatedByContext,
           r.GuestTssAllocatedByContext, r.GuestPagingAllocatedByContext,
           r.HostExitStackAllocatedByContext, r.RestoreContextAllocatedByContext);
    printf("Freed vmxon=%u vmcs=%u code=%u stack=%u gdt=%u idt=%u tss=%u paging=%u host=%u restore=%u\n",
           r.VmxonFreedByContext, r.VmcsFreedByContext,
           r.GuestCodeFreedByContext, r.GuestStackFreedByContext,
           r.GuestGdtFreedByContext, r.GuestIdtFreedByContext,
           r.GuestTssFreedByContext, r.GuestPagingFreedByContext,
           r.HostExitStackFreedByContext, r.RestoreContextFreedByContext);
    printf("Active set=%u blocked=%u cleared=%u cleanup=%u/%u double=%u leak=%u\n",
           r.ActiveSet, r.ActiveAlreadySetBlocked, r.ActiveCleared,
           r.CleanupStarted, r.CleanupFinished, r.DoubleCleanupPrevented,
           r.LeakCheckPassed);
    printf("VMLAUNCH=%u/%u Guest=%u VMEXIT=%u HLT=%u Unexpected=%u VMRESUME=%u\n",
           r.VmlaunchAttemptedCount, r.VmlaunchSucceededCount, r.GuestEnteredCount,
           r.VmexitObservedCount, r.HltExitObservedCount, r.UnexpectedExitObservedCount,
           r.VmresumeAttemptedCount);
}

int main(int argc, char* argv[])
{
    bool enabled = false;
    bool auditOnly = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--enable-vcpu2-single-shot") == 0) enabled = true;
        if (strcmp(argv[i], "--audit-only") == 0) auditOnly = true;
        if (strcmp(argv[i], "--blocked") == 0) { enabled = false; auditOnly = false; }
    }

    printf("=== 5.2A-VCPU2 Persistent Resource Allocators ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : (auditOnly ? "AUDIT-ONLY" : "BLOCKED"));

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_52A_VCPU2_INPUT in;
    memset(&in, 0, sizeof(in));
    if (enabled || auditOnly) {
        in.Magic = APPEX_52A_VCPU2_MAGIC;
        in.StructSize = sizeof(in);
        in.EnableVcpu2SingleShot = 1;
        in.AcknowledgeRisk = 1;
        in.RequireCpu0Only = 1;
        in.RequirePersistentAllocators = 1;
        in.RequireNoVmresume = 1;
        in.RequireCleanup = 1;
        in.RequireNoQemu = 1;
        in.RequireNoLinux = 1;
        in.RequireNoAndroid = 1;
        in.RequireNoAllCpu = 1;
        in.RequireLeakCheck = 1;
        in.RequireNoDoubleCleanup = 1;
        in.RequireLegacyCompatibility = 1;
    }

    APPEX_52A_VCPU2_RESULT r;
    memset(&r, 0, sizeof(r));
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_52A_VCPU2_RESOURCE_ALLOCATORS,
                              (enabled || auditOnly) ? &in : NULL,
                              (enabled || auditOnly) ? sizeof(in) : 0,
                              &r, sizeof(r), &returned, NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_52A_VCPU2_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Version", r.Version, 1);
    check_eq64("Returned", returned, sizeof(r));
    check_eq64("QemuBlockedConfirmed", r.QemuBlockedConfirmed, 1);
    check_eq64("AndroidNotAttempted", r.AndroidNotAttempted, 1);
    check_eq64("LinuxNotAttempted", r.LinuxNotAttempted, 1);

    if (!enabled && !auditOnly) {
        check_eq64("StatusCode", r.StatusCode, APPEX_52A_STATUS_BLOCKED);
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
    check_eq64("PersistentContextAllocated", r.PersistentContextAllocated, 1);
    check_eq64("PersistentContextNonPaged", r.PersistentContextNonPaged, 1);
    check_eq64("PersistentContextInitialized", r.PersistentContextInitialized, 1);
    check_eq64("PersistentAllocatorsPresent", r.PersistentAllocatorsPresent, 1);
    check_eq64("VmxonAllocatedByContext", r.VmxonAllocatedByContext, 1);
    check_eq64("VmcsAllocatedByContext", r.VmcsAllocatedByContext, 1);
    check_eq64("GuestCodeAllocatedByContext", r.GuestCodeAllocatedByContext, 1);
    check_eq64("GuestStackAllocatedByContext", r.GuestStackAllocatedByContext, 1);
    check_eq64("GuestGdtAllocatedByContext", r.GuestGdtAllocatedByContext, 1);
    check_eq64("GuestIdtAllocatedByContext", r.GuestIdtAllocatedByContext, 1);
    check_eq64("GuestTssAllocatedByContext", r.GuestTssAllocatedByContext, 1);
    check_eq64("GuestPagingAllocatedByContext", r.GuestPagingAllocatedByContext, 1);
    check_eq64("HostExitStackAllocatedByContext", r.HostExitStackAllocatedByContext, 1);
    check_eq64("RestoreContextAllocatedByContext", r.RestoreContextAllocatedByContext, 1);
    check_eq64("VmxonFreedByContext", r.VmxonFreedByContext, 1);
    check_eq64("VmcsFreedByContext", r.VmcsFreedByContext, 1);
    check_eq64("GuestCodeFreedByContext", r.GuestCodeFreedByContext, 1);
    check_eq64("GuestStackFreedByContext", r.GuestStackFreedByContext, 1);
    check_eq64("GuestGdtFreedByContext", r.GuestGdtFreedByContext, 1);
    check_eq64("GuestIdtFreedByContext", r.GuestIdtFreedByContext, 1);
    check_eq64("GuestTssFreedByContext", r.GuestTssFreedByContext, 1);
    check_eq64("GuestPagingFreedByContext", r.GuestPagingFreedByContext, 1);
    check_eq64("HostExitStackFreedByContext", r.HostExitStackFreedByContext, 1);
    check_eq64("RestoreContextFreedByContext", r.RestoreContextFreedByContext, 1);
    check_eq64("FutureSharedMemoryReserved", r.FutureSharedMemoryReserved, 1);
    check_eq64("FutureFramebufferReserved", r.FutureFramebufferReserved, 1);
    check_eq64("ActiveSet", r.ActiveSet, 1);
    check_eq64("ActiveCleared", r.ActiveCleared, 1);
    check_eq64("CleanupStarted", r.CleanupStarted, 1);
    check_eq64("CleanupFinished", r.CleanupFinished, 1);
    check_eq64("DoubleCleanupPrevented", r.DoubleCleanupPrevented, 1);
    check_eq64("LeakCheckPassed", r.LeakCheckPassed, 1);
    check_eq64("LegacyCompatibilityPassed", r.LegacyCompatibilityPassed, 1);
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
        check_eq64("StatusCode", r.StatusCode, APPEX_52A_STATUS_AUDIT_ONLY);
        check_eq64("ActiveAlreadySetBlocked", r.ActiveAlreadySetBlocked, 1);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 0);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 0);
        printf("\nAudit-only VMLAUNCH attempted: no\n");
        printf("Audit-only VMRESUME attempted: no\n");
        printf("QEMU/Android attempted: no/no\n");
    } else {
        check_eq64("GateAllowed", r.GateAllowed, 1);
        check_eq64("BlockedByGate", r.BlockedByGate, 0);
        check_eq64("StatusCode", r.StatusCode, APPEX_52A_STATUS_PASS);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 1);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 1);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 1);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 1);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 1);
        check_eq64("UnexpectedExitObservedCount", r.UnexpectedExitObservedCount, 0);
        check_eq64("ExitReasonBasic", r.ExitReason & 0xFFFFULL, APPEX_52A_EXIT_REASON_HLT);
        check_eq64("ExitQualification", r.ExitQualification, 0);
        check_nonzero("GuestRipOnExit", r.GuestRipOnExit);
        check_nonzero("GuestRspOnExit", r.GuestRspOnExit);
        check_true("GuestRflagsOnExit reserved bit set", (r.GuestRflagsOnExit & 0x2ULL) == 0x2ULL);
        check_eq64("VmxInstructionError", r.VmxInstructionError, 0);
        printf("\n5.2A enabled smoke count: exactly one\n");
        printf("VM-exit reason: HLT (12)\n");
        printf("VMRESUME attempted: no\n");
        printf("QEMU/Android attempted: no/no\n");
    }

    if (failCount) {
        print_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
