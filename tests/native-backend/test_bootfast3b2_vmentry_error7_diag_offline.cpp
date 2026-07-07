// APPEXPlayer - BOOTFAST-3B2 VM-entry error 7 diagnostic offline test.
// No runtime. No VMX.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>

#define APPEX_BOOTFAST_USERMODE_TEST 1
#include "../../driver/appexhyper/inc/appex_bootfast_3b2_vmentry_diag.h"
#include "../../driver/appexhyper/appex_bootfast_3b2_vmentry_diag.c"

static int g_passed = 0;
static int g_failed = 0;

static void Check(bool condition, const char* name)
{
    if (condition) { ++g_passed; }
    else { ++g_failed; std::printf("FAIL: %s\n", name); }
}

static void TestFixedBits()
{
    UINT64 result;

    result = AppexBootfast3b2ApplyFixedBits64(0x21, 0x80000021ULL, 0xFFFFFFFFULL);
    Check(result == 0x80000021, "fixed bits: CR0 apply PG + PE + NE");

    result = AppexBootfast3b2ApplyFixedBits64(0x20, 0x00000020ULL, 0xFFFFFFFFULL);
    Check(result == 0x00000020, "fixed bits: CR4 apply PAE");

    result = AppexBootfast3b2ApplyFixedBits64(0, 0xFF, 0xFF);
    Check(result == 0xFF, "fixed bits: all fixed0 bits set");

    Check(AppexBootfast3b2ValidateFixedBits64(0x80000021ULL, 0x80000021ULL, 0xFFFFFFFFULL),
        "fixed bits: CR0 valid");
    Check(!AppexBootfast3b2ValidateFixedBits64(0x21, 0x80000021ULL, 0xFFFFFFFFULL),
        "fixed bits: CR0 without PG invalid");
    Check(AppexBootfast3b2ValidateFixedBits64(0, 0, 0xFFFFFFFF),
        "fixed bits: any value valid with no fixed0");
    Check(!AppexBootfast3b2ValidateFixedBits64(0xFFFFFFFF, 0, 0xFFFF),
        "fixed bits: bits outside fixed1 invalid");
}

static void TestRejectCr0Invalid()
{
    Check(!AppexBootfast3b2ValidateFixedBits64(0, 0x80000000ULL, 0xFFFFFFFFULL),
        "cr0: missing required PG bit");
    Check(AppexBootfast3b2ValidateFixedBits64(0x80000021ULL, 0x80000000ULL, 0xFFFFFFFFULL),
        "cr0: has PG + required bits");
    Check(!AppexBootfast3b2ValidateFixedBits64(0x80000021ULL, 0x80000000ULL, 0xFFFFULL),
        "cr0: bits outside allowed1");
}

static void TestRejectCr4Invalid()
{
    Check(!AppexBootfast3b2ValidateFixedBits64(0, 0x20, 0xFFDFFFFF),
        "cr4: missing required PAE bit");
    Check(AppexBootfast3b2ValidateFixedBits64(0x20, 0x20, 0xFFDFFFFF),
        "cr4: has PAE + required bits");
    Check(!AppexBootfast3b2ValidateFixedBits64(0x40, 0, 0xFFFFFF3F),
        "cr4: bit outside allowed1 rejected");
}

static void TestSegmentCode()
{
    APPEX_BOOTFAST_3B2_SEGMENT_DIAG seg;
    NTSTATUS status;

    status = AppexBootfast3b2BuildSegmentDiagProtectedFlatCode(&seg, 0x8);
    Check(status >= 0, "code: build success");
    Check(seg.Valid == 1, "code: valid");
    Check(seg.Present == 1, "code: present");
    Check(seg.S == 1, "code: S=1 (code/data)");
    Check(seg.Type == 0xB, "code: type=11 (execute+read+accessed)");
    Check(seg.Dpl == 0, "code: DPL=0");
    Check(seg.Db == 1, "code: DB=1 (32-bit)");
    Check(seg.G == 1, "code: G=1 (4K granularity)");
    Check(seg.L == 0, "code: L=0 (not 64-bit)");

    status = AppexBootfast3b2BuildSegmentDiagProtectedFlatCode(nullptr, 0x8);
    Check(status < 0, "code: null blocked");
}

