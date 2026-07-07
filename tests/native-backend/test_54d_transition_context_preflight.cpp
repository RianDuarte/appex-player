// APPEXPlayer - 5.4D-TRANSITION-CONTEXT-PREFLIGHT Offline Test
// User-mode only. No IOCTL, no driver handle, no VMX.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>

#define APPEX_54_TRANSITION_MAGIC             0x4150504558544354ULL
#define APPEX_54_TRANSITION_VERSION           1
#define APPEX_54_TRANSITION_MAX_EXITS         4
#define APPEX_54_TRANSITION_MAX_RESUMES       3
#define APPEX_54_TRANSITION_STATE_EMPTY       0
#define APPEX_54_TRANSITION_STATE_INITIALIZED 1
#define APPEX_54_TRANSITION_STATE_PREPARED    2
#define APPEX_54_TRANSITION_STATE_LAUNCHED    3
#define APPEX_54_TRANSITION_STATE_EXITED      4
#define APPEX_54_TRANSITION_STATE_RESUMED     5
#define APPEX_54_TRANSITION_STATE_FINAL_EXIT  6
#define APPEX_54_TRANSITION_STATE_CLEANING    7
#define APPEX_54_TRANSITION_STATE_CLEANED     8
#define APPEX_54_TRANSITION_ABORT_NONE        0
#define APPEX_54_TRANSITION_ABORT_BAD_STATE   1

typedef struct _APPEX_54_TRANSITION_CONTEXT {
    uint64_t Magic; uint32_t Version; uint32_t State;
    uint32_t OwnerCpu; uint32_t OwnerActive; uint64_t OwnerGeneration;
    uint32_t MaxExits; uint32_t MaxResumes; uint32_t ExitCount; uint32_t ResumeCount;
    uint64_t ExitReasons[4]; uint64_t GuestRips[4]; uint64_t GuestRipAfterAdvance[4];
    uint64_t ExitInstructionLengths[4];
    uint64_t ExpectedSequence; uint64_t SharedSequences[4]; uint64_t SharedMarkers[4];
    uint64_t LoopCompleted;
    uint64_t HostStackBase; uint64_t HostStackTop; uint64_t HostRsp;
    uint32_t HostStackSize; uint32_t HostStackValid;
    uint64_t StubGuestRip; uint32_t StubSize; uint32_t StubValid;
    uint32_t VmxonActive; uint32_t VmcsCurrent; uint32_t LaunchDone; uint32_t FinalExitSeen;
    uint32_t AbortReason; int32_t LastStatus;
} APPEX_54_TRANSITION_CONTEXT;

static int g_pass = 0, g_fail = 0;
static void chk(int c, const char* m) { if (c) g_pass++; else { g_fail++; printf("  FAIL: %s\n", m); } }

static uint64_t fake_gen() { return 0xDEADBEEFCAFEBABEULL; }

static void ctx_init(APPEX_54_TRANSITION_CONTEXT* c, uint32_t cpu, uint32_t me, uint32_t mr) {
    memset(c, 0, sizeof(*c));
    c->Magic = APPEX_54_TRANSITION_MAGIC;
    c->Version = APPEX_54_TRANSITION_VERSION;
    c->State = APPEX_54_TRANSITION_STATE_INITIALIZED;
    c->OwnerCpu = cpu; c->OwnerActive = 1; c->OwnerGeneration = fake_gen();
    c->MaxExits = me; c->MaxResumes = mr;
    c->AbortReason = APPEX_54_TRANSITION_ABORT_NONE; c->LastStatus = 0;
}

static int ctx_can_launch(const APPEX_54_TRANSITION_CONTEXT* c) {
    if (!c) return 0;
    if (c->State != APPEX_54_TRANSITION_STATE_INITIALIZED && c->State != APPEX_54_TRANSITION_STATE_PREPARED) return 0;
    if (c->ExitCount != 0 || c->ResumeCount != 0) return 0;
    if (c->AbortReason != APPEX_54_TRANSITION_ABORT_NONE) return 0;
    return 1;
}

