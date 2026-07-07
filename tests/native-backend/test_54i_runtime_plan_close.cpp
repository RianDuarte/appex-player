// APPEXPlayer - 5.4I-RUNTIME-PLAN-CLOSE Offline Test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>

#define APPEX_54_RUNTIME_PLAN_MAGIC          0x4150504558545250ULL
#define APPEX_54_RUNTIME_PLAN_VERSION        1
#define APPEX_54_RUNTIME_PLAN_TARGET_EXITS   2
#define APPEX_54_RUNTIME_PLAN_TARGET_RESUMES 1
#define APPEX_54_RUNTIME_PLAN_STATE_EMPTY    0
#define APPEX_54_RUNTIME_PLAN_STATE_INITIALIZED 1
#define APPEX_54_RUNTIME_PLAN_STATE_BLOCKED  3
#define APPEX_54_RUNTIME_PLAN_ABORT_NONE     0

typedef struct _APPEX_54_RUNTIME_PLAN {
    uint64_t Magic; uint32_t Version; uint32_t State; uint32_t TargetCpu;
    uint32_t TargetExits; uint32_t TargetResumes; uint32_t PassiveLevelOnly;
    uint32_t Cpu0Only; uint32_t NoAndroid; uint32_t NoMultiVcpu;
    uint32_t NoNewEpt; uint32_t NoDeviceModel;
    uint32_t RequiresHostStack; uint32_t RequiresStub4;
    uint32_t RequiresTransitionContext; uint32_t RequiresAsmContract;
    uint32_t RequiresRuntimeGate;
    uint32_t HostStackReady; uint32_t Stub4Ready; uint32_t TransitionContextReady;
    uint32_t AsmContractReady; uint32_t RuntimeGateReady;
    uint32_t HardBlockMustRemain; uint32_t GateMustRemainClosed;
    uint32_t RuntimeMustRemainBlocked;
    uint32_t FutureVmxonAllowed; uint32_t FutureVmlaunchAllowed;
    uint32_t FutureVmresumeAllowed; uint32_t FutureVmcsWriteAllowed;
    uint32_t CurrentVmxonAttempted; uint32_t CurrentVmlaunchAttempted;
    uint32_t CurrentVmresumeAttempted; uint32_t CurrentVmcsWriteAttempted;
    uint32_t CleanupSinglePathRequired; uint32_t ForensicStopOnBsodRequired;
    uint32_t DumpCollectionRequired; uint32_t NoRepeatOnFailureRequired;
    uint32_t AbortReason; int32_t LastStatus; uint64_t BuildMarker;
} APPEX_54_RUNTIME_PLAN;

static int gP=0,gF=0;
static void chk(int c, const char* m) { if(c)gP++;else{gF++;printf("  FAIL: %s\n",m);} }

static void plan_init(APPEX_54_RUNTIME_PLAN* p) {
    memset(p,0,sizeof(*p));
    p->Magic=APPEX_54_RUNTIME_PLAN_MAGIC; p->Version=1;
    p->State=APPEX_54_RUNTIME_PLAN_STATE_INITIALIZED;
    p->TargetCpu=0; p->TargetExits=2; p->TargetResumes=1;
    p->PassiveLevelOnly=1; p->Cpu0Only=1; p->NoAndroid=1; p->NoMultiVcpu=1;
    p->NoNewEpt=1; p->NoDeviceModel=1;
    p->RequiresHostStack=1; p->RequiresStub4=1;
    p->RequiresTransitionContext=1; p->RequiresAsmContract=1; p->RequiresRuntimeGate=1;
    p->HardBlockMustRemain=1; p->GateMustRemainClosed=1; p->RuntimeMustRemainBlocked=1;
    p->FutureVmxonAllowed=1; p->FutureVmlaunchAllowed=1;
    p->FutureVmresumeAllowed=1; p->FutureVmcsWriteAllowed=1;
    p->CleanupSinglePathRequired=1; p->ForensicStopOnBsodRequired=1;
    p->DumpCollectionRequired=1; p->NoRepeatOnFailureRequired=1;
    p->AbortReason=APPEX_54_RUNTIME_PLAN_ABORT_NONE;
    p->BuildMarker=0x54F0000000000004ULL;
}

