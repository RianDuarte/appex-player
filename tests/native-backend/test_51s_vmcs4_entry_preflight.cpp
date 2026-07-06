// test_51s_vmcs4_entry_preflight.cpp
// 5.1S-VMCS4: VM-entry preflight validation, no VMLAUNCH.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51S_VMCS4_ENTRY_PREFLIGHT CTL_CODE(FILE_DEVICE_UNKNOWN,0x8CF,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51S_VMCS4_MAGIC 0x51345356
#define APPEX_51S_STATUS_BLOCKED 0
#define APPEX_51S_STATUS_PASS    1
#define APPEX_51S_ENTRY_PREFLIGHT_PASS_AUDIT_ONLY 1

typedef struct _APPEX_51S_VMCS4_INPUT {
    UINT32 Magic, StructSize;
    UINT32 EnableEntryPreflightOnce, AcknowledgeRisk;
    UINT32 RequireAllCpus, RequireNoVmlaunch, RequireNoVmresume, RequireNoGuestEntry;
    UINT32 RequireReadback, RequireVmEntryValidation, Reserved0, Reserved1;
} APPEX_51S_VMCS4_INPUT;

typedef struct _APPEX_51S_VMCS4_RESULT {
    UINT32 Magic, StructSize, StatusCode, Version;
    UINT32 CpuCount, EnteredCount, CompletedCount, ExpectedCpuCount;
    UINT64 EnteredMask, CompletedMask, ExpectedCpuMask;
    UINT32 BlockedByGate, InvalidInput, RequireAllCpusFailed, GateAllowed;
    UINT32 VmxonAttemptedCount, VmxonSucceededCount, VmxoffAttemptedCount, VmxoffSucceededCount;
    UINT32 VmclearAttemptedCount, VmclearSucceededCount, VmptrldAttemptedCount, VmptrldSucceededCount;
    UINT32 ControlWriteAttemptedCount, ControlWriteSucceededCount, ControlReadbackSucceededCount, HostWriteAttemptedCount;
    UINT32 HostWriteSucceededCount, HostReadbackSucceededCount, GuestWriteAttemptedCount, GuestWriteSucceededCount;
    UINT32 GuestReadbackSucceededCount, SegmentWriteAttemptedCount, SegmentWriteSucceededCount, SegmentReadbackSucceededCount;
    UINT32 FullVmcsSetupSucceededCount, FullVmcsReadbackSucceededCount, ControlValidationSucceededCount, HostValidationSucceededCount;
    UINT32 GuestValidationSucceededCount, SegmentValidationSucceededCount, Cr0FixedValidationSucceededCount, Cr4FixedValidationSucceededCount;
    UINT32 RflagsValidationSucceededCount, ActivityStateValidationSucceededCount, InterruptibilityValidationSucceededCount, TrValidationSucceededCount;
    UINT32 LdtrValidationSucceededCount, GdtrIdtrValidationSucceededCount, VmEntryPreflightSucceededCount, EntryPreflightClassification;
    UINT32 FutureVmlaunchReady, FutureVmlaunchBlockedReason, Cr4SetSucceededCount, Cr4RestoredCount;
    UINT32 RegionAllocatedCount, RegionFreedCount, VmcsAllocatedCount, VmcsFreedCount;
    UINT32 VmlaunchAttemptedCount, VmresumeAttemptedCount, GuestEnteredCount, InputEnableReceived;
    UINT32 AcknowledgeRiskReceived, RequireAllCpusReceived, RequireNoVmlaunchReceived, RequireNoVmresumeReceived;
    UINT32 RequireNoGuestEntryReceived, RequireReadbackReceived, RequireVmEntryValidationReceived, Reserved0;
    UINT64 FailureMask, ReadbackFailureMask, ValidationFailureMask, CleanupFailureMask;
    UINT64 FirstFailureCpu, FirstFailureStep, FirstFailureStatus, FirstVmInstructionError;
    UINT64 ControlWriteMask, HostWriteMask, GuestWriteMask, SegmentWriteMask;
    UINT64 ControlReadbackMask, HostReadbackMask, GuestReadbackMask, SegmentReadbackMask;
    UINT64 ControlValidationMask, HostValidationMask, GuestValidationMask, SegmentValidationMask;
    UINT64 EntryPreflightValidationMask, VmxonSucceededMask, VmclearSucceededMask, VmptrldSucceededMask;
    UINT64 VmxoffSucceededMask, Cr4RestoredMask, VmxonRegionFreedMask, VmcsRegionFreedMask;
} APPEX_51S_VMCS4_RESULT;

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

static void print_detail(const APPEX_51S_VMCS4_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("CpuCount=%u Expected=%u Entered=%u Completed=%u\n",
           r.CpuCount, r.ExpectedCpuCount, r.EnteredCount, r.CompletedCount);
    printf("EnteredMask=0x%llX CompletedMask=0x%llX ExpectedMask=0x%llX\n",
           r.EnteredMask, r.CompletedMask, r.ExpectedCpuMask);
    printf("FailureMask=0x%llX ReadbackFailureMask=0x%llX ValidationFailureMask=0x%llX CleanupFailureMask=0x%llX\n",
           r.FailureMask, r.ReadbackFailureMask, r.ValidationFailureMask, r.CleanupFailureMask);
    printf("FirstFailureCpu=%llu Step=%llu Status=0x%llX VmInstructionError=0x%llX\n",
           r.FirstFailureCpu, r.FirstFailureStep, r.FirstFailureStatus, r.FirstVmInstructionError);
    printf("EntryPreflightClassification=%u FutureVmlaunchReady=%u BlockedReason=%u\n",
           r.EntryPreflightClassification, r.FutureVmlaunchReady, r.FutureVmlaunchBlockedReason);
}

