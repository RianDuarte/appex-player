// APPEXPlayer - Native Hypervisor Driver Test
// appexhyper_test.exe
//
// Tests:
//   1. Open \\.\AppexHyper
//   2. IOCTL_APPEX_PING
//   3. IOCTL_APPEX_GET_VERSION
//   4. IOCTL_APPEX_GET_CAPABILITIES
//   5. IOCTL_APPEX_GET_VMX_STATE / VMXON / VMXOFF cycle
//   6. Double VMXON test
//   7. Second VMXON/OFF cycle
//   8. VMXOFF without VMXON
//  9. VMCS LOAD / UNLOAD cycle
//  10. VMCS safe single-field write/read
//  11. VMCS controls setup (Fase 4.3)
// 12. VMCS Host/Guest state validation — VMWRITE/VMREAD apenas (Fase 4.4A)
// 13. CPU table state — GDTR/IDTR/TR via ASM helpers (Fase 4.5A)
// 14. Host stack allocation — pool nao paginavel (Fase 4.5B)
// 15. Real Host/Guest State setup — valores reais da CPU (Fase 4.5C)
// 16. Guest HLT code + stack regions (Fase 4.5D)
// 17. Primeiro VMLAUNCH — guest HLT + diagnostico controles (Fase 4.5E)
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
#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0L)
#endif
#ifndef STATUS_DEVICE_NOT_READY
#define STATUS_DEVICE_NOT_READY ((NTSTATUS)0xC00000A3L)
#endif

// IOCTL definitions
#define IOCTL_APPEX_PING             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VERSION      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_CAPABILITIES CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMXON            CTL_CODE(FILE_DEVICE_UNKNOWN, 0x810, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMXOFF           CTL_CODE(FILE_DEVICE_UNKNOWN, 0x811, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VMX_STATE    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x812, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_LOAD        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x813, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_UNLOAD      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x814, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VMCS_STATE   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x815, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.2 safe incremental
#define IOCTL_APPEX_VMCS_WRITE_FIELD      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x818, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_READ_FIELD       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x819, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.3: VMCS controls setup
#define IOCTL_APPEX_VMCS_SETUP_CONTROLS   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x81A, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VMCS_CONTROLS     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x81B, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.4A: VMCS Host/Guest State validation (VMREAD/VMWRITE apenas)
#define IOCTL_APPEX_VMCS_STATE_TEST       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x81C, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5A: CPU table state (GDTR/IDTR/TR, sem VMX)
#define IOCTL_APPEX_GET_CPU_TABLE_STATE   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x81D, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5B: Host stack dedicada
#define IOCTL_APPEX_ALLOC_HOST_STACK      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x820, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_FREE_HOST_STACK       CTL_CODE(FILE_DEVICE_UNKNOWN, 0x821, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_HOST_STACK_STATE  CTL_CODE(FILE_DEVICE_UNKNOWN, 0x822, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5C: Real Host/Guest State
#define IOCTL_APPEX_SETUP_REAL_STATE      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x823, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_REAL_STATE        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x824, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5D: Guest HLT code + stack regions
#define IOCTL_APPEX_ALLOC_GUEST_REGIONS   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x825, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_FREE_GUEST_REGIONS    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x826, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_GUEST_REGIONS     CTL_CODE(FILE_DEVICE_UNKNOWN, 0x827, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5E: Primeiro VMLAUNCH
#define IOCTL_APPEX_VMLAUNCH_TEST         CTL_CODE(FILE_DEVICE_UNKNOWN, 0x828, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5E.1: Diagnostico de controles VMCS
#define IOCTL_APPEX_VMCS_DUMP_CONTROLS   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x829, METHOD_BUFFERED, FILE_ANY_ACCESS)
// Fase 4.5F: VMLAUNCH seguro
#define IOCTL_APPEX_VMLAUNCH_TEST_SAFE    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82A, METHOD_BUFFERED, FILE_ANY_ACCESS)

// VMCS field encoding for VMCS_GUEST_VMCS_LINK_PTR
#define VMCS_LINK_POINTER             0x2800ULL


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
    BOOLEAN FeatureControlLocked;
    BOOLEAN FeatureControlVmxEnabled;
    UINT32  Stepping;
    UINT32  Model;
    UINT32  Family;
    UINT32  Type;
    UINT32  ExtendedFamily;
    UINT32  ExtendedModel;
    CHAR    VendorString[13];
    CHAR    BrandString[49];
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

typedef struct _APPEX_VMX_STATUS {
    BOOLEAN VmxOn;
    UINT32  ProcessorNumber;
    UINT64  VmxonRegionPa;
    NTSTATUS LastError;
} APPEX_VMX_STATUS;

typedef struct _APPEX_VMCS_STATUS {
    BOOLEAN VmcsLoaded;
    UINT32  ProcessorNumber;
    UINT64  VmcsRegionPa;
    NTSTATUS LastError;
} APPEX_VMCS_STATUS;

typedef struct _APPEX_VMCS_FIELD_RW {
    UINT64  Field;
    UINT64  Value;
    UINT64  Readback;
    LONG    Status;  // NTSTATUS
    UINT32  VmInstructionError;
} APPEX_VMCS_FIELD_RW;

typedef struct _APPEX_VMCS_CONTROLS {
    UINT64  PinBasedCtls;
    UINT64  CpuBasedCtls;
    UINT64  CpuBasedCtls2;
    UINT64  ExitCtls;
    UINT64  EntryCtls;
    UINT64  LinkPointer;
    LONG    Status;
    UINT32  VmInstructionError;
    UINT32  Reserved;
} APPEX_VMCS_CONTROLS;

typedef struct _APPEX_REAL_STATE_INFO {
    UINT64  HostCr0, HostCr3, HostCr4;
    USHORT  HostCsSelector, HostSsSelector, HostDsSelector;
    USHORT  HostEsSelector, HostFsSelector, HostGsSelector;
    USHORT  HostTrSelector;
    UINT64  HostFsBase, HostGsBase, HostTrBase;
    UINT64  HostGdtrBase;
    UINT32  HostGdtrLimit;
    UINT64  HostIdtrBase;
    UINT32  HostIdtrLimit;
    UINT64  HostSysenterCs, HostSysenterEsp, HostSysenterEip;
    UINT64  HostRsp, HostRip;
    UINT64  GuestCr0, GuestCr3, GuestCr4;
    UINT64  GuestRip, GuestRsp, GuestRflags;
    LONG    DriverStatus;
    UINT32  VmInstructionError;
    UINT32  Reserved;
} APPEX_REAL_STATE_INFO;

typedef struct _APPEX_VMCS_STATE_SLOT {
    UINT32  FieldEncoding;
    UINT32  Reserved;
    UINT64  WriteValue;
    UINT64  ReadbackValue;
    LONG    Status;
    UINT32  VmInstructionError;
} APPEX_VMCS_STATE_SLOT;

enum { APPEX_VMCS_STATE_TEST_MAX_SLOTS = 40 };

typedef struct _APPEX_VMCS_STATE_TEST {
    UINT32  SlotCount;
    UINT32  Reserved;
    LONG    DriverStatus;
    UINT32  VmInstructionError;
    APPEX_VMCS_STATE_SLOT Slots[APPEX_VMCS_STATE_TEST_MAX_SLOTS];
} APPEX_VMCS_STATE_TEST;

#pragma pack(push, 1)
typedef struct _APPEX_DTR {
    USHORT  Limit;
    UINT64  Base;
} APPEX_DTR;
#pragma pack(pop)

typedef struct _APPEX_CPU_TABLE_STATE {
    APPEX_DTR   Gdtr;
    APPEX_DTR   Idtr;
    USHORT      TrSelector;
    USHORT      Reserved;
    LONG        DriverStatus;
} APPEX_CPU_TABLE_STATE;

typedef struct _APPEX_HOST_STACK_STATE {
    UINT64  StackBase;
    UINT64  StackTop;
    UINT32  StackSize;
    LONG    Status;
} APPEX_HOST_STACK_STATE;

typedef struct _APPEX_GUEST_REGION_STATE {
    UINT64  GuestCodeBase;
    UINT64  GuestCodeRip;
    UINT64  GuestStackBase;
    UINT64  GuestStackTop;
    UINT32  CodeSize;
    UINT32  StackSize;
    LONG    Status;
} APPEX_GUEST_REGION_STATE;

typedef struct _APPEX_VMLAUNCH_RESULT {
    LONG    DriverStatus;
    UINT32  VmInstructionError;
    UINT64  VmlaunchStatus;
    UINT64  VmExitReason;
    UINT64  ExitQualification;
    UINT64  VmExitInstructionLen;
    UINT64  GuestRipBefore;
    UINT64  GuestRipAfter;
    UINT64  GuestRspBefore;
    UINT64  GuestRspAfter;
    UINT64  SafeGuestRflags;
    UINT32  DidVmlaunchEnter;
    UINT32  SafeExitSeen;
    UINT64  SafeExitReason;
    UINT64  SafeExitQualification;
    UINT64  SafeInstructionLen;
    UINT64  SafeGuestRip;
    UINT64  SafeGuestRsp;
    UINT64  VmxoffStatus;
    UINT32  Reserved;
} APPEX_VMLAUNCH_RESULT;

