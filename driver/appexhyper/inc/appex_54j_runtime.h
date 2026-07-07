// APPEXPlayer - 5.4J First Safe Runtime Re-Entry
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <ntddk.h>

#define APPEX_54J_FIRST_SAFE_RUNTIME1_MAGIC   0x4150504558544A31ULL
#define APPEX_54J_FIRST_SAFE_RUNTIME1_VERSION 1
#define APPEX_54J_BUILD_MARKER                0x54A0000000000001ULL

typedef struct _APPEX_54J_FIRST_SAFE_RUNTIME1_RESULT {
    UINT64 Magic; UINT32 Version; NTSTATUS Status;
    UINT32 GateAllow; UINT32 HardBlockActive; UINT32 RuntimeBlocked;
    UINT32 CpuIndex; UINT32 PassiveLevelAtEntry; UINT32 PassiveLevelAtExit; UINT32 Cpu0OnlyValidated;
    UINT32 HostStackInitialized; UINT32 HostStackValidBeforeLaunch; UINT32 HostStackValidAfterFirstExit;
    UINT32 HostStackValidAfterResume; UINT32 HostStackValidAfterSecondExit; UINT32 HostStackValidAfterCleanup;
    UINT32 Stub4Built; UINT32 Stub4Valid; UINT32 StubHltCountPlanned; UINT32 StubHltCountUsed;
    UINT32 TransitionContextInitialized; UINT32 TransitionContextValid; UINT32 TransitionExitCount; UINT32 TransitionResumeCount; UINT32 TransitionFinalExitSeen;
    UINT32 AsmContractInitialized; UINT32 AsmFrame0Prepared; UINT32 AsmFrame0Returned; UINT32 AsmFrame1Prepared; UINT32 AsmFrame1Returned; UINT32 NoStaleFrame;
    UINT32 VmxonAttempted; UINT32 VmxonSucceeded; UINT32 VmcsSetupAttempted; UINT32 VmcsSetupSucceeded;
    UINT32 VmlaunchAttempted; UINT32 VmlaunchSucceeded; UINT32 VmresumeAttempted; UINT32 VmresumeSucceeded;
    UINT32 VmlaunchInstructionError;
    UINT32 VmexitCount; UINT32 HltExitCount; UINT32 UnexpectedExitCount;
    UINT64 FirstExitReason; UINT64 SecondExitReason; UINT64 FirstGuestRip; UINT64 SecondGuestRip;
    UINT64 FirstGuestRipAfterAdvance; UINT64 SecondGuestRipAfterAdvance;
    UINT32 SharedSequence1Valid; UINT32 SharedMarker0Valid; UINT32 SharedSequence2Valid; UINT32 SharedMarker1Valid;
    UINT32 DidNotReachThirdHlt; UINT32 DidNotReachFourthHlt; UINT32 DidNotCallSecondVmresume;
    UINT32 CleanupStarted; UINT32 CleanupCompleted; UINT32 CleanupOnce; UINT32 VmxoffDone; UINT32 Cr4Restored; UINT32 ResourcesFreed;
    UINT32 NoBsodObserved; UINT32 NoNewDumpObservedByTest; UINT32 NoRuntimeRepeat;
    UINT64 BuildMarker;
} APPEX_54J_FIRST_SAFE_RUNTIME1_RESULT;

typedef APPEX_54J_FIRST_SAFE_RUNTIME1_RESULT *PAPPEX_54J_FIRST_SAFE_RUNTIME1_RESULT;

NTSTATUS AppexHandle54jFirstSafeRuntime1(PIRP Irp, PIO_STACK_LOCATION IrpSp, ULONG inputLength, ULONG outputLength, PVOID *outputBuffer, ULONG *bytesReturned);

#ifdef __cplusplus
}
#endif
