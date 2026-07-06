// test_51t_guest0_readiness.cpp
// 5.1T-GUEST0: Minimal real guest stub readiness, no VMLAUNCH.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51T_GUEST0_READINESS CTL_CODE(FILE_DEVICE_UNKNOWN,0x8D0,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51T_GUEST0_MAGIC 0x54304751
#define APPEX_51T_STATUS_BLOCKED 0
#define APPEX_51T_STATUS_PASS 1
#define APPEX_51T_CLASS_NOT_READY_PAGING_MODE 2
#define APPEX_51T_MISSING_PAGING_MODE_PLAN 0x1

typedef struct _APPEX_51T_GUEST0_INPUT {
    UINT32 Magic, StructSize;
    UINT32 EnableGuest0ReadinessOnce, AcknowledgeRisk;
    UINT32 RequireNoVmlaunch, RequireNoVmresume, RequireNoGuestEntry, RequireCleanup;
    UINT32 TargetCpuMode, RequireReadback, RequireEntryPreflight, Reserved;
} APPEX_51T_GUEST0_INPUT;

typedef struct _APPEX_51T_GUEST0_RESULT {
    UINT32 Magic, StructSize, StatusCode, Version;
    UINT32 CpuCount, TargetCpuCount, EnteredCount, CompletedCount;
    UINT64 EnteredMask, CompletedMask, TargetCpuMask;
    UINT32 BlockedByGate, InvalidInput, GateAllowed, TargetCpuModeReceived;
    UINT32 VmxonAttemptedCount, VmxonSucceededCount, VmclearSucceededCount, VmptrldSucceededCount, VmxoffSucceededCount;
    UINT32 GuestCodeAllocatedCount, GuestCodePreparedCount, GuestCodeFreedCount;
    UINT32 GuestStackAllocatedCount, GuestStackPreparedCount, GuestStackFreedCount;
    UINT32 GuestGdtAllocatedCount, GuestGdtPreparedCount, GuestGdtFreedCount;
    UINT32 GuestIdtAllocatedCount, GuestIdtPreparedCount, GuestIdtFreedCount;
    UINT32 GuestTssAllocatedCount, GuestTssPreparedCount, GuestTssFreedCount;
    UINT32 GuestPagingAllocatedCount, GuestPagingPreparedCount, GuestPagingFreedCount;
    UINT32 HostExitStackAllocatedCount, HostExitStackPreparedCount, HostExitStackFreedCount;
    UINT32 HostExitRipValidCount, HostExitRspValidCount;
    UINT32 GuestRipValidCount, GuestRspValidCount, GuestCr0ValidCount, GuestCr3ValidCount, GuestCr4ValidCount;
    UINT32 GuestGdtrValidCount, GuestIdtrValidCount, GuestTrValidCount;
    UINT32 FullVmcsSetupSucceededCount, VmcsReadbackSucceededCount, EntryPreflightSucceededCount;
    UINT32 ReadyForFirstVmlaunchSmokeCount, ReadinessClassification, MissingRequirementMask, Reserved0;
    UINT32 Cr4SetSucceededCount, Cr4RestoredCount;
    UINT32 VmlaunchAttemptedCount, VmresumeAttemptedCount, GuestEnteredCount, CleanupSucceededCount;
    UINT64 GuestCodeVa, GuestCodePa, GuestStackVa, GuestStackPa, GuestRip, GuestRsp;
    UINT64 GuestGdtPa, GuestIdtPa, GuestTssPa, HostExitRip, HostExitRsp;
    UINT64 FailureMask, ValidationFailureMask, CleanupFailureMask;
    UINT64 FirstFailureCpu, FirstFailureStep, FirstFailureStatus, FirstVmInstructionError;
} APPEX_51T_GUEST0_RESULT;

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

static void print_detail(const APPEX_51T_GUEST0_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("CpuCount=%u TargetCpuCount=%u Entered=%u Completed=%u\n",
           r.CpuCount, r.TargetCpuCount, r.EnteredCount, r.CompletedCount);
    printf("EnteredMask=0x%llX CompletedMask=0x%llX TargetMask=0x%llX\n",
           r.EnteredMask, r.CompletedMask, r.TargetCpuMask);
    printf("GuestCode PA=0x%llX GuestRip=0x%llX GuestStack PA=0x%llX GuestRsp=0x%llX\n",
           r.GuestCodePa, r.GuestRip, r.GuestStackPa, r.GuestRsp);
    printf("GDT=0x%llX IDT=0x%llX TSS=0x%llX HostRip=0x%llX HostRsp=0x%llX\n",
           r.GuestGdtPa, r.GuestIdtPa, r.GuestTssPa, r.HostExitRip, r.HostExitRsp);
    printf("FailureMask=0x%llX ValidationFailureMask=0x%llX CleanupFailureMask=0x%llX\n",
           r.FailureMask, r.ValidationFailureMask, r.CleanupFailureMask);
    printf("FirstFailureCpu=%llu Step=%llu Status=0x%llX VmInstructionError=0x%llX\n",
           r.FirstFailureCpu, r.FirstFailureStep, r.FirstFailureStatus, r.FirstVmInstructionError);
}

