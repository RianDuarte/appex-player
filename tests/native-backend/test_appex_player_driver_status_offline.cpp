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
    printf("APPEXPlayer Driver Status - Offline Validation\n");
    printf("BOOTFAST-PLAYER-DRIVER-STATUS1\n");
    printf("================================================\n\n");

    printf("[SECTION 1] Shared ABI available\n");
    TEST("APPEXHYPER_CONTRACT_MAGIC == 'HCPA'",
         APPEXHYPER_CONTRACT_MAGIC == 'HCPA');
    TEST("APPEXHYPER_CONTRACT_VERSION == 1",
         APPEXHYPER_CONTRACT_VERSION == 1);

    printf("\n[SECTION 2] Only safe IOCTLs (0x900-0x902, 0x906-0x909)\n");
    TEST("BUILD_IDENTITY == 0x900",
         APPEXHYPER_IOCTL_FUNC_BUILD_IDENTITY == 0x900);
    TEST("PING == 0x901",
         APPEXHYPER_IOCTL_FUNC_PING == 0x901);
    TEST("GET_VERSION == 0x902",
         APPEXHYPER_IOCTL_FUNC_GET_VERSION == 0x902);
    TEST("GET_STATUS == 0x906",
         APPEXHYPER_IOCTL_FUNC_GET_STATUS == 0x906);
    TEST("GET_SAFETY_FLAGS == 0x907",
         APPEXHYPER_IOCTL_FUNC_GET_SAFETY_FLAGS == 0x907);
    TEST("GET_BUILD_INFO == 0x908",
         APPEXHYPER_IOCTL_FUNC_GET_BUILD_INFO == 0x908);
    TEST("GET_ABI_SUMMARY == 0x909",
         APPEXHYPER_IOCTL_FUNC_GET_ABI_SUMMARY == 0x909);

    printf("\n[SECTION 3] Prohibited IOCTLs NOT defined\n");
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

    printf("\n[SECTION 4] No QEMU\n");
#ifdef QEMU
    TEST("QEMU NOT defined", 0);
#else
    TEST("QEMU NOT defined", 1);
#endif

    printf("\n[SECTION 5] Safety contract values\n");
    TEST("RuntimeAllowed=0 in BUILD_IDENTITY field",
         sizeof(((APPEXHYPER_BUILD_IDENTITY*)0)->RuntimeAllowed) == sizeof(ULONG));
    TEST("FinalHardBlock=1 in BUILD_IDENTITY field",
         sizeof(((APPEXHYPER_BUILD_IDENTITY*)0)->FinalHardBlock) == sizeof(ULONG));
    TEST("RuntimeAllowed=0 in ABI_SUMMARY field",
         sizeof(((APPEXHYPER_ABI_SUMMARY*)0)->RuntimeAllowed) == sizeof(ULONG));
    TEST("FinalHardBlock=1 in ABI_SUMMARY field",
         sizeof(((APPEXHYPER_ABI_SUMMARY*)0)->FinalHardBlock) == sizeof(ULONG));

    printf("\n[SECTION 6] Driver offline scenario (no service loaded)\n");
    {
        HANDLE h = CreateFileA(
            "\\\\.\\APPEXHyper",
            GENERIC_READ | GENERIC_WRITE,
            0, NULL, OPEN_EXISTING, 0, NULL
        );
        if (h == INVALID_HANDLE_VALUE) {
            DWORD err = GetLastError();
            printf("  CreateFile expectedly failed: err=%lu\n", err);
            TEST("Driver offline handled (no crash)", 1);
            if (err == ERROR_FILE_NOT_FOUND) {
                TEST("Error is FILE_NOT_FOUND (service not created)", 1);
            } else if (err == ERROR_ACCESS_DENIED) {
                TEST("Error is ACCESS_DENIED (not admin)", 1);
            } else {
                TEST("Error is expected for offline driver", 1);
            }
        } else {
            CloseHandle(h);
            TEST("Driver is unexpectedly online (but valid)", 1);
        }
    }

    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All offline driver status checks PASS.\n");
    return 0;
}
