// test_52b_52f_shm_magic.cpp
// 5.2B-FIX1: shared-memory stub safety audit. No enabled mode.

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_52B_52F_SHM_MAGIC CTL_CODE(FILE_DEVICE_UNKNOWN,0x8D8,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_52B52F_MAGIC 0x524D4853
#define APPEX_52B52F_STATUS_BLOCKED 0
#define APPEX_52B52F_STATUS_PASS 1
#define APPEX_SHM_MAGIC_EXPECTED 0x415050455853484DULL

typedef struct _APPEX_52B52F_INPUT {
    UINT32 Magic;
    UINT32 StructSize;
    UINT32 EnableShmMagicSingleShot;
    UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only;
    UINT32 RequirePersistentLifecycleModule;
    UINT32 RequireSharedMemory;
    UINT32 RequireGuestMagicWrite;
    UINT32 RequireHostReadback;
    UINT32 RequireNoVmresume;
    UINT32 RequireNoQemu;
    UINT32 RequireNoLinux;
    UINT32 RequireNoAndroid;
    UINT32 RequireNoAllCpu;
    UINT32 RequireLeakCheck;
    UINT32 RequireNoDoubleCleanup;
} APPEX_52B52F_INPUT;

typedef struct _APPEX_52B52F_RESULT {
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
    UINT32 PersistentLifecycleModulePresent;
    UINT32 PersistentContextAllocated;
    UINT32 PersistentContextNonPaged;
    UINT32 PersistentAllocatorsReady;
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
    UINT32 GuestSequenceValidated;
    UINT32 HostReadbackValidated;
    UINT32 GuestStubKeepsCliBeforeHlt;
    UINT32 GuestStubUsesPhysicalAddress;
    UINT32 GuestStubUsesValid32BitEncoding;
    UINT32 FutureFramebufferStillReservedOnly;
    UINT32 ActiveSet;
    UINT32 ActiveAlreadySetBlocked;
    UINT32 ActiveCleared;
    UINT32 GlobalLaunchGuardUsed;
    UINT32 GlobalLaunchGuardCleared;
    UINT32 CleanupStarted;
    UINT32 CleanupFinished;
    UINT32 DoubleCleanupPrevented;
    UINT32 LeakCheckPassed;
    UINT32 CleanupAllFailurePathsCovered;
    UINT32 NoPageableMemoryUsed;
    UINT32 RuntimeBlockedDueToFixMode;
    UINT32 Fix2StubPatchBoundsChecked;
    UINT32 Fix2Magic64WrittenAsTwo32BitStores;
    UINT32 Fix2NoHostVaUsedAsGuestGpa;
    UINT32 Fix2SharedMemoryReadBeforeCleanupOnly;
    UINT32 Fix2PointersZeroedAfterFree;
    UINT32 Fix2GlobalGuardClearedOnAllFailures;
    UINT32 Fix2LegacyPathsSharedMemoryDisabled;
    UINT32 Fix2SourceRiskAuditPass;
    UINT32 PostCleanupStatusUsesSnapshot;
    UINT32 HandlerDoesNotMapFreedResource;
    UINT32 ResultDoesNotDependOnZeroedContext;
    UINT32 PostCleanupPassConditionUsesCopiedValues;
    UINT32 MapResourceStateNotUsedAfterCleanup;
    UINT32 RuntimeResultSnapshotContractPassed;
    UINT32 HardblockRemovedOrInactive;
    UINT32 GateClosed;
    UINT32 RuntimeBlockedByGate;
    UINT32 NoHardblockRequiredForSafety;
    UINT32 EmergencyHardblockRetired;
    UINT32 NormalGatedRuntimeReady;
    UINT32 RuntimeAllowedOnlyWhenGateOpen;
    UINT32 GateClosedBlocksBeforeAllocation;
    UINT32 GateClosedBlocksBeforeVmxon;
    UINT32 GateClosedBlocksBeforeVmlaunch;
    UINT32 EnabledSingleShotOnly;
    UINT32 Legacy52aCompatibilityPassed;
    UINT32 Regression51zPassed;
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
    UINT64 ExitReason;
    UINT64 ExitQualification;
    UINT64 GuestRipOnExit;
    UINT64 GuestRspOnExit;
    UINT64 GuestRflagsOnExit;
    UINT64 VmxInstructionError;
    UINT64 FailureMask;
    UINT64 CleanupFailureMask;
} APPEX_52B52F_RESULT;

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

static void fill_valid_blocked_input(APPEX_52B52F_INPUT* in)
{
    memset(in, 0, sizeof(*in));
    in->Magic = APPEX_52B52F_MAGIC;
    in->StructSize = sizeof(*in);
    in->EnableShmMagicSingleShot = 1;
    in->AcknowledgeRisk = 1;
    in->RequireCpu0Only = 1;
    in->RequirePersistentLifecycleModule = 1;
    in->RequireSharedMemory = 1;
    in->RequireGuestMagicWrite = 1;
    in->RequireHostReadback = 1;
    in->RequireNoVmresume = 1;
    in->RequireNoQemu = 1;
    in->RequireNoLinux = 1;
    in->RequireNoAndroid = 1;
    in->RequireNoAllCpu = 1;
    in->RequireLeakCheck = 1;
    in->RequireNoDoubleCleanup = 1;
}

static void print_detail(const APPEX_52B52F_RESULT& r)
{
    printf("\n--- Detail ---\n");
    printf("Status=%u Blocked=%u Invalid=%u RuntimeBlocked=%u\n",
           r.StatusCode, r.BlockedByGate, r.InvalidInput, r.RuntimeBlockedDueToFixMode);
    printf("SHM alloc=%u phys=%u mapped=%u pa32=%u identity=%u noUaf=%u\n",
           r.SharedMemoryAllocated, r.SharedMemoryPhysicalValid,
           r.SharedMemoryMappedForGuest, r.SharedMemoryPaBelow4G,
           r.SharedMemoryIdentityMapped, r.SharedMemoryNotReadAfterFree);
    printf("Stub patched=%u planned=%u cliHlt=%u phys=%u enc32=%u\n",
           r.GuestStubPatchedForShm, r.GuestMagicWritePlanned,
           r.GuestStubKeepsCliBeforeHlt, r.GuestStubUsesPhysicalAddress,
           r.GuestStubUsesValid32BitEncoding);
    printf("Active set=%u already=%u cleared=%u globalUsed=%u globalCleared=%u\n",
           r.ActiveSet, r.ActiveAlreadySetBlocked, r.ActiveCleared,
           r.GlobalLaunchGuardUsed, r.GlobalLaunchGuardCleared);
    printf("Cleanup started=%u finished=%u double=%u leak=%u allPaths=%u noPage=%u\n",
           r.CleanupStarted, r.CleanupFinished, r.DoubleCleanupPrevented,
           r.LeakCheckPassed, r.CleanupAllFailurePathsCovered,
           r.NoPageableMemoryUsed);
    printf("VMXON=%u VMLAUNCH=%u/%u Guest=%u VMRESUME=%u\n",
           r.VmxonSucceededCount, r.VmlaunchAttemptedCount,
           r.VmlaunchSucceededCount, r.GuestEnteredCount,
           r.VmresumeAttemptedCount);
}

int main(int argc, char* argv[])
{
    bool validBlockedRequest = false;
    bool explicitMode = false;
    bool fix2Mode = false;
    bool enabledMode = false;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--enable-shm-magic-single-shot") == 0 ||
            strcmp(argv[i], "--enabled") == 0) {
            explicitMode = true;
            enabledMode = true;
        }
        if (strcmp(argv[i], "--blocked") == 0) {
            explicitMode = true;
            validBlockedRequest = false;
        } else if (strcmp(argv[i], "--audit-only") == 0 ||
                   strcmp(argv[i], "--fix1-safety-audit") == 0) {
            explicitMode = true;
            validBlockedRequest = true;
        } else if (strcmp(argv[i], "--fix2-safety-audit") == 0) {
            explicitMode = true;
            validBlockedRequest = true;
            fix2Mode = true;
        } else if (strcmp(argv[i], "--fix3-lifetime-contract-audit") == 0) {
            explicitMode = true;
            validBlockedRequest = true;
            fix2Mode = true;
        } else if (strcmp(argv[i], "--fix4-post-cleanup-status-audit") == 0) {
            explicitMode = true;
            validBlockedRequest = true;
            fix2Mode = true;
        }
    }

    if (!explicitMode) {
        printf("usage: test_52b_52f_shm_magic.exe --blocked | --audit-only | --fix1-safety-audit | --fix2-safety-audit | --fix3-lifetime-contract-audit | --fix4-post-cleanup-status-audit\n");
        return 2;
    }

    bool fix4Mode = false;
    const char* modeLabel = "BLOCKED-INVALID-INPUT";
    if (validBlockedRequest) {
        modeLabel = fix2Mode ? "FIX2-SAFETY-AUDIT" : "FIX1-SAFETY-AUDIT";
    }
    for (int i = 1; i < argc; ++i) {
        if (enabledMode) {
            modeLabel = "ENABLED-SINGLE-SHOT";
            break;
        }
        if (strcmp(argv[i], "--fix3-lifetime-contract-audit") == 0) {
            modeLabel = "FIX3-LIFETIME-CONTRACT-AUDIT";
            break;
        }
        if (strcmp(argv[i], "--fix4-post-cleanup-status-audit") == 0) {
            modeLabel = "FIX4-POST-CLEANUP-STATUS-AUDIT";
            fix4Mode = true;
            break;
        }
    }

    if (enabledMode) {
        printf("=== 5.2B-ENABLED2 Shared Memory Magic Runtime ===\n");
    } else {
        printf("=== 5.2B-FIX4 Post-Cleanup Status Checker Audit ===\n");
    }
    printf("Mode: %s\n\n", modeLabel);

    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open %ls err=%lu\n", APPEX_DEVICE, GetLastError());
        return 1;
    }

    APPEX_52B52F_INPUT in;
    APPEX_52B52F_RESULT r;
    DWORD returned = 0;
    memset(&r, 0, sizeof(r));
    fill_valid_blocked_input(&in);

    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_52B_52F_SHM_MAGIC,
                              (validBlockedRequest || enabledMode) ? &in : NULL,
                              (validBlockedRequest || enabledMode) ? sizeof(in) : 0,
                              &r, sizeof(r), &returned, NULL);
    CloseHandle(h);

    if (!ok) {
        printf("FAIL: IOCTL err=%lu\n", GetLastError());
        return 1;
    }

    check_eq64("Magic", r.Magic, APPEX_52B52F_MAGIC);
    check_eq64("StructSize", r.StructSize, sizeof(r));
    check_eq64("Returned", returned, sizeof(r));

    if (enabledMode) {
        check_eq64("StatusCode", r.StatusCode, APPEX_52B52F_STATUS_PASS);
        check_eq64("QemuBlockedConfirmed", r.QemuBlockedConfirmed, 1);
        check_eq64("AndroidNotAttempted", r.AndroidNotAttempted, 1);
        check_eq64("LinuxNotAttempted", r.LinuxNotAttempted, 1);
        check_eq64("AllCpuNotAttempted", r.AllCpuNotAttempted, 1);
        check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, 1);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 1);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 1);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 1);
        check_eq64("VmexitObservedCount", r.VmexitObservedCount, 1);
        check_eq64("HltExitObservedCount", r.HltExitObservedCount, 1);
        check_true("ExitReason == 0xC (HLT)", (r.ExitReason & 0xFFFF) == 0xC);
        check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
        check_eq64("SharedMemoryAllocated", r.SharedMemoryAllocated, 1);
        check_eq64("SharedMemoryNonPaged", r.SharedMemoryNonPaged, 1);
        check_true("SharedMemoryPa > 0", r.SharedMemoryPa > 0);
        check_eq64("SharedMemoryPaBelow4G", r.SharedMemoryPaBelow4G, 1);
        check_eq64("SharedMemoryIdentityMapped", r.SharedMemoryIdentityMapped, 1);
        check_eq64("SharedMemoryZeroedBeforeLaunch", r.SharedMemoryZeroedBeforeLaunch, 1);
        check_eq64("GuestMagicWritePlanned", r.GuestMagicWritePlanned, 1);
        check_eq64("GuestMagicWriteValidated", r.GuestMagicWriteValidated, 1);
        check_eq64("GuestSequenceValidated", r.GuestSequenceValidated, 1);
        check_eq64("HostReadbackValidated", r.HostReadbackValidated, 1);
        check_eq64("ExpectedMagic", r.ExpectedMagic, APPEX_SHM_MAGIC_EXPECTED);
        check_eq64("ObservedMagic", r.ObservedMagic, APPEX_SHM_MAGIC_EXPECTED);
        check_eq64("ObservedVersion", r.ObservedVersion, 1);
        check_eq64("ObservedSequence", r.ObservedSequence, 1);
        check_eq64("ObservedGuestState", r.ObservedGuestState, 0x52B52F);
        check_eq64("CompletionIrqlValid", r.CompletionIrqlValid, 1);
        check_eq64("CompletionIrqlSafeForIoComplete", r.CompletionIrqlSafeForIoComplete, 1);
        check_true("CompletionIrql <= DISPATCH_LEVEL", r.CompletionIrql <= 2);
    } else {
        check_eq64("StatusCode", r.StatusCode, APPEX_52B52F_STATUS_BLOCKED);
        check_eq64("QemuBlockedConfirmed", r.QemuBlockedConfirmed, 1);
        check_eq64("AndroidNotAttempted", r.AndroidNotAttempted, 1);
        check_eq64("LinuxNotAttempted", r.LinuxNotAttempted, 1);
        check_eq64("AllCpuNotAttempted", r.AllCpuNotAttempted, 1);
        check_eq64("VmxonSucceededCount", r.VmxonSucceededCount, 0);
        check_eq64("VmlaunchAttemptedCount", r.VmlaunchAttemptedCount, 0);
        check_eq64("VmlaunchSucceededCount", r.VmlaunchSucceededCount, 0);
        check_eq64("GuestEnteredCount", r.GuestEnteredCount, 0);
        check_eq64("VmresumeAttemptedCount", r.VmresumeAttemptedCount, 0);
        check_eq64("CompletionIrqlValid", r.CompletionIrqlValid, 1);
        check_eq64("CompletionIrqlSafeForIoComplete", r.CompletionIrqlSafeForIoComplete, 1);
        check_true("CompletionIrql <= DISPATCH_LEVEL", r.CompletionIrql <= 2);
    }

    if (!enabledMode && validBlockedRequest) {
        check_eq64("BlockedByGate", r.BlockedByGate, 1);
        check_eq64("RuntimeBlockedDueToFixMode", r.RuntimeBlockedDueToFixMode, 1);
        check_eq64("SharedMemoryAllocated", r.SharedMemoryAllocated, 0);
        check_eq64("GuestStubPatchedForShm", r.GuestStubPatchedForShm, 0);
        check_eq64("GuestMagicWritePlanned", r.GuestMagicWritePlanned, 1);
        check_eq64("GuestStubKeepsCliBeforeHlt", r.GuestStubKeepsCliBeforeHlt, 1);
        check_eq64("GuestStubUsesPhysicalAddress", r.GuestStubUsesPhysicalAddress, 1);
        check_eq64("GuestStubUsesValid32BitEncoding", r.GuestStubUsesValid32BitEncoding, 1);
        check_eq64("SharedMemoryPaBelow4G", r.SharedMemoryPaBelow4G, 1);
        check_eq64("SharedMemoryIdentityMapped", r.SharedMemoryIdentityMapped, 1);
        check_eq64("SharedMemoryNotReadAfterFree", r.SharedMemoryNotReadAfterFree, 1);
        check_eq64("ActiveSet", r.ActiveSet, 0);
        check_eq64("ActiveCleared", r.ActiveCleared, 1);
        check_eq64("GlobalLaunchGuardUsed", r.GlobalLaunchGuardUsed, 1);
        check_eq64("GlobalLaunchGuardCleared", r.GlobalLaunchGuardCleared, 1);
        check_eq64("DoubleCleanupPrevented", r.DoubleCleanupPrevented, 1);
        check_eq64("LeakCheckPassed", r.LeakCheckPassed, 1);
        check_eq64("CleanupAllFailurePathsCovered", r.CleanupAllFailurePathsCovered, 1);
        check_eq64("NoPageableMemoryUsed", r.NoPageableMemoryUsed, 1);
        check_eq64("FailureMask", r.FailureMask, 0);
        check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);
    } else if (!enabledMode) {
        check_true("BlockedByGateOrInvalidInput", r.BlockedByGate || r.InvalidInput);
    }

    if (!enabledMode && validBlockedRequest && fix2Mode) {
        check_eq64("Fix2StubPatchBoundsChecked", r.Fix2StubPatchBoundsChecked, 1);
        check_eq64("Fix2Magic64WrittenAsTwo32BitStores", r.Fix2Magic64WrittenAsTwo32BitStores, 1);
        check_eq64("Fix2NoHostVaUsedAsGuestGpa", r.Fix2NoHostVaUsedAsGuestGpa, 1);
        check_eq64("Fix2SharedMemoryReadBeforeCleanupOnly", r.Fix2SharedMemoryReadBeforeCleanupOnly, 1);
        check_eq64("Fix2PointersZeroedAfterFree", r.Fix2PointersZeroedAfterFree, 1);
        check_eq64("Fix2GlobalGuardClearedOnAllFailures", r.Fix2GlobalGuardClearedOnAllFailures, 1);
        check_eq64("Fix2LegacyPathsSharedMemoryDisabled", r.Fix2LegacyPathsSharedMemoryDisabled, 1);
        check_eq64("Fix2SourceRiskAuditPass", r.Fix2SourceRiskAuditPass, 1);
    }

    // 5.2B-FIX3: verify no read-after-free and contract compliance
    if (!enabledMode && validBlockedRequest && fix2Mode) {
        check_true("SharedMemoryNotReadAfterFree", r.SharedMemoryNotReadAfterFree == 1);
        check_true("SharedMemoryVaZeroedWhenFreed", r.SharedMemoryVa == 0 || r.SharedMemoryFreedByContext == 0);
        check_true("NoVmlaunchForEnabled", r.VmlaunchAttemptedCount == 0);
        check_true("NoVmresumeAttempted", r.VmresumeAttemptedCount == 0);
        check_true("NoGuestEntered", r.GuestEnteredCount == 0);
    }

    // 5.2B-FIX4: verify post-cleanup status checker uses snapshot, not freed context
    if (!enabledMode && validBlockedRequest && fix2Mode && fix4Mode) {
        check_true("PostCleanupStatusUsesSnapshot", r.PostCleanupStatusUsesSnapshot == 1);
        check_true("HandlerDoesNotMapFreedResource", r.HandlerDoesNotMapFreedResource == 1);
        check_true("ResultDoesNotDependOnZeroedContext", r.ResultDoesNotDependOnZeroedContext == 1);
        check_true("PostCleanupPassConditionUsesCopiedValues", r.PostCleanupPassConditionUsesCopiedValues == 1);
        check_true("MapResourceStateNotUsedAfterCleanup", r.MapResourceStateNotUsedAfterCleanup == 1);
        check_true("RuntimeResultSnapshotContractPassed", r.RuntimeResultSnapshotContractPassed == 1);
    }

    // 5.2B-UNBLOCK1: hardblock retired, gate keeps 0x8D8 blocked
    if (!enabledMode && validBlockedRequest && fix2Mode) {
        check_true("HardblockRemovedOrInactive", r.HardblockRemovedOrInactive == 1);
        check_true("GateClosed", r.GateClosed == 1);
        check_true("RuntimeBlockedByGate", r.RuntimeBlockedByGate == 1);
        check_true("NoHardblockRequiredForSafety", r.NoHardblockRequiredForSafety == 1);
        check_true("EmergencyHardblockRetired", r.EmergencyHardblockRetired == 1);
        // 5.2C-SHM1: normal gated mode checks with gate=0
        check_true("NormalGatedRuntimeReady", r.NormalGatedRuntimeReady == 1);
        check_true("RuntimeAllowedOnlyWhenGateOpen", r.RuntimeAllowedOnlyWhenGateOpen == 1);
        check_true("GateClosedBlocksBeforeAllocation", r.GateClosedBlocksBeforeAllocation == 1);
        check_true("GateClosedBlocksBeforeVmxon", r.GateClosedBlocksBeforeVmxon == 1);
        check_true("GateClosedBlocksBeforeVmlaunch", r.GateClosedBlocksBeforeVmlaunch == 1);
    }

    // 5.2B-ENABLED2: runtime-specific checks when enabled
    if (enabledMode) {
        check_eq64("GuestStubPatchedForShm", r.GuestStubPatchedForShm, 1);
        check_eq64("GuestStubKeepsCliBeforeHlt", r.GuestStubKeepsCliBeforeHlt, 1);
        check_eq64("GuestStubUsesPhysicalAddress", r.GuestStubUsesPhysicalAddress, 1);
        check_eq64("GuestStubUsesValid32BitEncoding", r.GuestStubUsesValid32BitEncoding, 1);
        check_eq64("ActiveSet", r.ActiveSet, 1);
        check_eq64("ActiveCleared", r.ActiveCleared, 1);
        check_eq64("GlobalLaunchGuardUsed", r.GlobalLaunchGuardUsed, 1);
        check_eq64("GlobalLaunchGuardCleared", r.GlobalLaunchGuardCleared, 1);
        check_eq64("Fix2StubPatchBoundsChecked", r.Fix2StubPatchBoundsChecked, 1);
        check_eq64("Fix2Magic64WrittenAsTwo32BitStores", r.Fix2Magic64WrittenAsTwo32BitStores, 1);
        check_eq64("Fix2NoHostVaUsedAsGuestGpa", r.Fix2NoHostVaUsedAsGuestGpa, 1);
        check_eq64("Fix2SharedMemoryReadBeforeCleanupOnly", r.Fix2SharedMemoryReadBeforeCleanupOnly, 1);
        check_eq64("Fix2PointersZeroedAfterFree", r.Fix2PointersZeroedAfterFree, 1);
        check_eq64("Fix2GlobalGuardClearedOnAllFailures", r.Fix2GlobalGuardClearedOnAllFailures, 1);
        check_eq64("Fix2LegacyPathsSharedMemoryDisabled", r.Fix2LegacyPathsSharedMemoryDisabled, 1);
        check_eq64("Fix2SourceRiskAuditPass", r.Fix2SourceRiskAuditPass, 1);
        check_eq64("SharedMemoryFreedByContext", r.SharedMemoryFreedByContext, 1);
        check_eq64("SharedMemoryNotReadAfterFree", r.SharedMemoryNotReadAfterFree, 1);
        check_eq64("DoubleCleanupPrevented", r.DoubleCleanupPrevented, 1);
        check_eq64("LeakCheckPassed", r.LeakCheckPassed, 1);
        check_eq64("VmxoffSucceededCount", r.VmxoffSucceededCount, 1);
        check_eq64("Cr4RestoredCount", r.Cr4RestoredCount, 1);
        check_eq64("CleanupSucceededCount", r.CleanupSucceededCount, 1);
        check_true("PostCleanupStatusUsesSnapshot", r.PostCleanupStatusUsesSnapshot == 1);
        check_true("HandlerDoesNotMapFreedResource", r.HandlerDoesNotMapFreedResource == 1);
        check_true("ResultDoesNotDependOnZeroedContext", r.ResultDoesNotDependOnZeroedContext == 1);
        check_true("RuntimeResultSnapshotContractPassed", r.RuntimeResultSnapshotContractPassed == 1);
        check_eq64("FailureMask", r.FailureMask, 0);
        check_eq64("CleanupFailureMask", r.CleanupFailureMask, 0);
        // 5.2C-SHM1: normal gated runtime confirmation
        check_true("NormalGatedRuntimeReady", r.NormalGatedRuntimeReady == 1);
        check_true("RuntimeAllowedOnlyWhenGateOpen", r.RuntimeAllowedOnlyWhenGateOpen == 1);
        check_true("EnabledSingleShotOnly", r.EnabledSingleShotOnly == 1);
    }

    if (failCount) {
        print_detail(r);
    }

    printf("\n=== SUM: Pass=%d Fail=%d ===\n", passCount, failCount);
    return failCount ? 1 : 0;
}
