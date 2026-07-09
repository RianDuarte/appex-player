#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "..\..\shared\appexhyper\appexhyper_contract.h"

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
    printf("================================================\n");
    printf("APPEXHyper VMXON/OFF - Offline Validation\n");
    printf("BOOTFAST-VMX-CLEAN-VMXON-OFF1\n");
    printf("================================================\n\n");

    printf("[SECTION 1] IOCTLs 0x90B, 0x90C defined\n");
    TEST("APPEXHYPER_IOCTL_FUNC_VMXON_OFF_BLOCKED_CHECK == 0x90B",
         APPEXHYPER_IOCTL_FUNC_VMXON_OFF_BLOCKED_CHECK == 0x90B);
    TEST("APPEXHYPER_IOCTL_FUNC_VMXON_OFF_ENABLED_ONCE == 0x90C",
         APPEXHYPER_IOCTL_FUNC_VMXON_OFF_ENABLED_ONCE == 0x90C);
#ifdef IOCTL_APPEXHYPER_VMXON_OFF_BLOCKED_CHECK
    TEST("IOCTL_APPEXHYPER_VMXON_OFF_BLOCKED_CHECK defined", 1);
#else
    TEST("IOCTL_APPEXHYPER_VMXON_OFF_BLOCKED_CHECK defined", 0);
#endif
#ifdef IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE
    TEST("IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE defined", 1);
#else
    TEST("IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE defined", 0);
#endif

    printf("\n[SECTION 2] ErrorStage constants\n");
    TEST("APPEXHYPER_VMXON_STAGE_NONE == 0", APPEXHYPER_VMXON_STAGE_NONE == 0);
    TEST("APPEXHYPER_VMXON_STAGE_BLOCKED == 1", APPEXHYPER_VMXON_STAGE_BLOCKED == 1);
    TEST("APPEXHYPER_VMXON_STAGE_VMXON == 6", APPEXHYPER_VMXON_STAGE_VMXON == 6);
    TEST("APPEXHYPER_VMXON_STAGE_CLEANUP == 9", APPEXHYPER_VMXON_STAGE_CLEANUP == 9);

    printf("\n[SECTION 3] APPEXHYPER_VMXON_OFF_RESULT struct\n");
    TEST("struct has Size field",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->Size) == sizeof(ULONG));
    TEST("struct has VmxonRegionAllocated field",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->VmxonRegionAllocated) == sizeof(ULONG));
    TEST("struct has VmxonAttempted field",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->VmxonAttempted) == sizeof(ULONG));
    TEST("struct has VmxonSucceeded field",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->VmxonSucceeded) == sizeof(ULONG));
    TEST("struct has VmxoffAttempted field",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->VmxoffAttempted) == sizeof(ULONG));
    TEST("struct has VmxoffSucceeded field",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->VmxoffSucceeded) == sizeof(ULONG));
    TEST("struct has Cr4Before field (ULONGLONG)",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->Cr4Before) == sizeof(ULONGLONG));
    TEST("struct has VmxonPhysicalAddress field (ULONGLONG)",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->VmxonPhysicalAddress) == sizeof(ULONGLONG));
    TEST("struct has ErrorStage field",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->ErrorStage) == sizeof(ULONG));
    TEST("struct has VmxEnabledFinal field",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->VmxEnabledFinal) == sizeof(ULONG));
    TEST("struct has VmcsAllocatedFinal field",
         sizeof(((APPEXHYPER_VMXON_OFF_RESULT*)0)->VmcsAllocatedFinal) == sizeof(ULONG));

    printf("\n[SECTION 4] ABI version bumped to 3\n");
    TEST("APPEXHYPER_CONTRACT_ABI_VERSION == 3",
         APPEXHYPER_CONTRACT_ABI_VERSION == 3);
    TEST("ABI_SUMMARY has VmxonOffResultSize",
         sizeof(((APPEXHYPER_ABI_SUMMARY*)0)->VmxonOffResultSize) == sizeof(ULONG));

    printf("\n[SECTION 5] Prohibited IOCTLs still NOT defined\n");
#ifdef APPEXHYPER_IOCTL_FUNC_RUNTIME
    TEST("0x903 NOT defined", 0);