int main(int argc, char* argv[])
{
    bool enabled = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--enable-guest0-readiness-once") == 0) enabled = true;
        if (strcmp(argv[i], "--blocked") == 0) enabled = false;
    }

    printf("=== 5.1T-GUEST0 Minimal Guest Stub Readiness ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : "BLOCKED");

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_51T_GUEST0_INPUT in;
    memset(&in, 0, sizeof(in));
    if (enabled) {
        in.Magic = APPEX_51T_GUEST0_MAGIC;
        in.StructSize = sizeof(in);
        in.EnableGuest0ReadinessOnce = 1;
        in.AcknowledgeRisk = 1;
        in.RequireNoVmlaunch = 1;
        in.RequireNoVmresume = 1;
        in.RequireNoGuestEntry = 1;
        in.RequireCleanup = 1;
        in.TargetCpuMode = 0;
        in.RequireReadback = 1;
        in.RequireEntryPreflight = 1;
    }

    APPEX_51T_GUEST0_RESULT r;
    memset(&r, 0, sizeof(r));
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_51T_GUEST0_READINESS,
                              enabled ? &in : NULL,
                              enabled ? sizeof(in) : 0,
                              &r, sizeof(r), &returned, NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_51T_GUEST0_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Version", r.Version, 1);
    check_eq64("Returned", returned, sizeof(r));

    if (!enabled) {
        check_eq64("StatusCode", r.StatusCode, APPEX_51T_STATUS_BLOCKED);
        check_nonzero("BlockedByGateOrInvalidInput", r.BlockedByGate || r.InvalidInput);
        check_eq64("VmxonAttemptedCount", r.VmxonAttemptedCount, 0);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
        check_eq64("FailureMask", r.FailureMask, 0);
        printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
        return failCount ? 1 : 0;
    }

    check_eq64("GateAllowed", r.GateAllowed, 1);
    check_eq64("StatusCode", r.StatusCode, APPEX_51T_STATUS_PASS);
    check_eq64("TargetCpuCount", r.TargetCpuCount, 1);
    check_eq64("EnteredCount", r.EnteredCount, 1);
    check_eq64("CompletedCount", r.CompletedCount, 1);
    check_eq64("EnteredMask", r.EnteredMask, r.TargetCpuMask);
    check_eq64("CompletedMask", r.CompletedMask, r.TargetCpuMask);

    check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, 1);
    check_eq64("VmclearSucceededCount", r.VmclearSucceededCount, 1);
    check_eq64("VmptrldSucceededCount", r.VmptrldSucceededCount, 1);
    check_eq64("VmxoffSucceededCount", r.VmxoffSucceededCount, 1);

    check_eq64("GuestCodeAllocatedCount", r.GuestCodeAllocatedCount, 1);
    check_eq64("GuestCodePreparedCount", r.GuestCodePreparedCount, 1);
    check_eq64("GuestStackPreparedCount", r.GuestStackPreparedCount, 1);
    check_eq64("GuestGdtPreparedCount", r.GuestGdtPreparedCount, 1);
    check_eq64("GuestIdtPreparedCount", r.GuestIdtPreparedCount, 1);
    check_eq64("GuestTssPreparedCount", r.GuestTssPreparedCount, 1);
    check_eq64("GuestPagingPreparedCount", r.GuestPagingPreparedCount, 0);
    check_eq64("HostExitStackPreparedCount", r.HostExitStackPreparedCount, 1);
    check_eq64("HostExitRipValidCount", r.HostExitRipValidCount, 1);
    check_eq64("HostExitRspValidCount", r.HostExitRspValidCount, 1);

    check_eq64("GuestRipValidCount", r.GuestRipValidCount, 1);
    check_eq64("GuestRspValidCount", r.GuestRspValidCount, 1);
    check_eq64("GuestCr0ValidCount", r.GuestCr0ValidCount, 1);
    check_eq64("GuestCr3ValidCount", r.GuestCr3ValidCount, 1);
    check_eq64("GuestCr4ValidCount", r.GuestCr4ValidCount, 1);
    check_eq64("GuestGdtrValidCount", r.GuestGdtrValidCount, 1);
    check_eq64("GuestIdtrValidCount", r.GuestIdtrValidCount, 1);
    check_eq64("GuestTrValidCount", r.GuestTrValidCount, 1);
    check_nonzero("GuestCodePa", r.GuestCodePa);
    check_nonzero("GuestStackPa", r.GuestStackPa);
    check_nonzero("GuestGdtPa", r.GuestGdtPa);
    check_nonzero("GuestIdtPa", r.GuestIdtPa);
    check_nonzero("GuestTssPa", r.GuestTssPa);
    check_nonzero("HostExitRip", r.HostExitRip);
    check_nonzero("HostExitRsp", r.HostExitRsp);

    check_eq64("FullVmcsSetupSucceededCount", r.FullVmcsSetupSucceededCount, 1);
    check_eq64("VmcsReadbackSucceededCount", r.VmcsReadbackSucceededCount, 1);
    check_eq64("EntryPreflightSucceededCount", r.EntryPreflightSucceededCount, 1);
    check_eq64("ReadyForFirstVmlaunchSmokeCount", r.ReadyForFirstVmlaunchSmokeCount, 0);
    check_eq64("ReadinessClassification", r.ReadinessClassification, APPEX_51T_CLASS_NOT_READY_PAGING_MODE);
    check_eq64("MissingRequirementMask", r.MissingRequirementMask, APPEX_51T_MISSING_PAGING_MODE_PLAN);

    check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
    check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
    check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
    check_eq64("Cr4RestoredCount", r.Cr4RestoredCount, 1);
    check_eq64("CleanupSucceededCount", r.CleanupSucceededCount, 1);
    check_eq64("FailureMask", r.FailureMask, 0);
    check_eq64("ValidationFailureMask", r.ValidationFailureMask, 0);
    check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);

    printf("\nGuest stub memory prepared: yes\n");
    printf("Guest entrypoint valid: yes\n");
    printf("Guest stack valid: yes\n");
    printf("Guest descriptor tables valid: yes\n");
    printf("Paging plan valid: no - paging/guest-mode structures not ready\n");
    printf("Ready for first controlled VMLAUNCH smoke: no\n");

    if (failCount) {
        print_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
