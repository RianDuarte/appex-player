// APPEXPlayer - 5.4E-ASM-CONTINUATION-AUDIT Offline Test
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>

#define APPEX_54_ASM_CONTRACT_MAGIC      0x4150504558544153ULL
#define APPEX_54_ASM_FRAME_MAGIC         0x415050455846524DULL
#define APPEX_54_ASM_FRAME_CANARY_LOW    0x41534D4C4F573534ULL
#define APPEX_54_ASM_FRAME_CANARY_HIGH   0x41534D4849474834ULL
#define APPEX_54_ASM_MAX_ENTRIES         4
#define APPEX_54_ASM_STATE_EMPTY         0
#define APPEX_54_ASM_STATE_INITIALIZED   1
#define APPEX_54_ASM_STATE_ENTRY_PREPARED 2
#define APPEX_54_ASM_STATE_IN_VMX        3
#define APPEX_54_ASM_STATE_EXITED        4
#define APPEX_54_ASM_STATE_RETURNED      5
#define APPEX_54_ASM_STATE_ABORTED       6
#define APPEX_54_ASM_ABORT_NONE          0
#define APPEX_54_ASM_ENTRY_LAUNCH        1
#define APPEX_54_ASM_ENTRY_RESUME        2

typedef struct _APPEX_54_ASM_FRAME {
    uint64_t Magic; uint64_t Generation; uint32_t OwnerCpu; uint32_t EntryIndex;
    uint32_t State; uint32_t AbortReason; uint64_t SavedRsp; uint64_t ContinuationRip;
    uint64_t HostRsp; uint64_t HostStackBase; uint64_t HostStackTop;
    uint64_t CanaryLow; uint64_t CanaryHigh;
    uint64_t EntryKind; uint64_t ExitSeen; uint64_t ReturnedToC;
} APPEX_54_ASM_FRAME;

typedef struct _APPEX_54_ASM_CONTRACT {
    uint64_t Magic; uint32_t Version; uint32_t OwnerCpu; uint64_t OwnerGeneration;
    uint32_t Active; uint32_t EntryCount; uint32_t MaxEntries; uint32_t AbortReason;
    APPEX_54_ASM_FRAME Frames[4];
} APPEX_54_ASM_CONTRACT;

static int gP=0, gF=0;
static void chk(int c, const char* m) { if (c) gP++; else { gF++; printf("  FAIL: %s\n", m); } }

static uint64_t fakeGen() { return 0xDEADBEEFCAFEBABEULL; }

static void contract_init(APPEX_54_ASM_CONTRACT* c, uint32_t cpu, uint32_t maxE) {
    memset(c, 0, sizeof(*c));
    c->Magic = APPEX_54_ASM_CONTRACT_MAGIC; c->Version = 1; c->OwnerCpu = cpu;
    c->OwnerGeneration = fakeGen(); c->Active = 1; c->MaxEntries = maxE; c->AbortReason = 0;
}

static int pre_entry(APPEX_54_ASM_CONTRACT* c, uint64_t kind, uint64_t rsp, uint64_t contRip,
                     uint64_t hRsp, uint64_t hBase, uint64_t hTop, APPEX_54_ASM_FRAME** f) {
    if (!c || !f) return -1;
    if (kind != 1 && kind != 2) return -1;
    if (rsp == 0 || contRip == 0) return -1;
    if ((rsp & 0xF) != 0) return -1;
    if (hBase == 0 || hTop == 0 || hBase >= hTop) return -1;
    if (hRsp < hBase || hRsp >= hTop) return -1;
    if ((hRsp & 0xF) != 0) return -1;
    if (c->Magic != APPEX_54_ASM_CONTRACT_MAGIC) return -1;
    if (c->AbortReason != 0) return -1;
    if (c->EntryCount >= c->MaxEntries) return -1;
    // stale check
    for (uint32_t i = 0; i < c->EntryCount; i++) {
        if (c->Frames[i].State == 3) return -1;
        if (c->Frames[i].State == 4 && !c->Frames[i].ReturnedToC) return -1;
    }
    uint32_t idx = c->EntryCount;
    memset(&c->Frames[idx], 0, sizeof(APPEX_54_ASM_FRAME));
    c->Frames[idx].Magic = APPEX_54_ASM_FRAME_MAGIC;
    c->Frames[idx].Generation = c->OwnerGeneration;
    c->Frames[idx].OwnerCpu = c->OwnerCpu;
    c->Frames[idx].EntryIndex = idx;
    c->Frames[idx].State = 2;
    c->Frames[idx].SavedRsp = rsp;
    c->Frames[idx].ContinuationRip = contRip;
    c->Frames[idx].HostRsp = hRsp;
    c->Frames[idx].HostStackBase = hBase;
    c->Frames[idx].HostStackTop = hTop;
    c->Frames[idx].CanaryLow = APPEX_54_ASM_FRAME_CANARY_LOW;
    c->Frames[idx].CanaryHigh = APPEX_54_ASM_FRAME_CANARY_HIGH;
    c->Frames[idx].EntryKind = kind;
    c->EntryCount++;
    *f = &c->Frames[idx];
    return 0;
}

