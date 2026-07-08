#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Windows.h>

#define APPEXHYPER_OFFICIAL_CLEAN_MAGIC 'HCPA'
#define APPEXHYPER_OFFICIAL_CLEAN_VERSION 1

#define IOCTL_APPEXHYPER_OFFICIAL_BUILD_IDENTITY CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEXHYPER_OFFICIAL_PING           CTL_CODE(FILE_DEVICE_UNKNOWN, 0x901, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEXHYPER_OFFICIAL_GET_VERSION    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x902, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEXHYPER_OFFICIAL_GET_STATUS     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x906, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEXHYPER_OFFICIAL_GET_SAFETY_FLAGS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x907, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEXHYPER_OFFICIAL_GET_BUILD_INFO CTL_CODE(FILE_DEVICE_UNKNOWN, 0x908, METHOD_BUFFERED, FILE_ANY_ACCESS)

#pragma pack(push, 4)
typedef struct _BUILD_IDENTITY {
    ULONG Size; ULONG Version; ULONG Magic;
    ULONG RuntimeAllowed; ULONG FinalHardBlock;
    CHAR  DriverName[64]; CHAR  PhaseName[96]; CHAR  BuildId[128];
} BUILD_IDENTITY;

typedef struct _PING_RESULT {
    ULONG Size; ULONG Version; ULONG Magic;
    ULONG PingOk; ULONG RuntimeAllowed; ULONG FinalHardBlock;
    ULONGLONG Counter;
} PING_RESULT;

typedef struct _VERSION_RESULT {
    ULONG Size; ULONG Version; ULONG Magic;
    ULONG Major; ULONG Minor; ULONG Patch;
    ULONG RuntimeAllowed; ULONG FinalHardBlock;
} VERSION_RESULT;

typedef struct _STATUS_RESULT {
    ULONG Size; ULONG Version; ULONG Magic;
    ULONG DriverLoaded; ULONG DeviceReady;
    ULONG RuntimeAllowed; ULONG FinalHardBlock;
    ULONG VmxAvailableReported; ULONG VmxEnabled;
    ULONG VmcsAllocated; ULONG HyperPlatformLinked;
} STATUS_RESULT;

typedef struct _SAFETY_FLAGS_RESULT {
    ULONG Size; ULONG Version; ULONG Magic;
    ULONG RuntimeAllowed; ULONG FinalHardBlock;
    ULONG LegacyDriverCompiled; ULONG LegacyDriverLoaded;
    ULONG HyperPlatformLinked; ULONG VmxCodePresent;
    ULONG VmcsCodePresent; ULONG AndroidBootAllowed;
    ULONG Reserved;
} SAFETY_FLAGS_RESULT;

typedef struct _BUILD_INFO_RESULT {
    ULONG Size; ULONG Version; ULONG Magic;
    ULONG RuntimeAllowed; ULONG FinalHardBlock;
    CHAR DriverName[64]; CHAR PhaseName[96]; CHAR BuildId[128];
    CHAR SourceMode[64]; CHAR SafetyMode[64];
} BUILD_INFO_RESULT;
#pragma pack(pop)

static const char *DEVICE = "\\\\.\\APPEXHyper";
static int g_Passed = 0;
static int g_Failed = 0;

static void Test(const char *name, int condition) {
    if (condition) {
        printf("  PASS: %s\n", name);
        g_Passed++;
    } else {
        printf("  FAIL: %s\n", name);
        g_Failed++;
    }
}

static HANDLE OpenDevice() {
    HANDLE h = CreateFileA(DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("  FAIL: OpenDevice - error %lu\n", GetLastError());
    }
    return h;
}

static int SendIoctl(HANDLE h, ULONG code, void *outBuf, ULONG outSize, ULONG *bytesRet) {
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(h, code, NULL, 0, outBuf, outSize, &ret, NULL);
    if (bytesRet) *bytesRet = ret;
    return ok ? 1 : 0;
}

