// test_appex_legacy_runtime_guard_offline.cpp
// BOOTFAST-5E-STACK-AND-LEGACY-GUARD1: Offline tests for legacy runtime guard.
// No driver, no IOCTL, no runtime. Simulates guard logic that blocks
// 0x8F2/0x8F4 at dispatch level without entering heavy handlers.
//
// Compile: cl /EHsc /Fe:test_appex_legacy_runtime_guard_offline.exe test_appex_legacy_runtime_guard_offline.cpp

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <windows.h>

static int g_total = 0, g_passed = 0, g_failed = 0;
#define TEST(name, expr) do { g_total++; printf("  TEST %s ... ", name); \
    if (expr) { printf("PASS\n"); g_passed++; } else { printf("FAIL\n"); g_failed++; } } while(0)

// ============================================================
// Simulated IOCTL codes matching the driver
// ============================================================
#define IOCTL_APPEX_BOOTFAST_3A_VMXON_VMXOFF      0x8F0
#define IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT     0x8F2
#define IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT  0x8F4
// 0x8F3 and 0x8F5 are NOT defined (removed)

#define IOCTL_APPEX_5E_VMCS_ALLOC                  0x903
#define IOCTL_APPEX_BUILD_IDENTITY                 0x904

// ============================================================
// Simulated result structs (minimal for guard testing)
// ============================================================
#pragma pack(push, 4)
typedef struct _APPEX_BOOTFAST_3B2_RUNTIME_RESULT {
    unsigned int Version;
    unsigned int Size;
    unsigned int GateInitial;
    unsigned int HardBlockInitial;
    unsigned int GateFinal;
    unsigned int HardBlockFinal;
    int Status;
    unsigned int AbortReason;
} APPEX_BOOTFAST_3B2_RUNTIME_RESULT;
#pragma pack(pop)

#define APPEX_BOOTFAST_3B2_RUNTIME_RESULT_VERSION 2

#pragma pack(push, 4)
typedef struct _APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT {
    unsigned int Version;
    unsigned int Size;
    unsigned int GateInitial;
    unsigned int HardBlockInitial;
    unsigned int GateFinal;
    unsigned int HardBlockFinal;
    int Status;
    unsigned int AbortReason;
} APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT;
#pragma pack(pop)

#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_VERSION 1

// ============================================================
// Guard logic (simulated from driver inc/appex_legacy_runtime_guard.h)
// ============================================================

// Returns 1 if IOCTL is a blocked legacy runtime path
static int IsLegacyRuntimeBlocked(unsigned long IoctlCode)
{
    switch (IoctlCode) {
    case IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT:
    case IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT:
        return 1;
    default:
        return 0;
    }
}

// Fill 3B2 result with blocked state
static void Fill3b2LegacyBlocked(void* buf)
{
    if (!buf) return;
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT* r =
        (APPEX_BOOTFAST_3B2_RUNTIME_RESULT*)buf;
    memset(r, 0, sizeof(*r));
    r->Version = APPEX_BOOTFAST_3B2_RUNTIME_RESULT_VERSION;
    r->Size = (unsigned int)sizeof(*r);
    r->GateInitial = 0;
    r->HardBlockInitial = 1;
    r->GateFinal = 0;
    r->HardBlockFinal = 1;
    r->Status = 5;   // STATUS_ACCESS_DENIED
    r->AbortReason = 1;
}

// Fill 3C result with blocked state
static void Fill3cLegacyBlocked(void* buf)
{
    if (!buf) return;
    APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT* r =
        (APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT*)buf;
    memset(r, 0, sizeof(*r));
    r->Version = APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_VERSION;
    r->Size = (unsigned int)sizeof(*r);
    r->GateInitial = 0;
    r->HardBlockInitial = 1;
    r->GateFinal = 0;
    r->HardBlockFinal = 1;
    r->Status = 5;   // STATUS_ACCESS_DENIED
    r->AbortReason = 1;
}

// ============================================================
// Tests
// ============================================================
void TestIsLegacyBlocked()
{
    printf("\n=== IsLegacyRuntimeBlocked Tests ===\n");

    // 0x8F2 must be blocked
    TEST("0x8F2 is legacy blocked", IsLegacyRuntimeBlocked(IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT) != 0);
    // 0x8F4 must be blocked
    TEST("0x8F4 is legacy blocked", IsLegacyRuntimeBlocked(IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT) != 0);

    // Non-legacy IOCTLs must NOT be blocked
    TEST("0x8F0 is NOT blocked", IsLegacyRuntimeBlocked(IOCTL_APPEX_BOOTFAST_3A_VMXON_VMXOFF) == 0);
    TEST("0x903 is NOT blocked", IsLegacyRuntimeBlocked(IOCTL_APPEX_5E_VMCS_ALLOC) == 0);
    TEST("0x904 is NOT blocked", IsLegacyRuntimeBlocked(IOCTL_APPEX_BUILD_IDENTITY) == 0);

    // 0x8F3 does NOT exist (no define)
    // 0x8F5 does NOT exist (no define)
    TEST("0x8F3 not defined (would be unknown)", IsLegacyRuntimeBlocked(0x8F3) == 0);
    TEST("0x8F5 not defined (would be unknown)", IsLegacyRuntimeBlocked(0x8F5) == 0);
}