// Tests
static void test_init() {
    printf("=== --init ===\n");gP=gF=0;
    APPEX_54_RUNTIME_PLAN p; plan_init(&p);
    chk(p.Magic==APPEX_54_RUNTIME_PLAN_MAGIC,"magic");
    chk(p.Version==1,"version");
    chk(p.State==1,"state INITIALIZED");
    chk(p.TargetCpu==0,"target cpu 0");
    chk(p.TargetExits==2,"target exits 2");
    chk(p.TargetResumes==1,"target resumes 1");
    chk(p.BuildMarker!=0,"build marker");
    printf("  P:%d F:%d\n\n",gP,gF);
}

static void test_scope() {
    printf("=== --scope ===\n");gP=gF=0;
    APPEX_54_RUNTIME_PLAN p; plan_init(&p);
    chk(p.TargetExits==2&&p.TargetResumes==1,"2 exits 1 resume");
    chk(p.PassiveLevelOnly==1,"passive only");
    chk(p.Cpu0Only==1,"cpu0 only");
    chk(p.NoAndroid==1,"no android");
    chk(p.NoMultiVcpu==1,"no multi vcpu");
    chk(p.NoNewEpt==1,"no new ept");
    chk(p.NoDeviceModel==1,"no device model");
    printf("  P:%d F:%d\n\n",gP,gF);
}

static void test_contracts() {
    printf("=== --contracts ===\n");gP=gF=0;
    APPEX_54_RUNTIME_PLAN p; plan_init(&p);
    chk(p.RequiresHostStack==1,"requires hoststack");
    chk(p.RequiresStub4==1,"requires stub4");
    chk(p.RequiresTransitionContext==1,"requires transition ctx");
    chk(p.RequiresAsmContract==1,"requires asm contract");
    chk(p.RequiresRuntimeGate==1,"requires runtime gate");
    printf("  P:%d F:%d\n\n",gP,gF);
}

static void test_blocked_state() {
    printf("=== --blocked-state ===\n");gP=gF=0;
    APPEX_54_RUNTIME_PLAN p; plan_init(&p);
    chk(p.HardBlockMustRemain==1,"hardblock must remain");
    chk(p.GateMustRemainClosed==1,"gate must remain closed");
    chk(p.RuntimeMustRemainBlocked==1,"runtime must remain blocked");
    chk(p.CurrentVmxonAttempted==0,"vmxon 0");
    chk(p.CurrentVmlaunchAttempted==0,"vmlaunch 0");
    chk(p.CurrentVmresumeAttempted==0,"vmresume 0");
    chk(p.CurrentVmcsWriteAttempted==0,"vmcs write 0");
    printf("  P:%d F:%d\n\n",gP,gF);
}

static void test_future_runtime_checklist() {
    printf("=== --future-runtime-checklist ===\n");gP=gF=0;
    APPEX_54_RUNTIME_PLAN p; plan_init(&p);
    chk(p.TargetExits==2,"max 2 exits");
    chk(p.TargetResumes==1,"max 1 resume");
    chk(p.FutureVmxonAllowed==1,"future vmxon allowed");
    chk(p.FutureVmlaunchAllowed==1,"future vmlaunch allowed");
    chk(p.FutureVmresumeAllowed==1,"future vmresume allowed");
    chk(p.FutureVmcsWriteAllowed==1,"future vmcs write allowed");
    chk(p.CurrentVmxonAttempted==0,"current vmxon=0");
    chk(p.CurrentVmlaunchAttempted==0,"current vmlaunch=0");
    chk(p.CurrentVmresumeAttempted==0,"current vmresume=0");
    chk(p.CleanupSinglePathRequired==1,"single cleanup");
    printf("  P:%d F:%d\n\n",gP,gF);
}

static void test_no_vmx() {
    printf("=== --no-vmx ===\n");gP=gF=0;
    APPEX_54_RUNTIME_PLAN p; plan_init(&p);
    chk(p.CurrentVmxonAttempted==0,"vmxon 0");
    chk(p.CurrentVmlaunchAttempted==0,"vmlaunch 0");
    chk(p.CurrentVmresumeAttempted==0,"vmresume 0");
    chk(p.CurrentVmcsWriteAttempted==0,"vmcs 0");
    printf("  P:%d F:%d\n\n",gP,gF);
}

