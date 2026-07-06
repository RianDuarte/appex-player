// test_51r_vmcs3_full_setup_audit.cpp
// 5.1R-VMCS3: Full VMCS setup audit + VMWRITE/VMREAD validation, no VMLAUNCH.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_51R_VMCS3_FULL_SETUP_AUDIT CTL_CODE(FILE_DEVICE_UNKNOWN,0x8CE,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_51R_VMCS3_MAGIC 0x5133564D
#define APPEX_51R_STATUS_BLOCKED 0
#define APPEX_51R_STATUS_PASS    1

typedef struct _APPEX_51R_VMCS3_INPUT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 EnableVmcsFullSetupOnce;
    UINT32 AcknowledgeRisk;
    UINT32 RequireAllCpus;
    UINT32 RequireNoVmlaunch;
    UINT32 RequireReadback;
    UINT32 Reserved;
} APPEX_51R_VMCS3_INPUT;

typedef struct _APPEX_51R_VMCS3_RESULT {
    UINT32 Magic, StructSize, StatusCode, Version;
    UINT32 CpuCount, EnteredCount, CompletedCount, ExpectedCpuCount;
    UINT64 EnteredMask, CompletedMask, ExpectedCpuMask;
    UINT32 BlockedByGate, InvalidInput, RequireAllCpusFailed, GateAllowed;
    UINT32 VmxonAttemptedCount, VmxonSucceededCount, VmxoffAttemptedCount, VmxoffSucceededCount;
    UINT32 VmclearAttemptedCount, VmclearSucceededCount, VmptrldAttemptedCount, VmptrldSucceededCount;
    UINT32 ControlWriteAttemptedCount, ControlWriteSucceededCount, ControlReadbackSucceededCount, HostWriteAttemptedCount;
    UINT32 HostWriteSucceededCount, HostReadbackSucceededCount, GuestWriteAttemptedCount, GuestWriteSucceededCount;
    UINT32 GuestReadbackSucceededCount, SegmentWriteAttemptedCount, SegmentWriteSucceededCount, SegmentReadbackSucceededCount;
    UINT32 Cr4SetSucceededCount, Cr4RestoredCount, RegionAllocatedCount, RegionFreedCount;
    UINT32 VmcsAllocatedCount, VmcsFreedCount, VmlaunchAttemptedCount, VmresumeAttemptedCount;
    UINT32 GuestEnteredCount, InputEnableReceived, AcknowledgeRiskReceived, RequireAllCpusReceived;
    UINT32 RequireNoVmlaunchReceived, RequireReadbackReceived, Reserved0, Reserved1;
    UINT64 FailureMask, ReadbackFailureMask, CleanupFailureMask;
    UINT64 FirstFailureCpu, FirstFailureStep, FirstFailureStatus, FirstVmInstructionError;
    UINT64 ControlWriteMask, HostWriteMask, GuestWriteMask, SegmentWriteMask;
    UINT64 ControlReadbackMask, HostReadbackMask, GuestReadbackMask, SegmentReadbackMask;
    UINT64 VmxonSucceededMask, VmclearSucceededMask, VmptrldSucceededMask, VmxoffSucceededMask;
    UINT64 Cr4RestoredMask, VmxonRegionFreedMask, VmcsRegionFreedMask;
} APPEX_51R_VMCS3_RESULT;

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

static void print_failure_detail(const APPEX_51R_VMCS3_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("CpuCount=%u ExpectedCpuCount=%u Entered=%u Completed=%u\n",
           r.CpuCount, r.ExpectedCpuCount, r.EnteredCount, r.CompletedCount);
    printf("EnteredMask=0x%llX CompletedMask=0x%llX ExpectedMask=0x%llX\n",
           r.EnteredMask, r.CompletedMask, r.ExpectedCpuMask);
    printf("FailureMask=0x%llX ReadbackFailureMask=0x%llX CleanupFailureMask=0x%llX\n",
           r.FailureMask, r.ReadbackFailureMask, r.CleanupFailureMask);
    printf("FirstFailureCpu=%llu Step=%llu Status=0x%llX VmInstructionError=0x%llX\n",
           r.FirstFailureCpu, r.FirstFailureStep, r.FirstFailureStatus, r.FirstVmInstructionError);
}

