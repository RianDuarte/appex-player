// test_52d_shm2_stub_variation.cpp
// 5.2D-SHM2: Shared memory stub variation, multi-field write, no VMRESUME

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_52D_SHM2_STUB_VARIATION CTL_CODE(FILE_DEVICE_UNKNOWN,0x8D9,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_52D_MAGIC                 0x32444853
#define APPEX_52D_STATUS_BLOCKED        0
#define APPEX_52D_STATUS_PASS           1
#define APPEX_52D_SHM_MAGIC_EXPECTED    0x415050455853484DULL
#define APPEX_52D_PATTERN_A             0x1111222233334444ULL
#define APPEX_52D_PATTERN_B             0x5555666677778888ULL
#define APPEX_52D_PATTERN_C             0x99AABBCCDDEEFF00ULL

typedef struct _APPEX_52D_INPUT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 EnableShm2SingleShot;
    UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only;
    UINT32 RequireSharedMemory;
    UINT32 RequireHostReadback;
    UINT32 RequireNoVmresume;
    UINT32 RequireNoQemu;
    UINT32 RequireNoLinux;
    UINT32 RequireNoAndroid;
    UINT32 RequireNoAllCpu;
    UINT32 RequireLeakCheck;
    UINT32 RequireNoDoubleCleanup;
} APPEX_52D_INPUT;

typedef struct _APPEX_52D_RESULT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 StatusCode;
    UINT32 CpuCount;
    UINT32 TargetCpu;
    UINT32 TargetCpuCount;
    UINT32 BlockedByGate;
    UINT32 InvalidInput;
    UINT32 QemuBlockedConfirmed;
    UINT32 AndroidNotAttempted;
    UINT32 LinuxNotAttempted;
    UINT32 AllCpuNotAttempted;
    UINT32 SharedMemoryAllocated;
    UINT32 SharedMemoryNonPaged;
    UINT32 SharedMemoryPhysicalValid;
    UINT32 SharedMemoryMappedForGuest;
    UINT32 SharedMemoryZeroedBeforeLaunch;
    UINT32 SharedMemoryOwnedByContext;
    UINT32 SharedMemoryFreedByContext;
    UINT32 SharedMemoryPaBelow4G;
    UINT32 SharedMemoryIdentityMapped;
    UINT32 SharedMemoryNotReadAfterFree;
    UINT32 GuestStubPatchedForShm;
    UINT32 GuestMagicWritePlanned;
    UINT32 GuestMagicWriteValidated;
    UINT32 PatternAValidated;
    UINT32 PatternBValidated;
    UINT32 PatternCValidated;
    UINT32 ChecksumValidated;
    UINT32 StubPhaseValidated;
    UINT32 StubCompletedValidated;
    UINT32 MultiFieldWriteValidated;
    UINT32 Shm2VariationValidated;
    UINT32 HostReadbackValidated;
    UINT32 ActiveSet;
    UINT32 ActiveAlreadySetBlocked;
    UINT32 ActiveCleared;
    UINT32 GlobalLaunchGuardUsed;
    UINT32 GlobalLaunchGuardCleared;
    UINT32 CleanupStarted;
    UINT32 CleanupFinished;
    UINT32 DoubleCleanupPrevented;
    UINT32 LeakCheckPassed;
    UINT32 NoPageableMemoryUsed;
    UINT32 RuntimeBlockedDueToFixMode;
    UINT32 VmxonSucceededCount;
    UINT32 VmclearSucceededCount;
    UINT32 VmptrldSucceededCount;
    UINT32 GuestReadinessSucceededCount;
    UINT32 VmcsSetupSucceededCount;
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
    UINT64 SharedMemoryVa;
    UINT64 SharedMemoryPa;
    UINT64 SharedMemorySize;
    UINT64 ExpectedMagic;
    UINT64 ObservedMagic;
    UINT64 ObservedVersion;
    UINT64 ObservedSequence;
    UINT64 ObservedGuestState;
    UINT64 ObservedPatternA;
    UINT64 ObservedPatternB;
    UINT64 ObservedPatternC;
    UINT64 ExpectedChecksum;
    UINT64 ObservedChecksum;
    UINT64 ObservedStubPhase;
    UINT64 ObservedStubCompleted;
    UINT64 ExitReason;
    UINT64 ExitQualification;
    UINT64 GuestRipOnExit;
    UINT64 GuestRspOnExit;
    UINT64 GuestRflagsOnExit;
    UINT64 VmxInstructionError;
    UINT64 FailureMask;
    UINT64 CleanupFailureMask;
} APPEX_52D_RESULT;