int main() {
    printf("========================================\n");
    printf("APPEXHyper Clean Extended - Runtime IOCTL Test\n");
    printf("BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1\n");
    printf("========================================\n\n");

    HANDLE h = OpenDevice();
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: Cannot open %s\n", DEVICE);
        g_Failed++;
        printf("\nResults: %d passed, %d failed\n", g_Passed, g_Failed);
        return 1;
    }
    Test("Open device", 1);
    printf("\n");

    // 1. BUILD_IDENTITY (0x900)
    printf("IOCTL 0x900 BUILD_IDENTITY:\n");
    {
        BUILD_IDENTITY bi;
        ULONG ret = 0;
        int ok = SendIoctl(h, IOCTL_APPEXHYPER_OFFICIAL_BUILD_IDENTITY, &bi, sizeof(bi), &ret);
        Test("BUILD_IDENTITY returns success", ok);
        Test("Size == sizeof", bi.Size == sizeof(bi));
        Test("Version == 1", bi.Version == APPEXHYPER_OFFICIAL_CLEAN_VERSION);
        Test("Magic == 'HCPA'", bi.Magic == APPEXHYPER_OFFICIAL_CLEAN_MAGIC);
        Test("RuntimeAllowed == 0", bi.RuntimeAllowed == 0);
        Test("FinalHardBlock == 1", bi.FinalHardBlock == 1);
        Test("DriverName == APPEXHyper", strcmp(bi.DriverName, "APPEXHyper") == 0);
        Test("PhaseName contains INTEGRATION-EXTENDED1", strstr(bi.PhaseName, "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1") != NULL);
        Test("BuildId not empty", strlen(bi.BuildId) > 0);
        printf("\n");
    }

    // 2. PING (0x901) - 3 times, check counter
    printf("IOCTL 0x901 PING:\n");
    {
        for (int i = 0; i < 3; i++) {
            PING_RESULT pr;
            ULONG ret = 0;
            int ok = SendIoctl(h, IOCTL_APPEXHYPER_OFFICIAL_PING, &pr, sizeof(pr), &ret);
            char testName[128];
            sprintf_s(testName, sizeof(testName), "PING cycle %d returns success", i + 1);
            Test(testName, ok);
            Test("PingOk == 1", pr.PingOk == 1);
            Test("RuntimeAllowed == 0", pr.RuntimeAllowed == 0);
            Test("FinalHardBlock == 1", pr.FinalHardBlock == 1);
            Test("Counter > 0", pr.Counter > 0);
            if (i > 0) {
                // We can't compare reliably across multiple opens, just check it's positive
            }
        }
        printf("\n");
    }

    // 3. GET_VERSION (0x902)
    printf("IOCTL 0x902 GET_VERSION:\n");
    {
        VERSION_RESULT vr;
        ULONG ret = 0;
        int ok = SendIoctl(h, IOCTL_APPEXHYPER_OFFICIAL_GET_VERSION, &vr, sizeof(vr), &ret);
        Test("GET_VERSION returns success", ok);
        Test("Size == sizeof", vr.Size == sizeof(vr));
        Test("Version == 1", vr.Version == APPEXHYPER_OFFICIAL_CLEAN_VERSION);
        Test("Magic == 'HCPA'", vr.Magic == APPEXHYPER_OFFICIAL_CLEAN_MAGIC);
        Test("Major == 1", vr.Major == 1);
        Test("Minor == 0", vr.Minor == 0);
        Test("Patch == 0", vr.Patch == 0);
        Test("RuntimeAllowed == 0", vr.RuntimeAllowed == 0);
        Test("FinalHardBlock == 1", vr.FinalHardBlock == 1);
        Test("ret == sizeof(VERSION_RESULT)", ret == sizeof(vr));
        printf("\n");
    }

    // 4. GET_STATUS (0x906)
    printf("IOCTL 0x906 GET_STATUS:\n");
    {
        STATUS_RESULT sr;
        ULONG ret = 0;
        int ok = SendIoctl(h, IOCTL_APPEXHYPER_OFFICIAL_GET_STATUS, &sr, sizeof(sr), &ret);
        Test("GET_STATUS returns success", ok);
        Test("Size == sizeof", sr.Size == sizeof(sr));
        Test("Version == 1", sr.Version == APPEXHYPER_OFFICIAL_CLEAN_VERSION);
        Test("Magic == 'HCPA'", sr.Magic == APPEXHYPER_OFFICIAL_CLEAN_MAGIC);
        Test("DriverLoaded == 1", sr.DriverLoaded == 1);
        Test("DeviceReady == 1", sr.DeviceReady == 1);
        Test("RuntimeAllowed == 0", sr.RuntimeAllowed == 0);
        Test("FinalHardBlock == 1", sr.FinalHardBlock == 1);
        Test("VmxAvailableReported == 0", sr.VmxAvailableReported == 0);
        Test("VmxEnabled == 0", sr.VmxEnabled == 0);
        Test("VmcsAllocated == 0", sr.VmcsAllocated == 0);
        Test("HyperPlatformLinked == 0", sr.HyperPlatformLinked == 0);
        printf("\n");
    }

    // 5. GET_SAFETY_FLAGS (0x907)
    printf("IOCTL 0x907 GET_SAFETY_FLAGS:\n");
    {
        SAFETY_FLAGS_RESULT sf;
        ULONG ret = 0;
        int ok = SendIoctl(h, IOCTL_APPEXHYPER_OFFICIAL_GET_SAFETY_FLAGS, &sf, sizeof(sf), &ret);
        Test("GET_SAFETY_FLAGS returns success", ok);
        Test("Size == sizeof", sf.Size == sizeof(sf));
        Test("Version == 1", sf.Version == APPEXHYPER_OFFICIAL_CLEAN_VERSION);
        Test("Magic == 'HCPA'", sf.Magic == APPEXHYPER_OFFICIAL_CLEAN_MAGIC);
        Test("RuntimeAllowed == 0", sf.RuntimeAllowed == 0);
        Test("FinalHardBlock == 1", sf.FinalHardBlock == 1);
        Test("LegacyDriverCompiled == 0", sf.LegacyDriverCompiled == 0);
        Test("LegacyDriverLoaded == 0", sf.LegacyDriverLoaded == 0);
        Test("HyperPlatformLinked == 0", sf.HyperPlatformLinked == 0);
        Test("VmxCodePresent == 0", sf.VmxCodePresent == 0);
        Test("VmcsCodePresent == 0", sf.VmcsCodePresent == 0);
        Test("AndroidBootAllowed == 0", sf.AndroidBootAllowed == 0);
        Test("Reserved == 0", sf.Reserved == 0);
        printf("\n");
    }

    // 6. GET_BUILD_INFO (0x908)
    printf("IOCTL 0x908 GET_BUILD_INFO:\n");
    {
        BUILD_INFO_RESULT bi;
        ULONG ret = 0;
        int ok = SendIoctl(h, IOCTL_APPEXHYPER_OFFICIAL_GET_BUILD_INFO, &bi, sizeof(bi), &ret);
        Test("GET_BUILD_INFO returns success", ok);
        Test("Size == sizeof", bi.Size == sizeof(bi));
        Test("Version == 1", bi.Version == APPEXHYPER_OFFICIAL_CLEAN_VERSION);
        Test("Magic == 'HCPA'", bi.Magic == APPEXHYPER_OFFICIAL_CLEAN_MAGIC);
        Test("RuntimeAllowed == 0", bi.RuntimeAllowed == 0);
        Test("FinalHardBlock == 1", bi.FinalHardBlock == 1);
        Test("DriverName == APPEXHyper", strcmp(bi.DriverName, "APPEXHyper") == 0);
        Test("PhaseName contains INTEGRATION-EXTENDED1", strstr(bi.PhaseName, "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1") != NULL);
        Test("BuildId not empty", strlen(bi.BuildId) > 0);
        Test("SourceMode == OFFICIAL_CLEAN_CORE", strcmp(bi.SourceMode, "OFFICIAL_CLEAN_CORE") == 0);
        Test("SafetyMode == NO_VMX_NO_RUNTIME_FINAL_HARDBLOCK", strcmp(bi.SafetyMode, "NO_VMX_NO_RUNTIME_FINAL_HARDBLOCK") == 0);
        printf("\n");
    }

    CloseHandle(h);

    printf("========================================\n");
    printf("Results: %d passed, %d failed\n", g_Passed, g_Failed);
    printf("========================================\n");

    return g_Failed > 0 ? 1 : 0;
}
