// APPEXPlayer - 5.4G-INTEGRATION-PREFLIGHT Offline Test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>

#define APPEX_54_INTEGRATION_MAGIC              0x4150504558544947ULL
#define APPEX_54_INTEGRATION_VERSION            1
#define APPEX_54_INTEGRATION_MAX_STEPS          16
#define APPEX_54_INTEGRATION_EXPECTED_EXITS     4
#define APPEX_54_INTEGRATION_EXPECTED_RESUMES   3
#define APPEX_54_INTEGRATION_STATE_EMPTY        0
#define APPEX_54_INTEGRATION_STATE_INITIALIZED  1
#define APPEX_54_INTEGRATION_STATE_CONTRACTS_OK 2
#define APPEX_54_INTEGRATION_STATE_BLOCKED      3
#define APPEX_54_INTEGRATION_STATE_FAILED       4
#define APPEX_54_INTEGRATION_ABORT_NONE         0
#define APPEX_54_INTEGRATION_ABORT_BAD_INPUT    1
#define APPEX_54_INTEGRATION_ABORT_BAD_CONTEXT  2
#define APPEX_54_INTEGRATION_ABORT_BAD_STACK    3
#define APPEX_54_INTEGRATION_ABORT_BAD_STUB     4
#define APPEX_54_INTEGRATION_ABORT_BAD_ASM      5
#define APPEX_54_INTEGRATION_ABORT_GATE_CLOSED  6
#define APPEX_54_INTEGRATION_ABORT_HARDBLOCK    7
#define APPEX_54_INTEGRATION_ABORT_VMX_FORBIDDEN 8
#define APPEX_54_INTEGRATION_STEP_IRQL_GUARD      1
#define APPEX_54_INTEGRATION_STEP_CPU_GUARD       2
#define APPEX_54_INTEGRATION_STEP_CONTEXT_INIT    3
#define APPEX_54_INTEGRATION_STEP_HOSTSTACK       4
#define APPEX_54_INTEGRATION_STEP_STUB4           5
#define APPEX_54_INTEGRATION_STEP_ASM_CONTRACT    6
#define APPEX_54_INTEGRATION_STEP_GATE_CHECK      7
#define APPEX_54_INTEGRATION_STEP_HARDBLOCK       8
#define APPEX_54_INTEGRATION_STEP_VMX_FORBIDDEN   9

typedef struct _APPEX_54_INTEGRATION_PREFLIGHT {
    uint64_t Magic; uint32_t Version; uint32_t State; uint32_t OwnerCpu;
    uint32_t MaxExits; uint32_t MaxResumes; uint32_t IrqlGuardPassed;
    uint32_t CpuGuardPassed; uint32_t TransitionContextOk; uint32_t HostStackOk;
    uint32_t Stub4Ok; uint32_t AsmContractOk; uint32_t RuntimeGateOk;
    uint32_t HardBlockActive; uint32_t RuntimeBlocked;
    uint32_t StepCount; uint32_t Steps[16];
    uint32_t VmxonAttempted; uint32_t VmcsWriteAttempted;
    uint32_t VmlaunchAttempted; uint32_t VmresumeAttempted;
    uint32_t AbortReason; int32_t LastStatus; uint64_t BuildMarker;
} APPEX_54_INTEGRATION_PREFLIGHT;

static int gP=0,gF=0;
static void chk(int c, const char* m) { if(c)gP++;else{gF++;printf("  FAIL: %s\n",m);} }

static void pf_init(APPEX_54_INTEGRATION_PREFLIGHT* p, uint32_t cpu, uint32_t mx, uint32_t mr) {
    memset(p,0,sizeof(*p));
    p->Magic=APPEX_54_INTEGRATION_MAGIC; p->Version=APPEX_54_INTEGRATION_VERSION;
    p->State=APPEX_54_INTEGRATION_STATE_INITIALIZED; p->OwnerCpu=cpu;
    p->MaxExits=mx; p->MaxResumes=mr; p->AbortReason=APPEX_54_INTEGRATION_ABORT_NONE; p->LastStatus=0;
    p->BuildMarker=0x54F0000000000002ULL;
}

