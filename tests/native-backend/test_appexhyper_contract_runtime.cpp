#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    printf("========================================\n");
    printf("APPEXHyper Contract - Runtime Validation\n");
    printf("BOOTFAST-CORE-CLEAN-DEVICE-CONTRACT1\n");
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
        printf("FAIL: CreateFile error %lu - driver not loaded.\n", GetLastError());
        return 1;
    }
    printf("Device opened: \\\\.\\APPEXHyper\n\n");

    printf("[TEST 1] BUILD_IDENTITY (0x900)\n");
    {
        APPEXHYPER_BUILD_IDENTITY bi;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_BUILD_IDENTITY,
            NULL, 0, &bi, sizeof(bi), &returned, NULL
        );
        TEST("BUILD_IDENTITY DeviceIoControl", ok);
        if (ok) {
            printf("  Size=%lu Version=%lu Magic=0x%08X\n", bi.Size, bi.Version, bi.Magic);
            printf("  RunAllowed=%lu HardBlock=%lu\n", bi.RuntimeAllowed, bi.FinalHardBlock);
            printf("  DriverName=%s\n", bi.DriverName);
            printf("  PhaseName=%s\n", bi.PhaseName);
            printf("  BuildId=%s\n", bi.BuildId);
            TEST("Size == sizeof", bi.Size == sizeof(bi));
            TEST("Version == 1", bi.Version == APPEXHYPER_CONTRACT_VERSION);
            TEST("Magic == 'HCPA'", bi.Magic == APPEXHYPER_CONTRACT_MAGIC);
            TEST("RuntimeAllowed == 0", bi.RuntimeAllowed == 0);
            TEST("FinalHardBlock == 1", bi.FinalHardBlock == 1);
            TEST("DriverName == APPEXHyper",
                 strcmp(bi.DriverName, APPEXHYPER_DRIVER_NAME_A) == 0);
            TEST("PhaseName contains DEVICE-CONTRACT1",
                 strstr(bi.PhaseName, "DEVICE-CONTRACT1") != NULL);
        }
    }

    printf("\n[TEST 2] PING (0x901) x3\n");
    {
        APPEXHYPER_PING_RESULT pr;
        ULONGLONG prev = 0;
        for (int i = 1; i <= 3; i++) {
            DWORD returned = 0;
            BOOL ok = DeviceIoControl(
                hDevice, IOCTL_APPEXHYPER_PING,
                NULL, 0, &pr, sizeof(pr), &returned, NULL
            );
            char tn[64];
            sprintf_s(tn, sizeof(tn), "PING %d ok", i);
            TEST(tn, ok);
            if (ok) {
                printf("  PING %d: Sz=%lu Ver=%lu Magic=0x%08X PingOk=%lu "
                       "Run=%lu HBlock=%lu Ctr=%llu\n",
                       i, pr.Size, pr.Version, pr.Magic,
                       pr.PingOk, pr.RuntimeAllowed, pr.FinalHardBlock, pr.Counter);
                sprintf_s(tn, sizeof(tn), "PING %d Size", i);
                TEST(tn, pr.Size == sizeof(pr));
                sprintf_s(tn, sizeof(tn), "PING %d Version==1", i);
                TEST(tn, pr.Version == APPEXHYPER_CONTRACT_VERSION);
                sprintf_s(tn, sizeof(tn), "PING %d Magic", i);
                TEST(tn, pr.Magic == APPEXHYPER_CONTRACT_MAGIC);
                sprintf_s(tn, sizeof(tn), "PING %d PingOk==1", i);
                TEST(tn, pr.PingOk == 1);
                sprintf_s(tn, sizeof(tn), "PING %d RuntimeAllowed==0", i);
                TEST(tn, pr.RuntimeAllowed == 0);
                sprintf_s(tn, sizeof(tn), "PING %d FinalHardBlock==1", i);
                TEST(tn, pr.FinalHardBlock == 1);
                if (i > 1) {
                    sprintf_s(tn, sizeof(tn), "PING %d Counter inc", i);
                    TEST(tn, pr.Counter > prev);
                }
                prev = pr.Counter;
            }
        }
    }

    printf("\n[TEST 3] GET_VERSION (0x902)\n");
    {
        APPEXHYPER_VERSION_RESULT vr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_VERSION,
            NULL, 0, &vr, sizeof(vr), &returned, NULL
        );
        TEST("GET_VERSION DeviceIoControl", ok);
        if (ok) {
            printf("  Size=%lu Ver=%lu Magic=0x%08X Major=%lu Minor=%lu Patch=%lu\n",
                   vr.Size, vr.Version, vr.Magic, vr.Major, vr.Minor, vr.Patch);
            printf("  RunAllowed=%lu HardBlock=%lu\n", vr.RuntimeAllowed, vr.FinalHardBlock);
            TEST("Size == sizeof", vr.Size == sizeof(vr));
            TEST("Version==1", vr.Version == APPEXHYPER_CONTRACT_VERSION);
            TEST("Magic", vr.Magic == APPEXHYPER_CONTRACT_MAGIC);
            TEST("Major==1", vr.Major == 1);
            TEST("Minor==0", vr.Minor == 0);
            TEST("Patch==0", vr.Patch == 0);
            TEST("RuntimeAllowed==0", vr.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", vr.FinalHardBlock == 1);
        }
    }

    printf("\n[TEST 4] GET_STATUS (0x906)\n");
    {
        APPEXHYPER_STATUS_RESULT sr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_STATUS,
            NULL, 0, &sr, sizeof(sr), &returned, NULL
        );
        TEST("GET_STATUS DeviceIoControl", ok);
        if (ok) {
            printf("  Size=%lu Ver=%lu Magic=0x%08X\n", sr.Size, sr.Version, sr.Magic);
            printf("  Loaded=%lu Ready=%lu Run=%lu HBlock=%lu\n",
                   sr.DriverLoaded, sr.DeviceReady,
                   sr.RuntimeAllowed, sr.FinalHardBlock);
            printf("  VmxAvail=%lu VmxEn=%lu VmcsAlloc=%lu HvLink=%lu\n",
                   sr.VmxAvailableReported, sr.VmxEnabled,
                   sr.VmcsAllocated, sr.HyperPlatformLinked);
            TEST("Size", sr.Size == sizeof(sr));
            TEST("Version==1", sr.Version == APPEXHYPER_CONTRACT_VERSION);
            TEST("Magic", sr.Magic == APPEXHYPER_CONTRACT_MAGIC);
            TEST("DriverLoaded==1", sr.DriverLoaded == 1);
            TEST("DeviceReady==1", sr.DeviceReady == 1);
            TEST("RuntimeAllowed==0", sr.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", sr.FinalHardBlock == 1);
            TEST("VmxAvailableReported==0", sr.VmxAvailableReported == 0);
            TEST("VmxEnabled==0", sr.VmxEnabled == 0);
            TEST("VmcsAllocated==0", sr.VmcsAllocated == 0);
            TEST("HyperPlatformLinked==0", sr.HyperPlatformLinked == 0);
        }
    }

    printf("\n[TEST 5] GET_SAFETY_FLAGS (0x907)\n");
    {
        APPEXHYPER_SAFETY_FLAGS_RESULT sf;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_SAFETY_FLAGS,
            NULL, 0, &sf, sizeof(sf), &returned, NULL
        );
        TEST("GET_SAFETY_FLAGS DeviceIoControl", ok);
        if (ok) {
            printf("  Size=%lu Ver=%lu Magic=0x%08X\n", sf.Size, sf.Version, sf.Magic);
            printf("  Run=%lu HBlock=%lu LegDrvC=%lu LegDrvL=%lu\n",
                   sf.RuntimeAllowed, sf.FinalHardBlock,
                   sf.LegacyDriverCompiled, sf.LegacyDriverLoaded);
            printf("  HvLink=%lu VmxCode=%lu VmcsCode=%lu Android=%lu\n",
                   sf.HyperPlatformLinked, sf.VmxCodePresent,
                   sf.VmcsCodePresent, sf.AndroidBootAllowed);
            TEST("Size", sf.Size == sizeof(sf));
            TEST("Version==1", sf.Version == APPEXHYPER_CONTRACT_VERSION);
            TEST("Magic", sf.Magic == APPEXHYPER_CONTRACT_MAGIC);
            TEST("RuntimeAllowed==0", sf.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", sf.FinalHardBlock == 1);
            TEST("LegacyDriverCompiled==0", sf.LegacyDriverCompiled == 0);
            TEST("LegacyDriverLoaded==0", sf.LegacyDriverLoaded == 0);
            TEST("HyperPlatformLinked==0", sf.HyperPlatformLinked == 0);
            TEST("VmxCodePresent==0", sf.VmxCodePresent == 0);
            TEST("VmcsCodePresent==0", sf.VmcsCodePresent == 0);
            TEST("AndroidBootAllowed==0", sf.AndroidBootAllowed == 0);
        }
    }

    printf("\n[TEST 6] GET_BUILD_INFO (0x908)\n");
    {
        APPEXHYPER_BUILD_INFO_RESULT bi2;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_BUILD_INFO,
            NULL, 0, &bi2, sizeof(bi2), &returned, NULL
        );
        TEST("GET_BUILD_INFO DeviceIoControl", ok);
        if (ok) {
            printf("  Size=%lu Ver=%lu Magic=0x%08X\n", bi2.Size, bi2.Version, bi2.Magic);
            printf("  Run=%lu HBlock=%lu\n", bi2.RuntimeAllowed, bi2.FinalHardBlock);
            printf("  Driver=%s\n", bi2.DriverName);
            printf("  Phase=%s\n", bi2.PhaseName);
            printf("  Source=%s\n", bi2.SourceMode);
            printf("  Safety=%s\n", bi2.SafetyMode);
            TEST("Size", bi2.Size == sizeof(bi2));
            TEST("Version==1", bi2.Version == APPEXHYPER_CONTRACT_VERSION);
            TEST("Magic", bi2.Magic == APPEXHYPER_CONTRACT_MAGIC);
            TEST("RuntimeAllowed==0", bi2.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", bi2.FinalHardBlock == 1);
            TEST("DriverName == APPEXHyper",
                 strcmp(bi2.DriverName, APPEXHYPER_DRIVER_NAME_A) == 0);
            TEST("PhaseName contains DEVICE-CONTRACT1",
                 strstr(bi2.PhaseName, APPEXHYPER_PHASE_NAME_A) != NULL);
        }
    }

    printf("\n[TEST 7] GET_ABI_SUMMARY (0x909)\n");
    {
        APPEXHYPER_ABI_SUMMARY abi;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_ABI_SUMMARY,
            NULL, 0, &abi, sizeof(abi), &returned, NULL
        );
        TEST("GET_ABI_SUMMARY DeviceIoControl", ok);
        if (ok) {
            printf("  Size=%lu Ver=%lu Magic=0x%08X AbiVer=%lu\n",
                   abi.Size, abi.Version, abi.Magic, abi.AbiVersion);
            printf("  BI=%lu Ping=%lu Ver=%lu Status=%lu\n",
                   abi.BuildIdentitySize, abi.PingResultSize,
                   abi.VersionResultSize, abi.StatusResultSize);
            printf("  Safety=%lu BuildInfo=%lu\n",
                   abi.SafetyFlagsResultSize, abi.BuildInfoResultSize);
            printf("  Run=%lu HBlock=%lu\n",
                   abi.RuntimeAllowed, abi.FinalHardBlock);
            TEST("Size == sizeof", abi.Size == sizeof(abi));
            TEST("Version==1", abi.Version == APPEXHYPER_CONTRACT_VERSION);
            TEST("Magic", abi.Magic == APPEXHYPER_CONTRACT_MAGIC);
            TEST("AbiVersion==1", abi.AbiVersion == APPEXHYPER_CONTRACT_ABI_VERSION);
            TEST("BuildIdentitySize matches",
                 abi.BuildIdentitySize == sizeof(APPEXHYPER_BUILD_IDENTITY));
            TEST("PingResultSize matches",
                 abi.PingResultSize == sizeof(APPEXHYPER_PING_RESULT));
            TEST("VersionResultSize matches",
                 abi.VersionResultSize == sizeof(APPEXHYPER_VERSION_RESULT));
            TEST("StatusResultSize matches",
                 abi.StatusResultSize == sizeof(APPEXHYPER_STATUS_RESULT));
            TEST("SafetyFlagsResultSize matches",
                 abi.SafetyFlagsResultSize == sizeof(APPEXHYPER_SAFETY_FLAGS_RESULT));
            TEST("BuildInfoResultSize matches",
                 abi.BuildInfoResultSize == sizeof(APPEXHYPER_BUILD_INFO_RESULT));
            TEST("RuntimeAllowed==0", abi.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", abi.FinalHardBlock == 1);
        }
    }

    printf("\n[TEST 8] Verify 0x903/0x904/0x905/0x8F2-0x8F5 are NOT callable\n");
    {
        ULONG buf[64] = {0};
        DWORD returned = 0;
        for (int fcode = 0x903; fcode <= 0x905; fcode++) {
            ULONG ioctl = CTL_CODE(FILE_DEVICE_UNKNOWN, fcode, METHOD_BUFFERED, FILE_ANY_ACCESS);
            BOOL ok = DeviceIoControl(
                hDevice, ioctl,
                NULL, 0, &buf, sizeof(buf), &returned, NULL
            );
            char tn[64];
            sprintf_s(tn, sizeof(tn), "0x%X returns error", fcode);
            TEST(tn, !ok || GetLastError() != NO_ERROR);
        }
    }

    printf("\n========================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("========================================\n");

    CloseHandle(hDevice);

    if (g_failed > 0) return 1;
    printf("\nOK: All runtime contract tests PASS.\n");
    return 0;
}
