// APPEXPlayer - BOOTFAST-3B2 VMCS audit offline test.
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstddef>
#include <cstdlib>

#define APPEX_BOOTFAST_USERMODE_TEST 1
#include "../../driver/appexhyper/inc/appex_bootfast_3b2_vmcs_audit.h"
#include "../../driver/appexhyper/appex_bootfast_3b2_vmcs_audit.c"

static int g_passed = 0, g_failed = 0;
static void Check(bool c, const char* n) { if (c) ++g_passed; else { ++g_failed; std::printf("FAIL: %s\n", n); } }

static void TestAbiLayout()
{
    size_t sz = sizeof(APPEX_BOOTFAST_3B2_RUNTIME_RESULT);
    std::printf("VMCS audit: sizeof(RUNTIME_RESULT) = %zu\n", sz);
    Check(sz == 388, "vmcs: sizeof == 388");
}

static void TestVmcsAudit()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT plan = {};
    APPEX_BOOTFAST_3B2_VMCS_AUDIT audit;
    NTSTATUS status;

    // Set up a valid plan
    plan.GuestCr0 = 0x80000021ULL;
    plan.GuestCr3 = 0x100000;
    plan.GuestCr4 = 0x2020;  // PAE=1, VMXE=1
    plan.GuestRip = 0x100000;
    plan.GuestRsp = 0x10F000;
    plan.GuestGdtrBase = 0x100100;
    plan.GuestGdtrLimit = 31;
    plan.Pml4Gpa = 0x101000;

    status = AppexBootfast3b2BuildVmcsAuditOffline(&audit, &plan);
    Check(status >= 0, "audit: build OK");
    Check(audit.Version == APPEX_BOOTFAST_3B2_VMCS_AUDIT_VERSION, "audit: version");
    Check(AppexBootfast3b2ValidateVmcsAuditOffline(&audit), "audit: validate valid");
    Check(audit.Cr0FixedBitsOk == 1, "audit: CR0 bits OK");
    Check(audit.Cr4FixedBitsOk == 1, "audit: CR4 bits OK");
    Check(audit.EferOk == 1, "audit: EFER OK");
    Check(audit.SegmentFieldsOk == 1, "audit: segments OK");
    Check(audit.DescriptorTablesOk == 1, "audit: descriptors OK");
    Check(audit.PagingOk == 1, "audit: paging OK");
    Check(audit.OverallValid == 1, "audit: overall valid");

    status = AppexBootfast3b2BuildVmcsAuditOffline(nullptr, &plan);
    Check(status < 0, "audit: null audit blocked");
    status = AppexBootfast3b2BuildVmcsAuditOffline(&audit, nullptr);
    Check(status < 0, "audit: null plan blocked");
}

static void TestRejectBadCr0()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT plan = {};
    plan.GuestCr0 = 0; plan.GuestCr3 = 0x100000; plan.GuestCr4 = 0x2020;
    plan.GuestRip = 0x100000; plan.GuestRsp = 0x10F000;
    plan.GuestGdtrBase = 0x100100; plan.GuestGdtrLimit = 31;
    APPEX_BOOTFAST_3B2_VMCS_AUDIT a;
    AppexBootfast3b2BuildVmcsAuditOffline(&a, &plan);
    Check(!AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badCR0: PE=0 blocked");
    Check(a.BlockedReason == APPEX_BOOTFAST_3B2_AUDIT_BLOCK_CR0, "badCR0: reason CR0");
}

static void TestRejectBadCr4()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT plan = {};
    plan.GuestCr0 = 0x21ULL; plan.GuestCr3 = 0x100000; plan.GuestCr4 = 0;
    plan.GuestRip = 0x100000; plan.GuestRsp = 0x10F000;
    plan.GuestGdtrBase = 0x100100; plan.GuestGdtrLimit = 31;
    APPEX_BOOTFAST_3B2_VMCS_AUDIT a;
    AppexBootfast3b2BuildVmcsAuditOffline(&a, &plan);
    Check(!AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badCR4: no CR0.PG/CR4.PAE blocked");
}

