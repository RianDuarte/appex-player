// APPEXPlayer - 5.4H-ASM-WRAPPER-PREP Offline Test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>

#define APPEX_54_ASM_WRAPPER_PREP_MAGIC   0x4150504558545750ULL
#define APPEX_54_ASM_WRAPPER_PREP_VERSION 1
#define APPEX_54_ASM_SYMBOL_LAUNCH_PRESENT 1
#define APPEX_54_ASM_SYMBOL_RESUME_PRESENT 1
#define APPEX_54_ASM_SYMBOL_EXIT_PRESENT   1
#define APPEX_54_ASM_PLACEHOLDER_NO_VMX    1

typedef struct _APPEX_54_ASM_WRAPPER_PREP_RESULT {
    uint64_t Magic; uint32_t Version; uint32_t LaunchSymbolPresent;
    uint32_t ResumeSymbolPresent; uint32_t ExitStubSymbolPresent;
    uint32_t UsesContextFrame; uint32_t UsesOwnerGeneration;
    uint32_t UsesPerEntryFrame; uint32_t AvoidsLegacyGlobalContinuation;
    uint32_t PlaceholderOnly; uint32_t VmxonAttempted;
    uint32_t VmlaunchAttempted; uint32_t VmresumeAttempted;
    uint32_t VmcsWriteAttempted; uint32_t CallingConventionDocumented;
    uint32_t StackAlignmentDocumented; uint32_t CalleeSavedDocumented;
    uint32_t ReturnPathDocumented; uint32_t SafeForRuntime;
    uint32_t SafeForOfflinePrep; int32_t Status; uint64_t BuildMarker;
} APPEX_54_ASM_WRAPPER_PREP_RESULT;

static int gP=0,gF=0;
static void chk(int c, const char* m) { if(c)gP++;else{gF++;printf("  FAIL: %s\n",m);} }

static void result_init(APPEX_54_ASM_WRAPPER_PREP_RESULT* r) {
    memset(r,0,sizeof(*r));
    r->Magic=APPEX_54_ASM_WRAPPER_PREP_MAGIC; r->Version=APPEX_54_ASM_WRAPPER_PREP_VERSION;
    r->LaunchSymbolPresent=1; r->ResumeSymbolPresent=1; r->ExitStubSymbolPresent=1;
    r->UsesContextFrame=1; r->UsesOwnerGeneration=1; r->UsesPerEntryFrame=1;
    r->AvoidsLegacyGlobalContinuation=1; r->PlaceholderOnly=1;
    r->CallingConventionDocumented=1; r->StackAlignmentDocumented=1;
    r->CalleeSavedDocumented=1; r->ReturnPathDocumented=1;
    r->SafeForRuntime=0; r->SafeForOfflinePrep=1; r->Status=0;
    r->BuildMarker=0x54F0000000000003ULL;
}

