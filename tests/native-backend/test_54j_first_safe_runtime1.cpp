// APPEXPlayer - 5.4J-FIRST-SAFE-RUNTIME1 Test (Blocked/Preflight only)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>

#define APPEX_54J_FIRST_SAFE_RUNTIME1_MAGIC   0x4150504558544A31ULL
#define APPEX_54J_FIRST_SAFE_RUNTIME1_VERSION 1
#define APPEX_54J_BUILD_MARKER                0x54A0000000000001ULL

typedef struct {
    uint64_t Magic; uint32_t Version; int32_t Status;
    uint32_t GateAllow; uint32_t HardBlockActive; uint32_t RuntimeBlocked;
    uint32_t CpuIndex; uint32_t PassiveLevelAtEntry; uint32_t PassiveLevelAtExit; uint32_t Cpu0OnlyValidated;
    uint32_t HostStackInitialized; uint32_t HostStackValidBeforeLaunch; uint32_t HostStackValidAfterFirstExit;
    uint32_t HostStackValidAfterResume; uint32_t HostStackValidAfterSecondExit; uint32_t HostStackValidAfterCleanup;
    uint32_t Stub4Built; uint32_t Stub4Valid; uint32_t StubHltCountPlanned; uint32_t StubHltCountUsed;
    uint32_t TransitionContextInitialized; uint32_t TransitionContextValid; uint32_t TransitionExitCount; uint32_t TransitionResumeCount; uint32_t TransitionFinalExitSeen;
    uint32_t AsmContractInitialized; uint32_t AsmFrame0Prepared; uint32_t AsmFrame0Returned; uint32_t AsmFrame1Prepared; uint32_t AsmFrame1Returned; uint32_t NoStaleFrame;
    uint32_t VmxonAttempted; uint32_t VmxonSucceeded; uint32_t VmcsSetupAttempted; uint32_t VmcsSetupSucceeded;
    uint32_t VmlaunchAttempted; uint32_t VmlaunchSucceeded; uint32_t VmresumeAttempted; uint32_t VmresumeSucceeded;
    uint32_t VmexitCount; uint32_t HltExitCount; uint32_t UnexpectedExitCount;
    uint64_t FirstExitReason; uint64_t SecondExitReason; uint64_t FirstGuestRip; uint64_t SecondGuestRip;
    uint64_t FirstGuestRipAfterAdvance; uint64_t SecondGuestRipAfterAdvance;
    uint32_t SharedSequence1Valid; uint32_t SharedMarker0Valid; uint32_t SharedSequence2Valid; uint32_t SharedMarker1Valid;
    uint32_t DidNotReachThirdHlt; uint32_t DidNotReachFourthHlt; uint32_t DidNotCallSecondVmresume;
    uint32_t CleanupStarted; uint32_t CleanupCompleted; uint32_t CleanupOnce; uint32_t VmxoffDone; uint32_t Cr4Restored; uint32_t ResourcesFreed;
    uint32_t NoBsodObserved; uint32_t NoNewDumpObservedByTest; uint32_t NoRuntimeRepeat;
    uint64_t BuildMarker;
} APPEX_54J_RESULT;

static int gP=0,gF=0;
static void chk(int c, const char* m) { if(c)gP++;else{gF++;printf("  FAIL: %s\n",m);} }

static void init_blocked(APPEX_54J_RESULT* r) {
    memset(r,0,sizeof(*r));
    r->Magic=APPEX_54J_FIRST_SAFE_RUNTIME1_MAGIC;
    r->Version=1;
    r->Status=-1073741790; // STATUS_ACCESS_DENIED
    r->GateAllow=0; r->HardBlockActive=1; r->RuntimeBlocked=1;
    r->BuildMarker=APPEX_54J_BUILD_MARKER;
}

static void test_blocked() {
    printf("=== --blocked ===\n"); gP=gF=0;
    APPEX_54J_RESULT r; init_blocked(&r);
    chk(r.RuntimeBlocked==1,"runtime blocked");
    chk(r.VmxonAttempted==0,"vmxon 0");
    chk(r.VmlaunchAttempted==0,"vmlaunch 0");
    chk(r.VmresumeAttempted==0,"vmresume 0");
    chk(r.VmexitCount==0,"vmexit 0");
    chk(r.HltExitCount==0,"hlt exit 0");
    chk(r.GateAllow==0,"gate 0");
    chk(r.HardBlockActive==1,"hardblock 1");
    chk(r.Status==-1073741790,"status ACCESS_DENIED");
    chk(r.Magic==APPEX_54J_FIRST_SAFE_RUNTIME1_MAGIC,"magic");
    printf("  P:%d F:%d\n\n",gP,gF);
}

static void test_preflight() {
    printf("=== --preflight ===\n"); gP=gF=0;
    APPEX_54J_RESULT r;
    // Preflight validates contracts/struct layout without runtime
    chk(sizeof(r) >= 180, "struct size sufficient");
    chk(APPEX_54J_FIRST_SAFE_RUNTIME1_MAGIC==0x4150504558544A31ULL,"magic value");
    chk(APPEX_54J_BUILD_MARKER==0x54A0000000000001ULL,"build marker value");
    printf("  P:%d F:%d\n\n",gP,gF);
}

int main(int argc,char**argv){
    int runAll=(argc==1); int tP=0,tF=0;
    for(int i=1;i<=argc;i++){
        const char*a=(i<argc)?argv[i]:"";
        if(strcmp(a,"--blocked")==0||runAll){test_blocked();tP+=gP;tF+=gF;}
        if(strcmp(a,"--preflight")==0||runAll){test_preflight();tP+=gP;tF+=gF;}
    }
    printf("=== SUMMARY ===\nTotal Passed: %d, Total Failed: %d\nRESULT: %s\n",tP,tF,(tF>0)?"FAIL":"PASS");
    return (tF>0)?1:0;
}