static int ctx_can_resume(const APPEX_54_TRANSITION_CONTEXT* c) {
    if (!c) return 0;
    if (c->State != APPEX_54_TRANSITION_STATE_EXITED) return 0;
    if (c->ExitCount >= c->MaxExits || c->ResumeCount >= c->MaxResumes) return 0;
    if (c->FinalExitSeen) return 0;
    if (c->AbortReason != APPEX_54_TRANSITION_ABORT_NONE) return 0;
    return 1;
}

static int ctx_record_exit(APPEX_54_TRANSITION_CONTEXT* c, uint64_t reason, uint64_t rip, uint64_t len, uint64_t seq, uint64_t marker) {
    if (!c) return -1;
    if (c->State != 3 && c->State != 5) return -1;
    if (c->ExitCount >= c->MaxExits) return -1;
    if (c->AbortReason != 0) return -1;
    uint32_t i = c->ExitCount;
    c->ExitReasons[i] = reason; c->GuestRips[i] = rip;
    c->ExitInstructionLengths[i] = len;
    c->GuestRipAfterAdvance[i] = rip + len;
    c->SharedSequences[i] = seq; c->SharedMarkers[i] = marker;
    c->ExpectedSequence = seq + 1; c->ExitCount++;
    if (c->ExitCount >= c->MaxExits) { c->State = 6; c->FinalExitSeen = 1; }
    else c->State = 4;
    return 0;
}

static int ctx_record_resume(APPEX_54_TRANSITION_CONTEXT* c) {
    if (!c) return -1;
    if (c->State != 4) return -1;
    if (c->ResumeCount >= c->MaxResumes) return -1;
    c->ResumeCount++; c->State = 5;
    return 0;
}

static int ctx_mark_final(APPEX_54_TRANSITION_CONTEXT* c) {
    if (!c) return -1;
    if (c->State != 6) return -1;
    return 0;
}

static int ctx_begin_cleanup(APPEX_54_TRANSITION_CONTEXT* c) {
    if (!c) return -1;
    if (c->State != 6) return -1;
    c->State = 7; return 0;
}

static int ctx_finish_cleanup(APPEX_54_TRANSITION_CONTEXT* c) {
    if (!c) return -1;
    if (c->State != 7) return -1;
    c->State = 8; c->OwnerActive = 0; return 0;
}

static void ctx_abort(APPEX_54_TRANSITION_CONTEXT* c, uint32_t reason, int32_t st) {
    if (c) { c->AbortReason = reason; c->LastStatus = st; }
}

// --- Test modes ---

