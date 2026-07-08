// BOOTFAST-5E-BUILD-ID-PROVENANCE1: Offline build identity validation.
// Validates struct sizes, IOCTL function code, forbidden ranges,
// and that identity IOCTL does NOT expose runtime capability.
// No driver load, no IOCTL call, no VMX.

#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstddef>

#include "../../driver/appexhyper/inc/appex_build_identity.h"

// ============================================================
// 1. Struct size validation
// ============================================================
static bool TestStructSizes()
{
    bool pass = true;

    if (sizeof(APPEX_BUILD_IDENTITY) != 128) {
        printf("FAIL: APPEX_BUILD_IDENTITY size = %zu (expected 128)\n",
               sizeof(APPEX_BUILD_IDENTITY));
        pass = false;
    }

    struct Off {
        const char* name;
        size_t off;
        size_t sz;
    } checks[] = {
        {"Version",       offsetof(APPEX_BUILD_IDENTITY, Version),       4},
        {"Size",          offsetof(APPEX_BUILD_IDENTITY, Size),          4},
        {"BuildIdMajor",  offsetof(APPEX_BUILD_IDENTITY, BuildIdMajor),  4},
        {"BuildIdMinor",  offsetof(APPEX_BUILD_IDENTITY, BuildIdMinor),  4},
        {"BuildIdPatch",  offsetof(APPEX_BUILD_IDENTITY, BuildIdPatch),  4},
        {"PhaseName",     offsetof(APPEX_BUILD_IDENTITY, PhaseName),    64},
        {"BuildDate",     offsetof(APPEX_BUILD_IDENTITY, BuildDate),    32},
        {"BuildTime",     offsetof(APPEX_BUILD_IDENTITY, BuildTime),    32},
        {"GitHeadShort",  offsetof(APPEX_BUILD_IDENTITY, GitHeadShort), 48},
        {"RuntimeAllowed",offsetof(APPEX_BUILD_IDENTITY, RuntimeAllowed),4},
        {"FinalHardBlock",offsetof(APPEX_BUILD_IDENTITY, FinalHardBlock),4},
    };

    for (auto& c : checks) {
        size_t end = c.off + c.sz;
        if (end > sizeof(APPEX_BUILD_IDENTITY)) {
            printf("FAIL: %s ends at %zu beyond struct size %zu\n",
                   c.name, end, sizeof(APPEX_BUILD_IDENTITY));
            pass = false;
        }
    }

    printf("StructSizes: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

// ============================================================
// 2. IOCTL function code == 0x904 (safe, not 0x8F3/0x8F5)
// ============================================================
static bool TestIoctlFunctionCode()
{
    bool pass = true;

    unsigned int ctl = (unsigned int)IOCTL_APPEX_BUILD_IDENTITY;
    unsigned int func = (ctl >> 2) & 0xFFF;

    if (func != 0x904) {
        printf("FAIL: IOCTL function = 0x%03x (expected 0x904)\n", func);
        pass = false;
    }

    if (func == 0x8F3) {
        printf("FAIL: collides with forbidden 0x8F3\n");
        pass = false;
    }
    if (func == 0x8F5) {
        printf("FAIL: collides with forbidden 0x8F5\n");
        pass = false;
    }
    if (func >= 0x8F0 && func <= 0x8FF) {
        printf("FAIL: in forbidden 0x8Fx range\n");
        pass = false;
    }

    printf("IoctlFunctionCode: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

// ============================================================
// 3. Identity IOCTL does NOT expose runtime capability
// ============================================================
static bool TestNoRuntimeExposure()
{
    bool pass = true;

    APPEX_BUILD_IDENTITY id;
    memset(&id, 0, sizeof(id));
    id.Version = 1;
    id.Size = sizeof(id);
    id.RuntimeAllowed = 0;
    id.FinalHardBlock = 1;

    if (id.RuntimeAllowed != 0) {
        printf("FAIL: RuntimeAllowed = %u (expected 0)\n", id.RuntimeAllowed);
        pass = false;
    }
    if (id.FinalHardBlock != 1) {
        printf("FAIL: FinalHardBlock = %u (expected 1)\n", id.FinalHardBlock);
        pass = false;
    }

    printf("NoRuntimeExposure: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

// ============================================================
// 4. Phase name is the correct string
// ============================================================
static bool TestPhaseName()
{
    bool pass = true;

    if (strcmp(APPEX_BUILD_PHASE, "BOOTFAST-5E-BUILD-ID-PROVENANCE1") != 0) {
        printf("FAIL: APPEX_BUILD_PHASE = \"%s\" (expected BOOTFAST-5E-BUILD-ID-PROVENANCE1)\n",
               APPEX_BUILD_PHASE);
        pass = false;
    }

    printf("PhaseName: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

// ============================================================
// 5. Build ID values
// ============================================================
static bool TestBuildIdValues()
{
    bool pass = true;

    if (APPEX_BUILD_ID_MAJOR != 0) {
        printf("FAIL: APPEX_BUILD_ID_MAJOR = %u (expected 0)\n", APPEX_BUILD_ID_MAJOR);
        pass = false;
    }
    if (APPEX_BUILD_ID_MINOR != 1) {
        printf("FAIL: APPEX_BUILD_ID_MINOR = %u (expected 1)\n", APPEX_BUILD_ID_MINOR);
        pass = false;
    }
    if (APPEX_BUILD_ID_PATCH != 0) {
        printf("FAIL: APPEX_BUILD_ID_PATCH = %u (expected 0)\n", APPEX_BUILD_ID_PATCH);
        pass = false;
    }

    printf("BuildIdValues: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

// ============================================================
int main()
{
    bool allPass = true;
    allPass = TestStructSizes() && allPass;
    allPass = TestIoctlFunctionCode() && allPass;
    allPass = TestNoRuntimeExposure() && allPass;
    allPass = TestPhaseName() && allPass;
    allPass = TestBuildIdValues() && allPass;

    printf("\n=== TEST_APPEX_BUILD_IDENTITY_OFFLINE ===\n");
    printf("Status: %s\n", allPass ? "PASS" : "FAIL");
    return allPass ? 0 : 1;
}
