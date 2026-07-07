// APPEXPlayer - BOOTFAST-3B2 ABI layout validation test.
// Verifies shared struct alignment between kernel and user-mode.
#include <cstdio>
#include <cstdint>
#include <cstddef>
#include <cstring>

// Include the ABI-safe shared header directly (no APPEX_BOOTFAST_USERMODE_TEST needed)
#include "../../driver/appexhyper/inc/appex_bootfast_3b2_runtime_result.h"

static int g_passed = 0, g_failed = 0;
static void Check(bool c, const char* n) { if (c) ++g_passed; else { ++g_failed; std::printf("FAIL: %s\n", n); } }

static void TestSizeOf()
{
    size_t sz = sizeof(APPEX_BOOTFAST_3B2_RUNTIME_RESULT);
    std::printf("sizeof(APPEX_BOOTFAST_3B2_RUNTIME_RESULT) = %zu\n", sz);
    // Expected size with pack(4): 388 bytes
    Check(sz == 388, "sizeof == 388");
}

static void TestOffsets()
{
#define OFF(field) ((size_t)offsetof(APPEX_BOOTFAST_3B2_RUNTIME_RESULT, field))
    std::printf("Version=%zu Size=%zu GateInitial=%zu HardBlockInitial=%zu\n", OFF(Version), OFF(Size), OFF(GateInitial), OFF(HardBlockInitial));
    std::printf("CpuIndex=%zu Passive=%zu Affinity=%zu\n", OFF(CpuIndex), OFF(PassiveLevelObserved), OFF(AffinityPinned));
    std::printf("GuestContractValid=%zu VmcsPreflightValid=%zu HostVaBlk=%zu HostReuseBlk=%zu\n",
        OFF(GuestContractValid), OFF(VmcsPreflightValid), OFF(HostVaRipRspBlocked), OFF(HostStateReuseBlocked));
    std::printf("VmxonAttempted=%zu VmxonSucceeded=%zu VmcsAllocated=%zu\n", OFF(VmxonAttempted), OFF(VmxonSucceeded), OFF(VmcsAllocated));
    std::printf("VmInstructionError=%zu GuestRip=%zu GuestCr0=%zu\n", OFF(VmInstructionError), OFF(GuestRip), OFF(GuestCr0));
    std::printf("GuestEfer=%zu Cr0Fixed0=%zu Cr4Fixed0=%zu\n", OFF(GuestEfer), OFF(Cr0Fixed0), OFF(Cr4Fixed0));
    std::printf("GuestGdtrBase=%zu GuestGdtrLimit=%zu\n", OFF(GuestGdtrBase), OFF(GuestGdtrLimit));
    std::printf("StateDiagValid=%zu IdPaging=%zu Pml4Gpa=%zu\n", OFF(GuestStateDiagValid), OFF(IdentityPagingInstalled), OFF(Pml4Gpa));
    std::printf("IdentitySize=%zu\n", OFF(IdentitySize));

    Check(OFF(Version) == 0, "Version at 0");
    Check(OFF(Size) == 4, "Size at 4");
    Check(OFF(VmInstructionError) == 168, "VmInstructionError at 168");
    Check(OFF(GuestCr0) == 200, "GuestCr0 at 200");
    Check(OFF(GuestCr4) == 216, "GuestCr4 at 216");
    Check(OFF(GuestEfer) == 224, "GuestEfer at 224");
    Check(OFF(Cr0Fixed0) == 232, "Cr0Fixed0 at 232");
    Check(OFF(GuestGdtrBase) == 320, "GuestGdtrBase at 320");
    Check(OFF(GuestStateDiagValid) == 340, "GuestStateDiagValid at 340");
    Check(OFF(IdentityPagingInstalled) == 348, "IdentityPagingInstalled at 348");
    Check(OFF(Pml4Gpa) == 356, "Pml4Gpa at 356");
    Check(OFF(IdentitySize) == 380, "IdentitySize at 380");
#undef OFF
}

static void TestVersion()
{
    Check(APPEX_BOOTFAST_3B2_RUNTIME_RESULT_VERSION == 2, "version == 2");
}

static int RunSizeOf() { TestSizeOf(); return g_failed ? 1 : 0; }
static int RunOffsets() { TestOffsets(); return g_failed ? 1 : 0; }
static int RunVersion() { TestVersion(); return g_failed ? 1 : 0; }

static int RunFull()
{
    TestSizeOf();
    TestOffsets();
    TestVersion();
    return g_failed ? 1 : 0;
}

int main(int argc, char** argv)
{
    int rc = 2;
    if (argc != 2) { std::printf("usage: ... --sizeof|--offsets|--version|--full\n"); return 2; }
    if (std::strcmp(argv[1], "--sizeof") == 0) rc = RunSizeOf();
    else if (std::strcmp(argv[1], "--offsets") == 0) rc = RunOffsets();
    else if (std::strcmp(argv[1], "--version") == 0) rc = RunVersion();
    else if (std::strcmp(argv[1], "--full") == 0) rc = RunFull();
    else { std::printf("unknown: %s\n", argv[1]); rc = 2; }
    std::printf("passed=%d failed=%d RESULT=%s\n", g_passed, g_failed, (rc==0&&g_failed==0)?"PASS":"FAIL");
    return (rc==0&&g_failed==0)?0:rc;
}