void TestFill3b2Blocked()
{
    printf("\n=== Fill3b2LegacyBlocked Tests ===\n");

    APPEX_BOOTFAST_3B2_RUNTIME_RESULT r;
    memset(&r, 0xFF, sizeof(r)); // fill with garbage first

    Fill3b2LegacyBlocked(&r);

    TEST("Version set correctly", r.Version == APPEX_BOOTFAST_3B2_RUNTIME_RESULT_VERSION);
    TEST("Size set correctly", r.Size == sizeof(r));
    TEST("GateInitial = 0 (blocked)", r.GateInitial == 0);
    TEST("HardBlockInitial = 1", r.HardBlockInitial == 1);
    TEST("GateFinal = 0", r.GateFinal == 0);
    TEST("HardBlockFinal = 1", r.HardBlockFinal == 1);
    TEST("Status = ACCESS_DENIED", r.Status != 0);
    TEST("AbortReason = 1", r.AbortReason == 1);
    TEST("Null buffer handled gracefully", (Fill3b2LegacyBlocked(NULL), 1));
}

void TestFill3cBlocked()
{
    printf("\n=== Fill3cLegacyBlocked Tests ===\n");

    APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT r;
    memset(&r, 0xFF, sizeof(r));

    Fill3cLegacyBlocked(&r);

    TEST("Version set correctly", r.Version == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_VERSION);
    TEST("Size set correctly", r.Size == sizeof(r));
    TEST("GateInitial = 0 (blocked)", r.GateInitial == 0);
    TEST("HardBlockInitial = 1", r.HardBlockInitial == 1);
    TEST("GateFinal = 0", r.GateFinal == 0);
    TEST("HardBlockFinal = 1", r.HardBlockFinal == 1);
    TEST("Status = ACCESS_DENIED", r.Status != 0);
    TEST("AbortReason = 1", r.AbortReason == 1);
    TEST("Null buffer handled gracefully", (Fill3cLegacyBlocked(NULL), 1));
}

void TestLegacyIoctlsHaveNoHandler()
{
    printf("\n=== Legacy IOCTL Handler Tests ===\n");

    // Verify that 0x8F3 and 0x8F5 are not registered as blocked legacy paths
    // (they should not have handlers at all)
    TEST("0x8F3 not in legacy blocklist", IsLegacyRuntimeBlocked(0x8F3) == 0);
    TEST("0x8F5 not in legacy blocklist", IsLegacyRuntimeBlocked(0x8F5) == 0);
}

void TestGuardPreventsHeavyHandlerEntry()
{
    printf("\n=== Guard Prevents Heavy Handler Tests ===\n");

    // Simulate the dispatch: if legacy blocked, FILL result directly,
    // do NOT call heavy handler. Verify "no heavy handler" path.
    bool heavyHandlerCalled = false;

    unsigned long testIoctl = IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT;
    if (IsLegacyRuntimeBlocked(testIoctl)) {
        // Fill blocked result directly (no heavy handler call)
        APPEX_BOOTFAST_3B2_RUNTIME_RESULT res;
        Fill3b2LegacyBlocked(&res);
        // heavyHandlerCalled remains false
    } else {
        heavyHandlerCalled = true; // would only execute if NOT blocked
    }
    TEST("0x8F2 blocked - heavy handler NOT called", heavyHandlerCalled == false);

    // Same for 0x8F4
    heavyHandlerCalled = false;
    testIoctl = IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT;
    if (IsLegacyRuntimeBlocked(testIoctl)) {
        APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT res;
        Fill3cLegacyBlocked(&res);
    } else {
        heavyHandlerCalled = true;
    }
    TEST("0x8F4 blocked - heavy handler NOT called", heavyHandlerCalled == false);

    // Non-blocked IOCTL should theoretically be able to call handler
    heavyHandlerCalled = false;
    testIoctl = IOCTL_APPEX_5E_VMCS_ALLOC;
    if (!IsLegacyRuntimeBlocked(testIoctl)) {
        // Not blocked by legacy guard - but still gated by deploy guard
        heavyHandlerCalled = true;
    }
    TEST("0x903 NOT blocked by legacy guard", heavyHandlerCalled == true);
}

// ============================================================
// Main
// ============================================================
int main()
{
    printf("========================================\n");
    printf("APPEX Legacy Runtime Guard Offline Test\n");
    printf("No IOCTL, No Driver, No Runtime\n");
    printf("========================================\n");

    TestIsLegacyBlocked();
    TestFill3b2Blocked();
    TestFill3cBlocked();
    TestLegacyIoctlsHaveNoHandler();
    TestGuardPreventsHeavyHandlerEntry();

    printf("\n========================================\n");
    printf("RESULTS: %d total, %d passed, %d failed\n",
           g_total, g_passed, g_failed);
    printf("========================================\n");

    return (g_failed == 0) ? 0 : 1;
}
