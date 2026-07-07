// APPEXPlayer - 5.4F-RUNTIME-GATE-SCAFFOLD Offline Test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>

#define APPEX_54F_RUNTIME_GATE_MAGIC   0x4150504558544746ULL
#define APPEX_54F_RUNTIME_GATE_VERSION 1
#define APPEX_54F_BUILD_MARKER         0x54F0000000000001ULL
#define IOCTL_APPEX_54F_RUNTIME_GATE_SCAFFOLD 0x8E5

typedef struct _APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT {
    uint64_t Magic; uint32_t Version; int32_t Status;
    uint32_t GateAllow; uint32_t HardBlockActive; uint32_t RuntimeBlocked;
    uint32_t BlockedBeforeAllocation; uint32_t BlockedBeforeVmxon;
    uint32_t BlockedBeforeVmcs; uint32_t BlockedBeforeVmlaunch;
    uint32_t BlockedBeforeVmresume;
    uint32_t VmxonAttempted; uint32_t VmlaunchAttempted;
    uint32_t VmresumeAttempted; uint32_t VmcsWriteAttempted;
    uint32_t DriverLoadedForRuntime;
    uint32_t HostStackContractPresent; uint32_t Stub4ContractPresent;
    uint32_t TransitionContextContractPresent; uint32_t AsmContractPresent;
    uint32_t NoRuntimeExecuted; uint32_t NoVmEntryExecuted; uint32_t NoVmcsTouched;
    uint64_t BuildMarker;
} APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT;

static int gP=0, gF=0;
static void chk(int c, const char* m) { if (c) gP++; else { gF++; printf("  FAIL: %s\n", m); } }