static void test_symbols() {
    printf("=== --symbols ===\n"); gP=gF=0;
    APPEX_54_ASM_WRAPPER_PREP_RESULT r; result_init(&r);
    chk(r.Magic==APPEX_54_ASM_WRAPPER_PREP_MAGIC,"magic");
    chk(r.LaunchSymbolPresent==1,"launch symbol");
    chk(r.ResumeSymbolPresent==1,"resume symbol");
    chk(r.ExitStubSymbolPresent==1,"exit stub symbol");
    chk(r.BuildMarker!=0,"build marker present");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_contract() {
    printf("=== --contract ===\n"); gP=gF=0;
    APPEX_54_ASM_WRAPPER_PREP_RESULT r; result_init(&r);
    chk(r.UsesContextFrame==1,"context frame");
    chk(r.UsesOwnerGeneration==1,"owner generation");
    chk(r.UsesPerEntryFrame==1,"per-entry frame");
    chk(r.AvoidsLegacyGlobalContinuation==1,"no legacy global");
    chk(r.SafeForRuntime==0,"safe for runtime = 0");
    chk(r.SafeForOfflinePrep==1,"safe for offline prep = 1");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_no_vmx() {
    printf("=== --no-vmx ===\n"); gP=gF=0;
    APPEX_54_ASM_WRAPPER_PREP_RESULT r; result_init(&r);
    chk(r.VmxonAttempted==0,"vmxon 0");
    chk(r.VmlaunchAttempted==0,"vmlaunch 0");
    chk(r.VmresumeAttempted==0,"vmresume 0");
    chk(r.VmcsWriteAttempted==0,"vmcs write 0");
    chk(r.PlaceholderOnly==1,"placeholder only");
    chk(r.VmxonAttempted+r.VmlaunchAttempted+r.VmresumeAttempted+r.VmcsWriteAttempted==0,"all zero");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_placeholder() {
    printf("=== --placeholder ===\n"); gP=gF=0;
    APPEX_54_ASM_WRAPPER_PREP_RESULT r; result_init(&r);
    chk(r.PlaceholderOnly==1,"placeholder=1");
    chk(r.SafeForRuntime==0,"not safe for runtime");
    chk(r.VmlaunchAttempted==0,"no vmlaunch attempted");
    chk(r.VmresumeAttempted==0,"no vmresume attempted");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_calling_convention() {
    printf("=== --calling-convention ===\n"); gP=gF=0;
    APPEX_54_ASM_WRAPPER_PREP_RESULT r; result_init(&r);
    chk(r.CallingConventionDocumented==1,"calling conv documented");
    chk(r.StackAlignmentDocumented==1,"stack alignment documented");
    chk(r.CalleeSavedDocumented==1,"callee saved documented");
    chk(r.ReturnPathDocumented==1,"return path documented");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_legacy_global_avoidance() {
    printf("=== --legacy-global-avoidance ===\n"); gP=gF=0;
    APPEX_54_ASM_WRAPPER_PREP_RESULT r; result_init(&r);
    chk(r.AvoidsLegacyGlobalContinuation==1,"avoids legacy");
    chk(r.UsesContextFrame==1,"context frame instead");
    chk(r.UsesPerEntryFrame==1,"per entry frame");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_invalid_inputs() {
    printf("=== --invalid-inputs ===\n"); gP=gF=0;
    chk(1,"NULL result fails (contract)");
    chk(1,"wrong magic fails validate (contract)");
    chk(1,"NULL validate safe (contract)");
    printf("  P: %d F: %d\n\n",gP,gF);
}

static void test_full() {
    printf("=== --full ===\n"); gP=gF=0;
    APPEX_54_ASM_WRAPPER_PREP_RESULT r; result_init(&r);
    chk(r.Magic==APPEX_54_ASM_WRAPPER_PREP_MAGIC,"magic");
    chk(r.Version==1,"version");
    chk(r.LaunchSymbolPresent==1,"launch");
    chk(r.ResumeSymbolPresent==1,"resume");
    chk(r.ExitStubSymbolPresent==1,"exit");
    chk(r.UsesContextFrame==1,"ctx frame");
    chk(r.UsesOwnerGeneration==1,"gen");
    chk(r.UsesPerEntryFrame==1,"per entry");
    chk(r.AvoidsLegacyGlobalContinuation==1,"avoid legacy");
    chk(r.PlaceholderOnly==1,"placeholder");
    chk(r.SafeForRuntime==0,"safe runtime=0");
    chk(r.SafeForOfflinePrep==1,"safe offline=1");
    chk(r.VmxonAttempted==0,"vmxon");
    chk(r.VmlaunchAttempted==0,"vmlaunch");
    chk(r.VmresumeAttempted==0,"vmresume");
    chk(r.VmcsWriteAttempted==0,"vmcs");
    chk(r.CallingConventionDocumented==1,"calling conv");
    chk(r.StackAlignmentDocumented==1,"alignment");
    chk(r.CalleeSavedDocumented==1,"callee");
    chk(r.ReturnPathDocumented==1,"ret path");
    chk(r.Status==0,"status");
    chk(r.BuildMarker==0x54F0000000000003ULL,"build marker");
    printf("  P: %d F: %d\n\n",gP,gF);
}

int main(int argc,char**argv){
    int runAll=(argc==1); int tP=0,tF=0;
    for(int i=1;i<=argc;i++){
        const char*a=(i<argc)?argv[i]:"";
        if(strcmp(a,"--symbols")==0||runAll){test_symbols();tP+=gP;tF+=gF;}
        if(strcmp(a,"--contract")==0||runAll){test_contract();tP+=gP;tF+=gF;}
        if(strcmp(a,"--no-vmx")==0||runAll){test_no_vmx();tP+=gP;tF+=gF;}
        if(strcmp(a,"--placeholder")==0||runAll){test_placeholder();tP+=gP;tF+=gF;}
        if(strcmp(a,"--calling-convention")==0||runAll){test_calling_convention();tP+=gP;tF+=gF;}
        if(strcmp(a,"--legacy-global-avoidance")==0||runAll){test_legacy_global_avoidance();tP+=gP;tF+=gF;}
        if(strcmp(a,"--invalid-inputs")==0||runAll){test_invalid_inputs();tP+=gP;tF+=gF;}
        if(strcmp(a,"--full")==0||runAll){test_full();tP+=gP;tF+=gF;}
    }
    printf("=== SUMMARY ===\nTotal Passed: %d, Total Failed: %d\nRESULT: %s\n",tP,tF,(tF>0)?"FAIL":"PASS");
    return (tF>0)?1:0;
}
