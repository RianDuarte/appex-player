// APPEXPlayer - BOOTFAST-3C minimal VMCS offline test.
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdlib>

#define APPEX_BOOTFAST_USERMODE_TEST 1
#include "../../driver/appexhyper/inc/appex_bootfast_3c_minimal_vmcs.h"
#include "../../driver/appexhyper/appex_bootfast_3c_minimal_vmcs.c"

static int g_passed = 0;
static int g_failed = 0;

static void Check(bool condition, const char* name)
{
    if (condition) {
        ++g_passed;
    } else {
        ++g_failed;
        std::printf("FAIL: %s\n", name);
    }
}

static APPEX_BOOTFAST_3C_FIELD* FindField(APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* plan, unsigned long long encoding)
{
    for (unsigned int i = 0; i < plan->FieldCount; ++i) {
        if (plan->Fields[i].Encoding == encoding) {
            return &plan->Fields[i];
        }
    }
    return nullptr;
}

static void TestBuildPlan()
{
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan = {};
    int rc = AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan);
    Check(rc == 0, "build-plan: build OK");
    Check(plan.Version == APPEX_BOOTFAST_3C_MINIMAL_VMCS_VERSION, "build-plan: version");
    Check(plan.Size == sizeof(plan), "build-plan: size");
    Check(plan.GuestMode == APPEX_BOOTFAST_3C_GUEST_MODE_PROTECTED32_PAGING, "build-plan: guest mode");
    Check(plan.FieldCount == 75, "build-plan: field count 75");
    Check(plan.GuestFieldCount == 45, "build-plan: guest count 45");
    Check(plan.ControlFieldCount == 9, "build-plan: control count 9");
    Check(plan.HostFieldCount == 21, "build-plan: host count 21");
    Check(plan.OverallValid == 1, "build-plan: overall valid");
    Check(AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(nullptr) != 0, "build-plan: null rejected");
}

static void TestValidatePlan()
{
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan = {};
    AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan);
    Check(AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(&plan) == 0, "validate-plan: valid");
    Check(plan.Cr0FixedOk == 1, "validate-plan: CR0");
    Check(plan.Cr4FixedOk == 1, "validate-plan: CR4");
    Check(plan.ControlsFixedOk == 1, "validate-plan: controls");
    Check(plan.SegmentStateOk == 1, "validate-plan: segments");
    Check(plan.DescriptorTablesOk == 1, "validate-plan: descriptors");
    Check(plan.ActivityStateOk == 1, "validate-plan: activity");
    Check(plan.EferOk == 1, "validate-plan: efer");
    Check(plan.PagingStateOk == 1, "validate-plan: paging");
    Check(AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(nullptr) != 0, "validate-plan: null rejected");
}

static void TestReferenceAudit()
{
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan = {};
    AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan);
    Check(AppexBootfast3cAuditAgainstKnownGoodReferences(&plan) == 0, "reference-audit: valid");
    Check(plan.UsesUnrestrictedGuest == 0, "reference-audit: unrestricted not selected");
    Check(plan.UsesProtectedMode == 1, "reference-audit: protected selected");
    Check(plan.UsesPaging == 1, "reference-audit: paging selected");
    Check(AppexBootfast3cAuditAgainstKnownGoodReferences(nullptr) != 0, "reference-audit: null rejected");
}

static void TestRejectBadCr0()
{
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan = {};
    AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan);
    plan.GuestCr0 &= ~0x80000000ULL;
    Check(AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(&plan) != 0, "reject-bad-cr0: blocked");
    Check(plan.BlockedReason == APPEX_BOOTFAST_3C_BLOCK_CR0, "reject-bad-cr0: reason");
}

static void TestRejectBadCr4()
{
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan = {};
    AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan);
    plan.GuestCr4 &= ~0x20ULL;
    Check(AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(&plan) != 0, "reject-bad-cr4: blocked");
    Check(plan.BlockedReason == APPEX_BOOTFAST_3C_BLOCK_CR4, "reject-bad-cr4: reason");
}

static void TestRejectBadSegments()
{
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan = {};
    AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan);
    APPEX_BOOTFAST_3C_FIELD* cs = FindField(&plan, 0x4816ULL);
    Check(cs != nullptr, "reject-bad-segments: cs found");
    if (cs != nullptr) {
        cs->Value = 0;
    }
    Check(AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(&plan) != 0, "reject-bad-segments: blocked");
    Check(plan.BlockedReason == APPEX_BOOTFAST_3C_BLOCK_SEGMENTS, "reject-bad-segments: reason");
}

static void TestRejectBadTr()
{
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan = {};
    AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan);
    APPEX_BOOTFAST_3C_FIELD* tr = FindField(&plan, 0x4822ULL);
    Check(tr != nullptr, "reject-bad-tr: tr found");
    if (tr != nullptr) {
        tr->Value = 0x10000ULL;
    }
    Check(AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(&plan) != 0, "reject-bad-tr: blocked");
    Check(plan.BlockedReason == APPEX_BOOTFAST_3C_BLOCK_SEGMENTS, "reject-bad-tr: reason");
}

static void TestRejectBadEfer()
{
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan = {};
    AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan);
    plan.GuestEfer = 0x100ULL;
    Check(AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(&plan) != 0, "reject-bad-efer: blocked");
    Check(plan.BlockedReason == APPEX_BOOTFAST_3C_BLOCK_EFER, "reject-bad-efer: reason");
}

