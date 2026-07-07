// APPEXPlayer - 5.4J ENABLED Runtime Test
// Opens \\.\AppexHyper and sends IOCTL 0x8E6
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define APPEX_54J_FIRST_SAFE_RUNTIME1_MAGIC 0x4150504558544A31ULL
#define APPEX_54J_BUILD_MARKER 0x54A0000000000001ULL
#define IOCTL_APPEX_54J_FIRST_SAFE_RUNTIME1 CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8E6, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef struct {
    ULONGLONG Magic; ULONG Version; LONG Status;
    ULONG GateAllow; ULONG HardBlockActive; ULONG RuntimeBlocked;
    ULONG CpuIndex; ULONG PassiveLevelAtEntry; ULONG PassiveLevelAtExit; ULONG Cpu0OnlyValidated;
    ULONG HostStackInitialized; ULONG HostStackValidBeforeLaunch; ULONG HostStackValidAfterFirstExit;
    ULONG HostStackValidAfterResume; ULONG HostStackValidAfterSecondExit; ULONG HostStackValidAfterCleanup;
    ULONG Stub4Built; ULONG Stub4Valid; ULONG StubHltCountPlanned; ULONG StubHltCountUsed;
    ULONG TransitionContextInitialized; ULONG TransitionContextValid; ULONG TransitionExitCount; ULONG TransitionResumeCount; ULONG TransitionFinalExitSeen;
    ULONG AsmContractInitialized; ULONG AsmFrame0Prepared; ULONG AsmFrame0Returned; ULONG AsmFrame1Prepared; ULONG AsmFrame1Returned; ULONG NoStaleFrame;
    ULONG VmxonAttempted; ULONG VmxonSucceeded; ULONG VmcsSetupAttempted; ULONG VmcsSetupSucceeded;
    ULONG VmlaunchAttempted; ULONG VmlaunchSucceeded; ULONG VmresumeAttempted; ULONG VmresumeSucceeded;
    ULONG VmlaunchInstructionError;
    ULONG VmexitCount; ULONG HltExitCount; ULONG UnexpectedExitCount;
    ULONGLONG FirstExitReason; ULONGLONG SecondExitReason; ULONGLONG FirstGuestRip; ULONGLONG SecondGuestRip;
    ULONGLONG FirstGuestRipAfterAdvance; ULONGLONG SecondGuestRipAfterAdvance;
    ULONG SharedSequence1Valid; ULONG SharedMarker0Valid; ULONG SharedSequence2Valid; ULONG SharedMarker1Valid;
    ULONG DidNotReachThirdHlt; ULONG DidNotReachFourthHlt; ULONG DidNotCallSecondVmresume;
    ULONG CleanupStarted; ULONG CleanupCompleted; ULONG CleanupOnce; ULONG VmxoffDone; ULONG Cr4Restored; ULONG ResourcesFreed;
    ULONG NoBsodObserved; ULONG NoNewDumpObservedByTest; ULONG NoRuntimeRepeat;
    ULONGLONG BuildMarker;
} APPEX_54J_RESULT;

