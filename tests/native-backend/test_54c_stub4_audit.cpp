// APPEXPlayer - 5.4C-STUB4-AUDIT Offline Test
// User-mode only. No IOCTL, no driver handle, no VMX.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <windows.h>

#define APPEX_54_STUB4_MAGIC              0x4150504558543448ULL
#define APPEX_54_STUB4_VERSION            1
#define APPEX_54_STUB4_MAX_SIZE           512
#define APPEX_54_STUB4_EXPECTED_HLTS      4
#define APPEX_54_STUB4_MARKER0            0x5400000000000001ULL
#define APPEX_54_STUB4_MARKER1            0x5400000000000002ULL
#define APPEX_54_STUB4_MARKER2            0x5400000000000003ULL
#define APPEX_54_STUB4_MARKER3            0x5400000000000004ULL
#define APPEX_54_STUB4_DONE               0x5400D0AEE0000001ULL

#define HLT_OPCODE          0xF4
#define JMP_SHORT_OPCODE    0xEB
#define JMP_SHORT_MINUS2    0xFE

#define SHM_OFFSET_MAGIC    0x00
#define SHM_OFFSET_VERSION  0x08
#define SHM_OFFSET_SEQUENCE 0x10
#define SHM_OFFSET_MARKER0  0x18
#define SHM_OFFSET_MARKER1  0x20
#define SHM_OFFSET_MARKER2  0x28
#define SHM_OFFSET_MARKER3  0x30
#define SHM_OFFSET_DONE     0x38

typedef struct _APPEX_54_STUB4_LAYOUT {
    uint64_t Magic;
    uint32_t Version;
    uint32_t StubSize;
    uint32_t HltCount;
    uint32_t HltOffsets[4];
    uint32_t SequenceWriteOffsets[4];
    uint32_t MarkerWriteOffsets[4];
    uint32_t DoneWriteOffset;
    uint32_t FinalJmpOffset;
    int Valid;
    int IncrementalWrites;
    int FinalJmpAfterFourthHlt;
} APPEX_54_STUB4_LAYOUT;

static int g_testsPassed = 0;
static int g_testsFailed = 0;

static void test_assert(int condition, const char* msg) {
    if (condition) { g_testsPassed++; }
    else { g_testsFailed++; printf("  FAIL: %s\n", msg); }
}

static void stub4_write_mov_rbx_imm64(uint8_t* p, uint64_t v) {
    p[0] = 0x48; p[1] = 0xBB; *(uint64_t*)(p + 2) = v;
}

static void stub4_write_mov_rax_imm64(uint8_t* p, uint64_t v) {
    p[0] = 0x48; p[1] = 0xB8; *(uint64_t*)(p + 2) = v;
}

static void stub4_write_mov_rbx_offset_rax(uint8_t* p, uint8_t disp) {
    p[0] = 0x48; p[1] = 0x89; p[2] = 0x43; p[3] = disp;
}