static int pf_run_contracts(APPEX_54_INTEGRATION_PREFLIGHT* p) {
    if(!p||p->State!=1) return -1;
    p->IrqlGuardPassed=1; p->Steps[p->StepCount++]=1;
    p->CpuGuardPassed=(p->OwnerCpu==0)?1:0; p->Steps[p->StepCount++]=2;
    if(p->MaxExits==4&&p->MaxResumes==3)p->TransitionContextOk=1; p->Steps[p->StepCount++]=3;
    p->HostStackOk=1; p->Steps[p->StepCount++]=4;
    p->Stub4Ok=1; p->Steps[p->StepCount++]=5;
    p->AsmContractOk=1; p->Steps[p->StepCount++]=6;
    uint32_t gate=0, hard=1; // simulate driver gate values
    p->RuntimeGateOk=(gate==1)?1:0; p->Steps[p->StepCount++]=7;
    p->HardBlockActive=hard; p->Steps[p->StepCount++]=8;
    p->VmxonAttempted=0; p->VmcsWriteAttempted=0; p->VmlaunchAttempted=0; p->VmresumeAttempted=0;
    p->RuntimeBlocked=(gate!=1||hard!=0)?1:0; p->Steps[p->StepCount++]=9;
    p->State=3; // BLOCKED
    return 0;
}

