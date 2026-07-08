#include <windows.h>
#include <stdio.h>
#include <stdlib.h>

#define IOCTL_APPEXHYPER_OFFICIAL_BUILD_IDENTITY \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_OFFICIAL_PING \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x901, METHOD_BUFFERED, FILE_ANY_ACCESS)

#pragma pack(push, 1)
typedef struct _APPEXHYPER_OFFICIAL_BUILD_IDENTITY {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    CHAR  DriverName[64];
    CHAR  PhaseName[96];
    CHAR  BuildId[128];
} APPEXHYPER_OFFICIAL_BUILD_IDENTITY;

typedef struct _APPEXHYPER_OFFICIAL_PING_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG PingOk;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    ULONGLONG Counter;
} APPEXHYPER_OFFICIAL_PING_RESULT;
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
    printf("APPEXHyper Official Clean - IOCTL Test\n");
    printf("BOOTFAST-CORE-CLEAN-INTEGRATION1\n");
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
        printf("FAIL: CreateFile error %lu\n", GetLastError());
        return 1;
    }
    printf("Device opened: \\\\.\\APPEXHyper\n\n");

    printf("[TEST 1] BUILD_IDENTITY\n");
    APPEXHYPER_OFFICIAL_BUILD_IDENTITY bi;
    DWORD bytesReturned = 0;
    BOOL ok = DeviceIoControl(
        hDevice, IOCTL_APPEXHYPER_OFFICIAL_BUILD_IDENTITY,
        NULL, 0, &bi, sizeof(bi), &bytesReturned, NULL
    );

    if (!ok) {
        printf("  FAIL: BUILD_IDENTITY error %lu\n", GetLastError());
        tests_failed++;
    } else {
        printf("  Size=%lu Version=%lu Magic=0x%08X\n", bi.Size, bi.Version, bi.Magic);
        printf("  RuntimeAllowed=%lu FinalHardBlock=%lu\n", bi.RuntimeAllowed, bi.FinalHardBlock);
        printf("  DriverName=%s\n", bi.DriverName);
        printf("  PhaseName=%s\n", bi.PhaseName);
        printf("  BuildId=%s\n", bi.BuildId);

        TEST("Size == sizeof", bi.Size == sizeof(bi));
        TEST("Version == 1", bi.Version == 1);
        TEST("Magic == 'HCPA'", bi.Magic == 'HCPA');
        TEST("RuntimeAllowed == 0", bi.RuntimeAllowed == 0);
        TEST("FinalHardBlock == 1", bi.FinalHardBlock == 1);
        TEST("DriverName == APPEXHyper", strcmp(bi.DriverName, "APPEXHyper") == 0);
        TEST("PhaseName contains INTEGRATION1", strstr(bi.PhaseName, "BOOTFAST-CORE-CLEAN-INTEGRATION1") != NULL);
        TEST("BuildId non-empty", strlen(bi.BuildId) > 0);
    }

    printf("\n[TEST 2] PING (3x)\n");
    APPEXHYPER_OFFICIAL_PING_RESULT pr;
    ULONGLONG prevCounter = 0;

    for (int i = 1; i <= 3; i++) {
        bytesReturned = 0;
        ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_OFFICIAL_PING,
            NULL, 0, &pr, sizeof(pr), &bytesReturned, NULL
        );

        if (!ok) {
            printf("  FAIL [PING %d] error %lu\n", i, GetLastError());
            tests_failed++;
        } else {
            printf("  PING %d: Size=%lu Ver=%lu Magic=0x%08X PingOk=%lu "
                   "Runtime=%lu HBlock=%lu Counter=%llu\n",
                   i, pr.Size, pr.Version, pr.Magic,
                   pr.PingOk, pr.RuntimeAllowed, pr.FinalHardBlock, pr.Counter);

            char tn[128];
            sprintf_s(tn, sizeof(tn), "PING %d Size", i); TEST(tn, pr.Size == sizeof(pr));
            sprintf_s(tn, sizeof(tn), "PING %d Version", i); TEST(tn, pr.Version == 1);
            sprintf_s(tn, sizeof(tn), "PING %d Magic", i); TEST(tn, pr.Magic == 'HCPA');
            sprintf_s(tn, sizeof(tn), "PING %d PingOk==1", i); TEST(tn, pr.PingOk == 1);
            sprintf_s(tn, sizeof(tn), "PING %d RuntimeAllowed==0", i); TEST(tn, pr.RuntimeAllowed == 0);
            sprintf_s(tn, sizeof(tn), "PING %d FinalHardBlock==1", i); TEST(tn, pr.FinalHardBlock == 1);
            if (i > 1) {
                sprintf_s(tn, sizeof(tn), "PING %d Counter increased", i);
                TEST(tn, pr.Counter > prevCounter);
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
    if (tests_failed > 0) { printf("\nFAIL.\n"); return 1; }
    printf("\nOK: All IOCTL tests passed.\n");
    return 0;
}