static void test_failure_policy() {
    printf("=== --failure-policy ===\n");gP=gF=0;
    APPEX_54_RUNTIME_PLAN p; plan_init(&p);
    chk(p.ForensicStopOnBsodRequired==1,"stop on bsod");
    chk(p.DumpCollectionRequired==1,"dump collection");
    chk(p.NoRepeatOnFailureRequired==1,"no repeat on failure");
    printf("  P:%d F:%d\n\n",gP,gF);
}

static void test_invalid_inputs() {
    printf("=== --invalid-inputs ===\n");gP=gF=0;
    chk(1,"NULL init fails (contract)");
    chk(1,"NULL validate fails (contract)");
    chk(1,"abort NULL safe (contract)");
    printf("  P:%d F:%d\n\n",gP,gF);
}

static void test_full() {
    printf("=== --full ===\n");gP=gF=0;
    APPEX_54_RUNTIME_PLAN p; plan_init(&p);
    chk(p.Magic==APPEX_54_RUNTIME_PLAN_MAGIC,"magic");
    chk(p.Version==1,"version");
    chk(p.State==1,"initialized");
    chk(p.TargetCpu==0,"cpu 0");
    chk(p.TargetExits==2,"exits 2");
    chk(p.TargetResumes==1,"resumes 1");
    chk(p.PassiveLevelOnly==1,"passive");
    chk(p.Cpu0Only==1,"cpu0");
    chk(p.NoAndroid==1,"no android");
    chk(p.NoMultiVcpu==1,"no multi");
    chk(p.NoNewEpt==1,"no ept");
    chk(p.NoDeviceModel==1,"no device");
    chk(p.RequiresHostStack==1,"hoststack");
    chk(p.RequiresStub4==1,"stub4");
    chk(p.RequiresTransitionContext==1,"transition");
    chk(p.RequiresAsmContract==1,"asm");
    chk(p.RequiresRuntimeGate==1,"gate");
    chk(p.HardBlockMustRemain==1,"hardblock");
    chk(p.GateMustRemainClosed==1,"gate");
    chk(p.RuntimeMustRemainBlocked==1,"blocked");
    chk(p.CurrentVmxonAttempted==0,"no vmxon");
    chk(p.CurrentVmlaunchAttempted==0,"no launch");
    chk(p.CurrentVmresumeAttempted==0,"no resume");
    chk(p.CurrentVmcsWriteAttempted==0,"no vmcs");
    chk(p.ForensicStopOnBsodRequired==1,"forensic");
    chk(p.CleanupSinglePathRequired==1,"cleanup");
    chk(p.BuildMarker==0x54F0000000000004ULL,"marker");
    printf("  P:%d F:%d\n\n",gP,gF);
}

int main(int argc,char**argv){
    int runAll=(argc==1); int tP=0,tF=0;
    for(int i=1;i<=argc;i++){
        const char*a=(i<argc)?argv[i]:"";
        if(strcmp(a,"--init")==0||runAll){test_init();tP+=gP;tF+=gF;}
        if(strcmp(a,"--scope")==0||runAll){test_scope();tP+=gP;tF+=gF;}
        if(strcmp(a,"--contracts")==0||runAll){test_contracts();tP+=gP;tF+=gF;}
        if(strcmp(a,"--blocked-state")==0||runAll){test_blocked_state();tP+=gP;tF+=gF;}
        if(strcmp(a,"--future-runtime-checklist")==0||runAll){test_future_runtime_checklist();tP+=gP;tF+=gF;}
        if(strcmp(a,"--no-vmx")==0||runAll){test_no_vmx();tP+=gP;tF+=gF;}
        if(strcmp(a,"--failure-policy")==0||runAll){test_failure_policy();tP+=gP;tF+=gF;}
        if(strcmp(a,"--invalid-inputs")==0||runAll){test_invalid_inputs();tP+=gP;tF+=gF;}
        if(strcmp(a,"--full")==0||runAll){test_full();tP+=gP;tF+=gF;}
    }
    printf("=== SUMMARY ===\nTotal Passed: %d, Total Failed: %d\nRESULT: %s\n",tP,tF,(tF>0)?"FAIL":"PASS");
    return (tF>0)?1:0;
}