static void TestRejectBadEfer()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT plan = {};
    plan.GuestCr0 = 0x80000021ULL; plan.GuestCr3 = 0x100000; plan.GuestCr4 = 0x20;
    plan.GuestRip = 0x100000; plan.GuestRsp = 0x10F000;
    plan.GuestGdtrBase = 0x100100; plan.GuestGdtrLimit = 31;
    APPEX_BOOTFAST_3B2_VMCS_AUDIT a;
    AppexBootfast3b2BuildVmcsAuditOffline(&a, &plan);
    Check(AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badEFER: EFER=0 is valid");
    // Corrupt EFER with long mode
    a.GuestEfer = 0x100; // LME=1, LMA=0 → invalid for protected mode
    Check(!AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badEFER: LME=1 blocked");
}

static void TestRejectBadCs()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT plan = {};
    plan.GuestCr0 = 0x80000021ULL; plan.GuestCr3 = 0x100000; plan.GuestCr4 = 0x20;
    plan.GuestRip = 0x100000; plan.GuestRsp = 0x10F000;
    plan.GuestGdtrBase = 0x100100; plan.GuestGdtrLimit = 31;
    APPEX_BOOTFAST_3B2_VMCS_AUDIT a;
    AppexBootfast3b2BuildVmcsAuditOffline(&a, &plan);
    Check(AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badCS: valid first");
    // Now corrupt CS access rights  
    a.GuestCsAccessRights = 0; // no present, no code
    Check(!AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badCS: invalid CSR blocked");
}

static void TestRejectBadSs()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT plan = {};
    plan.GuestCr0 = 0x80000021ULL; plan.GuestCr3 = 0x100000; plan.GuestCr4 = 0x20;
    plan.GuestRip = 0x100000; plan.GuestRsp = 0x10F000;
    plan.GuestGdtrBase = 0x100100; plan.GuestGdtrLimit = 31;
    APPEX_BOOTFAST_3B2_VMCS_AUDIT a;
    AppexBootfast3b2BuildVmcsAuditOffline(&a, &plan);
    Check(AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badSS: valid first");
    a.GuestSsAccessRights = 0x18; // code segment for SS - invalid
    Check(!AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badSS: SS as code blocked");
}

static void TestRejectBadTr()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT plan = {};
    plan.GuestCr0 = 0x80000021ULL; plan.GuestCr3 = 0x100000; plan.GuestCr4 = 0x20;
    plan.GuestRip = 0x100000; plan.GuestRsp = 0x10F000;
    plan.GuestGdtrBase = 0x100100; plan.GuestGdtrLimit = 31;
    APPEX_BOOTFAST_3B2_VMCS_AUDIT a;
    AppexBootfast3b2BuildVmcsAuditOffline(&a, &plan);
    Check(AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badTR: valid first");
    a.GuestTrAccessRights = 0; // not present
    Check(!AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badTR: TR not present blocked");
}

static void TestRejectBadCr3()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT plan = {};
    plan.GuestCr0 = 0x80000021ULL; plan.GuestCr3 = 0;
    plan.GuestCr4 = 0x20;
    plan.GuestRip = 0x100000; plan.GuestRsp = 0x10F000;
    plan.GuestGdtrBase = 0x100100; plan.GuestGdtrLimit = 31;
    APPEX_BOOTFAST_3B2_VMCS_AUDIT a;
    AppexBootfast3b2BuildVmcsAuditOffline(&a, &plan);
    Check(!AppexBootfast3b2ValidateVmcsAuditOffline(&a), "badCR3: CR3=0 blocked");
}

static void TestProtectedPaging32()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT plan = {};
    plan.GuestCr0 = 0x80000021ULL; plan.GuestCr3 = 0x100000; plan.GuestCr4 = 0x20;
    plan.GuestRip = 0x100000; plan.GuestRsp = 0x10F000;
    plan.GuestGdtrBase = 0x100100; plan.GuestGdtrLimit = 31;
    APPEX_BOOTFAST_3B2_VMCS_AUDIT a;
    AppexBootfast3b2BuildVmcsAuditOffline(&a, &plan);
    AppexBootfast3b2ValidateVmcsAuditOffline(&a);
    Check(AppexBootfast3b2AuditMatchesProtectedModePaging32(&a), "p32: valid");
    Check(!AppexBootfast3b2AuditMatchesProtectedModePaging32(nullptr), "p32: null blocked");
    a.GuestCr0 = 0x21; a.Cr0FixedBitsOk = 0; // no PG
    Check(!AppexBootfast3b2AuditMatchesProtectedModePaging32(&a), "p32: no PG blocked");
}

static bool CheckNoVmx(const char* path)
{
    FILE* f = fopen(path, "rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);
    char* t = (char*)malloc((size_t)sz + 1); if (!t) { fclose(f); return false; }
    size_t r = fread(t, 1, (size_t)sz, f); fclose(f); t[r] = 0;
    bool found = false;
    const char* bad[] = {"__vmx_on","__vmx_vmlaunch","__vmx_vmresume","__vmx_vmwrite","DeviceIoControl","CreateFile","sc.exe start"};
    for (auto b : bad) { if (strstr(t, b)) { std::printf("VMX in %s: '%s'\n", path, b); found = true; } }
    free(t); return !found;
}

static int TestSourceAudit()
{
    const char* paths[] = {"../../driver/appexhyper/inc/appex_bootfast_3b2_vmcs_audit.h", "../../driver/appexhyper/appex_bootfast_3b2_vmcs_audit.c"};
    for (auto p : paths) Check(CheckNoVmx(p), p);
    return g_failed ? 1 : 0;
}

static int RunAbiLayout() { TestAbiLayout(); return g_failed ? 1 : 0; }
static int RunVmcsAudit() { TestVmcsAudit(); return g_failed ? 1 : 0; }

static int RunFull()
{
    TestAbiLayout(); TestVmcsAudit(); TestRejectBadCr0(); TestRejectBadCr4();
    TestRejectBadEfer(); TestRejectBadCs(); TestRejectBadSs(); TestRejectBadTr();
    TestRejectBadCr3(); TestProtectedPaging32(); TestSourceAudit();
    return g_failed ? 1 : 0;
}

int main(int argc, char** argv)
{
    if (argc != 2) { std::printf("usage: ... --abi-layout|--vmcs-audit|--reject-bad-cr0|...|--full\n"); return 2; }
    int rc = 2;
    if (std::strcmp(argv[1],"--abi-layout")==0) rc=RunAbiLayout();
    else if (std::strcmp(argv[1],"--vmcs-audit")==0) rc=RunVmcsAudit();
    else if (std::strcmp(argv[1],"--reject-bad-cr0")==0) { TestRejectBadCr0(); rc=g_failed?1:0; }
    else if (std::strcmp(argv[1],"--reject-bad-cr4")==0) { TestRejectBadCr4(); rc=g_failed?1:0; }
    else if (std::strcmp(argv[1],"--reject-bad-efer")==0) { TestRejectBadEfer(); rc=g_failed?1:0; }
    else if (std::strcmp(argv[1],"--reject-bad-cs")==0) { TestRejectBadCs(); rc=g_failed?1:0; }
    else if (std::strcmp(argv[1],"--reject-bad-ss")==0) { TestRejectBadSs(); rc=g_failed?1:0; }
    else if (std::strcmp(argv[1],"--reject-bad-tr")==0) { TestRejectBadTr(); rc=g_failed?1:0; }
    else if (std::strcmp(argv[1],"--reject-bad-cr3")==0) { TestRejectBadCr3(); rc=g_failed?1:0; }
    else if (std::strcmp(argv[1],"--protected-paging32")==0) { TestProtectedPaging32(); rc=g_failed?1:0; }
    else if (std::strcmp(argv[1],"--source-audit")==0) { TestSourceAudit(); rc=g_failed?1:0; }
    else if (std::strcmp(argv[1],"--full")==0) rc=RunFull();
    else { std::printf("unknown: %s\n", argv[1]); rc=2; }
    std::printf("passed=%d failed=%d RESULT=%s\n", g_passed, g_failed, (rc==0&&g_failed==0)?"PASS":"FAIL");
    return (rc==0&&g_failed==0)?0:rc;
}