static int passCount = 0;
static int failCount = 0;

static void check_eq64(const char* name, unsigned long long actual, unsigned long long expected)
{
    if (actual == expected) { ++passCount; printf("  PASS: %s = 0x%llX\n", name, actual); }
    else { ++failCount; printf("  FAIL: %s = 0x%llX expected 0x%llX\n", name, actual, expected); }
}

static void check_true(const char* name, bool value)
{
    if (value) { ++passCount; printf("  PASS: %s\n", name); }
    else { ++failCount; printf("  FAIL: %s\n", name); }
}

static void fill_valid_input(APPEX_52D_INPUT* in)
{
    memset(in, 0, sizeof(*in));
    in->Magic = APPEX_52D_MAGIC;
    in->StructSize = sizeof(*in);
    in->EnableShm2SingleShot = 1;
    in->AcknowledgeRisk = 1;
    in->RequireCpu0Only = 1;
    in->RequireSharedMemory = 1;
    in->RequireHostReadback = 1;
    in->RequireNoVmresume = 1;
    in->RequireNoQemu = 1;
    in->RequireNoLinux = 1;
    in->RequireNoAndroid = 1;
    in->RequireNoAllCpu = 1;
    in->RequireLeakCheck = 1;
    in->RequireNoDoubleCleanup = 1;
}

static void print_detail(const APPEX_52D_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("Status=%u Blocked=%u\n", r.StatusCode, r.BlockedByGate);
    printf("VMLAUNCH=%u/%u Guest=%u VMEXIT=%u HLT=%u VMRESUME=%u\n",
           r.VmlaunchAttemptedCount, r.VmlaunchSucceededCount, r.GuestEnteredCount,
           r.VmexitObservedCount, r.HltExitObservedCount, r.VmresumeAttemptedCount);
    printf("PatternA=%llx B=%llx C=%llx\n", r.ObservedPatternA, r.ObservedPatternB, r.ObservedPatternC);
}