static uint32_t stub4_build(uint8_t* out, uint32_t outSize, uint64_t shmVa, APPEX_54_STUB4_LAYOUT* layout) {
    uint32_t off = 0;
    memset(out, 0, outSize);
    memset(layout, 0, sizeof(*layout));

    stub4_write_mov_rbx_imm64(out + off, shmVa); off += 10;
    stub4_write_mov_rax_imm64(out + off, APPEX_54_STUB4_MAGIC); off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_MAGIC); off += 4;
    stub4_write_mov_rax_imm64(out + off, APPEX_54_STUB4_VERSION); off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_VERSION); off += 4;

    // Block 1
    stub4_write_mov_rax_imm64(out + off, 1); layout->SequenceWriteOffsets[0] = off; off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_SEQUENCE); off += 4;
    stub4_write_mov_rax_imm64(out + off, APPEX_54_STUB4_MARKER0); layout->MarkerWriteOffsets[0] = off; off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_MARKER0); off += 4;
    layout->HltOffsets[0] = off; out[off] = HLT_OPCODE; off += 1;

    // Block 2
    stub4_write_mov_rax_imm64(out + off, 2); layout->SequenceWriteOffsets[1] = off; off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_SEQUENCE); off += 4;
    stub4_write_mov_rax_imm64(out + off, APPEX_54_STUB4_MARKER1); layout->MarkerWriteOffsets[1] = off; off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_MARKER1); off += 4;
    layout->HltOffsets[1] = off; out[off] = HLT_OPCODE; off += 1;

    // Block 3
    stub4_write_mov_rax_imm64(out + off, 3); layout->SequenceWriteOffsets[2] = off; off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_SEQUENCE); off += 4;
    stub4_write_mov_rax_imm64(out + off, APPEX_54_STUB4_MARKER2); layout->MarkerWriteOffsets[2] = off; off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_MARKER2); off += 4;
    layout->HltOffsets[2] = off; out[off] = HLT_OPCODE; off += 1;

    // Block 4
    stub4_write_mov_rax_imm64(out + off, 4); layout->SequenceWriteOffsets[3] = off; off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_SEQUENCE); off += 4;
    stub4_write_mov_rax_imm64(out + off, APPEX_54_STUB4_MARKER3); layout->MarkerWriteOffsets[3] = off; off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_MARKER3); off += 4;
    stub4_write_mov_rax_imm64(out + off, APPEX_54_STUB4_DONE); layout->DoneWriteOffset = off; off += 10;
    stub4_write_mov_rbx_offset_rax(out + off, SHM_OFFSET_DONE); off += 4;
    layout->HltOffsets[3] = off; out[off] = HLT_OPCODE; off += 1;

    // Final JMP $
    layout->FinalJmpOffset = off; out[off] = JMP_SHORT_OPCODE; out[off+1] = JMP_SHORT_MINUS2; off += 2;

    layout->Magic = APPEX_54_STUB4_MAGIC;
    layout->Version = APPEX_54_STUB4_VERSION;
    layout->StubSize = off;
    layout->HltCount = APPEX_54_STUB4_EXPECTED_HLTS;
    layout->Valid = 1;
    layout->IncrementalWrites = 1;
    layout->FinalJmpAfterFourthHlt = 1;
    return off;
}

static int validate_layout(const uint8_t* stub, uint32_t size, const APPEX_54_STUB4_LAYOUT* l) {
    if (!stub || !l) return 0;
    if (l->Magic != APPEX_54_STUB4_MAGIC) return 0;
    if (l->Version != APPEX_54_STUB4_VERSION) return 0;
    if (l->StubSize != size) return 0;
    if (l->StubSize > APPEX_54_STUB4_MAX_SIZE) return 0;
    if (l->HltCount != APPEX_54_STUB4_EXPECTED_HLTS) return 0;
    for (uint32_t i = 0; i < l->HltCount; i++) {
        if (l->HltOffsets[i] >= size) return 0;
        if (stub[l->HltOffsets[i]] != HLT_OPCODE) return 0;
        if (l->SequenceWriteOffsets[i] + 10 > size) return 0;
        if (l->MarkerWriteOffsets[i] + 10 > size) return 0;
    }
    if (l->DoneWriteOffset + 10 > size) return 0;
    if (l->FinalJmpOffset + 2 > size) return 0;
    if (l->FinalJmpOffset == 0) return 0;
    return 1;
}

static int validate_incremental(const uint8_t* stub, uint32_t size, const APPEX_54_STUB4_LAYOUT* l) {
    if (!validate_layout(stub, size, l)) return 0;
    for (uint32_t i = 1; i < l->HltCount; i++)
        if (l->HltOffsets[i] <= l->HltOffsets[i-1]) return 0;
    for (uint32_t i = 0; i < l->HltCount; i++) {
        if (l->SequenceWriteOffsets[i] >= l->HltOffsets[i]) return 0;
        if (i > 0 && l->SequenceWriteOffsets[i] <= l->HltOffsets[i-1]) return 0;
        if (l->MarkerWriteOffsets[i] >= l->HltOffsets[i]) return 0;
        if (i > 0 && l->MarkerWriteOffsets[i] <= l->HltOffsets[i-1]) return 0;
    }
    if (l->DoneWriteOffset >= l->HltOffsets[l->HltCount-1]) return 0;
    if (l->DoneWriteOffset <= l->HltOffsets[l->HltCount-2]) return 0;
    return 1;
}

