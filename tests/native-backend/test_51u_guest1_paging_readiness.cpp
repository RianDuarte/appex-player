// test_51u_guest1_paging_readiness.cpp
// 5.1U-GUEST1: Guest paging/mode readiness, no VMLAUNCH.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51U_GUEST1_PAGING_READINESS CTL_CODE(FILE_DEVICE_UNKNOWN,0x8D1,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51U_GUEST1_MAGIC 0x55314751
#define APPEX_51U_STATUS_BLOCKED 0
#define APPEX_51U_STATUS_PASS 1
#define APPEX_51U_GUEST_MODE_PROTECTED 1

typedef struct _APPEX_51U_GUEST1_INPUT {
    UINT32 Magic, StructSize;
    UINT32 EnableGuest1PagingReadinessOnce, AcknowledgeRisk;
    UINT32 RequireNoVmlaunch, RequireNoVmresume, RequireNoGuestEntry, RequireCleanup;
    UINT32 TargetCpuMode, RequestedGuestMode, RequireReadback, RequireEntryPreflight;
    UINT32 RequirePagingReady, RequireReadyForFirstVmlaunchSmoke, Reserved0, Reserved1;
} APPEX_51U_GUEST1_INPUT;

typedef struct _APPEX_51U_GUEST1_RESULT {
    UINT32 Magic, StructSize, StatusCode, Version;
    UINT32 CpuCount, TargetCpuCount, EnteredCount, CompletedCount;
    UINT64 EnteredMask, CompletedMask, TargetCpuMask;
    UINT32 BlockedByGate, InvalidInput, GateAllowed, TargetCpuModeReceived;
    UINT32 RequestedGuestModeReceived, SelectedGuestMode, GuestModeDecisionValid, Reserved0;
    UINT32 VmxonAttemptedCount, VmxonSucceededCount, VmclearSucceededCount, VmptrldSucceededCount, VmxoffSucceededCount;
    UINT32 GuestCodeAllocatedCount, GuestCodePreparedCount, GuestCodeFreedCount;
    UINT32 GuestStackAllocatedCount, GuestStackPreparedCount, GuestStackFreedCount;
    UINT32 GuestGdtAllocatedCount, GuestGdtPreparedCount, GuestGdtFreedCount;
    UINT32 GuestIdtAllocatedCount, GuestIdtPreparedCount, GuestIdtFreedCount;
    UINT32 GuestTssAllocatedCount, GuestTssPreparedCount, GuestTssFreedCount;
    UINT32 GuestPagingAllocatedCount, GuestPagingPreparedCount, GuestPagingFreedCount;
    UINT32 HostExitStackAllocatedCount, HostExitStackPreparedCount, HostExitStackFreedCount;
    UINT32 HostExitRipValidCount, HostExitRspValidCount;
    UINT32 GuestCr0ValidCount, GuestCr3ValidCount, GuestCr4ValidCount, GuestEferValidCount;
    UINT32 GuestPagingIdentityMapValidCount, GuestRipMappedCount, GuestRspMappedCount, GuestTablesMappedCount;
    UINT32 GuestRipValidCount, GuestRspValidCount, GuestGdtrValidCount, GuestIdtrValidCount, GuestTrValidCount;
    UINT32 VmcsSetupSucceededCount, VmcsReadbackSucceededCount, EntryPreflightSucceededCount, ReadyForFirstVmlaunchSmokeCount;
    UINT32 Cr4SetSucceededCount, Cr4RestoredCount;
    UINT32 VmlaunchAttemptedCount, VmresumeAttemptedCount, GuestEnteredCount, CleanupSucceededCount;
    UINT64 GuestCr0, GuestCr3, GuestCr4, GuestEfer;
    UINT64 GuestRipPa, GuestRspPa, GuestPagingRootPa;
    UINT64 GuestCodeVa, GuestCodePa, GuestStackVa, GuestStackPa, GuestRip, GuestRsp;
    UINT64 GuestGdtPa, GuestIdtPa, GuestTssPa, HostExitRip, HostExitRsp;
    UINT64 FailureMask, ValidationFailureMask, CleanupFailureMask;
    UINT64 FirstFailureCpu, FirstFailureStep, FirstFailureStatus, FirstVmInstructionError;
} APPEX_51U_GUEST1_RESULT;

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

static void print_detail(const APPEX_51U_GUEST1_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("CpuCount=%u TargetCpuCount=%u Entered=%u Completed=%u\n",
           r.CpuCount, r.TargetCpuCount, r.EnteredCount, r.CompletedCount);
    printf("EnteredMask=0x%llX CompletedMask=0x%llX TargetMask=0x%llX\n",
           r.EnteredMask, r.CompletedMask, r.TargetCpuMask);
    printf("Mode=%u CR0=0x%llX CR3=0x%llX CR4=0x%llX EFER=0x%llX\n",
           r.SelectedGuestMode, r.GuestCr0, r.GuestCr3, r.GuestCr4, r.GuestEfer);
    printf("GuestCode PA=0x%llX GuestRip=0x%llX GuestStack PA=0x%llX GuestRsp=0x%llX\n",
           r.GuestCodePa, r.GuestRip, r.GuestStackPa, r.GuestRsp);
    printf("PagingRoot=0x%llX GDT=0x%llX IDT=0x%llX TSS=0x%llX\n",
           r.GuestPagingRootPa, r.GuestGdtPa, r.GuestIdtPa, r.GuestTssPa);
    printf("FailureMask=0x%llX ValidationFailureMask=0x%llX CleanupFailureMask=0x%llX\n",
           r.FailureMask, r.ValidationFailureMask, r.CleanupFailureMask);
    printf("FirstFailureCpu=%llu Step=%llu Status=0x%llX VmInstructionError=0x%llX\n",
           r.FirstFailureCpu, r.FirstFailureStep, r.FirstFailureStatus, r.FirstVmInstructionError);
}

