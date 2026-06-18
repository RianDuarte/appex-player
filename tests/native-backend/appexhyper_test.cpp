// APPEXPlayer - Native Hypervisor Driver Test
// appexhyper_test.exe
//
// Tests:
//   1. Open \\.\AppexHyper
//   2. IOCTL_APPEX_PING
//   3. IOCTL_APPEX_GET_VERSION
//   4. IOCTL_APPEX_GET_CAPABILITIES
//   5. Close handle
//
// Build (MSVC): cl /EHsc appexhyper_test.cpp
// Build (MinGW): g++ -o appexhyper_test.exe appexhyper_test.cpp -std=c++20 -O2 -m64 -lntdll
// Run: appexhyper_test.exe (Administrator recommended)

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

// Define NTSTATUS for MinGW compatibility
#ifndef NTSTATUS
typedef LONG NTSTATUS;
#endif

// IOCTL definitions
#define IOCTL_APPEX_PING             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VERSION      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_CAPABILITIES CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)


typedef struct _APPEX_DRIVER_VERSION {
    USHORT Major;
    USHORT Minor;
    USHORT Patch;
    USHORT Reserved;
    WCHAR  BuildDate[32];
    WCHAR  BuildTime[32];
} APPEX_DRIVER_VERSION;

typedef struct _APPEX_CPU_CAPABILITIES {
    BOOLEAN VmxSupported;
    BOOLEAN EptSupported;
    BOOLEAN UnrestrictedGuestSupported;
    BOOLEAN ApicvSupported;
    BOOLEAN Page1GSupported;
    BOOLEAN Page2MSupported;
    BOOLEAN MpxSupported;
    BOOLEAN SvpSupported;
    BOOLEAN NptSupported;
    BOOLEAN NripSupported;
    BOOLEAN NxSupported;
    BOOLEAN X2ApicSupported;
    BOOLEAN SmepSupported;
    BOOLEAN SmapSupported;
    BOOLEAN UmipSupported;
    UINT32  Stepping;
    UINT32  Model;
    UINT32  Family;
    UINT32  Type;
    UINT32  ExtendedFamily;
    UINT32  ExtendedModel;
    CHAR    VendorString[13];
    CHAR    BrandString[48];
    UINT32  MaxLeaf;
    UINT32  MaxExtendedLeaf;
    BOOLEAN RunningUnderHypervisor;
    CHAR    HypervisorVendor[13];
} APPEX_CPU_CAPABILITIES;

typedef struct _APPEX_PING_INPUT {
    ULONG  Magic;
    LARGE_INTEGER Timestamp;
} APPEX_PING_INPUT;

typedef struct _APPEX_PING_OUTPUT {
    ULONG   Magic;
    NTSTATUS DriverStatus;
    LARGE_INTEGER Timestamp;
    uintptr_t ProcessId;
    uintptr_t ThreadId;
} APPEX_PING_OUTPUT;


static int g_tests = 0;
static int g_passed = 0;
static int g_failed = 0;

#define TEST(name, cond) \
    do { \
        g_tests++; \
        printf("  %-45s ", name); \
        if (cond) { g_passed++; printf("[PASS]\n"); } \
        else { g_failed++; printf("[FAIL]\n"); } \
    } while(0)

const char* BoolStr(BOOLEAN b) {
    return b ? "YES" : "NO";
}

