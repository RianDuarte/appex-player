// APPEXPlayer - BOOTFAST-3B-REPLAN1 offline guest contract security test.
// No runtime. No VMX. No driver open. No DeviceIoControl. No sc.exe.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>

#define APPEX_BOOTFAST_USERMODE_TEST 1
#include "../../driver/appexhyper/inc/appex_bootfast_guest_contract.h"
#include "../../driver/appexhyper/appex_bootfast_guest_contract.c"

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

static void TestMemoryContract()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT contract;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&contract, buffer, fakePa, sizeof(buffer));
    Check(status >= 0, "memory contract build success");
    Check(contract.Valid == 1, "contract valid");
    Check(contract.Contains1HltStub == 1, "contains 1 HLT stub");
    Check(contract.HostVa == buffer, "host VA stored");
    Check(contract.HostPa.QuadPart == 0x100000, "host PA stored");
    Check(contract.GuestPhysicalBase == 0x100000, "guest physical base = PA");
    Check(contract.GuestRipGpa == 0x100000, "guest RIP GPA = base");
    Check(contract.GuestRspGpa != 0, "guest RSP GPA non-zero");
    Check(contract.HostVaUsedAsGuestRip == 0, "host VA not used as guest RIP");
    Check(contract.HostVaUsedAsGuestRsp == 0, "host VA not used as guest RSP");
    Check(buffer[0] == 0xF4, "HLT byte placed at base");
}

static void TestRejectHostVaRip()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT contract;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&contract, buffer, fakePa, sizeof(buffer));
    Check(status >= 0, "build contract for reject test");

    Check(contract.HostVaUsedAsGuestRip == 0, "HostVaUsedAsGuestRip default 0");
    Check(AppexBootfastGuestValidateNoHostVaRipRsp(&contract), "reject: valid contract passes");

    // Simulate the old 3B bug: HostVa used as GuestRip
    contract.GuestRipGpa = (uint64_t)(uintptr_t)buffer;
    Check(!AppexBootfastGuestValidateNoHostVaRipRsp(&contract), "reject: HostVa as GuestRip blocked");
    contract.GuestRipGpa = 0x100000;
    Check(AppexBootfastGuestValidateNoHostVaRipRsp(&contract), "reject: restored GPA passes");

    // Simulate HostVa as GuestRsp
    contract.GuestRspGpa = (uint64_t)(uintptr_t)buffer;
    Check(!AppexBootfastGuestValidateNoHostVaRipRsp(&contract), "reject: HostVa as GuestRsp blocked");
    contract.GuestRspGpa = 0x100000 - 0x20;
    Check(AppexBootfastGuestValidateNoHostVaRipRsp(&contract), "reject: restored GPA passes");

    // Null contract
    Check(!AppexBootfastGuestValidateNoHostVaRipRsp(nullptr), "reject: null contract blocked");
}

static void TestRejectHostVaRsp()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT contract;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&contract, buffer, fakePa, sizeof(buffer));
    Check(status >= 0, "build for RSP test");
    Check(AppexBootfastGuestValidateNoHostVaRipRsp(&contract), "RSP: valid passes");

    contract.GuestRspGpa = (uint64_t)(uintptr_t)buffer;
    Check(!AppexBootfastGuestValidateNoHostVaRipRsp(&contract), "RSP: HostVa as RSP blocked");

    // GPA can equal host VA numerically only if PA overlaps VA by coincidence;
    // the validation checks exact equality with HostVa pointer.
    contract.GuestRspGpa = 0x100000 - 0x20;
    Check(AppexBootfastGuestValidateNoHostVaRipRsp(&contract), "RSP: restored GPA passes");
}

static void TestGuestStateContract()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT memContract;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT stateContract;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&memContract, buffer, fakePa, sizeof(buffer));
    Check(status >= 0, "mem build for state test");

    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&stateContract, &memContract);
    Check(status >= 0, "state contract build success");
    Check(stateContract.GuestCr3 == 0, "state CR3 = 0 (no paging)");
    Check(stateContract.GuestRip == memContract.GuestRipGpa, "state RIP = GPA");
    Check(stateContract.GuestRsp == memContract.GuestRspGpa, "state RSP = GPA");
    Check(stateContract.CsSelector == 0x8, "CS = 0x8");
    Check(stateContract.SsSelector == 0x10, "SS = 0x10");
    Check(stateContract.DsSelector == 0x10, "DS = 0x10");
    Check(stateContract.EsSelector == 0x10, "ES = 0x10");
    Check(stateContract.TrSelector == 0x18, "TR = 0x18");
    Check(stateContract.UsesHostCr3 == 0, "UsesHostCr3 = 0");
    Check(stateContract.UsesHostGdtr == 0, "UsesHostGdtr = 0");
    Check(stateContract.UsesHostIdtr == 0, "UsesHostIdtr = 0");
    Check(stateContract.UsesHostTr == 0, "UsesHostTr = 0");
    Check(stateContract.UsesHostVaForRipRsp == 0, "UsesHostVaForRipRsp = 0");
    Check(stateContract.ValidForVmlaunch == 0, "ValidForVmlaunch initially 0");
    Check(stateContract.BlockedReason == 0, "BlockedReason initially NONE");

    // Null input
    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(nullptr, &memContract);
    Check(status < 0, "null contract blocked");

    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&stateContract, nullptr);
    Check(status < 0, "null memory blocked");
}