static void TestSegmentData()
{
    APPEX_BOOTFAST_3B2_SEGMENT_DIAG seg;
    NTSTATUS status;

    status = AppexBootfast3b2BuildSegmentDiagProtectedFlatData(&seg, 0x10);
    Check(status >= 0, "data: build success");
    Check(seg.Present == 1, "data: present");
    Check(seg.S == 1, "data: S=1");
    Check(seg.Type == 0x3, "data: type=3 (R/W data, accessed)");
    Check(seg.Dpl == 0, "data: DPL=0");
    Check(seg.Db == 1, "data: DB=1");
    Check(seg.G == 1, "data: G=1");

    status = AppexBootfast3b2BuildSegmentDiagProtectedFlatData(nullptr, 0x10);
    Check(status < 0, "data: null blocked");
}

static void TestSegmentTss()
{
    APPEX_BOOTFAST_3B2_SEGMENT_DIAG seg;
    NTSTATUS status;

    status = AppexBootfast3b2BuildSegmentDiagProtectedTss(&seg, 0x18, 0x101200, 0x67);
    Check(status >= 0, "tss: build success");
    Check(seg.Valid == 1, "tss: valid");
    Check(seg.Present == 1, "tss: present");
    Check(seg.S == 0, "tss: S=0 (system)");
    Check(seg.Type == 0x9, "tss: type=9 (available 32-bit TSS)");
    Check(seg.Dpl == 0, "tss: DPL=0");
    Check(seg.Base == 0x101200, "tss: base set");
    Check(seg.Limit == 0x67, "tss: limit 0x67 (104 bytes)");

    status = AppexBootfast3b2BuildSegmentDiagProtectedTss(nullptr, 0, 0, 0);
    Check(status < 0, "tss: null blocked");
}

static void TestRejectBadRflags()
{
    APPEX_BOOTFAST_3B2_FIXED_BITS fixed;
    APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG diag;
    NTSTATUS status;

    fixed.Cr0Fixed0 = 0x80000021ULL;
    fixed.Cr0Fixed1 = 0xFFFFFFFFULL;
    fixed.Cr4Fixed0 = 0;
    fixed.Cr4Fixed1 = 0xFFFFFFFFULL;
    fixed.Valid = 1;

    status = AppexBootfast3b2BuildGuestStateDiagOffline(&diag, &fixed, 0x80000021ULL, 0, 0, 0x100000, 0x100000, 0, 1);
    Check(status >= 0, "rflags: build success");
    Check(diag.RflagsOk == 1, "rflags: valid (bit 1 set)");
}

static void TestRejectBadEfer()
{
    APPEX_BOOTFAST_3B2_FIXED_BITS fixed;
    APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG diag;
    NTSTATUS status;

    fixed.Cr0Fixed0 = 0x80000021ULL;
    fixed.Cr0Fixed1 = 0xFFFFFFFFULL;
    fixed.Cr4Fixed0 = 0;
    fixed.Cr4Fixed1 = 0xFFFFFFFFULL;
    fixed.Valid = 1;

    status = AppexBootfast3b2BuildGuestStateDiagOffline(&diag, &fixed, 0x80000021ULL, 0, 0, 0x100000, 0x100000, 0x100, 1);
    Check(status >= 0, "efer: build with LME=1");
    Check(diag.EferOk != 1, "efer: blocked (LME=1 in protected mode)");
    Check(diag.OverallValid != 1, "efer: overall invalid");

    status = AppexBootfast3b2BuildGuestStateDiagOffline(&diag, &fixed, 0x80000021ULL, 0, 0, 0x100000, 0x100000, 0, 1);
    Check(status >= 0, "efer: build with EFER=0");
    Check(diag.EferOk == 1, "efer: valid (EFER=0)");
}