int main(int argc, char* argv[])
{
    bool enabled = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--enable-guest1-paging-readiness-once") == 0) enabled = true;
        if (strcmp(argv[i], "--blocked") == 0) enabled = false;
    }

    printf("=== 5.1U-GUEST1 Guest Paging/Mode Readiness ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : "BLOCKED");

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_51U_GUEST1_INPUT in;
    memset(&in, 0, sizeof(in));
    if (enabled) {
        in.Magic = APPEX_51U_GUEST1_MAGIC;
        in.StructSize = sizeof(in);
        in.EnableGuest1PagingReadinessOnce = 1;
        in.AcknowledgeRisk = 1;
        in.RequireNoVmlaunch = 1;
        in.RequireNoVmresume = 1;
        in.RequireNoGuestEntry = 1;
        in.RequireCleanup = 1;
        in.TargetCpuMode = 0;
        in.RequestedGuestMode = 0;
        in.RequireReadback = 1;
        in.RequireEntryPreflight = 1;
        in.RequirePagingReady = 1;
        in.RequireReadyForFirstVmlaunchSmoke = 1;
    }

    APPEX_51U_GUEST1_RESULT r;
    memset(&r, 0, sizeof(r));
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_51U_GUEST1_PAGING_READINESS,
                              enabled ? &in : NULL,
                              enabled ? sizeof(in) : 0,
                              &r, sizeof(r), &returned, NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_51U_GUEST1_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Version", r.Version, 1);
    check_eq64("Returned", returned, sizeof(r));

    if (!enabled) {
        check_eq64("StatusCode", r.StatusCode, APPEX_51U_STATUS_BLOCKED);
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
    check_eq64("StatusCode", r.StatusCode, APPEX_51U_STATUS_PASS);
    check_eq64("TargetCpuCount", r.TargetCpuCount, 1);
    check_eq64("EnteredCount", r.EnteredCount, 1);
    check_eq64("CompletedCount", r.CompletedCount, 1);
    check_eq64("EnteredMask", r.EnteredMask, r.TargetCpuMask);
    check_eq64("CompletedMask", r.CompletedMask, r.TargetCpuMask);

    check_eq64("SelectedGuestMode", r.SelectedGuestMode, APPEX_51U_GUEST_MODE_PROTECTED);
    check_eq64("GuestModeDecisionValid", r.GuestModeDecisionValid, 1);
    check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, 1);
    check_eq64("VmclearSucceededCount", r.VmclearSucceededCount, 1);
    check_eq64("VmptrldSucceededCount", r.VmptrldSucceededCount, 1);
    check_eq64("VmxoffSucceededCount", r.VmxoffSucceededCount, 1);

    check_eq64("GuestCodePreparedCount", r.GuestCodePreparedCount, 1);
    check_eq64("GuestStackPreparedCount", r.GuestStackPreparedCount, 1);
    check_eq64("GuestGdtPreparedCount", r.GuestGdtPreparedCount, 1);
    check_eq64("GuestIdtPreparedCount", r.GuestIdtPreparedCount, 1);
    check_eq64("GuestTssPreparedCount", r.GuestTssPreparedCount, 1);
    check_eq64("GuestPagingAllocatedCount", r.GuestPagingAllocatedCount, 1);
    check_eq64("GuestPagingPreparedCount", r.GuestPagingPreparedCount, 1);
    check_eq64("GuestPagingFreedCount", r.GuestPagingFreedCount, 1);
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

    check_eq64("VmcsSetupSucceededCount", r.VmcsSetupSucceededCount, 1);
    check_eq64("VmcsReadbackSucceededCount", r.VmcsReadbackSucceededCount, 1);
    check_eq64("EntryPreflightSucceededCount", r.EntryPreflightSucceededCount, 1);
    check_eq64("ReadyForFirstVmlaunchSmokeCount", r.ReadyForFirstVmlaunchSmokeCount, 1);
    check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
    check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
    check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
    check_eq64("Cr4RestoredCount", r.Cr4RestoredCount, 1);
    check_eq64("CleanupSucceededCount", r.CleanupSucceededCount, 1);
    check_eq64("FailureMask", r.FailureMask, 0);
    check_eq64("ValidationFailureMask", r.ValidationFailureMask, 0);
    check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);

    printf("\nGuest mode selected: protected paged non-long mode\n");
    printf("Guest paging identity map: yes\n");
    printf("Ready for first controlled VMLAUNCH smoke: yes\n");
    printf("VMLAUNCH/VMRESUME/guest entry attempted: no\n");

    if (failCount) {
        print_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
