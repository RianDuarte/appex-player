// test_appex_coreprobe_ping.cpp
// User-mode IOCTL test for APPEXCoreProbe micro-driver.
// Sends BUILD_IDENTITY and PING IOCTLs and validates responses.
// BOOTFAST-CORE-MICRODRIVER-PROBE1

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#define IOCTL_APPEX_COREPROBE_BUILD_IDENTITY \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEX_COREPROBE_PING \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x901, METHOD_BUFFERED, FILE_ANY_ACCESS)

#pragma pack(push, 1)
typedef struct _APPEX_COREPROBE_BUILD_IDENTITY {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    CHAR  DriverName[64];
    CHAR  PhaseName[96];
    CHAR  BuildId[128];
} APPEX_COREPROBE_BUILD_IDENTITY;

typedef struct _APPEX_COREPROBE_PING_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG PingOk;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    ULONGLONG Counter;
} APPEX_COREPROBE_PING_RESULT;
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
    printf("APPEXCoreProbe - User-mode IOCTL Test\n");
    printf("BOOTFAST-CORE-MICRODRIVER-PROBE1\n");
    printf("========================================\n\n");

    // Open device
    HANDLE hDevice = CreateFileA(
        "\\\\.\\APPEXCoreProbe",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("FAIL: CreateFile failed with error %lu\n", GetLastError());
        printf("Is the APPEXCoreProbe driver loaded?\n");
        return 1;
    }
    printf("Device opened: \\\\.\\APPEXCoreProbe\n\n");

    // ---- TEST 1: BUILD_IDENTITY ----
    printf("[TEST 1] IOCTL_APPEX_COREPROBE_BUILD_IDENTITY\n");
    APPEX_COREPROBE_BUILD_IDENTITY bi;
    DWORD bytesReturned = 0;
    BOOL ok = DeviceIoControl(
        hDevice,
        IOCTL_APPEX_COREPROBE_BUILD_IDENTITY,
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
        TEST("BUILD_IDENTITY Version == APPEX_COREPROBE_VERSION", bi.Version == 1);
        TEST("BUILD_IDENTITY Magic == 'PCXA'", bi.Magic == 'PCXA');
        TEST("BUILD_IDENTITY RuntimeAllowed == 0", bi.RuntimeAllowed == 0);
        TEST("BUILD_IDENTITY FinalHardBlock == 1", bi.FinalHardBlock == 1);
        TEST("BUILD_IDENTITY DriverName == APPEXCoreProbe",
             strcmp(bi.DriverName, "APPEXCoreProbe") == 0);
        TEST("BUILD_IDENTITY PhaseName contains BOOTFAST-CORE-MICRODRIVER-PROBE1",
             strstr(bi.PhaseName, "BOOTFAST-CORE-MICRODRIVER-PROBE1") != NULL);
        TEST("BUILD_IDENTITY BuildId non-empty", strlen(bi.BuildId) > 0);
    }

    // ---- TEST 2: PING x3 ----
    printf("\n[TEST 2] IOCTL_APPEX_COREPROBE_PING (3x)\n");
    APPEX_COREPROBE_PING_RESULT pr;
    ULONGLONG prevCounter = 0;

    for (int i = 1; i <= 3; i++) {
        bytesReturned = 0;
        ok = DeviceIoControl(
            hDevice,
            IOCTL_APPEX_COREPROBE_PING,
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
            TEST(testName, pr.Magic == 'PCXA');

            sprintf_s(testName, sizeof(testName), "PING %d PingOk==1", i);
            TEST(testName, pr.PingOk == 1);

            sprintf_s(testName, sizeof(testName), "PING %d RuntimeAllowed==0", i);
            TEST(testName, pr.RuntimeAllowed == 0);

            sprintf_s(testName, sizeof(testName), "PING %d FinalHardBlock==1", i);
            TEST(testName, pr.FinalHardBlock == 1);

            // Counter should increase each call
            if (i > 1) {
                sprintf_s(testName, sizeof(testName), "PING %d Counter increased", i);
                TEST(testName, pr.Counter > prevCounter);
            }
            prevCounter = pr.Counter;
        }
    }

    // ---- SUMMARY ----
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