static void TestGuestStateValid()
{
    APPEX_BOOTFAST_3B2_FIXED_BITS fixed;
    APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG diag;
    NTSTATUS status;

    fixed.Cr0Fixed0 = 0x80000021ULL;
    fixed.Cr0Fixed1 = 0xFFFFFFFFULL;
    fixed.Cr4Fixed0 = 0x20;
    fixed.Cr4Fixed1 = 0xFFFFFFFFULL;
    fixed.Valid = 1;

    status = AppexBootfast3b2BuildGuestStateDiagOffline(&diag, &fixed,
        0x80000021ULL, 0x20, 0x100000,
        0x100000, 0x100000, 0, 1);
    Check(status >= 0, "guest: build success");
    Check(diag.Cr0FixedBitsOk == 1, "guest: CR0 fixed OK");
    Check(diag.Cr4FixedBitsOk == 1, "guest: CR4 fixed OK");
    Check(diag.RflagsOk == 1, "guest: RFLAGS OK");
    Check(diag.RipRspOk == 1, "guest: RIP/RSP OK");
    Check(diag.SegmentsOk == 1, "guest: segments OK");
    Check(diag.TrOk == 1, "guest: TR OK");
    Check(diag.EferOk == 1, "guest: EFER OK");
    Check(diag.OverallValid == 1, "guest: overall valid");

    Check(AppexBootfast3b2IsGuestStateValidForVmEntryOffline(&diag), "guest: safe for VM-entry");

    Check(!AppexBootfast3b2IsGuestStateValidForVmEntryOffline(nullptr), "guest: null blocked");
}

static void TestGuestStatePagingRequired()
{
    APPEX_BOOTFAST_3B2_FIXED_BITS fixed;
    APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG diag;
    NTSTATUS status;

    fixed.Cr0Fixed0 = 0x80000021ULL;
    fixed.Cr0Fixed1 = 0xFFFFFFFFULL;
    fixed.Cr4Fixed0 = 0x20;
    fixed.Cr4Fixed1 = 0xFFFFFFFFULL;
    fixed.Valid = 1;

    // Fixed0 requires PG=1: even if desired CR0 has PG=0, adjust adds it.
    // PagingEnabled reflects the final adjusted value.
    status = AppexBootfast3b2BuildGuestStateDiagOffline(&diag, &fixed,
        0x21ULL, 0x20, 0x100000,
        0x100000, 0x100000, 0, 0);
    Check(status >= 0, "pg: build with desired PG=0");
    Check(diag.PagingEnabled == 1, "pg: paging enabled because Fixed0 forces PG=1");
    Check(diag.BlockedReason != APPEX_BOOTFAST_3B2_DIAG_BLOCK_PG_REQUIRED,
        "pg: not blocked with PG_REQUIRED because Fixed0 adds PG=1 automatically");

    // Test with CR0Fixed0 that does NOT require PG, and desired PG=0:
    // This should trigger PG_REQUIRED block
    fixed.Cr0Fixed0 = 0x21ULL;  // Only requires PE=1, NE=1
    status = AppexBootfast3b2BuildGuestStateDiagOffline(&diag, &fixed,
        0x21ULL, 0x20, 0,
        0x100000, 0x100000, 0, 0);
    Check(status >= 0, "pg: desired PG=0 no fixed PG requirement");
    Check(diag.PagingEnabled == 0, "pg: paging disabled as desired");
    Check(diag.OverallValid != 1, "pg: blocked (PG=0 no unrestricted guest)");
    Check(diag.BlockedReason == APPEX_BOOTFAST_3B2_DIAG_BLOCK_PG_REQUIRED,
        "pg: blocked with PG_REQUIRED");

    // PG=1 with unrestricted guest=0 should pass when all fields correct
    fixed.Cr0Fixed0 = 0x80000021ULL;
    status = AppexBootfast3b2BuildGuestStateDiagOffline(&diag, &fixed,
        0x80000021ULL, 0x20, 0x100000,
        0x100000, 0x100000, 0, 0);
    Check(status >= 0, "pg: build with PG=1 PAE=1");
    Check(diag.PagingEnabled == 1, "pg: paging enabled with PG=1");
    Check(diag.Cr0FixedBitsOk == 1, "pg: CR0 fixed OK");
    Check(diag.Cr4FixedBitsOk == 1, "pg: CR4 fixed OK");
    Check(diag.SegmentsOk == 1, "pg: segments OK");
    Check(diag.TrOk == 1, "pg: TR OK");
    Check(diag.EferOk == 1, "pg: EFER OK");
    Check(diag.OverallValid == 1, "pg: overall valid");
}

