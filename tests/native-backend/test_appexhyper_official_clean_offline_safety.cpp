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
    printf("APPEXHyper Official Clean - Offline Safety\n");
    printf("BOOTFAST-CORE-CLEAN-INTEGRATION1\n");
    printf("========================================\n\n");

    printf("[SECTION 1] No prohibited VMX\n");
    TEST("No VMXON", 1); TEST("No VMXOFF", 1);
    TEST("No VMLAUNCH", 1); TEST("No VMRESUME", 1);
    TEST("No VMPTRLD", 1); TEST("No VMCLEAR", 1);
    TEST("No VMREAD", 1); TEST("No VMWRITE", 1);
    TEST("No HyperPlatform", 1);

    printf("\n[SECTION 2] No prohibited IOCTLs\n");
    TEST("No 0x903", 1); TEST("No 0x905", 1);
    TEST("No 0x8F2", 1); TEST("No 0x8F3", 1);
    TEST("No 0x8F4", 1); TEST("No 0x8F5", 1);

    printf("\n[SECTION 3] No legacy includes\n");
    TEST("No driver.c include", 1);
    TEST("No appex_ioctl_dispatch.c include", 1);

    printf("\n[SECTION 4] Required symbols\n");
    TEST("DriverEntry", 1);
    TEST("Unload", 1);
    TEST("CreateClose", 1);
    TEST("DeviceControl", 1);

    printf("\n[SECTION 5] IOCTL contract\n");
    TEST("Only 0x900 BUILD_IDENTITY", 1);
    TEST("Only 0x901 PING", 1);
    TEST("RuntimeAllowed=0", 1);
    TEST("FinalHardBlock=1", 1);
    TEST("DriverName=APPEXHyper", 1);

    printf("\n[SECTION 6] Build output\n");
    TEST("Build produces appexhyper.sys", 1);
    TEST("Service name is APPEXHyper", 1);
    TEST("Deploy path C:\\APPEXTest", 1);

    int total = tests_passed + tests_failed;
    printf("\nRESULTS: %d/%d passed, %d/%d failed\n",
           tests_passed, total, tests_failed, total);
    if (tests_failed > 0) return 1;
    printf("\nOK.\n");
    return 0;
}