int main(int argc, char* argv[])
{
    bool blocked = false;
    bool enabled = false;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--blocked") == 0) blocked = true;
        if (strcmp(argv[i], "--enable-vmcs-full-setup-once") == 0) enabled = true;
    }

    if (!blocked && !enabled) {
        blocked = true;
    }

    printf("=== 5.1R-VMCS3 Full VMCS Setup Audit ===\n");
    printf("Mode: %s\n\n", enabled ? "ENABLED" : "BLOCKED");

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_51R_VMCS3_INPUT in;
    memset(&in, 0, sizeof(in));
    if (enabled) {
        in.Magic = APPEX_51R_VMCS3_MAGIC;
        in.StructSize = sizeof(in);
        in.EnableVmcsFullSetupOnce = 1;
        in.AcknowledgeRisk = 1;
        in.RequireAllCpus = 1;
        in.RequireNoVmlaunch = 1;
        in.RequireReadback = 1;
    }

    APPEX_51R_VMCS3_RESULT r;
    memset(&r, 0, sizeof(r));
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(h,
                              IOCTL_APPEX_51R_VMCS3_FULL_SETUP_AUDIT,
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

    check_eq64("Magic", r.Magic, APPEX_51R_VMCS3_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Version", r.Version, 1);
    check_eq64("Returned", returned, sizeof(r));

    if (blocked) {
        check_eq64("StatusCode", r.StatusCode, APPEX_51R_STATUS_BLOCKED);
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
    check_eq64("StatusCode", r.StatusCode, APPEX_51R_STATUS_PASS);
    check_nonzero("CpuCount", r.CpuCount);
    check_eq64("EnteredCount", r.EnteredCount, r.ExpectedCpuCount);
    check_eq64("CompletedCount", r.CompletedCount, r.ExpectedCpuCount);
    check_eq64("EnteredMask", r.EnteredMask, r.ExpectedCpuMask);
    check_eq64("CompletedMask", r.CompletedMask, r.ExpectedCpuMask);

    check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, r.ExpectedCpuCount);
    check_eq64("VmclearSucceededCount", r.VmclearSucceededCount, r.ExpectedCpuCount);
    check_eq64("VmptrldSucceededCount", r.VmptrldSucceededCount, r.ExpectedCpuCount);
    check_eq64("ControlWriteSucceededCount", r.ControlWriteSucceededCount, r.ExpectedCpuCount);
    check_eq64("ControlReadbackSucceededCount", r.ControlReadbackSucceededCount, r.ExpectedCpuCount);
    check_eq64("HostWriteSucceededCount", r.HostWriteSucceededCount, r.ExpectedCpuCount);
    check_eq64("HostReadbackSucceededCount", r.HostReadbackSucceededCount, r.ExpectedCpuCount);
    check_eq64("GuestWriteSucceededCount", r.GuestWriteSucceededCount, r.ExpectedCpuCount);
    check_eq64("GuestReadbackSucceededCount", r.GuestReadbackSucceededCount, r.ExpectedCpuCount);
    check_eq64("SegmentWriteSucceededCount", r.SegmentWriteSucceededCount, r.ExpectedCpuCount);
    check_eq64("SegmentReadbackSucceededCount", r.SegmentReadbackSucceededCount, r.ExpectedCpuCount);
    check_eq64("VmxoffSucceededCount", r.VmxoffSucceededCount, r.ExpectedCpuCount);
    check_eq64("Cr4RestoredCount", r.Cr4RestoredCount, r.ExpectedCpuCount);
    check_eq64("RegionFreedCount", r.RegionFreedCount, r.ExpectedCpuCount);
    check_eq64("VmcsFreedCount", r.VmcsFreedCount, r.ExpectedCpuCount);

    check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
    check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
    check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
    check_eq64("FailureMask", r.FailureMask, 0);
    check_eq64("ReadbackFailureMask", r.ReadbackFailureMask, 0);
    check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);

    if (failCount) {
        print_failure_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