static void TestRejectHostCr3()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT memContract;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT stateContract;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&memContract, buffer, fakePa, sizeof(buffer));
    Check(status >= 0, "build for CR3 test");

    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&stateContract, &memContract);
    Check(status >= 0, "build state for CR3 test");

    // Clean state should pass
    Check(AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "CR3: clean passes");

    // Simulate old bug: UsesHostCr3 = 1
    stateContract.UsesHostCr3 = 1;
    Check(!AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "CR3: host CR3 reuse blocked");

    // Restore
    stateContract.UsesHostCr3 = 0;
    Check(AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "CR3: restored passes");

    // Null
    Check(!AppexBootfastGuestValidateNoBlindHostStateReuse(nullptr), "CR3: null blocked");
}

static void TestRejectHostGdtrIdtrTr()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT memContract;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT stateContract;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&memContract, buffer, fakePa, sizeof(buffer));
    Check(status >= 0, "build for GDTR/IDTR/TR test");

    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&stateContract, &memContract);
    Check(status >= 0, "build state for GDTR/IDTR/TR test");

    Check(AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "GDTR: clean passes");

    stateContract.UsesHostGdtr = 1;
    Check(!AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "GDTR: host GDTR reuse blocked");
    stateContract.UsesHostGdtr = 0;
    Check(AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "GDTR: restored passes");

    stateContract.UsesHostIdtr = 1;
    Check(!AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "IDTR: host IDTR reuse blocked");
    stateContract.UsesHostIdtr = 0;

    stateContract.UsesHostTr = 1;
    Check(!AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "TR: host TR reuse blocked");
    stateContract.UsesHostTr = 0;

    stateContract.UsesHostVaForRipRsp = 1;
    Check(!AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "VAforRipRsp: blocked");
    stateContract.UsesHostVaForRipRsp = 0;

    Check(AppexBootfastGuestValidateNoBlindHostStateReuse(&stateContract), "all restored passes");
}

static void TestSafeForVmlaunch()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT memContract;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT stateContract;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&memContract, buffer, fakePa, sizeof(buffer));
    Check(status >= 0, "build for safe test");

    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&stateContract, &memContract);
    Check(status >= 0, "build state for safe test");

    // Clean state should be safe
    Check(AppexBootfastGuestIsSafeForVmlaunchAttempt(&memContract, &stateContract), "safe: clean state passes");

    // Corrupt memory contract
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT badMem = memContract;
    badMem.Valid = 0;
    Check(!AppexBootfastGuestIsSafeForVmlaunchAttempt(&badMem, &stateContract), "safe: invalid memory blocked");

    // Missing HLT stub
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT noHlt = memContract;
    noHlt.Contains1HltStub = 0;
    Check(!AppexBootfastGuestIsSafeForVmlaunchAttempt(&noHlt, &stateContract), "safe: no HLT stub blocked");

    // HostVa as RIP
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT hostRip = memContract;
    hostRip.GuestRipGpa = (uint64_t)(uintptr_t)buffer;
    Check(!AppexBootfastGuestIsSafeForVmlaunchAttempt(&hostRip, &stateContract), "safe: HostVa as RIP blocked");

    // Host state reuse
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT badState = stateContract;
    badState.UsesHostCr3 = 1;
    Check(!AppexBootfastGuestIsSafeForVmlaunchAttempt(&memContract, &badState), "safe: host CR3 reuse blocked");

    // Null state
    Check(!AppexBootfastGuestIsSafeForVmlaunchAttempt(&memContract, nullptr), "safe: null state blocked");
    Check(!AppexBootfastGuestIsSafeForVmlaunchAttempt(nullptr, &stateContract), "safe: null memory blocked");

    // Zero RIP/RSP guest
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT zeroRip = stateContract;
    zeroRip.GuestRip = 0;
    Check(!AppexBootfastGuestIsSafeForVmlaunchAttempt(&memContract, &zeroRip), "safe: zero RIP blocked");

    APPEX_BOOTFAST_GUEST_STATE_CONTRACT zeroRsp = stateContract;
    zeroRsp.GuestRsp = 0;
    Check(!AppexBootfastGuestIsSafeForVmlaunchAttempt(&memContract, &zeroRsp), "safe: zero RSP blocked");
}