int main(int argc, char* argv[])
{
    bool enabled = false;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--enable-entry-preflight-once") == 0) enabled = true;
        if (strcmp(argv[i], "--blocked") == 0) enabled = false;
    }

    printf("=== 5.1S-VMCS4 Entry Preflight Validator ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : "BLOCKED");

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_51S_VMCS4_INPUT in;
    memset(&in, 0, sizeof(in));
    if (enabled) {
        in.Magic = APPEX_51S_VMCS4_MAGIC;
        in.StructSize = sizeof(in);
        in.EnableEntryPreflightOnce = 1;
        in.AcknowledgeRisk = 1;
        in.RequireAllCpus = 1;
        in.RequireNoVmlaunch = 1;
        in.RequireNoVmresume = 1;
        in.RequireNoGuestEntry = 1;
        in.RequireReadback = 1;
        in.RequireVmEntryValidation = 1;
    }

    APPEX_51S_VMCS4_RESULT r;
    memset(&r, 0, sizeof(r));
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(h,
                              IOCTL_APPEX_51S_VMCS4_ENTRY_PREFLIGHT,
                              enabled ? &in : NULL,
                              enabled ? sizeof(in) : 0,
                              &r,
                              sizeof(r),
                              &returned,
                              NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_51S_VMCS4_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Version", r.Version, 1);
    check_eq64("Returned", returned, sizeof(r));

    if (!enabled) {
        check_eq64("StatusCode", r.StatusCode, APPEX_51S_STATUS_BLOCKED);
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
    check_eq64("StatusCode", r.StatusCode, APPEX_51S_STATUS_PASS);
    check_eq64("EntryPreflightClassification", r.EntryPreflightClassification, APPEX_51S_ENTRY_PREFLIGHT_PASS_AUDIT_ONLY);
    check_eq64("FutureVmlaunchReady", r.FutureVmlaunchReady, 0);
    check_nonzero("FutureVmlaunchBlockedReason", r.FutureVmlaunchBlockedReason);
    check_nonzero("CpuCount", r.CpuCount);
    check_eq64("EnteredCount", r.EnteredCount, r.ExpectedCpuCount);
    check_eq64("CompletedCount", r.CompletedCount, r.ExpectedCpuCount);
    check_eq64("EnteredMask", r.EnteredMask, r.ExpectedCpuMask);
    check_eq64("CompletedMask", r.CompletedMask, r.ExpectedCpuMask);

    check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, r.ExpectedCpuCount);
    check_eq64("VmclearSucceededCount", r.VmclearSucceededCount, r.ExpectedCpuCount);
    check_eq64("VmptrldSucceededCount", r.VmptrldSucceededCount, r.ExpectedCpuCount);
    check_eq64("FullVmcsSetupSucceededCount", r.FullVmcsSetupSucceededCount, r.ExpectedCpuCount);
    check_eq64("FullVmcsReadbackSucceededCount", r.FullVmcsReadbackSucceededCount, r.ExpectedCpuCount);
    check_eq64("ControlValidationSucceededCount", r.ControlValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("HostValidationSucceededCount", r.HostValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("GuestValidationSucceededCount", r.GuestValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("SegmentValidationSucceededCount", r.SegmentValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("Cr0FixedValidationSucceededCount", r.Cr0FixedValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("Cr4FixedValidationSucceededCount", r.Cr4FixedValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("RflagsValidationSucceededCount", r.RflagsValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("ActivityStateValidationSucceededCount", r.ActivityStateValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("InterruptibilityValidationSucceededCount", r.InterruptibilityValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("TrValidationSucceededCount", r.TrValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("LdtrValidationSucceededCount", r.LdtrValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("GdtrIdtrValidationSucceededCount", r.GdtrIdtrValidationSucceededCount, r.ExpectedCpuCount);
    check_eq64("VmEntryPreflightSucceededCount", r.VmEntryPreflightSucceededCount, r.ExpectedCpuCount);
    check_eq64("EntryPreflightValidationMask", r.EntryPreflightValidationMask, r.ExpectedCpuMask);

    check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
    check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
    check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
    check_eq64("VmxoffSucceededCount", r.VmxoffSucceededCount, r.ExpectedCpuCount);
    check_eq64("Cr4RestoredCount", r.Cr4RestoredCount, r.ExpectedCpuCount);
    check_eq64("RegionFreedCount", r.RegionFreedCount, r.ExpectedCpuCount);
    check_eq64("VmcsFreedCount", r.VmcsFreedCount, r.ExpectedCpuCount);
    check_eq64("FailureMask", r.FailureMask, 0);
    check_eq64("ReadbackFailureMask", r.ReadbackFailureMask, 0);
    check_eq64("ValidationFailureMask", r.ValidationFailureMask, 0);
    check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);

    printf("\nClassification: PASS audit-only, NOT READY for real VMLAUNCH\n");

    if (failCount) {
        print_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