#else
    TEST("0x903 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_RUNTIME2
    TEST("0x904 NOT defined", 0);
#else
    TEST("0x904 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_RUNTIME3
    TEST("0x905 NOT defined", 0);
#else
    TEST("0x905 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMXON
    TEST("0x8F2 NOT defined", 0);
#else
    TEST("0x8F2 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMXOFF
    TEST("0x8F3 NOT defined", 0);
#else
    TEST("0x8F3 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMCS_LOAD
    TEST("0x8F4 NOT defined", 0);
#else
    TEST("0x8F4 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMCS_UNLOAD
    TEST("0x8F5 NOT defined", 0);
#else
    TEST("0x8F5 NOT defined", 1);
#endif

    printf("\n[SECTION 6] Source code validation\n");
    {
        const char* src_path = "..\\..\\driver\\appexhyper_official_clean\\appexhyper_official_clean.c";
        FILE* f = fopen(src_path, "rb");
        if (!f) {
            printf("  Cannot open source (%s)\n", src_path);
            TEST("Source readable", 0);
        } else {
            fseek(f, 0, SEEK_END);
            long len = ftell(f);
            fseek(f, 0, SEEK_SET);
            char* buf = (char*)malloc((size_t)len + 1);
            size_t read = fread(buf, 1, (size_t)len, f);
            fclose(f);
            buf[read] = 0;

            // VMCS and VMLAUNCH must NOT appear
            TEST("No VMPTRLD in source", strstr(buf, "VMPTRLD") == NULL);
            TEST("No VMCLEAR in source", strstr(buf, "VMCLEAR") == NULL);
            TEST("No VMREAD in source", strstr(buf, "VMREAD") == NULL);
            TEST("No VMWRITE in source", strstr(buf, "VMWRITE") == NULL);
            TEST("No VMLAUNCH in source", strstr(buf, "VMLAUNCH") == NULL);
            TEST("No VMRESUME in source", strstr(buf, "VMRESUME") == NULL);

            // VMXON and VMXOFF must appear (they are the purpose of this phase)
            TEST("VMXON appears in source (enabled-once)",
                 strstr(buf, "__vmx_on") != NULL || strstr(buf, "VMXON") != NULL);
            TEST("VMXOFF appears in source (cleanup)",
                 strstr(buf, "__vmx_off") != NULL || strstr(buf, "VMXOFF") != NULL);

            // Blocked check must NOT call VMXON
            const char* blockedCheck = strstr(buf, "BLOCKED_CHECK");
            if (blockedCheck) {
                const char* blockedEnd = strstr(blockedCheck, "ENABLED_ONCE");
                size_t blockLen = blockedEnd ? (size_t)(blockedEnd - blockedCheck) : strlen(blockedCheck);
                char* blockSection = (char*)malloc(blockLen + 1);
                strncpy_s(blockSection, blockLen + 1, blockedCheck, blockLen);
                blockSection[blockLen] = 0;
                TEST("BLOCKED_CHECK does not call __vmx_on",
                     strstr(blockSection, "__vmx_on") == NULL);
                TEST("BLOCKED_CHECK does not call __vmx_off",
                     strstr(blockSection, "__vmx_off") == NULL);
                free(blockSection);
            } else {
                TEST("BLOCKED_CHECK handler exists", 0);
            }

            // InterlockedCompareExchange guard must exist
            TEST("InterlockedCompareExchange guard for enabled-once",
                 strstr(buf, "InterlockedCompareExchange") != NULL);

            // Cleanup: CR4 restore and region free
            TEST("CR4 restore in cleanup",
                 strstr(buf, "__writecr4") != NULL);
            TEST("VMXON region free in cleanup",
                 strstr(buf, "ExFreePoolWithTag") != NULL);

            // No prohibited references
            TEST("No HyperPlatform code in source",
                 strstr(buf, "hyperplatform") == NULL);
            TEST("No QEMU in source", strstr(buf, "QEMU") == NULL);

            free(buf);
        }
    }

    printf("\n[SECTION 7] Safety contract\n");
    TEST("APPEXHYPER_CONTRACT_MAGIC == 'HCPA'",
         APPEXHYPER_CONTRACT_MAGIC == 'HCPA');

    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All offline VMXON/OFF checks PASS.\n");
    return 0;
}