static bool CheckNoVmxInSource(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) return false;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* text = (char*)malloc((size_t)size + 1);
    if (!text) { fclose(f); return false; }

    size_t read = fread(text, 1, (size_t)size, f);
    fclose(f);
    text[read] = 0;

    bool foundVmx = false;
    const char* forbidden[] = {
        "__vmx_on", "__vmx_vmlaunch", "__vmx_vmresume", "__vmx_vmcall",
        "__vmx_vmclear", "__vmx_vmptrld", "__vmx_vmwrite", "__vmx_vmread",
        "__vmx_vmxon", "__vmx_vmxoff", "DeviceIoControl", "CreateFile",
        "sc.exe start"
    };
    for (const char* token : forbidden) {
        if (strstr(text, token)) {
            std::printf("VMX/IO FOUND in %s: '%s'\n", path, token);
            foundVmx = true;
        }
    }

    free(text);
    return !foundVmx;
}

static int TestSourceAudit()
{
    const char* paths[] = {
        "../../driver/appexhyper/inc/appex_bootfast_guest_contract.h",
        "../../driver/appexhyper/appex_bootfast_guest_contract.c"
        // Test file excluded: it contains VMX token strings in forbidden array literals
    };
    for (const char* path : paths) {
        bool clean = CheckNoVmxInSource(path);
        Check(clean, path);
    }
    return g_failed == 0 ? 0 : 1;
}

static int RunMemoryContract()
{
    TestMemoryContract();
    return g_failed == 0 ? 0 : 1;
}

static int RunRejectHostVaRip()
{
    TestRejectHostVaRip();
    return g_failed == 0 ? 0 : 1;
}

static int RunRejectHostVaRsp()
{
    TestRejectHostVaRsp();
    return g_failed == 0 ? 0 : 1;
}

static int RunGuestStateContract()
{
    TestGuestStateContract();
    return g_failed == 0 ? 0 : 1;
}

static int RunRejectHostCr3()
{
    TestRejectHostCr3();
    return g_failed == 0 ? 0 : 1;
}

static int RunRejectHostGdtrIdtrTr()
{
    TestRejectHostGdtrIdtrTr();
    return g_failed == 0 ? 0 : 1;
}

static int RunSafeForVmlaunch()
{
    TestSafeForVmlaunch();
    return g_failed == 0 ? 0 : 1;
}

static int RunSourceAudit()
{
    return TestSourceAudit();
}

static int RunFull()
{
    TestMemoryContract();
    TestRejectHostVaRip();
    TestRejectHostVaRsp();
    TestGuestStateContract();
    TestRejectHostCr3();
    TestRejectHostGdtrIdtrTr();
    TestSafeForVmlaunch();
    TestSourceAudit();
    return g_failed == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    int rc = 2;

    if (argc != 2) {
        std::printf("usage: test_bootfast3b_replan_guest_contract_offline.exe \\\n");
        std::printf("  --memory-contract | --reject-host-va-rip | --reject-host-va-rsp |\n");
        std::printf("  --guest-state-contract | --reject-host-cr3 | --reject-host-gdtr-idtr-tr |\n");
        std::printf("  --safe-for-vmlaunch | --source-audit | --full\n");
        return 2;
    }

    if (std::strcmp(argv[1], "--memory-contract") == 0) rc = RunMemoryContract();
    else if (std::strcmp(argv[1], "--reject-host-va-rip") == 0) rc = RunRejectHostVaRip();
    else if (std::strcmp(argv[1], "--reject-host-va-rsp") == 0) rc = RunRejectHostVaRsp();
    else if (std::strcmp(argv[1], "--guest-state-contract") == 0) rc = RunGuestStateContract();
    else if (std::strcmp(argv[1], "--reject-host-cr3") == 0) rc = RunRejectHostCr3();
    else if (std::strcmp(argv[1], "--reject-host-gdtr-idtr-tr") == 0) rc = RunRejectHostGdtrIdtrTr();
    else if (std::strcmp(argv[1], "--safe-for-vmlaunch") == 0) rc = RunSafeForVmlaunch();
    else if (std::strcmp(argv[1], "--source-audit") == 0) rc = RunSourceAudit();
    else if (std::strcmp(argv[1], "--full") == 0) rc = RunFull();
    else {
        std::printf("unknown mode: %s\n", argv[1]);
        rc = 2;
    }

    std::printf("passed=%d failed=%d\n", g_passed, g_failed);
    std::printf("RESULT: %s\n", (rc == 0 && g_failed == 0) ? "PASS" : "FAIL");
    return (rc == 0 && g_failed == 0) ? 0 : rc;
}