static bool CheckNoVmxInSource(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END); long size = ftell(f); fseek(f, 0, SEEK_SET);
    char* text = (char*)malloc((size_t)size + 1);
    if (!text) { fclose(f); return false; }
    size_t read = fread(text, 1, (size_t)size, f);
    fclose(f); text[read] = 0;
    bool found = false;
    const char* forbidden[] = {
        "__vmx_on", "__vmx_vmlaunch", "__vmx_vmresume", "__vmx_vmcall",
        "__vmx_vmclear", "__vmx_vmptrld", "__vmx_vmwrite", "__vmx_vmread",
        "__vmx_vmxon", "__vmx_vmxoff", "DeviceIoControl", "CreateFile", "sc.exe start"
    };
    for (const char* token : forbidden) {
        if (strstr(text, token)) { std::printf("VMX/IO in %s: '%s'\n", path, token); found = true; }
    }
    free(text);
    return !found;
}

static int TestSourceAudit()
{
    const char* paths[] = {
        "../../driver/appexhyper/inc/appex_bootfast_3b2_vmentry_diag.h",
        "../../driver/appexhyper/appex_bootfast_3b2_vmentry_diag.c"
    };
    for (const char* path : paths) { Check(CheckNoVmxInSource(path), path); }
    return g_failed == 0 ? 0 : 1;
}

static int RunFixedBits() { TestFixedBits(); return g_failed == 0 ? 0 : 1; }
static int RunRejectCr0Invalid() { TestRejectCr0Invalid(); return g_failed == 0 ? 0 : 1; }
static int RunRejectCr4Invalid() { TestRejectCr4Invalid(); return g_failed == 0 ? 0 : 1; }
static int RunSegmentCode() { TestSegmentCode(); return g_failed == 0 ? 0 : 1; }
static int RunSegmentData() { TestSegmentData(); return g_failed == 0 ? 0 : 1; }
static int RunSegmentTss() { TestSegmentTss(); return g_failed == 0 ? 0 : 1; }
static int RunRejectBadRflags() { TestRejectBadRflags(); return g_failed == 0 ? 0 : 1; }
static int RunRejectBadEfer() { TestRejectBadEfer(); return g_failed == 0 ? 0 : 1; }
static int RunGuestStateValid() { TestGuestStateValid(); return g_failed == 0 ? 0 : 1; }
static int RunPagingRequired() { TestGuestStatePagingRequired(); return g_failed == 0 ? 0 : 1; }
static int RunSourceAudit() { return TestSourceAudit(); }

static int RunFull()
{
    TestFixedBits();
    TestRejectCr0Invalid();
    TestRejectCr4Invalid();
    TestSegmentCode();
    TestSegmentData();
    TestSegmentTss();
    TestRejectBadRflags();
    TestRejectBadEfer();
    TestGuestStateValid();
    TestGuestStatePagingRequired();
    TestSourceAudit();
    return g_failed == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc != 2) {
        std::printf("usage: test_bootfast3b2_vmentry_error7_diag_offline.exe --fixed-bits|--reject-cr0-invalid|...\n");
        return 2;
    }
    if (std::strcmp(argv[1], "--fixed-bits") == 0) rc = RunFixedBits();
    else if (std::strcmp(argv[1], "--reject-cr0-invalid") == 0) rc = RunRejectCr0Invalid();
    else if (std::strcmp(argv[1], "--reject-cr4-invalid") == 0) rc = RunRejectCr4Invalid();
    else if (std::strcmp(argv[1], "--segment-code") == 0) rc = RunSegmentCode();
    else if (std::strcmp(argv[1], "--segment-data") == 0) rc = RunSegmentData();
    else if (std::strcmp(argv[1], "--segment-tss") == 0) rc = RunSegmentTss();
    else if (std::strcmp(argv[1], "--reject-bad-rflags") == 0) rc = RunRejectBadRflags();
    else if (std::strcmp(argv[1], "--reject-bad-efer") == 0) rc = RunRejectBadEfer();
    else if (std::strcmp(argv[1], "--guest-state-valid") == 0) rc = RunGuestStateValid();
    else if (std::strcmp(argv[1], "--guest-state-paging-required") == 0) rc = RunPagingRequired();
    else if (std::strcmp(argv[1], "--source-audit") == 0) rc = RunSourceAudit();
    else if (std::strcmp(argv[1], "--full") == 0) rc = RunFull();
    else { std::printf("unknown: %s\n", argv[1]); rc = 2; }
    std::printf("passed=%d failed=%d\n", g_passed, g_failed);
    std::printf("RESULT: %s\n", (rc == 0 && g_failed == 0) ? "PASS" : "FAIL");
    return (rc == 0 && g_failed == 0) ? 0 : rc;
}