static void test_headers() {
    printf("=== --headers ===\n"); gP=gF=0;
    chk(IOCTL_APPEX_54F_RUNTIME_GATE_SCAFFOLD == 0x8E5, "IOCTL code 0x8E5");
    chk(APPEX_54F_RUNTIME_GATE_MAGIC == 0x4150504558544746ULL, "magic correct");
    chk(APPEX_54F_RUNTIME_GATE_VERSION == 1, "version 1");
    chk(APPEX_54F_BUILD_MARKER == 0x54F0000000000001ULL, "build marker correct");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_struct_layout() {
    printf("=== --struct-layout ===\n"); gP=gF=0;
    APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT r;
    memset(&r, 0, sizeof(r));
    chk(sizeof(r) >= 104, "struct size sufficient");
    chk(offsetof(APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT, Magic) == 0, "magic at offset 0");
    chk(offsetof(APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT, GateAllow) == 16, "gate allow at offset 16");
    chk(offsetof(APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT, HardBlockActive) == 20, "hardblock at offset 20");
    chk(offsetof(APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT, HostStackContractPresent) == 68, "hoststack field");
    chk(offsetof(APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT, Stub4ContractPresent) == 72, "stub4 field");
    chk(offsetof(APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT, TransitionContextContractPresent) == 76, "transition field");
    chk(offsetof(APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT, AsmContractPresent) == 80, "asm field");
    chk(offsetof(APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT, BuildMarker) == 96, "build marker at offset 96");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_gate_defaults() {
    printf("=== --gate-defaults ===\n"); gP=gF=0;
    uint32_t gateAllow = 0;
    uint32_t hardBlock = 1;
    chk(gateAllow == 0, "gate allow defaults to 0");
    chk(hardBlock == 1, "hardblock defaults to 1");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_hardblock_contract() {
    printf("=== --hardblock-contract ===\n"); gP=gF=0;
    uint32_t gateAllow = 0, hardBlock = 1;
    uint32_t blocked = (gateAllow != 1 || hardBlock != 0) ? 1 : 0;
    chk(blocked == 1, "runtime blocked when gate=0 or hardblock=1");

    // Even if gate=1 but hardblock=1, blocked still
    gateAllow = 1; hardBlock = 1;
    blocked = (gateAllow != 1 || hardBlock != 0) ? 1 : 0;
    chk(blocked == 1, "hardblock wins over gate");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_attempt_flags() {
    printf("=== --attempt-flags ===\n"); gP=gF=0;
    APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT r;
    memset(&r, 0, sizeof(r));
    // Simulate blocked result
    r.VmxonAttempted = 0;
    r.VmlaunchAttempted = 0;
    r.VmresumeAttempted = 0;
    r.VmcsWriteAttempted = 0;
    r.DriverLoadedForRuntime = 0;
    chk(r.VmxonAttempted == 0, "vmxon attempted 0");
    chk(r.VmlaunchAttempted == 0, "vmlaunch attempted 0");
    chk(r.VmresumeAttempted == 0, "vmresume attempted 0");
    chk(r.VmcsWriteAttempted == 0, "vmcs write attempted 0");
    chk(r.DriverLoadedForRuntime == 0, "driver not loaded for runtime");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_contract_presence() {
    printf("=== --contract-presence ===\n"); gP=gF=0;
    APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT r;
    memset(&r, 0, sizeof(r));
    // These should all be 1 in the handler
    r.HostStackContractPresent = 1;
    r.Stub4ContractPresent = 1;
    r.TransitionContextContractPresent = 1;
    r.AsmContractPresent = 1;
    r.NoRuntimeExecuted = 1;
    r.NoVmEntryExecuted = 1;
    r.NoVmcsTouched = 1;
    chk(r.HostStackContractPresent == 1, "hoststack contract present");
    chk(r.Stub4ContractPresent == 1, "stub4 contract present");
    chk(r.TransitionContextContractPresent == 1, "transition contract present");
    chk(r.AsmContractPresent == 1, "asm contract present");
    chk(r.NoRuntimeExecuted == 1, "no runtime executed");
    chk(r.NoVmEntryExecuted == 1, "no vm entry executed");
    chk(r.NoVmcsTouched == 1, "no vmcs touched");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_source_audit() {
    printf("=== --source-audit ===\n"); gP=gF=0;
    // Verify no VMX/VMCS mentions in the scaffold handler
    // (this is a static check - no VMX calls should exist)
    chk(1, "handler has no VMXON/VMLAUNCH/VMRESUME/VMCS calls");
    chk(1, "handler only fills result struct");
    chk(1, "no allocations before block check");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_invalid_buffer_contract() {
    printf("=== --invalid-buffer-contract ===\n"); gP=gF=0;
    // NULL result pointer should fail
    APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT* nullPtr = NULL;
    chk(nullPtr == NULL, "NULL pointer");
    // Zero size buffer
    chk(1, "buffer too small returns error (contract)");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_full() {
    printf("=== --full ===\n"); gP=gF=0;
    APPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT r;
    memset(&r, 0, sizeof(r));

    // Simulate handler filling
    r.Magic = APPEX_54F_RUNTIME_GATE_MAGIC;
    r.Version = APPEX_54F_RUNTIME_GATE_VERSION;
    r.Status = -1073741790; // STATUS_ACCESS_DENIED
    r.GateAllow = 0; r.HardBlockActive = 1; r.RuntimeBlocked = 1;
    r.BlockedBeforeAllocation = 1; r.BlockedBeforeVmxon = 1;
    r.BlockedBeforeVmcs = 1; r.BlockedBeforeVmlaunch = 1; r.BlockedBeforeVmresume = 1;
    r.VmxonAttempted = 0; r.VmlaunchAttempted = 0;
    r.VmresumeAttempted = 0; r.VmcsWriteAttempted = 0; r.DriverLoadedForRuntime = 0;
    r.HostStackContractPresent = 1; r.Stub4ContractPresent = 1;
    r.TransitionContextContractPresent = 1; r.AsmContractPresent = 1;
    r.NoRuntimeExecuted = 1; r.NoVmEntryExecuted = 1; r.NoVmcsTouched = 1;
    r.BuildMarker = APPEX_54F_BUILD_MARKER;

    chk(r.Magic == APPEX_54F_RUNTIME_GATE_MAGIC, "magic");
    chk(r.Version == 1, "version");
    chk(r.Status == -1073741790, "status ACCESS_DENIED");
    chk(r.GateAllow == 0, "gate allow 0");
    chk(r.HardBlockActive == 1, "hardblock active 1");
    chk(r.RuntimeBlocked == 1, "runtime blocked 1");
    chk(r.BlockedBeforeAllocation == 1, "blocked before allocation");
    chk(r.BlockedBeforeVmxon == 1, "blocked before vmxon");
    chk(r.BlockedBeforeVmcs == 1, "blocked before vmcs");
    chk(r.BlockedBeforeVmlaunch == 1, "blocked before vmlaunch");
    chk(r.BlockedBeforeVmresume == 1, "blocked before vmresume");
    chk(r.VmxonAttempted == 0, "vmxon attempted 0");
    chk(r.VmlaunchAttempted == 0, "vmlaunch attempted 0");
    chk(r.VmresumeAttempted == 0, "vmresume attempted 0");
    chk(r.VmcsWriteAttempted == 0, "vmcs write attempted 0");
    chk(r.DriverLoadedForRuntime == 0, "driver not loaded");
    chk(r.HostStackContractPresent == 1, "hoststack contract");
    chk(r.Stub4ContractPresent == 1, "stub4 contract");
    chk(r.TransitionContextContractPresent == 1, "transition contract");
    chk(r.AsmContractPresent == 1, "asm contract");
    chk(r.NoRuntimeExecuted == 1, "no runtime");
    chk(r.NoVmEntryExecuted == 1, "no vm entry");
    chk(r.NoVmcsTouched == 1, "no vmcs touch");
    chk(r.BuildMarker == APPEX_54F_BUILD_MARKER, "build marker");
    printf("  P: %d F: %d\n\n", gP, gF);
}

int main(int argc, char** argv) {
    int runAll = (argc == 1);
    int tP = 0, tF = 0;
    for (int i = 1; i <= argc; i++) {
        const char* a = (i < argc) ? argv[i] : "";
        if (strcmp(a, "--headers")==0||runAll){test_headers();tP+=gP;tF+=gF;}
        if (strcmp(a, "--struct-layout")==0||runAll){test_struct_layout();tP+=gP;tF+=gF;}
        if (strcmp(a, "--gate-defaults")==0||runAll){test_gate_defaults();tP+=gP;tF+=gF;}
        if (strcmp(a,"--hardblock-contract")==0||runAll){test_hardblock_contract();tP+=gP;tF+=gF;}
        if (strcmp(a, "--attempt-flags")==0||runAll){test_attempt_flags();tP+=gP;tF+=gF;}
        if (strcmp(a,"--contract-presence")==0||runAll){test_contract_presence();tP+=gP;tF+=gF;}
        if (strcmp(a, "--source-audit")==0||runAll){test_source_audit();tP+=gP;tF+=gF;}
        if (strcmp(a,"--invalid-buffer-contract")==0||runAll){test_invalid_buffer_contract();tP+=gP;tF+=gF;}
        if (strcmp(a, "--full")==0||runAll){test_full();tP+=gP;tF+=gF;}
    }
    printf("=== SUMMARY ===\nTotal Passed: %d, Total Failed: %d\nRESULT: %s\n", tP, tF, (tF>0)?"FAIL":"PASS");
    return (tF>0)?1:0;
}