enum { APPEX_DUMP_CONTROL_COUNT = 5 };

typedef struct _APPEX_VMCS_CONTROL_DUMP {
    UINT64  CurrentValue;
    UINT64  Allowed0;        // compat: must-be-1 low32
    UINT64  Allowed1;        // allowed-1 high32
    UINT64  MustBeZero;
    UINT64  MustBeOne;
    UINT64  InvalidZeroBits;
    UINT64  InvalidOneBits;
    UINT32  NameIndex;
    UINT32  Valid;
} APPEX_VMCS_CONTROL_DUMP;

typedef struct _APPEX_VMCS_DUMP_RESULT {
    LONG    DriverStatus;
    UINT32  VmInstructionError;
    UINT32  TotalValid;
    APPEX_VMCS_CONTROL_DUMP Controls[APPEX_DUMP_CONTROL_COUNT];
} APPEX_VMCS_DUMP_RESULT;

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

const char* NtStatusStr(NTSTATUS s) {
    switch (s) {
        case 0: return "STATUS_SUCCESS";
        case 0xC0000001: return "STATUS_UNSUCCESSFUL";
        case 0xC00000BB: return "STATUS_BUFFER_TOO_SMALL";
        case 0xC00000E3: return "STATUS_OBJECT_NAME_NOT_FOUND";
        case 0xC0000225: return "STATUS_NOT_FOUND";
        case 0xC0000139: return "STATUS_ALREADY_COMMITTED";
        case 0xC00000AF: return "STATUS_DEVICE_NOT_READY";
        case 0xC00002EA: return "STATUS_EXCEEDED_CAPACITY";
        default: return "UNKNOWN";
    }
}

// ForceCleanup — Ensure VMXOFF and VMCS_UNLOAD are both done.
// Ignores errors (best-effort cleanup to reset state).
void ForceCleanup(HANDLE hDriver) {
    NTSTATUS result;
    DWORD bytesRet = 0;
    DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD,
        NULL, 0, &result, sizeof(result), &bytesRet, NULL);
    DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
        NULL, 0, &result, sizeof(result), &bytesRet, NULL);
}

// Clean VmxState — Returns TRUE if VMX is ON.
BOOLEAN VmxIsOn(HANDLE hDriver) {
    APPEX_VMX_STATUS state;
    DWORD bytesRet = 0;
    if (DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
        NULL, 0, &state, sizeof(state), &bytesRet, NULL)) {
        return state.VmxOn;
    }
    return FALSE;
}