int main(int argc, char* argv[])
{
    bool validRequest = false;
    bool explicitMode = false;
    bool safetyAuditMode = false;
    bool enabledMode = false;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--blocked") == 0) {
            explicitMode = true; validRequest = false;
        } else if (strcmp(argv[i], "--audit-only") == 0) {
            explicitMode = true; validRequest = true; safetyAuditMode = false;
        } else if (strcmp(argv[i], "--fix-safety-audit") == 0) {
            explicitMode = true; validRequest = true; safetyAuditMode = true;
        } else if (strcmp(argv[i], "--enable-shm2-single-shot") == 0 ||
                   strcmp(argv[i], "--enabled") == 0) {
            explicitMode = true; validRequest = true; enabledMode = true;
        }
    }

    if (!explicitMode) {
        printf("usage: test_52d_shm2_stub_variation.exe --blocked | --audit-only | --fix-safety-audit | --enable-shm2-single-shot\n");
        return 2;
    }

    printf("=== 5.2D-SHM2 Stub Variation ===\n");
    printf("Mode: %s\n\n", enabledMode ? "ENABLED-SINGLE-SHOT" :
                            (safetyAuditMode ? "FIX-SAFETY-AUDIT" :
                             (validRequest ? "AUDIT-ONLY" : "BLOCKED-INVALID-INPUT")));

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_52D_INPUT in;
    APPEX_52D_RESULT r;
    DWORD returned = 0;
    memset(&r, 0, sizeof(r));
    fill_valid_input(&in);

    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_52D_SHM2_STUB_VARIATION,
                              validRequest ? &in : NULL,
                              validRequest ? sizeof(in) : 0,
                              &r, sizeof(r), &returned, NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_52D_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Returned", returned, sizeof(r));

    if (enabledMode) {
        check_eq64("StatusCode", r.StatusCode, APPEX_52D_STATUS_PASS);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 1);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 1);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 1);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 1);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 1);
        check_true("ExitReason == 0xC (HLT)", (r.ExitReason & 0xFFFF) == 0xC);
        check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
        check_eq64("SharedMemoryAllocated", r.SharedMemoryAllocated, 1);
        check_eq64("SharedMemoryZeroedBeforeLaunch", r.SharedMemoryZeroedBeforeLaunch, 1);
        check_eq64("ExpectedMagic", r.ExpectedMagic, APPEX_52D_SHM_MAGIC_EXPECTED);
        check_eq64("ObservedMagic", r.ObservedMagic, APPEX_52D_SHM_MAGIC_EXPECTED);
        check_eq64("ObservedVersion", r.ObservedVersion, 1);
        check_eq64("ObservedSequence", r.ObservedSequence, 1);
        check_eq64("ObservedGuestState", r.ObservedGuestState, 0x0052D52DULL);
        check_eq64("ObservedPatternA", r.ObservedPatternA, APPEX_52D_PATTERN_A);
        check_eq64("ObservedPatternB", r.ObservedPatternB, APPEX_52D_PATTERN_B);
        check_eq64("ObservedPatternC", r.ObservedPatternC, APPEX_52D_PATTERN_C);
        check_true("ObservedStubPhase", r.ObservedStubPhase == 0x0052DULL);
        check_true("ObservedStubCompleted", r.ObservedStubCompleted == 1);
        UINT64 expectedCs = APPEX_52D_SHM_MAGIC_EXPECTED ^ APPEX_52D_PATTERN_A ^
                            APPEX_52D_PATTERN_B ^ APPEX_52D_PATTERN_C ^ 1ULL;
        check_eq64("ExpectedChecksum", r.ExpectedChecksum, expectedCs);
        check_eq64("ObservedChecksum", r.ObservedChecksum, expectedCs);
        check_eq64("PatternAValidated", r.PatternAValidated, 1);
        check_eq64("PatternBValidated", r.PatternBValidated, 1);
        check_eq64("PatternCValidated", r.PatternCValidated, 1);
        check_eq64("ChecksumValidated", r.ChecksumValidated, 1);
        check_eq64("StubPhaseValidated", r.StubPhaseValidated, 1);
        check_eq64("StubCompletedValidated", r.StubCompletedValidated, 1);
        check_eq64("MultiFieldWriteValidated", r.MultiFieldWriteValidated, 1);
        check_eq64("Shm2VariationValidated", r.Shm2VariationValidated, 1);
        check_eq64("GuestMagicWriteValidated", r.GuestMagicWriteValidated, 1);
        check_eq64("HostReadbackValidated", r.HostReadbackValidated, 1);
        check_eq64("GuestStubPatchedForShm", r.GuestStubPatchedForShm, 1);
        check_eq64("ActiveSet", r.ActiveSet, 1);
        check_eq64("ActiveCleared", r.ActiveCleared, 1);
        check_eq64("GlobalLaunchGuardUsed", r.GlobalLaunchGuardUsed, 1);
        check_eq64("GlobalLaunchGuardCleared", r.GlobalLaunchGuardCleared, 1);
        check_eq64("SharedMemoryFreedByContext", r.SharedMemoryFreedByContext, 1);
        check_eq64("SharedMemoryNotReadAfterFree", r.SharedMemoryNotReadAfterFree, 1);
        check_eq64("DoubleCleanupPrevented", r.DoubleCleanupPrevented, 1);
        check_eq64("LeakCheckPassed", r.LeakCheckPassed, 1);
        check_eq64("VmxoffSucceededCount", r.VmxoffSucceededCount, 1);
        check_eq64("Cr4RestoredCount", r.Cr4RestoredCount, 1);
        check_eq64("CleanupSucceededCount", r.CleanupSucceededCount, 1);
        check_eq64("FailureMask", r.FailureMask, 0);
        check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);
        check_eq64("CompletionIrqlValid", r.CompletionIrqlValid, 1);
        check_true("CompletionIrqlSafeForIoComplete", r.CompletionIrqlSafeForIoComplete == 1);
    } else {
        check_eq64("StatusCode", r.StatusCode, APPEX_52D_STATUS_BLOCKED);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);

        if (validRequest) {
            check_eq64("BlockedByGate", r.BlockedByGate, 1);
            check_eq64("SharedMemoryAllocated", r.SharedMemoryAllocated, 0);
            check_true("CompletionIrqlValid", r.CompletionIrqlValid == 1);
        } else {
            check_true("BlockedByGateOrInvalidInput", r.BlockedByGate || r.InvalidInput);
        }

        if (safetyAuditMode && validRequest) {
            check_eq64("DoubleCleanupPrevented", r.DoubleCleanupPrevented, 1);
            check_eq64("LeakCheckPassed", r.LeakCheckPassed, 1);
            check_eq64("NoPageableMemoryUsed", r.NoPageableMemoryUsed, 1);
            check_true("CompletionIrqlSafeForIoComplete", r.CompletionIrqlSafeForIoComplete == 1);
        }
    }

    if (failCount) print_detail(r);

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