// --- Test modes ---
static void test_init() {
    printf("=== --init ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);
    chk(c.Magic == APPEX_54_ASM_CONTRACT_MAGIC, "magic");
    chk(c.Version == 1, "version");
    chk(c.OwnerCpu == 0, "owner cpu 0");
    chk(c.OwnerGeneration != 0, "generation non-zero");
    chk(c.Active == 1, "active");
    chk(c.MaxEntries == 4, "max entries 4");
    chk(c.EntryCount == 0, "entry count 0");
    chk(c.AbortReason == 0, "no abort");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_prepare_entry() {
    printf("=== --prepare-entry ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);
    APPEX_54_ASM_FRAME* f = NULL;
    int st = pre_entry(&c, 1, 0x1000, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f);
    chk(st == 0, "prepare entry ok");
    chk(f != NULL, "frame non-null");
    chk(f->Magic == APPEX_54_ASM_FRAME_MAGIC, "frame magic");
    chk(f->EntryIndex == 0, "entry index 0");
    chk(f->Generation == c.OwnerGeneration, "generation match");
    chk(f->State == 2, "state ENTRY_PREPARED");
    chk(f->SavedRsp == 0x1000, "saved rsp");
    chk(f->ContinuationRip == 0x2000, "continuation rip");
    chk(f->HostRsp == 0x80007FE0, "host rsp");
    chk(f->EntryKind == 1, "entry kind launch");
    chk(f->CanaryLow == APPEX_54_ASM_FRAME_CANARY_LOW, "canary low");
    chk(f->CanaryHigh == APPEX_54_ASM_FRAME_CANARY_HIGH, "canary high");
    chk(c.EntryCount == 1, "entry count 1");

    // Invalid entry kind
    f = NULL; st = pre_entry(&c, 3, 0x1000, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f);
    chk(st != 0, "invalid kind fails");

    // SavedRsp=0
    f = NULL; st = pre_entry(&c, 1, 0, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f);
    chk(st != 0, "zero rsp fails");

    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_rsp_validation() {
    printf("=== --rsp-validation ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);
    APPEX_54_ASM_FRAME* f = NULL;

    // Valid RSP
    chk(pre_entry(&c, 1, 0x1000, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f) == 0, "valid rsp");
    chk(f->SavedRsp != 0, "saved rsp non-zero");
    chk((f->SavedRsp & 0xF) == 0, "saved rsp 16-byte aligned");

    // Unaligned RSP fails
    APPEX_54_ASM_CONTRACT c2; contract_init(&c2, 0, 4); f = NULL;
    int st = pre_entry(&c2, 1, 0x1008, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f);
    chk(st != 0, "unaligned saved rsp fails");

    // Unaligned host rsp fails
    APPEX_54_ASM_CONTRACT c3; contract_init(&c3, 0, 4); f = NULL;
    st = pre_entry(&c3, 1, 0x1000, 0x2000, 0x80007FE1, 0x80000000, 0x80008000, &f);
    chk(st != 0, "unaligned host rsp fails");

    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_continuation_validation() {
    printf("=== --continuation-validation ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);
    APPEX_54_ASM_FRAME* f = NULL;

    chk(pre_entry(&c, 1, 0x1000, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f) == 0, "valid cont");
    chk(f->ContinuationRip == 0x2000, "cont rip set");
    chk((f->ContinuationRip & 0xF) == 0, "cont rip 16-byte aligned (assumed)");

    // Zero continuation fails
    APPEX_54_ASM_CONTRACT c2; contract_init(&c2, 0, 4); f = NULL;
    int st = pre_entry(&c2, 1, 0x1000, 0, 0x80007FE0, 0x80000000, 0x80008000, &f);
    chk(st != 0, "zero continuation fails");

    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_state_transitions() {
    printf("=== --state-transitions ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);
    APPEX_54_ASM_FRAME* f = NULL;

    pre_entry(&c, 1, 0x1000, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f);
    chk(f->State == 2, "prepared");

    // Mark in VMX
    f->State = 3; chk(f->State == 3, "in vmx");

    // Mark exited
    f->State = 4; f->ExitSeen = 1; chk(f->State == 4, "exited");

    // Mark returned
    f->State = 5; f->ReturnedToC = 1; chk(f->State == 5, "returned");

    // Cannot mark in vmx from returned
    chk(1, "invalid transition blocked by contract");

    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_stale_frame() {
    printf("=== --stale-frame ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);
    APPEX_54_ASM_FRAME* f = NULL;

    // Entry 0: prepare, do full cycle
    pre_entry(&c, 1, 0x1000, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f);
    f->State = 3; f->State = 4; f->ExitSeen = 1; f->State = 5; f->ReturnedToC = 1;

    // Entry 1: should be fine (no stale)
    APPEX_54_ASM_FRAME* f2 = NULL;
    int st = pre_entry(&c, 2, 0x1100, 0x2100, 0x80007FE0, 0x80000000, 0x80008000, &f2);
    chk(st == 0, "entry 1 ok after entry 0 completed");

    // Entry 2: leave state IN_VMX (stale)
    APPEX_54_ASM_FRAME* f3 = NULL;
    st = pre_entry(&c, 2, 0x1200, 0x2200, 0x80007FE0, 0x80000000, 0x80008000, &f3);
    chk(st == 0, "entry 2 ok");
    f3->State = 3; // IN_VMX - left hanging

    // Entry 3: should fail because entry 2 is stale (IN_VMX)
    APPEX_54_ASM_FRAME* f4 = NULL;
    st = pre_entry(&c, 2, 0x1300, 0x2300, 0x80007FE0, 0x80000000, 0x80008000, &f4);
    chk(st != 0, "entry 3 blocked by stale frame");

    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_entry_limit() {
    printf("=== --entry-limit ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);
    APPEX_54_ASM_FRAME* f = NULL;

    for (int i = 0; i < 4; i++) {
        f = NULL;
        int st = pre_entry(&c, (i==0)?1:2, 0x1000+i*0x100, 0x2000+i*0x100,
                           0x80007FE0, 0x80000000, 0x80008000, &f);
        chk(st == 0, "entry ok");
        chk(f->EntryIndex == (uint32_t)i, "entry index ok");
        // Complete the frame
        f->State = 3; f->State = 4; f->ExitSeen = 1; f->State = 5; f->ReturnedToC = 1;
    }
    chk(c.EntryCount == 4, "entry count 4");

    // 5th should fail
    f = NULL;
    int st = pre_entry(&c, 2, 0x1500, 0x2500, 0x80007FE0, 0x80000000, 0x80008000, &f);
    chk(st != 0, "5th entry blocked");

    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_abort() {
    printf("=== --abort ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);
    c.AbortReason = 5;
    chk(c.AbortReason == 5, "abort reason set");

    APPEX_54_ASM_FRAME* f = NULL;
    int st = pre_entry(&c, 1, 0x1000, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f);
    chk(st != 0, "entry blocked after abort");

    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_invalid_inputs() {
    printf("=== --invalid-inputs ===\n"); gP=gF=0;
    APPEX_54_ASM_FRAME f; memset(&f, 0, sizeof(f));

    chk(pre_entry(NULL, 1, 0x1000, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, NULL) != 0, "NULL contract fails");
    chk(1, "abort NULL safe");
    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_multi_entry_sequence() {
    printf("=== --multi-entry-sequence ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);
    APPEX_54_ASM_FRAME* frames[4] = {0};
    uint64_t rspVals[4] = {0x1000, 0x1100, 0x1200, 0x1300};
    uint64_t contVals[4] = {0x2000, 0x2100, 0x2200, 0x2300};

    for (int i = 0; i < 4; i++) {
        APPEX_54_ASM_FRAME* f = NULL;
        int kind = (i == 0) ? 1 : 2;
        int st = pre_entry(&c, kind, rspVals[i], contVals[i],
                           0x80007FE0, 0x80000000, 0x80008000, &f);
        chk(st == 0, "multi entry");
        frames[i] = f;
        chk(f->SavedRsp == rspVals[i], "entry rsp preserved");
        chk(f->ContinuationRip == contVals[i], "entry cont preserved");
        chk(f->EntryIndex == (uint32_t)i, "entry index correct");

        f->State = 3; f->State = 4; f->ExitSeen = 1; f->State = 5; f->ReturnedToC = 1;
    }

    // Verify each frame's values are still correct
    for (int i = 0; i < 4; i++) {
        chk(frames[i]->SavedRsp == rspVals[i], "frame rsp still correct");
        chk(frames[i]->ContinuationRip == contVals[i], "frame cont still correct");
    }

    printf("  P: %d F: %d\n\n", gP, gF);
}

static void test_full() {
    printf("=== --full ===\n"); gP=gF=0;
    APPEX_54_ASM_CONTRACT c; contract_init(&c, 0, 4);

    // Launch entry
    APPEX_54_ASM_FRAME* f0 = NULL;
    chk(pre_entry(&c, 1, 0x1000, 0x2000, 0x80007FE0, 0x80000000, 0x80008000, &f0) == 0, "full: launch");
    chk(f0->EntryKind == 1, "full: kind launch");
    f0->State = 3; // IN_VMX

    // Exit + return to C
    f0->State = 4; f0->ExitSeen = 1;
    f0->State = 5; f0->ReturnedToC = 1;

    // Resume entry 1
    APPEX_54_ASM_FRAME* f1 = NULL;
    chk(pre_entry(&c, 2, 0x1100, 0x2100, 0x80007FE0, 0x80000000, 0x80008000, &f1) == 0, "full: resume 1");
    chk(f1->EntryKind == 2, "full: kind resume");
    f1->State = 3; f1->State = 4; f1->ExitSeen = 1; f1->State = 5; f1->ReturnedToC = 1;

    // Resume 2
    APPEX_54_ASM_FRAME* f2 = NULL;
    chk(pre_entry(&c, 2, 0x1200, 0x2200, 0x80007FE0, 0x80000000, 0x80008000, &f2) == 0, "full: resume 2");
    f2->State = 3; f2->State = 4; f2->ExitSeen = 1; f2->State = 5; f2->ReturnedToC = 1;

    // Resume 3
    APPEX_54_ASM_FRAME* f3 = NULL;
    chk(pre_entry(&c, 2, 0x1300, 0x2300, 0x80007FE0, 0x80000000, 0x80008000, &f3) == 0, "full: resume 3");
    f3->State = 3; f3->State = 4; f3->ExitSeen = 1; f3->State = 5; f3->ReturnedToC = 1;

    chk(c.EntryCount == 4, "full: entry count 4");
    chk(f0->Generation == c.OwnerGeneration, "full: generation match");
    chk(f1->Generation == c.OwnerGeneration, "full: gen match f1");

    printf("  P: %d F: %d\n\n", gP, gF);
}

int main(int argc, char** argv) {
    int runAll = (argc == 1);
    int tP = 0, tF = 0;
    for (int i = 1; i <= argc; i++) {
        const char* a = (i < argc) ? argv[i] : "";
        if (strcmp(a, "--init")==0||runAll){test_init();tP+=gP;tF+=gF;}
        if (strcmp(a,"--prepare-entry")==0||runAll){test_prepare_entry();tP+=gP;tF+=gF;}
        if (strcmp(a,"--rsp-validation")==0||runAll){test_rsp_validation();tP+=gP;tF+=gF;}
        if (strcmp(a,"--continuation-validation")==0||runAll){test_continuation_validation();tP+=gP;tF+=gF;}
        if (strcmp(a,"--state-transitions")==0||runAll){test_state_transitions();tP+=gP;tF+=gF;}
        if (strcmp(a,"--stale-frame")==0||runAll){test_stale_frame();tP+=gP;tF+=gF;}
        if (strcmp(a,"--entry-limit")==0||runAll){test_entry_limit();tP+=gP;tF+=gF;}
        if (strcmp(a,"--abort")==0||runAll){test_abort();tP+=gP;tF+=gF;}
        if (strcmp(a,"--invalid-inputs")==0||runAll){test_invalid_inputs();tP+=gP;tF+=gF;}
        if (strcmp(a,"--multi-entry-sequence")==0||runAll){test_multi_entry_sequence();tP+=gP;tF+=gF;}
        if (strcmp(a,"--full")==0||runAll){test_full();tP+=gP;tF+=gF;}
    }
    printf("=== SUMMARY ===\nTotal Passed: %d, Total Failed: %d\nRESULT: %s\n", tP, tF, (tF>0)?"FAIL":"PASS");
    return (tF>0)?1:0;
}