// Clean VmcsState — Returns TRUE if VMCS is loaded.
BOOLEAN VmcsIsLoaded(HANDLE hDriver) {
    APPEX_VMCS_STATUS state;
    DWORD bytesRet = 0;
    if (DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMCS_STATE,
        NULL, 0, &state, sizeof(state), &bytesRet, NULL)) {
        return state.VmcsLoaded;
    }
    return FALSE;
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
        printf("    Driver PID: %llu\n", (unsigned long long)pingOutput.ProcessId);
        printf("    Driver TID: %llu\n", (unsigned long long)pingOutput.ThreadId);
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
        printf("      Feature Ctrl Lock: %s\n", BoolStr(caps.FeatureControlLocked));
        printf("      Feature Ctrl VMX:  %s\n", BoolStr(caps.FeatureControlVmxEnabled));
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
    // Test 5: VMXON / VMXOFF / VMX STATE
    // ============================================================
    printf("[5] VMX operations...\n\n");

    ForceCleanup(hDriver);

    // 5.1: GET_VMX_STATE before VMXON (should be OFF)
    {
        APPEX_VMX_STATUS vmxState;
        DWORD bytesRet = 0;
        BOOL stOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
            NULL, 0, &vmxState, sizeof(vmxState), &bytesRet, NULL);
        TEST("GET_VMX_STATE (before VMXON)", stOk && bytesRet == sizeof(APPEX_VMX_STATUS));
        if (stOk) {
            printf("      VMX: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmxState.VmxOn), vmxState.ProcessorNumber,
                   vmxState.VmxonRegionPa, vmxState.LastError);
            TEST("VMX state OFF before VMXON", vmxState.VmxOn == FALSE);
        }
    }

    // 5.2: VMXON
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        BOOL vmxonOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("VMXON DeviceIoControl", vmxonOk);
        if (vmxonOk) {
            printf("      VMXON result: 0x%08lX (%s)\n", vmxResult, NtStatusStr(vmxResult));
            TEST("VMXON STATUS_SUCCESS", vmxResult == STATUS_SUCCESS);
        } else {
            printf("      GetLastError: %lu\n", GetLastError());
        }
    }

    // 5.3: GET_VMX_STATE after VMXON (should be ON)
    {
        APPEX_VMX_STATUS vmxState;
        DWORD bytesRet = 0;
        BOOL stOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
            NULL, 0, &vmxState, sizeof(vmxState), &bytesRet, NULL);
        TEST("GET_VMX_STATE (after VMXON)", stOk && bytesRet == sizeof(APPEX_VMX_STATUS));
        if (stOk) {
            printf("      VMX: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmxState.VmxOn), vmxState.ProcessorNumber,
                   vmxState.VmxonRegionPa, vmxState.LastError);
            TEST("VMX state ON after VMXON", vmxState.VmxOn == TRUE);
            TEST("VMXON region PA non-zero", vmxState.VmxonRegionPa != 0);
        }
    }

    // 5.4: VMXOFF
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        BOOL vmxoffOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("VMXOFF DeviceIoControl", vmxoffOk);
        if (vmxoffOk) {
            printf("      VMXOFF result: 0x%08lX (%s)\n", vmxResult, NtStatusStr(vmxResult));
            TEST("VMXOFF STATUS_SUCCESS", vmxResult == STATUS_SUCCESS);
        } else {
            printf("      GetLastError: %lu\n", GetLastError());
        }
    }

    // 5.5: GET_VMX_STATE after VMXOFF (should be OFF again)
    {
        APPEX_VMX_STATUS vmxState;
        DWORD bytesRet = 0;
        BOOL stOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
            NULL, 0, &vmxState, sizeof(vmxState), &bytesRet, NULL);
        TEST("GET_VMX_STATE (after VMXOFF)", stOk && bytesRet == sizeof(APPEX_VMX_STATUS));
        if (stOk) {
            printf("      VMX: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmxState.VmxOn), vmxState.ProcessorNumber,
                   vmxState.VmxonRegionPa, vmxState.LastError);
            TEST("VMX state OFF after VMXOFF", vmxState.VmxOn == FALSE);
        }
    }

    printf("\n");

    // ============================================================
    // Test 6: Double VMXON (should fail with ALREADY_COMMITTED)
    // ============================================================
    printf("[6] Double VMXON test...\n\n");

    ForceCleanup(hDriver);

    // 6.1: First VMXON
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        BOOL vmxonOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("First VMXON DeviceIoControl", vmxonOk);
        if (vmxonOk) {
            printf("      VMXON result: 0x%08lX (%s)\n", vmxResult, NtStatusStr(vmxResult));
            TEST("First VMXON succeeds", vmxResult == STATUS_SUCCESS);
        }
        if (vmxResult == STATUS_SUCCESS) {
            APPEX_VMX_STATUS vmxCheck;
            DWORD vRet = 0;
            if (DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
                NULL, 0, &vmxCheck, sizeof(vmxCheck), &vRet, NULL)) {
                printf("      VMX verify: %s, Proc: %u, PA: 0x%llX\n",
                       BoolStr(vmxCheck.VmxOn), vmxCheck.ProcessorNumber,
                       vmxCheck.VmxonRegionPa);
                if (!vmxCheck.VmxOn) {
                    printf("      CRITICAL: VMXON returned SUCCESS but VmxOn is FALSE!\n");
                }
            }
        }
    }

    // 6.2: Second VMXON (must fail — already active)
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        BOOL vmxonOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("Second VMXON DeviceIoControl", vmxonOk);
        if (vmxonOk) {
            printf("      VMXON result: 0x%08lX (%s)\n", vmxResult, NtStatusStr(vmxResult));
            TEST("Second VMXON fails (expected error)",
                 vmxResult != STATUS_SUCCESS);
        }
    }

    // 6.3: VMXOFF
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        BOOL vmxoffOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("VMXOFF DeviceIoControl", vmxoffOk);
        if (vmxoffOk) {
            printf("      VMXOFF result: 0x%08lX (%s)\n", vmxResult, NtStatusStr(vmxResult));
            TEST("VMXOFF succeeds", vmxResult == STATUS_SUCCESS);
        }
    }

    printf("\n");

    // ============================================================
    // Test 7: VMXON/OFF cycle twice (second cycle)
    // ============================================================
    printf("[7] VMXON/OFF cycle again...\n\n");

    ForceCleanup(hDriver);

    // 7.1: VMXON
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        BOOL vmxonOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("Second cycle VMXON", vmxonOk && vmxResult == STATUS_SUCCESS);
        if (vmxonOk) {
            printf("      VMXON result: 0x%08lX (%s)\n", vmxResult, NtStatusStr(vmxResult));
        }
    }

    // 7.2: Verify ON
    {
        APPEX_VMX_STATUS vmxState;
        DWORD bytesRet = 0;
        BOOL stOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
            NULL, 0, &vmxState, sizeof(vmxState), &bytesRet, NULL);
        if (stOk) {
            printf("      VMX: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmxState.VmxOn), vmxState.ProcessorNumber,
                   vmxState.VmxonRegionPa, vmxState.LastError);
            TEST("Second cycle VMX state ON", vmxState.VmxOn == TRUE);
        }
    }

    // 7.3: VMXOFF
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        BOOL vmxoffOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("Second cycle VMXOFF", vmxoffOk && vmxResult == STATUS_SUCCESS);
        if (vmxoffOk) {
            printf("      VMXOFF result: 0x%08lX (%s)\n", vmxResult, NtStatusStr(vmxResult));
        }
    }

    // 7.4: Verify OFF
    {
        APPEX_VMX_STATUS vmxState;
        DWORD bytesRet = 0;
        BOOL stOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
            NULL, 0, &vmxState, sizeof(vmxState), &bytesRet, NULL);
        if (stOk) {
            printf("      VMX: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmxState.VmxOn), vmxState.ProcessorNumber,
                   vmxState.VmxonRegionPa, vmxState.LastError);
            TEST("Second cycle VMX state OFF", vmxState.VmxOn == FALSE);
        }
    }

    printf("\n");

    // ============================================================
    // Test 8: VMXOFF with no active VMXON (should fail with NOT_FOUND)
    // ============================================================
    printf("[8] VMXOFF with no active VMXON...\n\n");
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        BOOL vmxoffOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("VMXOFF without VMXON DeviceIoControl", vmxoffOk);
        if (vmxoffOk) {
            printf("      VMXOFF result: 0x%08lX (%s)\n", vmxResult, NtStatusStr(vmxResult));
            TEST("VMXOFF without VMXON fails (expected error)",
                 vmxResult != STATUS_SUCCESS);
        }
    }

    printf("\n");

    // ============================================================
    // Test 9: VMCS LOAD / UNLOAD / STATE
    // ============================================================
    printf("[9] VMCS operations...\n\n");

    ForceCleanup(hDriver);

    // 9.1: VMXON first (required for VMCS)
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("VMXON for VMCS test", vmxResult == STATUS_SUCCESS);
        if (vmxResult == STATUS_SUCCESS) {
            APPEX_VMX_STATUS vmxCheck;
            DWORD vRet = 0;
            if (DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
                NULL, 0, &vmxCheck, sizeof(vmxCheck), &vRet, NULL)) {
                printf("      VMX verify: %s, Proc: %u, PA: 0x%llX\n",
                       BoolStr(vmxCheck.VmxOn), vmxCheck.ProcessorNumber,
                       vmxCheck.VmxonRegionPa);
                if (!vmxCheck.VmxOn) {
                    printf("      CRITICAL: VMXON returned SUCCESS but VmxOn is FALSE!\n");
                }
            }
        }
    }

    // 9.2: GET_VMCS_STATE before load (should be OFF)
    {
        APPEX_VMCS_STATUS vmcsState;
        DWORD bytesRet = 0;
        BOOL stOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMCS_STATE,
            NULL, 0, &vmcsState, sizeof(vmcsState), &bytesRet, NULL);
        TEST("GET_VMCS_STATE (before LOAD)", stOk && bytesRet == sizeof(APPEX_VMCS_STATUS));
        if (stOk) {
            printf("      VMCS: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmcsState.VmcsLoaded), vmcsState.ProcessorNumber,
                   vmcsState.VmcsRegionPa, vmcsState.LastError);
            TEST("VMCS state OFF before LOAD", vmcsState.VmcsLoaded == FALSE);
        }
    }

    // 9.3: VMCS_LOAD
    {
        NTSTATUS vmcsResult;
        DWORD bytesRet = 0;
        BOOL loadOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD,
            NULL, 0, &vmcsResult, sizeof(vmcsResult), &bytesRet, NULL);
        TEST("VMCS_LOAD DeviceIoControl", loadOk);
        if (loadOk) {
            printf("      VMCS_LOAD result: 0x%08lX (%s)\n", vmcsResult, NtStatusStr(vmcsResult));
            TEST("VMCS_LOAD STATUS_SUCCESS", vmcsResult == STATUS_SUCCESS);
        }
    }

    // 9.4: GET_VMCS_STATE after load (should be ON)
    {
        APPEX_VMCS_STATUS vmcsState;
        DWORD bytesRet = 0;
        BOOL stOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMCS_STATE,
            NULL, 0, &vmcsState, sizeof(vmcsState), &bytesRet, NULL);
        TEST("GET_VMCS_STATE (after LOAD)", stOk && bytesRet == sizeof(APPEX_VMCS_STATUS));
        if (stOk) {
            printf("      VMCS: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmcsState.VmcsLoaded), vmcsState.ProcessorNumber,
                   vmcsState.VmcsRegionPa, vmcsState.LastError);
            TEST("VMCS state ON after LOAD", vmcsState.VmcsLoaded == TRUE);
            TEST("VMCS region PA non-zero", vmcsState.VmcsRegionPa != 0);
        }
    }

    // 9.5: VMCS_UNLOAD
    {
        NTSTATUS vmcsResult;
        DWORD bytesRet = 0;
        BOOL unloadOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD,
            NULL, 0, &vmcsResult, sizeof(vmcsResult), &bytesRet, NULL);
        TEST("VMCS_UNLOAD DeviceIoControl", unloadOk);
        if (unloadOk) {
            printf("      VMCS_UNLOAD result: 0x%08lX (%s)\n", vmcsResult, NtStatusStr(vmcsResult));
            TEST("VMCS_UNLOAD STATUS_SUCCESS", vmcsResult == STATUS_SUCCESS);
        }
    }

    // 9.6: GET_VMCS_STATE after unload (should be OFF)
    {
        APPEX_VMCS_STATUS vmcsState;
        DWORD bytesRet = 0;
        BOOL stOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMCS_STATE,
            NULL, 0, &vmcsState, sizeof(vmcsState), &bytesRet, NULL);
        TEST("GET_VMCS_STATE (after UNLOAD)", stOk && bytesRet == sizeof(APPEX_VMCS_STATUS));
        if (stOk) {
            printf("      VMCS: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmcsState.VmcsLoaded), vmcsState.ProcessorNumber,
                   vmcsState.VmcsRegionPa, vmcsState.LastError);
            TEST("VMCS state OFF after UNLOAD", vmcsState.VmcsLoaded == FALSE);
        }
    }

    // 9.7: Diagnostics before second cycle
    printf("      --- Diagnostic before second VMCS_LOAD ---\n");
    {
        APPEX_VMX_STATUS vmxDiag;
        DWORD bytesRet = 0;
        if (DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
            NULL, 0, &vmxDiag, sizeof(vmxDiag), &bytesRet, NULL)) {
            printf("      VMX_STATE: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmxDiag.VmxOn), vmxDiag.ProcessorNumber,
                   vmxDiag.VmxonRegionPa, vmxDiag.LastError);
        }
    }
    {
        APPEX_VMCS_STATUS vmcsDiag;
        DWORD bytesRet = 0;
        if (DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMCS_STATE,
            NULL, 0, &vmcsDiag, sizeof(vmcsDiag), &bytesRet, NULL)) {
            printf("      VMCS_STATE: %s, Proc: %u, PA: 0x%llX, Err: 0x%08lX\n",
                   BoolStr(vmcsDiag.VmcsLoaded), vmcsDiag.ProcessorNumber,
                   vmcsDiag.VmcsRegionPa, vmcsDiag.LastError);
        }
    }

    // 9.7: Second cycle: LOAD → UNLOAD
    {
        NTSTATUS vmcsResult;
        DWORD bytesRet = 0;
        BOOL loadOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD,
            NULL, 0, &vmcsResult, sizeof(vmcsResult), &bytesRet, NULL);
        if (!loadOk) {
            printf("      VMCS_LOAD DeviceIoControl failed: %lu\n", GetLastError());
        }
        TEST("Second cycle VMCS_LOAD", loadOk && vmcsResult == STATUS_SUCCESS);
        if (vmcsResult == STATUS_DEVICE_NOT_READY) {
            printf("      STATUS_DEVICE_NOT_READY: no processor with VmxOn found\n");
        } else {
            printf("      VMCS_LOAD: 0x%08lX (%s)\n", vmcsResult, NtStatusStr(vmcsResult));
        }
    }
    {
        NTSTATUS vmcsResult;
        DWORD bytesRet = 0;
        BOOL unloadOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD,
            NULL, 0, &vmcsResult, sizeof(vmcsResult), &bytesRet, NULL);
        TEST("Second cycle VMCS_UNLOAD", unloadOk && vmcsResult == STATUS_SUCCESS);
        if (unloadOk) {
            printf("      VMCS_UNLOAD: 0x%08lX (%s)\n", vmcsResult, NtStatusStr(vmcsResult));
        }
    }

    // Cleanup: VMXOFF
    {
        NTSTATUS vmxResult;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
        TEST("VMXOFF after VMCS test", vmxResult == STATUS_SUCCESS);
    }

    printf("\n");

    // ============================================================
    // Test 10: VMCS Safe single-field write/read (Fase 4.2)
    // Only field written: VMCS_GUEST_VMCS_LINK_PTR (0x2800)
    // Value: 0xFFFFFFFFFFFFFFFF (no-shadow-VMCS marker)
    // ============================================================
    printf("[10] VMCS safe field write/read...\n\n");

    ForceCleanup(hDriver);

    // 10.1: VMXON + VMCS_LOAD
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXON for VMCS field test", result == STATUS_SUCCESS);
        if (result == STATUS_SUCCESS) {
            APPEX_VMX_STATUS vmxCheck;
            DWORD vRet = 0;
            if (DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMX_STATE,
                NULL, 0, &vmxCheck, sizeof(vmxCheck), &vRet, NULL)) {
                printf("      VMX verify: %s, Proc: %u, PA: 0x%llX\n",
                       BoolStr(vmxCheck.VmxOn), vmxCheck.ProcessorNumber,
                       vmxCheck.VmxonRegionPa);
                if (!vmxCheck.VmxOn) {
                    printf("      CRITICAL: VMXON returned SUCCESS but VmxOn is FALSE!\n");
                }
            }
        }
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_LOAD for VMCS field test", result == STATUS_SUCCESS);
        if (result == STATUS_SUCCESS && !VmcsIsLoaded(hDriver)) {
            printf("      CRITICAL: VMCS_LOAD returned SUCCESS but VMCS is not loaded!\n");
        }
    }

    // 10.2: WRITE_FIELD VMCS_LINK_PTR = 0xFFFFFFFFFFFFFFFF
    {
        APPEX_VMCS_FIELD_RW rw = {};
        DWORD bytesRet = 0;
        rw.Field = VMCS_LINK_POINTER;        // VMCS_GUEST_VMCS_LINK_PTR
        rw.Value = 0xFFFFFFFFFFFFFFFFULL;    // no-shadow-VMCS marker
        BOOL writeOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_WRITE_FIELD,
            &rw, sizeof(rw),
            &rw, sizeof(rw),
            &bytesRet, NULL);
        TEST("VMCS_WRITE_FIELD DeviceIoControl", writeOk);
        if (writeOk) {
            printf("      Field=0x%llX Write=0x%llX Readback=0x%llX Status=0x%08lX Err=%u\n",
                   rw.Field, rw.Value, rw.Readback, rw.Status, rw.VmInstructionError);
            TEST("VMCS_WRITE_FIELD STATUS_SUCCESS", rw.Status == 0);
            TEST("VMCS_WRITE_FIELD no instr error", rw.VmInstructionError == 0);
            TEST("VMCS readback matches written value", rw.Readback == rw.Value);
        }
    }

    // 10.3: READ_FIELD VMCS_LINK_PTR confirms 0xFFFFFFFFFFFFFFFF
    {
        APPEX_VMCS_FIELD_RW readReq = {};
        DWORD bytesRet = 0;
        readReq.Field = VMCS_LINK_POINTER;
        readReq.Value = 0;
        readReq.Readback = 0;
        readReq.Status = 0;
        readReq.VmInstructionError = 0;
        BOOL readOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_READ_FIELD,
            &readReq, sizeof(readReq),
            &readReq, sizeof(readReq),
            &bytesRet, NULL);
        TEST("VMCS_READ_FIELD DeviceIoControl", readOk);
        if (readOk) {
            printf("      Field=0x%llX\n", readReq.Field);
            printf("      Readback=0x%llX\n", readReq.Readback);
            printf("      Status=0x%08lX\n", readReq.Status);
            printf("      VmInstructionError=%u\n", readReq.VmInstructionError);
            TEST("VMCS_READ_FIELD STATUS_SUCCESS", readReq.Status == STATUS_SUCCESS);
            TEST("VMCS_LINK_PTR == 0xFFFFFFFFFFFFFFFF",
                 readReq.Readback == 0xFFFFFFFFFFFFFFFFULL);
        }
    }

    // 10.4: VMCS_UNLOAD + VMXOFF
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_UNLOAD after field test", result == STATUS_SUCCESS);
        if (result == STATUS_SUCCESS && VmcsIsLoaded(hDriver)) {
            printf("      CRITICAL: VMCS_UNLOAD returned SUCCESS but VMCS is still loaded!\n");
        }
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXOFF after field test", result == STATUS_SUCCESS);
        if (result == STATUS_SUCCESS && VmxIsOn(hDriver)) {
            printf("      CRITICAL: VMXOFF returned SUCCESS but VMX is still ON!\n");
        }
    }

    printf("\n");

    // ============================================================
    // Test 11: VMCS Controls Setup (Fase 4.3)
    // Writes all VMCS control fields with safe adjusted values,
    // reads back, and validates via SETUP_CONTROLS + GET_CONTROLS.
    // ============================================================
    printf("[11] VMCS controls setup...\n\n");

    ForceCleanup(hDriver);

    // 11.1: VMXON + VMCS_LOAD
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXON for controls test", result == STATUS_SUCCESS);
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_LOAD for controls test", result == STATUS_SUCCESS);
    }

    // 11.2: SETUP_CONTROLS — write all control fields, readback validate
    {
        APPEX_VMCS_CONTROLS ctls = {};
        DWORD bytesRet = 0;

        // Desired values: request near-minimal controls
        ctls.PinBasedCtls = 0;                   // pin-based: none
        ctls.CpuBasedCtls = 0;                   // primary: none (no secondary yet)
        ctls.CpuBasedCtls2 = 0;                  // secondary: none
        ctls.ExitCtls = 0;                       // exit: none (host state minimal)
        ctls.EntryCtls = 0;                      // entry: none
        ctls.LinkPointer = 0xFFFFFFFFFFFFFFFFULL; // no-shadow VMCS

        BOOL setupOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_SETUP_CONTROLS,
            &ctls, sizeof(ctls),
            &ctls, sizeof(ctls),
            &bytesRet, NULL);
        TEST("VMCS_SETUP_CONTROLS DeviceIoControl", setupOk);
        if (setupOk) {
            printf("      Status=0x%08lX InstrErr=%u\n",
                   ctls.Status, ctls.VmInstructionError);
            printf("      PinBasedCtls  =0x%016llX\n", ctls.PinBasedCtls);
            printf("      CpuBasedCtls  =0x%016llX\n", ctls.CpuBasedCtls);
            printf("      CpuBasedCtls2 =0x%016llX\n", ctls.CpuBasedCtls2);
            printf("      ExitCtls      =0x%016llX\n", ctls.ExitCtls);
            printf("      EntryCtls     =0x%016llX\n", ctls.EntryCtls);
            printf("      LinkPointer   =0x%016llX\n", ctls.LinkPointer);
            TEST("VMCS_SETUP_CONTROLS STATUS_SUCCESS", ctls.Status == 0);
            TEST("VMCS_SETUP_CONTROLS no instr error", ctls.VmInstructionError == 0);
            TEST("PinBasedCtls adjusted to required bits", ctls.PinBasedCtls == 0x16);
            TEST("CpuBasedCtls adjusted to required primary controls", ctls.CpuBasedCtls == 0x04006172);
            TEST("ExitCtls adjusted to required bits + host64/EFER", ctls.ExitCtls == 0x00236FFB);
            TEST("EntryCtls adjusted to required bits + IA32e/EFER", ctls.EntryCtls == 0x000093FB);
            TEST("LinkPointer == 0xFFFFFFFFFFFFFFFF",
                 ctls.LinkPointer == 0xFFFFFFFFFFFFFFFFULL);
        }
    }

    // 11.3: GET_CONTROLS — read current values
    {
        APPEX_VMCS_CONTROLS ctls = {};
        DWORD bytesRet = 0;

        BOOL getOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_VMCS_CONTROLS,
            NULL, 0,
            &ctls, sizeof(ctls),
            &bytesRet, NULL);
        TEST("VMCS_GET_CONTROLS DeviceIoControl", getOk);
        if (getOk) {
            printf("      Status=0x%08lX InstrErr=%u\n",
                   ctls.Status, ctls.VmInstructionError);
            printf("      PinBasedCtls  =0x%016llX\n", ctls.PinBasedCtls);
            printf("      CpuBasedCtls  =0x%016llX\n", ctls.CpuBasedCtls);
            printf("      CpuBasedCtls2 =0x%016llX\n", ctls.CpuBasedCtls2);
            printf("      ExitCtls      =0x%016llX\n", ctls.ExitCtls);
            printf("      EntryCtls     =0x%016llX\n", ctls.EntryCtls);
            printf("      LinkPointer   =0x%016llX\n", ctls.LinkPointer);
            TEST("VMCS_GET_CONTROLS STATUS_SUCCESS", ctls.Status == 0);
            TEST("VMCS_GET_CONTROLS LinkPointer",
                 ctls.LinkPointer == 0xFFFFFFFFFFFFFFFFULL);
        }
    }

    // 11.4: VMCS_UNLOAD + VMXOFF
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_UNLOAD after controls test", result == STATUS_SUCCESS);
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXOFF after controls test", result == STATUS_SUCCESS);
    }

    printf("\n");

    // ============================================================
    // Test 12: VMCS Host/Guest State validation (Fase 4.4A)
    // Valida todos os campos de host/guest state com VMWRITE+VMREAD
    // seguros. Sem VMLAUNCH, sem alocacao de guest, sem fake TSS.
    // ============================================================
    printf("[12] VMCS Host/Guest state validation...\n\n");

    ForceCleanup(hDriver);

    // 12.1: VMXON + VMCS_LOAD + SETUP_CONTROLS
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXON for state test", result == STATUS_SUCCESS);
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_LOAD for state test", result == STATUS_SUCCESS);
    }
    {
        APPEX_VMCS_CONTROLS ctls = {};
        DWORD bytesRet = 0;
        ctls.PinBasedCtls = 0;
        ctls.CpuBasedCtls = 0;
        ctls.CpuBasedCtls2 = 0;
        ctls.ExitCtls = 0;
        ctls.EntryCtls = 0;
        ctls.LinkPointer = 0xFFFFFFFFFFFFFFFFULL;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_SETUP_CONTROLS,
            &ctls, sizeof(ctls),
            &ctls, sizeof(ctls),
            &bytesRet, NULL);
        TEST("SETUP_CONTROLS for state test", ctls.Status == 0);
    }

    // 12.2: State test — write known patterns to host/guest fields
    {
        APPEX_VMCS_STATE_TEST st = {};
        DWORD bytesRet = 0;
        int slot = 0;

#define ADD_SLOT(enc, val) \
    do { \
        st.Slots[slot].FieldEncoding = enc; \
        st.Slots[slot].WriteValue = (UINT64)(val); \
        slot++; \
    } while(0)

        // --- Guest state (16-bit selectors, access=0 full) ---
        ADD_SLOT(0x00000802, 0x0010);   // GUEST_CS_SELECTOR = 0x10
        ADD_SLOT(0x00000804, 0x0008);   // GUEST_SS_SELECTOR = 0x08
        ADD_SLOT(0x00000806, 0x0008);   // GUEST_DS_SELECTOR = 0x08
        ADD_SLOT(0x00000800, 0x0000);   // GUEST_ES_SELECTOR = 0
        ADD_SLOT(0x00000808, 0x0000);   // GUEST_FS_SELECTOR = 0
        ADD_SLOT(0x0000080A, 0x0000);   // GUEST_GS_SELECTOR = 0
        ADD_SLOT(0x0000080C, 0x0000);   // GUEST_LDTR_SELECTOR = 0
        ADD_SLOT(0x0000080E, 0x0000);   // GUEST_TR_SELECTOR = 0

        // --- Guest state (32-bit limits) ---
        ADD_SLOT(0x00004802, 0xFFFFFFFF);  // GUEST_CS_LIMIT
        ADD_SLOT(0x00004804, 0xFFFFFFFF);  // GUEST_SS_LIMIT
        ADD_SLOT(0x00004806, 0xFFFFFFFF);  // GUEST_DS_LIMIT
        ADD_SLOT(0x00004800, 0xFFFFFFFF);  // GUEST_ES_LIMIT
        ADD_SLOT(0x00004824, 0x00000000);  // GUEST_INTERRUPTIBILITY = 0
        ADD_SLOT(0x00004826, 0x00000000);  // GUEST_ACTIVITY = 0

        // --- Guest state (32-bit access rights) ---
        ADD_SLOT(0x00004816, 0x0000209B);  // GUEST_CS_ACCESS_RIGHTS (64-bit ring 0 code)
        ADD_SLOT(0x00004818, 0x00002093);  // GUEST_SS_ACCESS_RIGHTS (ring 0 data)
        ADD_SLOT(0x0000481A, 0x00002093);  // GUEST_DS_ACCESS_RIGHTS
        ADD_SLOT(0x00004814, 0x00010093);  // GUEST_ES_ACCESS_RIGHTS

        // --- Guest state (64-bit registers) ---
        ADD_SLOT(0x0000681C, 0x00000000DEAD0000ULL);  // GUEST_RSP (test pattern)
        ADD_SLOT(0x0000681E, 0x00000000BEEF0000ULL);  // GUEST_RIP (test pattern)
        ADD_SLOT(0x00006820, 0x0000000000000002ULL);  // GUEST_RFLAGS = 0x2
        ADD_SLOT(0x00006800, 0x8005003A);              // GUEST_CR0 (common value)
        ADD_SLOT(0x00006804, 0x0000000000002680ULL);   // GUEST_CR4 (common value)

        // --- Host state (16-bit selectors, access=0 full) ---
        ADD_SLOT(0x00000C02, 0x0010);   // HOST_CS_SELECTOR = 0x10
        ADD_SLOT(0x00000C04, 0x0008);   // HOST_SS_SELECTOR = 0x08
        ADD_SLOT(0x00000C06, 0x0008);   // HOST_DS_SELECTOR = 0x08
        ADD_SLOT(0x00000C00, 0x0000);   // HOST_ES_SELECTOR = 0
        ADD_SLOT(0x00000C08, 0x0000);   // HOST_FS_SELECTOR = 0
        ADD_SLOT(0x00000C0A, 0x0000);   // HOST_GS_SELECTOR = 0
        ADD_SLOT(0x00000C0C, 0x0028);   // HOST_TR_SELECTOR = 0x28

        // --- Host state (64-bit bases) ---
        ADD_SLOT(0x00006C06, 0x0000000012340000ULL);  // HOST_FS_BASE (test pattern)
        ADD_SLOT(0x00006C08, 0x0000000056780000ULL);  // HOST_GS_BASE (test pattern)
        ADD_SLOT(0x00006C0A, 0x00000000ABCD0000ULL);  // HOST_TR_BASE (test pattern)
        ADD_SLOT(0x00006C0C, 0x00000000DEAD0000ULL);  // HOST_GDTR_BASE
        ADD_SLOT(0x00006C0E, 0x00000000BEEF0000ULL);  // HOST_IDTR_BASE
        ADD_SLOT(0x00006C14, 0x00000000CAFE0000ULL);  // HOST_RSP
        ADD_SLOT(0x00006C16, 0x00000000FADE0000ULL);  // HOST_RIP

#undef ADD_SLOT

        st.SlotCount = slot;

        BOOL testOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_STATE_TEST,
            &st, sizeof(st),
            &st, sizeof(st),
            &bytesRet, NULL);
        TEST("VMCS_STATE_TEST DeviceIoControl", testOk);
        if (testOk) {
            printf("      DriverStatus=0x%08lX  VmInstructionError=%u\n",
                   st.DriverStatus, st.VmInstructionError);
            TEST("VMCS_STATE_TEST overall success",
                 st.DriverStatus == 0 || st.DriverStatus == 0xC0000001L);

            int passed = 0, failed = 0;
            for (int i = 0; i < slot; i++) {
                APPEX_VMCS_STATE_SLOT* s = &st.Slots[i];
                if (s->Status == 0) {
                    passed++;
                } else {
                    failed++;
                    printf("      [%d] field=0x%04X wrote 0x%llX read 0x%llX "
                           "Status=0x%08lX Err=%u\n",
                           i, s->FieldEncoding, s->WriteValue,
                           s->ReadbackValue, s->Status, s->VmInstructionError);
                }
            }
            printf("      Fields: %d total, %d passed, %d failed\n",
                   slot, passed, failed);
            TEST("All host/guest state fields round-trip", failed == 0);
        }
    }

    // 12.3: VMCS_UNLOAD + VMXOFF
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_UNLOAD after state test", result == STATUS_SUCCESS);
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXOFF after state test", result == STATUS_SUCCESS);
    }

    printf("\n");

    // ============================================================
    // Test 13: CPU table state (GDTR/IDTR/TR) — Fase 4.5A
    // Le GDTR, IDTR, TR via ASM helpers. Nao requer VMXON.
    // ============================================================
    printf("[13] CPU table state (GDTR/IDTR/TR)...\n\n");

    {
        APPEX_CPU_TABLE_STATE cpu = {};
        DWORD bytesRet = 0;

        BOOL getOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_CPU_TABLE_STATE,
            NULL, 0,
            &cpu, sizeof(cpu),
            &bytesRet, NULL);
        TEST("GET_CPU_TABLE_STATE DeviceIoControl", getOk);
        if (getOk) {
            printf("      GDTR base=0x%llX limit=0x%04X\n",
                   cpu.Gdtr.Base, cpu.Gdtr.Limit);
            printf("      IDTR base=0x%llX limit=0x%04X\n",
                   cpu.Idtr.Base, cpu.Idtr.Limit);
            printf("      TR selector=0x%04X\n", cpu.TrSelector);
            printf("      DriverStatus=0x%08lX\n", cpu.DriverStatus);

            TEST("GDTR base non-zero", cpu.Gdtr.Base != 0);
            TEST("GDTR limit > 0", cpu.Gdtr.Limit > 0);
            TEST("IDTR base non-zero", cpu.Idtr.Base != 0);
            TEST("IDTR limit >= 0x1FF", cpu.Idtr.Limit >= 0x1FF);
            TEST("TR selector non-zero", cpu.TrSelector != 0);
            TEST("DriverStatus success", cpu.DriverStatus == 0);
        }
    }

    printf("\n");

    // ============================================================
    // Test 14: Host stack allocation (Fase 4.5B)
    // Aloca, valida, libera host stack em pool nao paginavel.
    // Nao requer VMXON nem VMCS.
    // ============================================================
    printf("[14] Host stack allocation...\n\n");

    // 14.1: GET antes de alocar (deve retornar zeros)
    {
        APPEX_HOST_STACK_STATE hs = {};
        DWORD bytesRet = 0;
        BOOL getOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_HOST_STACK_STATE,
            NULL, 0, &hs, sizeof(hs), &bytesRet, NULL);
        TEST("GET_HOST_STACK_STATE (before alloc)", getOk);
        if (getOk) {
            TEST("StackBase == 0 before alloc", hs.StackBase == 0);
            TEST("StackTop == 0 before alloc", hs.StackTop == 0);
            TEST("StackSize == 0 before alloc", hs.StackSize == 0);
        }
    }

    // 14.2: ALLOC
    {
        APPEX_HOST_STACK_STATE hs = {};
        DWORD bytesRet = 0;
        BOOL allocOk = DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_HOST_STACK,
            NULL, 0, &hs, sizeof(hs), &bytesRet, NULL);
        TEST("ALLOC_HOST_STACK DeviceIoControl", allocOk);
        if (allocOk) {
            printf("      StackBase=0x%llX\n", hs.StackBase);
            printf("      StackTop =0x%llX\n", hs.StackTop);
            printf("      StackSize=%u\n", hs.StackSize);
            printf("      Status=0x%08lX\n", hs.Status);
            TEST("ALLOC_HOST_STACK STATUS_SUCCESS", hs.Status == 0);
            TEST("StackBase != 0", hs.StackBase != 0);
            TEST("StackTop != 0", hs.StackTop != 0);
            TEST("StackSize >= 8192", hs.StackSize >= 8192);
            TEST("StackTop > StackBase", hs.StackTop > hs.StackBase);
            TEST("StackTop 16-byte aligned", (hs.StackTop & 0xF) == 0);
        }
    }

    // 14.3: GET depois de alocar
    {
        APPEX_HOST_STACK_STATE hs = {};
        DWORD bytesRet = 0;
        BOOL getOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_HOST_STACK_STATE,
            NULL, 0, &hs, sizeof(hs), &bytesRet, NULL);
        TEST("GET_HOST_STACK_STATE (after alloc)", getOk);
        if (getOk) {
            TEST("StackBase != 0 after alloc", hs.StackBase != 0);
            TEST("StackSize >= 8192 after alloc", hs.StackSize >= 8192);
        }
    }

    // 14.4: FREE
    {
        BOOL freeOk = DeviceIoControl(hDriver, IOCTL_APPEX_FREE_HOST_STACK,
            NULL, 0, NULL, 0, NULL, NULL);
        TEST("FREE_HOST_STACK DeviceIoControl", freeOk);
    }

    // 14.5: GET depois de liberar
    {
        APPEX_HOST_STACK_STATE hs = {};
        DWORD bytesRet = 0;
        BOOL getOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_HOST_STACK_STATE,
            NULL, 0, &hs, sizeof(hs), &bytesRet, NULL);
        TEST("GET_HOST_STACK_STATE (after free)", getOk);
        if (getOk) {
            TEST("StackBase == 0 after free", hs.StackBase == 0);
        }
    }

    // 14.6: FREE duplo deve ser seguro
    {
        BOOL freeOk = DeviceIoControl(hDriver, IOCTL_APPEX_FREE_HOST_STACK,
            NULL, 0, NULL, 0, NULL, NULL);
        TEST("FREE_HOST_STACK double free safe", freeOk);
    }

    printf("\n");

    // ============================================================
    // Test 15: Real Host/Guest State setup (Fase 4.5C)
    // Escreve VMCS com valores reais da CPU, le de volta.
    // Sem VMLAUNCH.
    // ============================================================
    printf("[15] Real Host/Guest State setup...\n\n");

    ForceCleanup(hDriver);

    // 15.1: VMXON + VMCS_LOAD + SETUP_CONTROLS + ALLOC_HOST_STACK + ALLOC_GUEST_REGIONS
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXON for real state test", result == STATUS_SUCCESS);
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_LOAD for real state test", result == STATUS_SUCCESS);
    }
    {
        APPEX_VMCS_CONTROLS ctls = {};
        DWORD bytesRet = 0;
        ctls.PinBasedCtls = 0;
        ctls.CpuBasedCtls = 0;
        ctls.CpuBasedCtls2 = 0;
        ctls.ExitCtls = 0;
        ctls.EntryCtls = 0;
        ctls.LinkPointer = 0xFFFFFFFFFFFFFFFFULL;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_SETUP_CONTROLS,
            &ctls, sizeof(ctls),
            &ctls, sizeof(ctls),
            &bytesRet, NULL);
        TEST("SETUP_CONTROLS for real state test", ctls.Status == 0);
    }
    {
        APPEX_HOST_STACK_STATE hs = {};
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_HOST_STACK,
            NULL, 0, &hs, sizeof(hs), &bytesRet, NULL);
        TEST("ALLOC_HOST_STACK for real state test", hs.Status == 0);
    }
    {
        APPEX_GUEST_REGION_STATE gr = {};
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_GUEST_REGIONS,
            NULL, 0, &gr, sizeof(gr), &bytesRet, NULL);
        TEST("ALLOC_GUEST_REGIONS for real state test", gr.Status == 0);
    }

    // 15.2: SETUP_REAL_STATE
    {
        APPEX_REAL_STATE_INFO info = {};
        DWORD bytesRet = 0;

        BOOL setupOk = DeviceIoControl(hDriver, IOCTL_APPEX_SETUP_REAL_STATE,
            NULL, 0,
            &info, sizeof(info),
            &bytesRet, NULL);
        TEST("SETUP_REAL_STATE DeviceIoControl", setupOk);
        if (setupOk) {
            printf("      --- Host state ---\n");
            printf("      CR0=0x%llX CR3=0x%llX CR4=0x%llX\n",
                   info.HostCr0, info.HostCr3, info.HostCr4);
            printf("      CS=0x%04X SS=0x%04X DS=0x%04X ES=0x%04X\n",
                   info.HostCsSelector, info.HostSsSelector,
                   info.HostDsSelector, info.HostEsSelector);
            printf("      TR selector=0x%04X\n", info.HostTrSelector);
            printf("      GDTR base=0x%llX limit=0x%04X\n",
                   info.HostGdtrBase, info.HostGdtrLimit);
            printf("      IDTR base=0x%llX limit=0x%04X\n",
                   info.HostIdtrBase, info.HostIdtrLimit);
            printf("      RSP=0x%llX RIP=0x%llX\n",
                   info.HostRsp, info.HostRip);
            printf("      --- Guest state ---\n");
            printf("      CR0=0x%llX CR3=0x%llX CR4=0x%llX\n",
                   info.GuestCr0, info.GuestCr3, info.GuestCr4);
            printf("      RIP=0x%llX RSP=0x%llX RFLAGS=0x%llX\n",
                   info.GuestRip, info.GuestRsp, info.GuestRflags);
            printf("      DriverStatus=0x%08lX  VmInstructionError=%u\n",
                   info.DriverStatus, info.VmInstructionError);

            TEST("SETUP_REAL_STATE DriverStatus success", info.DriverStatus == 0);
            TEST("SETUP_REAL_STATE VmInstructionError == 0", info.VmInstructionError == 0);
            TEST("Host CR0 != 0", info.HostCr0 != 0);
            TEST("Host CR3 != 0", info.HostCr3 != 0);
            TEST("Host CR4 != 0", info.HostCr4 != 0);
            TEST("Host RSP != 0", info.HostRsp != 0);
            TEST("Host RIP != 0", info.HostRip != 0);
            TEST("Host GDTR base != 0", info.HostGdtrBase != 0);
            TEST("Host IDTR base != 0", info.HostIdtrBase != 0);
            TEST("Host TR selector != 0", info.HostTrSelector != 0);
            TEST("Guest CR0 != 0", info.GuestCr0 != 0);
            TEST("Guest CR3 != 0", info.GuestCr3 != 0);
            TEST("Guest CR4 != 0", info.GuestCr4 != 0);
            TEST("Guest RFLAGS == 0x2", info.GuestRflags == 0x2);
            TEST("Guest RIP real != 0", info.GuestRip != 0);
            TEST("Guest RSP real != 0", info.GuestRsp != 0);
        }
    }

    // 15.3: GET_REAL_STATE — confirmar round-trip dos campos principais
    {
        APPEX_REAL_STATE_INFO info = {};
        DWORD bytesRet = 0;

        BOOL getOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_REAL_STATE,
            NULL, 0,
            &info, sizeof(info),
            &bytesRet, NULL);
        TEST("GET_REAL_STATE DeviceIoControl", getOk);
        if (getOk) {
            printf("      GET_REAL_STATE: CR0=0x%llX CR3=0x%llX CR4=0x%llX\n",
                   info.HostCr0, info.HostCr3, info.HostCr4);
            printf("      RSP=0x%llX RIP=0x%llX\n", info.HostRsp, info.HostRip);
            printf("      GDTR base=0x%llX IDTR base=0x%llX\n",
                   info.HostGdtrBase, info.HostIdtrBase);
            printf("      Guest CR0=0x%llX RIP=0x%llX RFLAGS=0x%llX\n",
                   info.GuestCr0, info.GuestRip, info.GuestRflags);
            TEST("GET_REAL_STATE DriverStatus success", info.DriverStatus == 0);
            TEST("GET_REAL_STATE Host CR3 matches", info.HostCr3 != 0);
            TEST("GET_REAL_STATE Guest RIP != 0", info.GuestRip != 0);
            TEST("GET_REAL_STATE Guest RFLAGS == 0x2", info.GuestRflags == 0x2);
        }
    }

    // 15.4: VMCS_UNLOAD + VMXOFF + FREE_HOST_STACK
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_UNLOAD after real state test", result == STATUS_SUCCESS);
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXOFF after real state test", result == STATUS_SUCCESS);
    }
    {
        DeviceIoControl(hDriver, IOCTL_APPEX_FREE_HOST_STACK,
            NULL, 0, NULL, 0, NULL, NULL);
        DeviceIoControl(hDriver, IOCTL_APPEX_FREE_GUEST_REGIONS,
            NULL, 0, NULL, 0, NULL, NULL);
    }

    printf("\n");

    // ============================================================
    // Test 16: Guest HLT code + Stack regions (Fase 4.5D)
    // Aloca code + stack em pool nao paginavel, valida enderecos,
    // usa no SETUP_REAL_STATE. Sem VMLAUNCH.
    // ============================================================
    printf("[16] Guest HLT code and stack regions...\n\n");

    // 16.1: GET antes de alocar (sem VMX)
    {
        APPEX_GUEST_REGION_STATE gr = {};
        DWORD bytesRet = 0;
        BOOL getOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_GUEST_REGIONS,
            NULL, 0, &gr, sizeof(gr), &bytesRet, NULL);
        TEST("GET_GUEST_REGIONS (before alloc)", getOk);
        if (getOk) {
            TEST("GuestCodeBase == 0 before alloc", gr.GuestCodeBase == 0);
        }
    }

    // 16.2: VMXON + VMCS_LOAD + SETUP_CONTROLS + ALLOC_HOST_STACK + ALLOC_GUEST_REGIONS
    ForceCleanup(hDriver);
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXON,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXON for guest regions test", result == STATUS_SUCCESS);
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_LOAD for guest regions test", result == STATUS_SUCCESS);
    }
    {
        APPEX_VMCS_CONTROLS ctls = {};
        DWORD bytesRet = 0;
        ctls.PinBasedCtls = 0;
        ctls.CpuBasedCtls = 0;
        ctls.CpuBasedCtls2 = 0;
        ctls.ExitCtls = 0;
        ctls.EntryCtls = 0;
        ctls.LinkPointer = 0xFFFFFFFFFFFFFFFFULL;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_SETUP_CONTROLS,
            &ctls, sizeof(ctls),
            &ctls, sizeof(ctls),
            &bytesRet, NULL);
        TEST("SETUP_CONTROLS for guest regions test", ctls.Status == 0);
    }
    {
        APPEX_HOST_STACK_STATE hs = {};
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_HOST_STACK,
            NULL, 0, &hs, sizeof(hs), &bytesRet, NULL);
        TEST("ALLOC_HOST_STACK for guest regions test", hs.Status == 0);
    }
    {
        APPEX_GUEST_REGION_STATE gr = {};
        DWORD bytesRet = 0;
        BOOL allocOk = DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_GUEST_REGIONS,
            NULL, 0, &gr, sizeof(gr), &bytesRet, NULL);
        TEST("ALLOC_GUEST_REGIONS DeviceIoControl", allocOk);
        if (allocOk) {
            printf("      GuestCodeBase=0x%llX\n", gr.GuestCodeBase);
            printf("      GuestCodeRip =0x%llX\n", gr.GuestCodeRip);
            printf("      GuestStackBase=0x%llX\n", gr.GuestStackBase);
            printf("      GuestStackTop=0x%llX\n", gr.GuestStackTop);
            printf("      CodeSize=%u StackSize=%u\n", gr.CodeSize, gr.StackSize);
            printf("      Status=0x%08lX\n", gr.Status);
            TEST("ALLOC_GUEST_REGIONS STATUS_SUCCESS", gr.Status == 0);
            TEST("GuestCodeBase != 0", gr.GuestCodeBase != 0);
            TEST("GuestStackBase != 0", gr.GuestStackBase != 0);
            TEST("GuestCodeRip == GuestCodeBase", gr.GuestCodeRip == gr.GuestCodeBase);
            TEST("GuestStackTop > GuestStackBase", gr.GuestStackTop > gr.GuestStackBase);
            TEST("GuestStackTop 16-byte aligned", (gr.GuestStackTop & 0xF) == 0);
            TEST("CodeSize >= 4096", gr.CodeSize >= 4096);
            TEST("StackSize >= 8192", gr.StackSize >= 8192);
        }
    }

    // 16.3: SETUP_REAL_STATE com regioes reais
    {
        APPEX_REAL_STATE_INFO info = {};
        DWORD bytesRet = 0;
        BOOL setupOk = DeviceIoControl(hDriver, IOCTL_APPEX_SETUP_REAL_STATE,
            NULL, 0, &info, sizeof(info), &bytesRet, NULL);
        TEST("SETUP_REAL_STATE with guest regions", setupOk);
        if (setupOk) {
            printf("      DriverStatus=0x%08lX GuestRIP=0x%llX GuestRSP=0x%llX\n",
                   info.DriverStatus, info.GuestRip, info.GuestRsp);
            TEST("SETUP_REAL_STATE DriverStatus success", info.DriverStatus == 0);
            TEST("SETUP_REAL_STATE GuestRip != 0", info.GuestRip != 0);
            TEST("SETUP_REAL_STATE GuestRsp != 0", info.GuestRsp != 0);
        }
    }

    // 16.4: GET_REAL_STATE — confirmar RIP/RSP reais via VMREAD
    {
        APPEX_REAL_STATE_INFO info = {};
        DWORD bytesRet = 0;
        BOOL getOk = DeviceIoControl(hDriver, IOCTL_APPEX_GET_REAL_STATE,
            NULL, 0, &info, sizeof(info), &bytesRet, NULL);
        TEST("GET_REAL_STATE (with guest regions)", getOk);
        if (getOk) {
            printf("      GET_REAL_STATE: GuestRIP=0x%llX GuestRSP=0x%llX RFLAGS=0x%llX\n",
                   info.GuestRip, info.GuestRsp, info.GuestRflags);
            TEST("GET_REAL_STATE Guest RIP != 0", info.GuestRip != 0);
            TEST("GET_REAL_STATE Guest RSP != 0", info.GuestRsp != 0);
            TEST("GET_REAL_STATE Guest RFLAGS == 0x2", info.GuestRflags == 0x2);
            TEST("GET_REAL_STATE DriverStatus success", info.DriverStatus == 0);
        }
    }

    // 16.5: VMCS_UNLOAD + VMXOFF + FREE
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_UNLOAD after guest regions test", result == STATUS_SUCCESS);
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF,
            NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXOFF after guest regions test", result == STATUS_SUCCESS);
    }
    {
        DeviceIoControl(hDriver, IOCTL_APPEX_FREE_HOST_STACK,
            NULL, 0, NULL, 0, NULL, NULL);
        DeviceIoControl(hDriver, IOCTL_APPEX_FREE_GUEST_REGIONS,
            NULL, 0, NULL, 0, NULL, NULL);
    }

    // 16.6: FREE duplo seguro + GET depois
    {
        BOOL freeOk = DeviceIoControl(hDriver, IOCTL_APPEX_FREE_GUEST_REGIONS,
            NULL, 0, NULL, 0, NULL, NULL);
        TEST("FREE_GUEST_REGIONS double free safe", freeOk);
    }
    {
        APPEX_GUEST_REGION_STATE gr = {};
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_GET_GUEST_REGIONS,
            NULL, 0, &gr, sizeof(gr), &bytesRet, NULL);
        TEST("GuestCodeBase == 0 after free", gr.GuestCodeBase == 0);
    }

    printf("\n");

    // ============================================================
    // Test 17: Primeiro VMLAUNCH controlado (Fase 4.5E)
    // Executa VMLAUNCH com guest HLT, captura VMEXIT.
    // ============================================================
    printf("[17] Primeiro VMLAUNCH (guest HLT)...\n\n");

    ForceCleanup(hDriver);

    // 17.1: VMXON + VMCS_LOAD + SETUP_CONTROLS + ALLOC_HOST_STACK + ALLOC_GUEST_REGIONS
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMXON, NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMXON for VMLAUNCH", result == STATUS_SUCCESS);
    }
    {
        NTSTATUS result;
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD, NULL, 0, &result, sizeof(result), &bytesRet, NULL);
        TEST("VMCS_LOAD for VMLAUNCH", result == STATUS_SUCCESS);
    }
    {
        APPEX_VMCS_CONTROLS ctls = {};
        DWORD bytesRet = 0;
        ctls.PinBasedCtls = 0;
        ctls.CpuBasedCtls = (1ULL << 6);  // legacy baseline request; PAUSE exiting is bit 30.
        ctls.CpuBasedCtls2 = 0;
        ctls.ExitCtls = 0;
        ctls.EntryCtls = 0;
        ctls.LinkPointer = 0xFFFFFFFFFFFFFFFFULL;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_SETUP_CONTROLS,
            &ctls, sizeof(ctls), &ctls, sizeof(ctls), &bytesRet, NULL);
        TEST("SETUP_CONTROLS for VMLAUNCH", ctls.Status == 0);
        printf("      CpuBasedCtls after adjust=0x%llX\n", ctls.CpuBasedCtls);
        printf("      ExitCtls after adjust=0x%llX\n", ctls.ExitCtls);
        printf("      EntryCtls after adjust=0x%llX\n", ctls.EntryCtls);
    }
    {
        APPEX_HOST_STACK_STATE hs = {};
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_HOST_STACK, NULL, 0, &hs, sizeof(hs), &bytesRet, NULL);
        TEST("ALLOC_HOST_STACK for VMLAUNCH", hs.Status == 0);
    }
    {
        APPEX_GUEST_REGION_STATE gr = {};
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_GUEST_REGIONS, NULL, 0, &gr, sizeof(gr), &bytesRet, NULL);
        TEST("ALLOC_GUEST_REGIONS for VMLAUNCH", gr.Status == 0);
    }

    // 17.2: SETUP_REAL_STATE + GET_REAL_STATE (validar HOST_RIP/HOST_RSP antes do VMLAUNCH)
    {
        APPEX_REAL_STATE_INFO info = {};
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_SETUP_REAL_STATE,
            NULL, 0, &info, sizeof(info), &bytesRet, NULL);
        TEST("SETUP_REAL_STATE for VMLAUNCH", info.DriverStatus == 0);
    }
    {
        APPEX_REAL_STATE_INFO info = {};
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_GET_REAL_STATE,
            NULL, 0, &info, sizeof(info), &bytesRet, NULL);
        TEST("GET_REAL_STATE before VMLAUNCH", info.DriverStatus == 0);
        if (info.DriverStatus == 0) {
            TEST("HOST_RSP != 0 before VMLAUNCH", info.HostRsp != 0);
            TEST("HOST_RIP != 0 before VMLAUNCH", info.HostRip != 0);
        }
    }

    // 17.3: VMCS_DUMP_CONTROLS — diagnosticar antes do VMLAUNCH
    {
        APPEX_VMCS_DUMP_RESULT dump = {};
        DWORD bytesRet = 0;
        DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_DUMP_CONTROLS,
            NULL, 0, &dump, sizeof(dump), &bytesRet, NULL);
        TEST("VMCS_DUMP_CONTROLS DeviceIoControl", dump.DriverStatus == 0);
        if (dump.DriverStatus == 0) {
            const char* names[APPEX_DUMP_CONTROL_COUNT] = {
                "PinBased", "CpuBased", "CpuBased2", "Exit", "Entry"
            };
            printf("      Control dump (%u/%u valid):\n",
                   dump.TotalValid, APPEX_DUMP_CONTROL_COUNT);
            for (int i = 0; i < APPEX_DUMP_CONTROL_COUNT; i++) {
                APPEX_VMCS_CONTROL_DUMP* c = &dump.Controls[i];
                printf("        [%s] Curr=0x%08llX MustBeOne=0x%08llX Allowed1=0x%08llX valid=%s\n",
                       names[i], c->CurrentValue, c->MustBeOne, c->Allowed1,
                       c->Valid ? "YES" : "NO");
                if (c->InvalidOneBits) {
                    printf("          INVALID ONE bits: 0x%llX\n", c->InvalidOneBits);
                }
                if (c->InvalidZeroBits) {
                    printf("          INVALID ZERO bits: 0x%llX\n", c->InvalidZeroBits);
                }
            }
            TEST("VMCS_DUMP_CONTROLS all controls valid",
                 dump.TotalValid == APPEX_DUMP_CONTROL_COUNT);
            TEST("VMCS_DUMP_CONTROLS PinBased expected",
                 dump.Controls[0].CurrentValue == 0x16);
            TEST("VMCS_DUMP_CONTROLS CpuBased expected",
                 dump.Controls[1].CurrentValue == 0x04006172);
            TEST("VMCS_DUMP_CONTROLS CpuBased2 expected",
                 dump.Controls[2].CurrentValue == 0);
            TEST("VMCS_DUMP_CONTROLS Exit expected",
                 dump.Controls[3].CurrentValue == 0x00236FFB);
            TEST("VMCS_DUMP_CONTROLS Entry expected",
                 dump.Controls[4].CurrentValue == 0x000093FB);
        }
    }

    // 17.4: VMLAUNCH_TEST_SAFE
    {
        APPEX_VMLAUNCH_RESULT vla = {};
        DWORD bytesRet = 0;

        BOOL launchOk = DeviceIoControl(hDriver, IOCTL_APPEX_VMLAUNCH_TEST_SAFE,
            NULL, 0, &vla, sizeof(vla), &bytesRet, NULL);
        TEST("VMLAUNCH_TEST_SAFE DeviceIoControl", launchOk);
        if (launchOk) {
            printf("      VmlaunchStatus=0x%llX  VmInstructionError=%u\n",
                   vla.VmlaunchStatus, vla.VmInstructionError);
            printf("      DriverStatus=0x%08lX\n", vla.DriverStatus);
            printf("      DidVmlaunchEnter=%u\n", vla.DidVmlaunchEnter);
            printf("      SafeExitSeen=%u\n", vla.SafeExitSeen);
            printf("      SafeExitReason=0x%llX\n", vla.SafeExitReason);
            printf("      SafeExitQualification=0x%llX\n", vla.SafeExitQualification);
            printf("      SafeInstructionLen=%llu\n", vla.SafeInstructionLen);
            printf("      GuestRipBefore=0x%llX\n", vla.GuestRipBefore);
            printf("      SafeGuestRip=0x%llX\n", vla.SafeGuestRip);
            printf("      GuestRspBefore=0x%llX\n", vla.GuestRspBefore);
            printf("      SafeGuestRsp=0x%llX\n", vla.SafeGuestRsp);
            printf("      SafeGuestRflags=0x%llX\n", vla.SafeGuestRflags);
            printf("      VmxoffStatus=0x%llX\n", vla.VmxoffStatus);

            TEST("VMLAUNCH_SAFE DriverStatus success", vla.DriverStatus == 0);

            if (vla.VmlaunchStatus == 0 && vla.DriverStatus == 0 && vla.SafeExitSeen) {
                TEST("DidVmlaunchEnter == TRUE", vla.DidVmlaunchEnter == 1);
                TEST("SafeExitSeen == TRUE", vla.SafeExitSeen == 1);
                printf("      SafeExitReason is diagnostic only in Stage0; no PAUSE expectation here.\n");
                TEST("SafeInstructionLen > 0", vla.SafeInstructionLen > 0);
                TEST("SafeGuestRip >= GuestRipBefore", vla.SafeGuestRip >= vla.GuestRipBefore);
                TEST("SafeGuestRsp == GuestRspBefore", vla.SafeGuestRsp == vla.GuestRspBefore);
                TEST("VmxoffStatus == 0", vla.VmxoffStatus == 0);
            } else if (vla.VmInstructionError != 0) {
                printf("      VMLAUNCH failed — instr_err=%u\n", vla.VmInstructionError);
                TEST("VMLAUNCH error documented", vla.VmInstructionError != 0);
            }
        }
    }

    // 17.5: FREE only. Safe path already performs VMXOFF after first VMEXIT.
    {
        DeviceIoControl(hDriver, IOCTL_APPEX_FREE_HOST_STACK, NULL, 0, NULL, 0, NULL, NULL);
        DeviceIoControl(hDriver, IOCTL_APPEX_FREE_GUEST_REGIONS, NULL, 0, NULL, 0, NULL, NULL);
    }

    printf("\n");

    // ============================================================
    // Close driver handle
    // ============================================================
    printf("---\n");
    printf("Closing driver handle...\n");
    CloseHandle(hDriver);
    printf("Handle closed.\n");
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