int main() {
    printf("========================================\n");
    printf(" APPEXPlayer - Driver Test\n");
    printf(" appexhyper_test.exe\n");
    printf("========================================\n\n");

    // ============================================================
    // Test 1: Open driver
    // ============================================================
    printf("[1] Opening \\\\.\\AppexHyper...\n");
    HANDLE hDriver = CreateFileW(
        L"\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    TEST("Driver handle opened", hDriver != INVALID_HANDLE_VALUE);

    if (hDriver == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        printf("\n  ERROR %lu: ", err);
        switch (err) {
            case ERROR_FILE_NOT_FOUND:
                printf("Driver not installed. Install appexhyper.sys first.\n");
                break;
            case ERROR_ACCESS_DENIED:
                printf("Access denied. Run as Administrator.\n");
                break;
            default:
                printf("Unknown error.\n");
                break;
        }
        printf("\n  To install driver:\n");
        printf("    1. Enable test signing: bcdedit /set testsigning on\n");
        printf("    2. Reboot\n");
        printf("    3. sc create APPEXHyper type= kernel binPath= C:\\path\\to\\appexhyper.sys\n");
        printf("    4. sc start APPEXHyper\n");
        printf("\n  Test cannot continue without driver.\n");
        return 1;
    }
    printf("\n");

    // ============================================================
    // Test 2: IOCTL_APPEX_PING
    // ============================================================
    printf("[2] IOCTL_APPEX_PING...\n");
    APPEX_PING_INPUT pingInput;
    APPEX_PING_OUTPUT pingOutput = {};
    DWORD bytesReturned = 0;

    pingInput.Magic = 0x41505045;  // "APPE"
    QueryPerformanceCounter(&pingInput.Timestamp);

    BOOL pingOk = DeviceIoControl(
        hDriver,
        IOCTL_APPEX_PING,
        &pingInput, sizeof(pingInput),
        &pingOutput, 128,
        &bytesReturned,
        NULL
    );

    TEST("PING DeviceIoControl", pingOk); if (!pingOk) printf("    GetLastError: %lu\n", GetLastError()); printf("    Output Magic: 0x%08X\n", pingOutput.Magic); printf("    Expected Magic: 0x41505045\n"); TEST("PING Magic matches", pingOutput.Magic == 0x41505045);
    if (pingOk) {
        printf("    Driver PID: %lu\n", pingOutput.ProcessId);
        printf("    Driver TID: %lu\n", pingOutput.ThreadId);
        printf("    Bytes returned: %lu\n", bytesReturned);
    }
    printf("\n");

    // ============================================================
    // Test 3: IOCTL_APPEX_GET_VERSION
    // ============================================================
    printf("[3] IOCTL_APPEX_GET_VERSION...\n");
    APPEX_DRIVER_VERSION version;
    bytesReturned = 0;

    BOOL verOk = DeviceIoControl(
        hDriver,
        IOCTL_APPEX_GET_VERSION,
        NULL, 0,
        &version, sizeof(version),
        &bytesReturned,
        NULL
    );

    TEST("VERSION succeeded", verOk && bytesReturned == sizeof(APPEX_DRIVER_VERSION));
    if (verOk) {
        printf("    Driver version: %u.%u.%u\n",
               version.Major, version.Minor, version.Patch);

        char dateStr[32] = {0};
        char timeStr[32] = {0};
        for (int i = 0; i < 31; i++) {
            dateStr[i] = (char)version.BuildDate[i];
            if (version.BuildDate[i] == 0) break;
        }
        for (int i = 0; i < 31; i++) {
            timeStr[i] = (char)version.BuildTime[i];
            if (version.BuildTime[i] == 0) break;
        }
        printf("    Build date: %s %s\n", dateStr, timeStr);
    }
    printf("\n");

    // ============================================================
    // Test 4: IOCTL_APPEX_GET_CAPABILITIES
    // ============================================================
    printf("[4] IOCTL_APPEX_GET_CAPABILITIES...\n");
    APPEX_CPU_CAPABILITIES caps;
    bytesReturned = 0;

    BOOL capsOk = DeviceIoControl(
        hDriver,
        IOCTL_APPEX_GET_CAPABILITIES,
        NULL, 0,
        &caps, sizeof(caps),
        &bytesReturned,
        NULL
    );

    TEST("CAPABILITIES succeeded", capsOk && bytesReturned == sizeof(APPEX_CPU_CAPABILITIES));
    if (capsOk) {
        printf("\n");
        printf("    CPU Information:\n");
        printf("      Vendor: %s\n", caps.VendorString);
        printf("      Brand:  %s\n", caps.BrandString);
        printf("      Family: %u, Model: %u, Stepping: %u\n",
               caps.Family, caps.Model, caps.Stepping);
        printf("\n");
        printf("    Virtualization Support:\n");
        printf("      Intel VMX:         %s\n", BoolStr(caps.VmxSupported));
        printf("      Intel EPT:         %s\n", BoolStr(caps.EptSupported));
        printf("      Unrestricted Guest: %s\n", BoolStr(caps.UnrestrictedGuestSupported));
        printf("      APICv:             %s\n", BoolStr(caps.ApicvSupported));
        printf("      AMD SVM:           %s\n", BoolStr(caps.SvpSupported));
        printf("      AMD NPT:           %s\n", BoolStr(caps.NptSupported));
        printf("      AMD NRIP:          %s\n", BoolStr(caps.NripSupported));
        printf("\n");
        printf("    Memory Support:\n");
        printf("      1GB Pages:         %s\n", BoolStr(caps.Page1GSupported));
        printf("      2MB Pages:         %s\n", BoolStr(caps.Page2MSupported));
        printf("      NX:                %s\n", BoolStr(caps.NxSupported));
        printf("\n");
        printf("    Security Features:\n");
        printf("      SMEP:              %s\n", BoolStr(caps.SmepSupported));
        printf("      SMAP:              %s\n", BoolStr(caps.SmapSupported));
        printf("      UMIP:              %s\n", BoolStr(caps.UmipSupported));
        printf("\n");
        printf("    Hypervisor:\n");
        printf("      Running under HV:  %s\n", BoolStr(caps.RunningUnderHypervisor));
        printf("      HV Vendor:         %s\n", caps.HypervisorVendor);
    }
    printf("\n");

    // ============================================================
    // Test 5: Close driver
    // ============================================================
    printf("[5] Closing driver handle...\n");
    BOOL closeOk = CloseHandle(hDriver);
    TEST("Handle closed", closeOk);
    printf("\n");

    // ============================================================
    // Results
    // ============================================================
    printf("========================================\n");
    printf(" RESULTS\n");
    printf("========================================\n");
    printf("  Total:  %d\n", g_tests);
    printf("  Passed: %d\n", g_passed);
    printf("  Failed: %d\n", g_failed);
    printf("========================================\n");

    if (g_failed == 0) {
        printf("\nAll tests passed! Driver is operational.\n");
    } else {
        printf("\nSome tests failed. Check driver installation.\n");
    }

    return g_failed > 0 ? 1 : 0;
}





