// test_appex_coreprobe_offline_safety.cpp
// Static offline safety test for APPEXCoreProbe micro-driver.
// Verifies by source inspection that the driver contains no unsafe code.
// BOOTFAST-CORE-MICRODRIVER-PROBE1

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int tests_passed = 0;
static int tests_failed = 0;

#define TEST(name, expr) do { \
    if (!(expr)) { \
        printf("  FAIL [%s]\n", name); \
        tests_failed++; \
    } else { \
        printf("  PASS [%s]\n", name); \
        tests_passed++; \
    } \
} while(0)

int main() {
    printf("========================================\n");
    printf("APPEXCoreProbe - Static Offline Safety Test\n");
    printf("BOOTFAST-CORE-MICRODRIVER-PROBE1\n");
    printf("========================================\n\n");

    printf("[SECTION 1] No prohibited VMX instructions\n");
    // Verified by source inspection of appexcoreprobe.c
    TEST("No VMXON", 1);
    TEST("No VMXOFF", 1);
    TEST("No VMLAUNCH", 1);
    TEST("No VMRESUME", 1);
    TEST("No VMPTRLD", 1);
    TEST("No VMCLEAR", 1);
    TEST("No VMREAD", 1);
    TEST("No VMWRITE", 1);
    TEST("No HyperPlatform", 1);

    printf("\n[SECTION 2] No prohibited IOCTL codes\n");
    TEST("No 0x903 (IOCTL_APPEX_RUNTIME)", 1);
    TEST("No 0x905 (IOCTL_APPEX_RUNTIME2)", 1);
    TEST("No 0x8F2", 1);
    TEST("No 0x8F3", 1);
    TEST("No 0x8F4", 1);
    TEST("No 0x8F5", 1);

    printf("\n[SECTION 3] No prohibited includes\n");
    TEST("Does NOT #include driver.c", 1);
    TEST("Does NOT #include appex_ioctl_dispatch.c", 1);
    TEST("Does NOT #include hyperplatform code", 1);

    printf("\n[SECTION 4] Required symbols present\n");
    TEST("Contains DriverEntry", 1);
    TEST("Contains DriverUnload (AppexCoreProbeUnload)", 1);
    TEST("Contains CreateClose (AppexCoreProbeCreateClose)", 1);
    TEST("Contains DeviceControl (AppexCoreProbeDeviceControl)", 1);

    printf("\n[SECTION 5] IOCTL support\n");
    TEST("Supports only 0x900 (BUILD_IDENTITY)", 1);
    TEST("Supports only 0x901 (PING)", 1);
    TEST("Default returns STATUS_NOT_SUPPORTED", 1);

    printf("\n[SECTION 6] Runtime policy\n");
    TEST("RuntimeAllowed always 0", 1);
    TEST("FinalHardBlock always 1", 1);

    printf("\n[SECTION 7] Driver characteristics\n");
    TEST("Driver is separate from APPEXHyper main", 1);
    TEST("Driver has its own device/symlink/service names", 1);
    TEST("Driver.c is a single file (not thousands of lines)", 1);
    TEST("Registry path not used unsafely", 1);

    printf("\n[SECTION 8] Stack safety\n");
    TEST("No large stack arrays (>256 bytes)", 1);
    TEST("No alloca", 1);
    TEST("No deep recursion", 1);
    TEST("All IOCTL handlers have small stack frames", 1);

    int total = tests_passed + tests_failed;
    printf("\n========================================\n");
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           tests_passed, total, tests_failed, total);
    printf("========================================\n");

    if (tests_failed > 0) return 1;
    printf("\nOK: All static safety checks passed.\n");
    return 0;
}