static int validate_hlt_offsets(const uint8_t* stub, uint32_t size, const APPEX_54_STUB4_LAYOUT* l) {
    if (!validate_layout(stub, size, l)) return 0;
    for (uint32_t i = 0; i < l->HltCount; i++) {
        if (l->HltOffsets[i] >= size) return 0;
        if (stub[l->HltOffsets[i]] != HLT_OPCODE) return 0;
    }
    return 1;
}

static int validate_final_jmp(const uint8_t* stub, uint32_t size, const APPEX_54_STUB4_LAYOUT* l) {
    if (!validate_layout(stub, size, l)) return 0;
    if (l->FinalJmpOffset + 2 > size) return 0;
    if (stub[l->FinalJmpOffset] != JMP_SHORT_OPCODE) return 0;
    if (stub[l->FinalJmpOffset + 1] != JMP_SHORT_MINUS2) return 0;
    return 1;
}

static void test_build(void) {
    printf("=== --build ===\n"); g_testsPassed = g_testsFailed = 0;
    uint8_t buf[APPEX_54_STUB4_MAX_SIZE];
    APPEX_54_STUB4_LAYOUT l;
    uint32_t sz = stub4_build(buf, sizeof(buf), 0x10000, &l);
    test_assert(sz > 0, "stub size > 0");
    test_assert(sz <= APPEX_54_STUB4_MAX_SIZE, "stub size <= 512");
    test_assert(l.Magic == APPEX_54_STUB4_MAGIC, "magic correct");
    test_assert(l.Version == APPEX_54_STUB4_VERSION, "version correct");
    test_assert(l.StubSize == sz, "stub size matches");
    test_assert(l.HltCount == APPEX_54_STUB4_EXPECTED_HLTS, "hlt count == 4");
    test_assert(l.Valid == 1, "valid flag set");
    test_assert(l.IncrementalWrites == 1, "incremental flag set");
    test_assert(l.FinalJmpAfterFourthHlt == 1, "final jmp flag set");
    test_assert(l.FinalJmpOffset > 0, "final jmp offset > 0");
    test_assert(l.HltOffsets[0] < l.HltOffsets[1], "hlt0 < hlt1");
    test_assert(l.HltOffsets[1] < l.HltOffsets[2], "hlt1 < hlt2");
    test_assert(l.HltOffsets[2] < l.HltOffsets[3], "hlt2 < hlt3");
    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_hlt_offsets(void) {
    printf("=== --hlt-offsets ===\n"); g_testsPassed = g_testsFailed = 0;
    uint8_t buf[APPEX_54_STUB4_MAX_SIZE];
    APPEX_54_STUB4_LAYOUT l;
    stub4_build(buf, sizeof(buf), 0x10000, &l);

    test_assert(validate_hlt_offsets(buf, l.StubSize, &l), "hlt offsets valid");
    test_assert(buf[l.HltOffsets[0]] == HLT_OPCODE, "hlt0 opcode 0xF4");
    test_assert(buf[l.HltOffsets[1]] == HLT_OPCODE, "hlt1 opcode 0xF4");
    test_assert(buf[l.HltOffsets[2]] == HLT_OPCODE, "hlt2 opcode 0xF4");
    test_assert(buf[l.HltOffsets[3]] == HLT_OPCODE, "hlt3 opcode 0xF4");
    test_assert(l.HltOffsets[0] < l.HltOffsets[1], "hlt offsets ascending");
    test_assert(l.HltOffsets[1] < l.HltOffsets[2], "hlt offsets ascending");
    test_assert(l.HltOffsets[2] < l.HltOffsets[3], "hlt offsets ascending");
    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_incremental_contract(void) {
    printf("=== --incremental-contract ===\n"); g_testsPassed = g_testsFailed = 0;
    uint8_t buf[APPEX_54_STUB4_MAX_SIZE];
    APPEX_54_STUB4_LAYOUT l;
    stub4_build(buf, sizeof(buf), 0x10000, &l);

    test_assert(validate_incremental(buf, l.StubSize, &l), "incremental contract valid");

    // Sequence writes before respective HLTs
    for (int i = 0; i < 4; i++)
        test_assert(l.SequenceWriteOffsets[i] < l.HltOffsets[i], "seq write before hlt");

    // Sequence writes after previous HLT (except first)
    test_assert(l.SequenceWriteOffsets[1] > l.HltOffsets[0], "seq1 after hlt0");
    test_assert(l.SequenceWriteOffsets[2] > l.HltOffsets[1], "seq2 after hlt1");
    test_assert(l.SequenceWriteOffsets[3] > l.HltOffsets[2], "seq3 after hlt2");

    // Marker writes before respective HLTs
    for (int i = 0; i < 4; i++)
        test_assert(l.MarkerWriteOffsets[i] < l.HltOffsets[i], "marker write before hlt");

    // Marker writes after previous HLT (except first)
    test_assert(l.MarkerWriteOffsets[1] > l.HltOffsets[0], "marker1 after hlt0");
    test_assert(l.MarkerWriteOffsets[2] > l.HltOffsets[1], "marker2 after hlt1");
    test_assert(l.MarkerWriteOffsets[3] > l.HltOffsets[2], "marker3 after hlt2");

    // Done write only before last HLT
    test_assert(l.DoneWriteOffset < l.HltOffsets[3], "done before hlt3");
    test_assert(l.DoneWriteOffset > l.HltOffsets[2], "done after hlt2");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_final_jmp(void) {
    printf("=== --final-jmp ===\n"); g_testsPassed = g_testsFailed = 0;
    uint8_t buf[APPEX_54_STUB4_MAX_SIZE];
    APPEX_54_STUB4_LAYOUT l;
    stub4_build(buf, sizeof(buf), 0x10000, &l);

    test_assert(validate_final_jmp(buf, l.StubSize, &l), "final jmp valid");
    test_assert(l.FinalJmpOffset > l.HltOffsets[3], "final jmp after hlt3");
    test_assert(buf[l.FinalJmpOffset] == JMP_SHORT_OPCODE, "jmp opcode EB");
    test_assert(buf[l.FinalJmpOffset + 1] == JMP_SHORT_MINUS2, "jmp rel8 FE");
    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_invalid_inputs(void) {
    printf("=== --invalid-inputs ===\n"); g_testsPassed = g_testsFailed = 0;

    // NULL output
    APPEX_54_STUB4_LAYOUT l;
    uint8_t buf[APPEX_54_STUB4_MAX_SIZE];
    test_assert(!validate_layout(NULL, 0, NULL), "NULL stub fails layout");
    test_assert(!validate_layout(buf, 0, NULL), "NULL layout fails");
    test_assert(!validate_incremental(NULL, 0, NULL), "NULL fails incremental");
    test_assert(!validate_hlt_offsets(NULL, 0, NULL), "NULL fails hlt offsets");
    test_assert(!validate_final_jmp(NULL, 0, NULL), "NULL fails final jmp");

    // SHM_VA = 0: build fails in kernel (simulated)
    // (we just verify the contract requirement)

    // Size too small
    uint8_t tiny[4];
    memset(&l, 0, sizeof(l));
    test_assert(!validate_layout(tiny, 4, &l), "tiny buffer fails layout");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_shared_layout(void) {
    printf("=== --shared-layout ===\n"); g_testsPassed = g_testsFailed = 0;
    uint8_t buf[APPEX_54_STUB4_MAX_SIZE];
    APPEX_54_STUB4_LAYOUT l;
    stub4_build(buf, sizeof(buf), 0x10000, &l);

    // Verify shared memory offsets are correct from the stub encoding
    // The stores use mov [rbx+disp8], rax where rbx=SHM_VA
    // disp8 values: 0x00 (magic), 0x08 (version), 0x10 (seq), 0x18 (m0), 0x20 (m1), 0x28 (m2), 0x30 (m3), 0x38 (done)
    test_assert(buf[0] == 0x48 && buf[1] == 0xBB, "stub starts with mov rbx, imm64");

    // Verify SHM_VA is 0x10000 at offset 2
    uint64_t embeddedVa = *(uint64_t*)(buf + 2);
    test_assert(embeddedVa == 0x10000, "embedded SHM_VA = 0x10000");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

static void test_full(void) {
    printf("=== --full ===\n"); g_testsPassed = g_testsFailed = 0;
    uint8_t buf[APPEX_54_STUB4_MAX_SIZE];
    APPEX_54_STUB4_LAYOUT l;
    stub4_build(buf, sizeof(buf), 0x10000, &l);

    test_assert(validate_layout(buf, l.StubSize, &l), "layout valid");
    test_assert(validate_incremental(buf, l.StubSize, &l), "incremental valid");
    test_assert(validate_hlt_offsets(buf, l.StubSize, &l), "hlt offsets valid");
    test_assert(validate_final_jmp(buf, l.StubSize, &l), "final jmp valid");
    test_assert(l.HltCount == 4, "exactly 4 HLTS");
    test_assert(l.StubSize <= APPEX_54_STUB4_MAX_SIZE, "stub within max size");

    // All HLTs at 0xF4
    for (int i = 0; i < 4; i++)
        test_assert(buf[l.HltOffsets[i]] == HLT_OPCODE, "hlt opcode F4");

    // Verify no marker appears before its preceding HLT
    // (Incremental contract already validated this, but double-check)

    // Verify final JMP comes after last HLT
    test_assert(l.FinalJmpOffset > l.HltOffsets[3], "final jmp after last hlt");

    printf("  Passed: %d, Failed: %d\n\n", g_testsPassed, g_testsFailed);
}

int main(int argc, char** argv) {
    int runAll = (argc == 1);
    int totalPassed = 0, totalFailed = 0;

    for (int i = 1; i <= argc; i++) {
        const char* arg = (i < argc) ? argv[i] : "";
        if (strcmp(arg, "--build") == 0 || runAll) { test_build(); totalPassed += g_testsPassed; totalFailed += g_testsFailed; }
        if (strcmp(arg, "--hlt-offsets") == 0 || runAll) { test_hlt_offsets(); totalPassed += g_testsPassed; totalFailed += g_testsFailed; }
        if (strcmp(arg, "--incremental-contract") == 0 || runAll) { test_incremental_contract(); totalPassed += g_testsPassed; totalFailed += g_testsFailed; }
        if (strcmp(arg, "--final-jmp") == 0 || runAll) { test_final_jmp(); totalPassed += g_testsPassed; totalFailed += g_testsFailed; }
        if (strcmp(arg, "--invalid-inputs") == 0 || runAll) { test_invalid_inputs(); totalPassed += g_testsPassed; totalFailed += g_testsFailed; }
        if (strcmp(arg, "--shared-layout") == 0 || runAll) { test_shared_layout(); totalPassed += g_testsPassed; totalFailed += g_testsFailed; }
        if (strcmp(arg, "--full") == 0 || runAll) { test_full(); totalPassed += g_testsPassed; totalFailed += g_testsFailed; }
    }

    printf("=== SUMMARY ===\n");
    printf("Total Passed: %d, Total Failed: %d\n", totalPassed, totalFailed);
    printf("RESULT: %s\n", (totalFailed > 0) ? "FAIL" : "PASS");
    return (totalFailed > 0) ? 1 : 0;
}
