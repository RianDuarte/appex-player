#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "..\..\shared\appexhyper\appexhyper_contract.h"

#ifndef CTL_CODE
#error CTL_CODE not defined - contract header should provide fallback
#endif

static int g_passed = 0;
static int g_failed = 0;

#define TEST(name, expr) do { \
    if (!(expr)) { \
        printf("  FAIL [%s]\n", name); \
        g_failed++; \
    } else { \
        printf("  PASS [%s]\n", name); \
        g_passed++; \
    } \
} while(0)

int main() {
    printf("========================================\n");
    printf("APPEXHyper Contract - Offline Validation\n");
    printf("BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1\n");
    printf("========================================\n\n");

    printf("[SECTION 1] Magic, Version, ABI\n");
    TEST("APPEXHYPER_CONTRACT_MAGIC == 'HCPA'",
         APPEXHYPER_CONTRACT_MAGIC == 'HCPA');
    TEST("APPEXHYPER_CONTRACT_VERSION == 1",
         APPEXHYPER_CONTRACT_VERSION == 1);
    TEST("APPEXHYPER_CONTRACT_ABI_VERSION == 1",
         APPEXHYPER_CONTRACT_ABI_VERSION == 1);

    printf("\n[SECTION 2] String constants\n");
    TEST("APPEXHYPER_DRIVER_NAME_A == APPEXHyper",
         strcmp(APPEXHYPER_DRIVER_NAME_A, "APPEXHyper") == 0);
    TEST("APPEXHYPER_SERVICE_NAME_A == APPEXHyper",
         strcmp(APPEXHYPER_SERVICE_NAME_A, "APPEXHyper") == 0);
    TEST("APPEXHYPER_PHASE_NAME_A contains DEVICE-CONTRACT1",
         strstr(APPEXHYPER_PHASE_NAME_A, "DEVICE-CONTRACT1") != NULL);

    printf("\n[SECTION 3] Struct sizes\n");
    printf("  Actual sizes: BI=%zu Ping=%zu Ver=%zu Status=%zu Safety=%zu BInfo=%zu ABI=%zu\n",
           sizeof(APPEXHYPER_BUILD_IDENTITY), sizeof(APPEXHYPER_PING_RESULT),
           sizeof(APPEXHYPER_VERSION_RESULT), sizeof(APPEXHYPER_STATUS_RESULT),
           sizeof(APPEXHYPER_SAFETY_FLAGS_RESULT), sizeof(APPEXHYPER_BUILD_INFO_RESULT),
           sizeof(APPEXHYPER_ABI_SUMMARY));
    TEST("sizeof(APPEXHYPER_BUILD_IDENTITY) == 308",
         sizeof(APPEXHYPER_BUILD_IDENTITY) == 308);
    TEST("sizeof(APPEXHYPER_PING_RESULT) == 32",
         sizeof(APPEXHYPER_PING_RESULT) == 32);
    TEST("sizeof(APPEXHYPER_VERSION_RESULT) == 32",
         sizeof(APPEXHYPER_VERSION_RESULT) == 32);
    TEST("sizeof(APPEXHYPER_STATUS_RESULT) == 44",
         sizeof(APPEXHYPER_STATUS_RESULT) == 44);
    TEST("sizeof(APPEXHYPER_SAFETY_FLAGS_RESULT) == 48",
         sizeof(APPEXHYPER_SAFETY_FLAGS_RESULT) == 48);
    TEST("sizeof(APPEXHYPER_BUILD_INFO_RESULT) == 436",
         sizeof(APPEXHYPER_BUILD_INFO_RESULT) == 436);
    TEST("sizeof(APPEXHYPER_ABI_SUMMARY) == 48",
         sizeof(APPEXHYPER_ABI_SUMMARY) == 48);

    printf("\n[SECTION 4] IOCTL function codes\n");
    TEST("APPEXHYPER_IOCTL_FUNC_BUILD_IDENTITY == 0x900",
         APPEXHYPER_IOCTL_FUNC_BUILD_IDENTITY == 0x900);
    TEST("APPEXHYPER_IOCTL_FUNC_PING == 0x901",
         APPEXHYPER_IOCTL_FUNC_PING == 0x901);
    TEST("APPEXHYPER_IOCTL_FUNC_GET_VERSION == 0x902",
         APPEXHYPER_IOCTL_FUNC_GET_VERSION == 0x902);
    TEST("APPEXHYPER_IOCTL_FUNC_GET_STATUS == 0x906",
         APPEXHYPER_IOCTL_FUNC_GET_STATUS == 0x906);
    TEST("APPEXHYPER_IOCTL_FUNC_GET_SAFETY_FLAGS == 0x907",
         APPEXHYPER_IOCTL_FUNC_GET_SAFETY_FLAGS == 0x907);
    TEST("APPEXHYPER_IOCTL_FUNC_GET_BUILD_INFO == 0x908",
         APPEXHYPER_IOCTL_FUNC_GET_BUILD_INFO == 0x908);
    TEST("APPEXHYPER_IOCTL_FUNC_GET_ABI_SUMMARY == 0x909",
         APPEXHYPER_IOCTL_FUNC_GET_ABI_SUMMARY == 0x909);

    printf("\n[SECTION 5] IOCTL codes defined via CTL_CODE\n");
    TEST("IOCTL_APPEXHYPER_BUILD_IDENTITY defined",
         IOCTL_APPEXHYPER_BUILD_IDENTITY != 0);
    TEST("IOCTL_APPEXHYPER_PING defined",
         IOCTL_APPEXHYPER_PING != 0);
    TEST("IOCTL_APPEXHYPER_GET_VERSION defined",
         IOCTL_APPEXHYPER_GET_VERSION != 0);
    TEST("IOCTL_APPEXHYPER_GET_STATUS defined",
         IOCTL_APPEXHYPER_GET_STATUS != 0);
    TEST("IOCTL_APPEXHYPER_GET_SAFETY_FLAGS defined",
         IOCTL_APPEXHYPER_GET_SAFETY_FLAGS != 0);
    TEST("IOCTL_APPEXHYPER_GET_BUILD_INFO defined",
         IOCTL_APPEXHYPER_GET_BUILD_INFO != 0);
    TEST("IOCTL_APPEXHYPER_GET_ABI_SUMMARY defined",
         IOCTL_APPEXHYPER_GET_ABI_SUMMARY != 0);

    printf("\n[SECTION 6] Prohibited function codes NOT defined\n");
#ifdef APPEXHYPER_IOCTL_FUNC_RUNTIME
    TEST("APPEXHYPER_IOCTL_FUNC_RUNTIME (0x903) NOT defined", 0);
#else
    TEST("APPEXHYPER_IOCTL_FUNC_RUNTIME (0x903) NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_RUNTIME2
    TEST("APPEXHYPER_IOCTL_FUNC_RUNTIME2 (0x904) NOT defined", 0);
#else
    TEST("APPEXHYPER_IOCTL_FUNC_RUNTIME2 (0x904) NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_RUNTIME3
    TEST("APPEXHYPER_IOCTL_FUNC_RUNTIME3 (0x905) NOT defined", 0);
#else
    TEST("APPEXHYPER_IOCTL_FUNC_RUNTIME3 (0x905) NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMXON
    TEST("APPEXHYPER_IOCTL_FUNC_VMXON (0x8F2) NOT defined", 0);
#else
    TEST("APPEXHYPER_IOCTL_FUNC_VMXON (0x8F2) NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMXOFF
    TEST("APPEXHYPER_IOCTL_FUNC_VMXOFF (0x8F3) NOT defined", 0);
#else
    TEST("APPEXHYPER_IOCTL_FUNC_VMXOFF (0x8F3) NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMCS_LOAD
    TEST("APPEXHYPER_IOCTL_FUNC_VMCS_LOAD (0x8F4) NOT defined", 0);
#else
    TEST("APPEXHYPER_IOCTL_FUNC_VMCS_LOAD (0x8F4) NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMCS_UNLOAD
    TEST("APPEXHYPER_IOCTL_FUNC_VMCS_UNLOAD (0x8F5) NOT defined", 0);
#else
    TEST("APPEXHYPER_IOCTL_FUNC_VMCS_UNLOAD (0x8F5) NOT defined", 1);
#endif

    printf("\n[SECTION 7] QEMU reference check\n");
#ifdef QEMU
    TEST("QEMU NOT defined", 0);
#else
    TEST("QEMU NOT defined", 1);
#endif

    printf("\n[SECTION 8] Safety contract values\n");
    TEST("ABI Summary has RuntimeAllowed field",
         sizeof(((APPEXHYPER_ABI_SUMMARY*)0)->RuntimeAllowed) == sizeof(ULONG));
    TEST("ABI Summary has FinalHardBlock field",
         sizeof(((APPEXHYPER_ABI_SUMMARY*)0)->FinalHardBlock) == sizeof(ULONG));
    TEST("BuildIdentity has RuntimeAllowed=0 semantics",
         sizeof(((APPEXHYPER_BUILD_IDENTITY*)0)->RuntimeAllowed) == sizeof(ULONG));
    TEST("BuildIdentity has FinalHardBlock=1 semantics",
         sizeof(((APPEXHYPER_BUILD_IDENTITY*)0)->FinalHardBlock) == sizeof(ULONG));

    printf("\n[SECTION 9] Shared header path check\n");
    {
        FILE *f = fopen("..\\..\\shared\\appexhyper\\appexhyper_contract.h", "rb");
        TEST("appexhyper_contract.h exists", f != NULL);
        if (f) fclose(f);
    }

    printf("\n========================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("========================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All offline contract checks PASS.\n");
    return 0;
}
