#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#define IOCTL_APPEXHYPER_CLEAN_BUILD_IDENTITY \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_CLEAN_PING \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x901, METHOD_BUFFERED, FILE_ANY_ACCESS)

#pragma pack(push, 1)
typedef struct _APPEXHYPER_CLEAN_BUILD_IDENTITY {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    CHAR  DriverName[64];
    CHAR  PhaseName[96];
    CHAR  BuildId[128];
} APPEXHYPER_CLEAN_BUILD_IDENTITY;

typedef struct _APPEXHYPER_CLEAN_PING_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG PingOk;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    ULONGLONG Counter;
} APPEXHYPER_CLEAN_PING_RESULT;
#pragma pack(pop)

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
    printf("APPEXHyperClean - User-mode IOCTL Test\n");
    printf("BOOTFAST-CORE-CLEAN-RUNTIME1\n");
    printf("========================================\n\n");

    HANDLE hDevice = CreateFileA(
        "\\\\.\\APPEXHyper",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("FAIL: CreateFile failed with error %lu\n", GetLastError());
        printf("Is the APPEXHyperClean driver loaded?\n");
        return 1;
    }
    printf("Device opened: \\\\.\\APPEXHyper\n\n");

    printf("[TEST 1] IOCTL_APPEXHYPER_CLEAN_BUILD_IDENTITY\n");
    APPEXHYPER_CLEAN_BUILD_IDENTITY bi;
    DWORD bytesReturned = 0;
    BOOL ok = DeviceIoControl(
        hDevice,
        IOCTL_APPEXHYPER_CLEAN_BUILD_IDENTITY,
        NULL, 0,
        &bi, sizeof(bi),
        &bytesReturned,
        NULL
    );

    if (!ok) {
        printf("  FAIL: DeviceIoControl BUILD_IDENTITY failed: %lu\n", GetLastError());
        tests_failed++;
    } else {
        printf("  Size: %lu\n", bi.Size);
        printf("  Version: %lu\n", bi.Version);
        printf("  Magic: 0x%08X\n", bi.Magic);
        printf("  RuntimeAllowed: %lu\n", bi.RuntimeAllowed);
        printf("  FinalHardBlock: %lu\n", bi.FinalHardBlock);
        printf("  DriverName: %s\n", bi.DriverName);
        printf("  PhaseName: %s\n", bi.PhaseName);
        printf("  BuildId: %s\n", bi.BuildId);
        printf("  BytesReturned: %lu\n", bytesReturned);

        TEST("BUILD_IDENTITY Size == sizeof(result)", bi.Size == sizeof(bi));
        TEST("BUILD_IDENTITY Version == 1", bi.Version == 1);
        TEST("BUILD_IDENTITY Magic == 'HCPA'", bi.Magic == 'HCPA');
        TEST("BUILD_IDENTITY RuntimeAllowed == 0", bi.RuntimeAllowed == 0);
        TEST("BUILD_IDENTITY FinalHardBlock == 1", bi.FinalHardBlock == 1);
        TEST("BUILD_IDENTITY DriverName == APPEXHyperClean",
             strcmp(bi.DriverName, "APPEXHyperClean") == 0);
        TEST("BUILD_IDENTITY PhaseName contains BOOTFAST-CORE-CLEAN",
             strstr(bi.PhaseName, "BOOTFAST-CORE-CLEAN") != NULL);
        TEST("BUILD_IDENTITY BuildId non-empty", strlen(bi.BuildId) > 0);
    }

    printf("\n[TEST 2] IOCTL_APPEXHYPER_CLEAN_PING (3x)\n");
    APPEXHYPER_CLEAN_PING_RESULT pr;
    ULONGLONG prevCounter = 0;

    for (int i = 1; i <= 3; i++) {
        bytesReturned = 0;
        ok = DeviceIoControl(
            hDevice,
            IOCTL_APPEXHYPER_CLEAN_PING,
            NULL, 0,
            &pr, sizeof(pr),
            &bytesReturned,
            NULL
        );

        if (!ok) {
            printf("  FAIL [PING call %d]: DeviceIoControl failed: %lu\n", i, GetLastError());
            tests_failed++;
        } else {
            printf("  PING %d: Size=%lu Version=%lu Magic=0x%08X "
                   "PingOk=%lu RuntimeAllowed=%lu FinalHardBlock=%lu Counter=%llu\n",
                   i, pr.Size, pr.Version, pr.Magic,
                   pr.PingOk, pr.RuntimeAllowed, pr.FinalHardBlock, pr.Counter);

            char testName[128];
            sprintf_s(testName, sizeof(testName), "PING %d Size", i);
            TEST(testName, pr.Size == sizeof(pr));

            sprintf_s(testName, sizeof(testName), "PING %d Version", i);
            TEST(testName, pr.Version == 1);

            sprintf_s(testName, sizeof(testName), "PING %d Magic", i);
            TEST(testName, pr.Magic == 'HCPA');

            sprintf_s(testName, sizeof(testName), "PING %d PingOk==1", i);
            TEST(testName, pr.PingOk == 1);

            sprintf_s(testName, sizeof(testName), "PING %d RuntimeAllowed==0", i);
            TEST(testName, pr.RuntimeAllowed == 0);

            sprintf_s(testName, sizeof(testName), "PING %d FinalHardBlock==1", i);
            TEST(testName, pr.FinalHardBlock == 1);

            if (i > 1) {
                sprintf_s(testName, sizeof(testName), "PING %d Counter increased", i);
                TEST(testName, pr.Counter > prevCounter);
            }
            prevCounter = pr.Counter;
        }
    }

    printf("\n========================================\n");
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           tests_passed, tests_passed + tests_failed,
           tests_failed, tests_passed + tests_failed);
    printf("========================================\n");

    CloseHandle(hDevice);
    printf("Device closed.\n");

    if (tests_failed > 0) {
        printf("\nFAIL: Some tests failed.\n");
        return 1;
    }
    printf("\nOK: All IOCTL tests passed.\n");
    return 0;
}