static void TestRejectBadControls()
{
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN plan = {};
    AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(&plan);
    APPEX_BOOTFAST_3C_FIELD* control = FindField(&plan, 0x4012ULL);
    Check(control != nullptr, "reject-bad-controls: entry controls found");
    if (control != nullptr) {
        control->Valid = 0;
    }
    Check(AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(&plan) != 0, "reject-bad-controls: blocked");
    Check(plan.BlockedReason == APPEX_BOOTFAST_3C_BLOCK_FIELD_COUNT, "reject-bad-controls: reason");
}

static bool ReadFileText(const char* path, char** text)
{
    FILE* file = std::fopen(path, "rb");
    if (file == nullptr) {
        return false;
    }
    std::fseek(file, 0, SEEK_END);
    long size = std::ftell(file);
    std::fseek(file, 0, SEEK_SET);
    if (size < 0) {
        std::fclose(file);
        return false;
    }
    char* buffer = static_cast<char*>(std::malloc(static_cast<size_t>(size) + 1));
    if (buffer == nullptr) {
        std::fclose(file);
        return false;
    }
    size_t read = std::fread(buffer, 1, static_cast<size_t>(size), file);
    std::fclose(file);
    buffer[read] = 0;
    *text = buffer;
    return true;
}

static void BuildBadTokens(const char** tokens, char storage[][32])
{
    std::snprintf(storage[0], 32, "%s%s", "__vmx", "_on");
    std::snprintf(storage[1], 32, "%s%s", "__vmx", "_vmwrite");
    std::snprintf(storage[2], 32, "%s%s", "__vmx", "_vmread");
    std::snprintf(storage[3], 32, "%s%s", "__vmx", "_vmlaunch");
    std::snprintf(storage[4], 32, "%s%s", "__vmx", "_vmresume");
    std::snprintf(storage[5], 32, "%s%s", "Device", "IoControl");
    std::snprintf(storage[6], 32, "%s%s", "sc.exe", " start");
    std::snprintf(storage[7], 32, "%s%s", "0x", "8F3");
    std::snprintf(storage[8], 32, "%s%s", "Vmcs", "Readback");
    for (int i = 0; i < 9; ++i) {
        tokens[i] = storage[i];
    }
}

static bool CheckNoForbiddenTokens(const char* path)
{
    char* text = nullptr;
    const char* tokens[9] = {};
    char storage[9][32] = {};
    bool found = false;

    if (!ReadFileText(path, &text)) {
        std::printf("source-audit: could not read %s\n", path);
        return false;
    }

    BuildBadTokens(tokens, storage);
    for (int i = 0; i < 9; ++i) {
        if (std::strstr(text, tokens[i]) != nullptr) {
            std::printf("source-audit: forbidden token in %s: %s\n", path, tokens[i]);
            found = true;
        }
    }

    std::free(text);
    return !found;
}

static void TestSourceAudit()
{
    const char* paths[] = {
        "../../driver/appexhyper/inc/appex_bootfast_3c_minimal_vmcs.h",
        "../../driver/appexhyper/appex_bootfast_3c_minimal_vmcs.c"
    };

    for (const char* path : paths) {
        Check(CheckNoForbiddenTokens(path), path);
    }
}

static int RunFull()
{
    TestBuildPlan();
    TestValidatePlan();
    TestReferenceAudit();
    TestRejectBadCr0();
    TestRejectBadCr4();
    TestRejectBadSegments();
    TestRejectBadTr();
    TestRejectBadEfer();
    TestRejectBadControls();
    TestSourceAudit();
    return g_failed == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    int rc = 2;

    if (argc != 2) {
        std::printf("usage: test_bootfast3c_minimal_vmcs_offline.exe --build-plan|--validate-plan|--reference-audit|--reject-bad-cr0|--reject-bad-cr4|--reject-bad-segments|--reject-bad-tr|--reject-bad-efer|--reject-bad-controls|--source-audit|--full\n");
        return 2;
    }

    if (std::strcmp(argv[1], "--build-plan") == 0) {
        TestBuildPlan(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--validate-plan") == 0) {
        TestValidatePlan(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--reference-audit") == 0) {
        TestReferenceAudit(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--reject-bad-cr0") == 0) {
        TestRejectBadCr0(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--reject-bad-cr4") == 0) {
        TestRejectBadCr4(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--reject-bad-segments") == 0) {
        TestRejectBadSegments(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--reject-bad-tr") == 0) {
        TestRejectBadTr(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--reject-bad-efer") == 0) {
        TestRejectBadEfer(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--reject-bad-controls") == 0) {
        TestRejectBadControls(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--source-audit") == 0) {
        TestSourceAudit(); rc = g_failed ? 1 : 0;
    } else if (std::strcmp(argv[1], "--full") == 0) {
        rc = RunFull();
    } else {
        std::printf("unknown: %s\n", argv[1]);
        rc = 2;
    }

    std::printf("passed=%d failed=%d RESULT=%s\n", g_passed, g_failed, (rc == 0 && g_failed == 0) ? "PASS" : "FAIL");
    return (rc == 0 && g_failed == 0) ? 0 : rc;
}