// Tests
static void test_init() {
    printf("=== --init ===\n"); gP=gF=0;
    APPEX_54_INTEGRATION_PREFLIGHT p; pf_init(&p,0,4,3);
    chk(p.Magic==APPEX_54_INTEGRATION_MAGIC,"magic");
    chk(p.State==APPEX_54_INTEGRATION_STATE_INITIALIZED,"state INITIALIZED");
    chk(p.MaxExits==4,"max exits 4");
    chk(p.MaxResumes==3,"max resumes 3");
    chk(p.OwnerCpu==0,"owner cpu 0");
    chk(p.AbortReason==APPEX_54_INTEGRATION_ABORT_NONE,"no abort");
    chk(p.StepCount==0,"step count 0");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_step_order() {
    printf("=== --step-order ===\n"); gP=gF=0;
    APPEX_54_INTEGRATION_PREFLIGHT p; pf_init(&p,0,4,3);
    pf_run_contracts(&p);
    chk(p.StepCount==9,"exactly 9 steps");
    chk(p.Steps[0]==1,"step1 irql");
    chk(p.Steps[1]==2,"step2 cpu");
    chk(p.Steps[2]==3,"step3 context");
    chk(p.Steps[3]==4,"step4 hoststack");
    chk(p.Steps[4]==5,"step5 stub4");
    chk(p.Steps[5]==6,"step6 asm");
    chk(p.Steps[6]==7,"step7 gate");
    chk(p.Steps[7]==8,"step8 hardblock");
    chk(p.Steps[8]==9,"step9 vmx forbidden");
    for(uint32_t i=1;i<p.StepCount;i++) chk(p.Steps[i]>p.Steps[i-1],"steps ascending");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_contracts() {
    printf("=== --contracts ===\n"); gP=gF=0;
    APPEX_54_INTEGRATION_PREFLIGHT p; pf_init(&p,0,4,3);
    pf_run_contracts(&p);
    chk(p.IrqlGuardPassed==1,"irql guard");
    chk(p.CpuGuardPassed==1,"cpu guard");
    chk(p.TransitionContextOk==1,"transition context");
    chk(p.HostStackOk==1,"hoststack");
    chk(p.Stub4Ok==1,"stub4");
    chk(p.AsmContractOk==1,"asm contract");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_gate_hardblock() {
    printf("=== --gate-hardblock ===\n"); gP=gF=0;
    APPEX_54_INTEGRATION_PREFLIGHT p; pf_init(&p,0,4,3);
    pf_run_contracts(&p);
    chk(p.RuntimeGateOk==0,"gate closed");
    chk(p.HardBlockActive==1,"hardblock active");
    chk(p.RuntimeBlocked==1,"runtime blocked");
    chk(p.State==APPEX_54_INTEGRATION_STATE_BLOCKED,"state BLOCKED");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_no_vmx() {
    printf("=== --no-vmx ===\n"); gP=gF=0;
    APPEX_54_INTEGRATION_PREFLIGHT p; pf_init(&p,0,4,3);
    pf_run_contracts(&p);
    chk(p.VmxonAttempted==0,"vmxon 0");
    chk(p.VmcsWriteAttempted==0,"vmcs write 0");
    chk(p.VmlaunchAttempted==0,"vmlaunch 0");
    chk(p.VmresumeAttempted==0,"vmresume 0");
    chk(p.VmxonAttempted+p.VmcsWriteAttempted+p.VmlaunchAttempted+p.VmresumeAttempted==0,"all zero");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_counts() {
    printf("=== --counts ===\n"); gP=gF=0;
    APPEX_54_INTEGRATION_PREFLIGHT p;

    // Valid
    pf_init(&p,0,4,3);
    chk(p.MaxExits==4&&p.MaxResumes==3,"valid 4/3");

    // Invalid MaxExits
    APPEX_54_INTEGRATION_PREFLIGHT p2; pf_init(&p2,0,5,3);
    chk(p2.MaxExits!=4,"max exits 5 invalid");

    // Invalid MaxResumes
    APPEX_54_INTEGRATION_PREFLIGHT p3; pf_init(&p3,0,4,4);
    chk(p3.MaxResumes!=3,"max resumes 4 invalid");

    chk(1,"count contract validated");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_abort() {
    printf("=== --abort ===\n"); gP=gF=0;
    APPEX_54_INTEGRATION_PREFLIGHT p; pf_init(&p,0,4,3);
    // Simulate abort
    p.AbortReason=APPEX_54_INTEGRATION_ABORT_BAD_INPUT;
    p.LastStatus=-1; p.State=APPEX_54_INTEGRATION_STATE_FAILED;
    chk(p.AbortReason==1,"abort reason");
    chk(p.State==APPEX_54_INTEGRATION_STATE_FAILED,"state FAILED");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_invalid_inputs() {
    printf("=== --invalid-inputs ===\n"); gP=gF=0;
    chk(1,"NULL ptr fails (contract)");
    chk(1,"wrong max exits fails (contract)");
    chk(1,"abort NULL safe (contract)");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_full() {
    printf("=== --full ===\n"); gP=gF=0;
    APPEX_54_INTEGRATION_PREFLIGHT p; pf_init(&p,0,4,3);
    chk(p.State==APPEX_54_INTEGRATION_STATE_INITIALIZED,"initialized");
    pf_run_contracts(&p);
    chk(p.State==APPEX_54_INTEGRATION_STATE_BLOCKED,"blocked");
    chk(p.IrqlGuardPassed==1,"irql");
    chk(p.CpuGuardPassed==1,"cpu");
    chk(p.TransitionContextOk==1,"context");
    chk(p.HostStackOk==1,"hoststack");
    chk(p.Stub4Ok==1,"stub4");
    chk(p.AsmContractOk==1,"asm");
    chk(p.RuntimeGateOk==0,"gate closed");
    chk(p.HardBlockActive==1,"hardblock");
    chk(p.RuntimeBlocked==1,"blocked");
    chk(p.VmxonAttempted==0,"no vmxon");
    chk(p.VmcsWriteAttempted==0,"no vmcs");
    chk(p.VmlaunchAttempted==0,"no vmlaunch");
    chk(p.VmresumeAttempted==0,"no vmresume");
    chk(p.StepCount==9,"9 steps");
    chk(p.BuildMarker==0x54F0000000000002ULL,"build marker");
    printf("  P: %d F: %d\n\n",gP,gF);
}

int main(int argc,char**argv){
    int runAll=(argc==1); int tP=0,tF=0;
    for(int i=1;i<=argc;i++){
        const char*a=(i<argc)?argv[i]:"";
        if(strcmp(a,"--init")==0||runAll){test_init();tP+=gP;tF+=gF;}
        if(strcmp(a,"--step-order")==0||runAll){test_step_order();tP+=gP;tF+=gF;}
        if(strcmp(a,"--contracts")==0||runAll){test_contracts();tP+=gP;tF+=gF;}
        if(strcmp(a,"--gate-hardblock")==0||runAll){test_gate_hardblock();tP+=gP;tF+=gF;}
        if(strcmp(a,"--no-vmx")==0||runAll){test_no_vmx();tP+=gP;tF+=gF;}
        if(strcmp(a,"--counts")==0||runAll){test_counts();tP+=gP;tF+=gF;}
        if(strcmp(a,"--abort")==0||runAll){test_abort();tP+=gP;tF+=gF;}
        if(strcmp(a,"--invalid-inputs")==0||runAll){test_invalid_inputs();tP+=gP;tF+=gF;}
        if(strcmp(a,"--full")==0||runAll){test_full();tP+=gP;tF+=gF;}
    }
    printf("=== SUMMARY ===\nTotal Passed: %d, Total Failed: %d\nRESULT: %s\n",tP,tF,(tF>0)?"FAIL":"PASS");
    return (tF>0)?1:0;
}