int main() {
    HANDLE h;
    DWORD bytesRet = 0;
    UCHAR buf[4096];
    APPEX_54J_RESULT* r = (APPEX_54J_RESULT*)buf;
    BOOL ok;
    DWORD err;
    DWORD_PTR prevAff;

    // Pin to CPU 0
    prevAff = SetThreadAffinityMask(GetCurrentThread(), 1ULL << 0);
    printf("CPU 0 affinity: prev=0x%llx\n", (ULONGLONG)prevAff);

    printf("Opening \\\\.\\AppexHyper...\n");
    h = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: CreateFile error %lu\n", GetLastError());
        return 1;
    }
    printf("OK: handle opened\n");

    memset(buf, 0, sizeof(buf));
    ok = DeviceIoControl(h, IOCTL_APPEX_54J_FIRST_SAFE_RUNTIME1, NULL, 0, buf, sizeof(buf), &bytesRet, NULL);
    err = GetLastError();

    if (!ok) {
        printf("FAIL: DeviceIoControl error %lu\n", err);
        CloseHandle(h);
        return 1;
    }

    printf("IOCTL returned OK, bytes=%lu\n", bytesRet);
    printf("Magic=0x%llx Version=%lu Status=%ld\n", r->Magic, r->Version, r->Status);
    printf("GateAllow=%lu HardBlockActive=%lu RuntimeBlocked=%lu\n", r->GateAllow, r->HardBlockActive, r->RuntimeBlocked);
    printf("CpuIndex=%lu PassiveEntry=%lu PassiveExit=%lu Cpu0Valid=%lu\n", r->CpuIndex, r->PassiveLevelAtEntry, r->PassiveLevelAtExit, r->Cpu0OnlyValidated);
    printf("HostStackInit=%lu ValidBeforeLaunch=%lu ValidAfter1stExit=%lu ValidAfterResume=%lu ValidAfter2ndExit=%lu\n", r->HostStackInitialized, r->HostStackValidBeforeLaunch, r->HostStackValidAfterFirstExit, r->HostStackValidAfterResume, r->HostStackValidAfterSecondExit);
    printf("Stub4Built=%lu HltUsed=%lu\n", r->Stub4Built, r->StubHltCountUsed);
    printf("TransitionCtx=%lu ExitCount=%lu ResumeCount=%lu\n", r->TransitionContextInitialized, r->TransitionExitCount, r->TransitionResumeCount);
    printf("AsmInit=%lu Frame0Prep=%lu Frame0Ret=%lu Frame1Prep=%lu Frame1Ret=%lu\n", r->AsmContractInitialized, r->AsmFrame0Prepared, r->AsmFrame0Returned, r->AsmFrame1Prepared, r->AsmFrame1Returned);
    printf("Vmxon=%lu/%lu Vmcs=%lu/%lu\n", r->VmxonAttempted, r->VmxonSucceeded, r->VmcsSetupAttempted, r->VmcsSetupSucceeded);
    printf("Vmlaunch=%lu/%lu Vmresume=%lu/%lu VMIErr=%lu\n", r->VmlaunchAttempted, r->VmlaunchSucceeded, r->VmresumeAttempted, r->VmresumeSucceeded, r->VmlaunchInstructionError);
    printf("VmexitCount=%lu HltExit=%lu Unexpected=%lu\n", r->VmexitCount, r->HltExitCount, r->UnexpectedExitCount);
    printf("FirstExitReason=0x%llx SecondExitReason=0x%llx\n", r->FirstExitReason, r->SecondExitReason);
    printf("FirstGuestRip=0x%llx SecondGuestRip=0x%llx\n", r->FirstGuestRip, r->SecondGuestRip);
    printf("Seq1=%lu Marker0=%lu Seq2=%lu Marker1=%lu\n", r->SharedSequence1Valid, r->SharedMarker0Valid, r->SharedSequence2Valid, r->SharedMarker1Valid);
    printf("No3rdHlt=%lu No4thHlt=%lu No2ndResume=%lu\n", r->DidNotReachThirdHlt, r->DidNotReachFourthHlt, r->DidNotCallSecondVmresume);
    printf("CleanupStarted=%lu Completed=%lu Once=%lu\n", r->CleanupStarted, r->CleanupCompleted, r->CleanupOnce);
    printf("Vmxoff=%lu Cr4=%lu Free=%lu\n", r->VmxoffDone, r->Cr4Restored, r->ResourcesFreed);
    printf("NoBsod=%lu NoDump=%lu BuildMarker=0x%llx\n", r->NoBsodObserved, r->NoNewDumpObservedByTest, r->BuildMarker);

    // Validation
    int fail = 0;
    if (r->VmlaunchAttempted != 1) { printf("FAIL: VMLAUNCH not attempted\n"); fail++; }
    if (r->VmlaunchSucceeded != 1) { printf("FAIL: VMLAUNCH not succeeded\n"); fail++; }
    if (r->VmresumeAttempted != 1) { printf("FAIL: VMRESUME not attempted\n"); fail++; }
    if (r->VmresumeSucceeded != 1) { printf("FAIL: VMRESUME not succeeded\n"); fail++; }
    if (r->VmexitCount != 2) { printf("FAIL: expected 2 vmexits, got %lu\n", r->VmexitCount); fail++; }
    if (r->HltExitCount != 2) { printf("FAIL: expected 2 hlt exits, got %lu\n", r->HltExitCount); fail++; }
    if (r->UnexpectedExitCount != 0) { printf("FAIL: unexpected exits\n"); fail++; }
    if (r->NoBsodObserved != 1) { printf("FAIL: BSOD observed\n"); fail++; }

    CloseHandle(h);
    SetThreadAffinityMask(GetCurrentThread(), prevAff);
    
    if (fail > 0) {
        printf("\n=== RESULT: FAIL (%d checks failed) ===\n", fail);
        return 1;
    }
    printf("\n=== RESULT: PASS ===\n");
    return 0;
}