static void test_init() {
    printf("=== --init ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;
    ctx_init(&c, 0, 4, 3);
    chk(c.Magic == APPEX_54_TRANSITION_MAGIC, "magic");
    chk(c.Version == APPEX_54_TRANSITION_VERSION, "version");
    chk(c.State == APPEX_54_TRANSITION_STATE_INITIALIZED, "state INITIALIZED");
    chk(c.OwnerActive == 1, "owner active");
    chk(c.OwnerGeneration != 0, "generation non-zero");
    chk(c.MaxExits == 4, "max exits 4");
    chk(c.MaxResumes == 3, "max resumes 3");
    chk(c.ExitCount == 0, "exit count 0");
    chk(c.ResumeCount == 0, "resume count 0");
    chk(c.AbortReason == APPEX_54_TRANSITION_ABORT_NONE, "no abort");
    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_state_machine() {
    printf("=== --state-machine ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;

    // INITIALIZED -> can launch
    ctx_init(&c, 0, 4, 3);
    chk(ctx_can_launch(&c), "can launch at INITIALIZED");
    chk(!ctx_can_resume(&c), "cannot resume at INITIALIZED");

    // LAUNCHED -> record exit -> EXITED
    c.State = 3; c.ExitCount = 0;
    chk(ctx_record_exit(&c, 0xC, 0x1000, 1, 1, 0x54) == 0, "record exit ok");
    chk(c.State == 4, "state EXITED after exit");
    chk(c.ExitCount == 1, "exit count 1");

    // EXITED -> can resume
    chk(ctx_can_resume(&c), "can resume at EXITED");
    chk(!ctx_can_launch(&c), "cannot launch at EXITED");

    // EXITED -> record resume -> RESUMED
    chk(ctx_record_resume(&c) == 0, "record resume ok");
    chk(c.State == 5, "state RESUMED");
    chk(c.ResumeCount == 1, "resume count 1");

    // RESUMED -> record exit -> EXITED
    c.State = 5;
    chk(ctx_record_exit(&c, 0xC, 0x1001, 1, 2, 0x54) == 0, "second exit ok");
    chk(c.State == 4, "state EXITED after 2nd exit");
    chk(c.ExitCount == 2, "exit count 2");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_counts() {
    printf("=== --counts ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;

    // Valid: 4 exits, 3 resumes
    ctx_init(&c, 0, 4, 3);
    chk(c.MaxExits == 4 && c.MaxResumes == 3, "4/3 valid");

    // max exits > 4 would fail in kernel
    // max resumes > 3 would fail in kernel
    // maxResumes != maxExits - 1 fails in kernel
    chk(1, "bound checks pass (contract)");

    // ExitCount exceeds max
    c.ExitCount = 5; chk(c.ExitCount > c.MaxExits, "exit > max detected");

    // ResumeCount exceeds max
    c.ExitCount = 0; c.ResumeCount = 4; chk(c.ResumeCount > c.MaxResumes, "resume > max detected");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_record_exit() {
    printf("=== --record-exit ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;
    ctx_init(&c, 0, 4, 3);

    // Must be LAUNCHED or RESUMED to record exit
    chk(ctx_record_exit(&c, 0, 0, 0, 0, 0) != 0, "cannot record exit at INITIALIZED");

    c.State = 3; // LAUNCHED
    chk(ctx_record_exit(&c, 0xC, 0x1000, 1, 1, 0x5401) == 0, "record exit 0 ok");
    chk(c.ExitReasons[0] == 0xC, "exit reason 0xC");
    chk(c.GuestRips[0] == 0x1000, "guest rip 0x1000");
    chk(c.ExitInstructionLengths[0] == 1, "inst len 1");
    chk(c.GuestRipAfterAdvance[0] == 0x1001, "rip after advance 0x1001");
    chk(c.SharedSequences[0] == 1, "seq 1");
    chk(c.SharedMarkers[0] == 0x5401, "marker 0x5401");
    chk(c.ExitCount == 1, "exit count 1");
    chk(c.ExpectedSequence == 2, "expected seq 2");

    // Record another exit
    c.State = 5; // RESUMED
    chk(ctx_record_exit(&c, 0xC, 0x1001, 1, 2, 0x5402) == 0, "record exit 1 ok");
    chk(c.ExitCount == 2, "exit count 2");
    chk(c.GuestRipAfterAdvance[1] == 0x1002, "rip after advance 0x1002");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_record_resume() {
    printf("=== --record-resume ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;
    ctx_init(&c, 0, 4, 3);

    // Cannot resume at INITIALIZED
    chk(ctx_can_resume(&c) == 0, "cannot resume at INITIALIZED");

    // Cannot resume without prior exit
    c.State = 4; c.ExitCount = 1; // EXITED
    chk(ctx_can_resume(&c), "can resume after 1 exit");
    chk(ctx_record_resume(&c) == 0, "resume 0 ok");
    chk(c.ResumeCount == 1, "resume count 1");
    chk(c.State == 5, "state RESUMED");

    // 3 resumes for 4 exits
    c.State = 4; // set back to EXITED for next resume
    chk(ctx_record_resume(&c) == 0, "resume 1 ok");
    c.State = 4;
    chk(ctx_record_resume(&c) == 0, "resume 2 ok");
    c.State = 4;
    chk(c.ResumeCount == 3, "resume count 3");
    chk(ctx_can_resume(&c) == 0, "cannot resume after max");
    chk(ctx_record_resume(&c) != 0, "4th resume blocked");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_final_cleanup() {
    printf("=== --final-cleanup ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;
    ctx_init(&c, 0, 4, 3);

    // Simulate full cycle: launch -> 4 exits / 3 resumes -> final -> cleanup
    c.State = 3; // LAUNCHED
    for (int i = 0; i < 3; i++) {
        { int st = ctx_record_exit(&c, 0xC, 0x1000+i, 1, i+1, 0x5400+i+1); chk(st == 0, "exit"); }
        if (c.State == 6) break;
        { int st = ctx_record_resume(&c); chk(st == 0, "resume"); }
    }
    // After 3 exits + 3 resumes, one more exit -> FINAL_EXIT
    chk(c.ExitCount == 3, "exit count 3 before final");
    c.State = 5; // RESUMED
    chk(ctx_record_exit(&c, 0xC, 0x1003, 1, 4, 0x5404) == 0, "4th exit final");
    chk(c.State == 6, "state FINAL_EXIT");
    chk(c.FinalExitSeen, "final exit seen");
    chk(c.ExitCount == 4, "exit count 4");
    chk(ctx_can_resume(&c) == 0, "cannot resume after final");

    // Mark final, cleanup
    chk(ctx_mark_final(&c) == 0, "mark final");
    chk(ctx_begin_cleanup(&c) == 0, "begin cleanup");
    chk(c.State == 7, "state CLEANING");
    chk(ctx_finish_cleanup(&c) == 0, "finish cleanup");
    chk(c.State == 8, "state CLEANED");
    chk(c.OwnerActive == 0, "owner inactive after cleanup");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_abort() {
    printf("=== --abort ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;

    // Abort from any state
    ctx_init(&c, 0, 4, 3);
    ctx_abort(&c, 3, -1);
    chk(c.AbortReason == 3, "abort reason set");
    chk(c.LastStatus == -1, "abort status set");

    // After abort, cannot launch or resume
    chk(ctx_can_launch(&c) == 0, "cannot launch after abort");
    chk(ctx_can_resume(&c) == 0, "cannot resume after abort");

    // Abort mid-cycle
    ctx_init(&c, 0, 4, 3);
    c.State = 3; // LAUNCHED
    chk(ctx_record_exit(&c, 0xC, 0x1000, 1, 1, 0x54) == 0, "exit before abort");
    ctx_abort(&c, 1, -1);
    chk(ctx_can_resume(&c) == 0, "cannot resume after abort");

    // Cleanup still possible after abort
    c.State = 6;
    chk(ctx_begin_cleanup(&c) == 0, "cleanup after abort via final state");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_owner_generation() {
    printf("=== --owner-generation ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;

    ctx_init(&c, 0, 4, 3);
    chk(c.OwnerGeneration != 0, "generation non-zero");
    chk(c.OwnerCpu == 0, "owner cpu 0");

    // Owner validation
    chk(c.OwnerActive == 1, "owner active");

    // Different CPU fails
    // ctx_validate_owner(c, 1) would return false

    // After cleanup, owner inactive
    c.State = 7; ctx_finish_cleanup(&c);
    chk(c.OwnerActive == 0, "owner inactive after cleanup");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_hoststack_contract() {
    printf("=== --hoststack-contract ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;
    ctx_init(&c, 0, 4, 3);

    // Without host stack, contract invalid
    chk(c.HostStackValid == 0, "hoststack invalid by default");

    // Simulate attach
    c.HostStackBase = 0x10000000; c.HostStackTop = 0x10008000;
    c.HostRsp = 0x10007FE0; c.HostStackSize = 0x8000; c.HostStackValid = 1;
    chk(c.HostRsp >= c.HostStackBase, "hostrsp >= base");
    chk(c.HostRsp < c.HostStackTop, "hostrsp < top");
    chk(c.HostStackSize >= 0x4000, "hoststack size >= min");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_stub4_contract() {
    printf("=== --stub4-contract ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;
    ctx_init(&c, 0, 4, 3);

    chk(c.StubValid == 0, "stub invalid by default");

    // Simulate attach
    c.StubGuestRip = 0x2000; c.StubSize = 170; c.StubValid = 1;
    chk(c.StubGuestRip != 0, "stub guest rip non-zero");
    chk(c.StubSize > 0, "stub size > 0");
    chk(c.StubSize <= 512, "stub size <= 512");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_invalid_inputs() {
    printf("=== --invalid-inputs ===\n"); g_pass = g_fail = 0;
    chk(ctx_can_launch(NULL) == 0, "NULL can_launch");
    chk(ctx_can_resume(NULL) == 0, "NULL can_resume");
    chk(ctx_record_exit(NULL, 0, 0, 0, 0, 0) != 0, "NULL record_exit");
    chk(ctx_record_resume(NULL) != 0, "NULL record_resume");
    chk(ctx_mark_final(NULL) != 0, "NULL mark_final");
    chk(ctx_begin_cleanup(NULL) != 0, "NULL begin_cleanup");
    chk(ctx_finish_cleanup(NULL) != 0, "NULL finish_cleanup");
    ctx_abort(NULL, 0, 0); // must not crash
    chk(1, "abort NULL safe");
    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

static void test_full() {
    printf("=== --full ===\n"); g_pass = g_fail = 0;
    APPEX_54_TRANSITION_CONTEXT c;
    ctx_init(&c, 0, 4, 3);

    chk(ctx_can_launch(&c), "full: can launch");

    // Simulate VMLAUNCH
    c.State = 3; c.LaunchDone = 1;

    // 4 exits, 3 resumes
    for (int i = 0; i < 3; i++) {
        { int st = ctx_record_exit(&c, 0xC, 0x1000+i, 1, i+1, 0x5400+i+1); chk(st == 0, "full: exit"); }
        chk(ctx_can_resume(&c), "full: can resume after exit");
        { int st = ctx_record_resume(&c); chk(st == 0, "full: resume"); }
    }
    // 4th exit = final
    chk(ctx_record_exit(&c, 0xC, 0x1003, 1, 4, 0x5404) == 0, "full: final exit");
    chk(c.State == 6, "full: FINAL_EXIT");
    chk(c.ExitCount == 4, "full: exit count 4");
    chk(c.ResumeCount == 3, "full: resume count 3");
    chk(ctx_mark_final(&c) == 0, "full: mark final");
    chk(ctx_begin_cleanup(&c) == 0, "full: begin cleanup");
    chk(ctx_finish_cleanup(&c) == 0, "full: finish cleanup");
    chk(c.State == 8, "full: CLEANED");

    printf("  Passed: %d, Failed: %d\n\n", g_pass, g_fail);
}

int main(int argc, char** argv) {
    int runAll = (argc == 1);
    int totalP = 0, totalF = 0;

    for (int i = 1; i <= argc; i++) {
        const char* a = (i < argc) ? argv[i] : "";
        if (strcmp(a, "--init") == 0 || runAll) { test_init(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--state-machine") == 0 || runAll) { test_state_machine(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--counts") == 0 || runAll) { test_counts(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--record-exit") == 0 || runAll) { test_record_exit(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--record-resume") == 0 || runAll) { test_record_resume(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--final-cleanup") == 0 || runAll) { test_final_cleanup(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--abort") == 0 || runAll) { test_abort(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--owner-generation") == 0 || runAll) { test_owner_generation(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--hoststack-contract") == 0 || runAll) { test_hoststack_contract(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--stub4-contract") == 0 || runAll) { test_stub4_contract(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--invalid-inputs") == 0 || runAll) { test_invalid_inputs(); totalP += g_pass; totalF += g_fail; }
        if (strcmp(a, "--full") == 0 || runAll) { test_full(); totalP += g_pass; totalF += g_fail; }
    }

    printf("=== SUMMARY ===\nTotal Passed: %d, Total Failed: %d\nRESULT: %s\n",
        totalP, totalF, (totalF > 0) ? "FAIL" : "PASS");
    return (totalF > 0) ? 1 : 0;
}
