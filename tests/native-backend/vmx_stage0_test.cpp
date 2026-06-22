#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;
#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0L)
#endif

#define IOCTL_APPEX_VMXON              CTL_CODE(FILE_DEVICE_UNKNOWN, 0x810, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMXOFF             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x811, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VMX_STATE      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x812, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_LOAD          CTL_CODE(FILE_DEVICE_UNKNOWN, 0x813, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_UNLOAD        CTL_CODE(FILE_DEVICE_UNKNOWN, 0x814, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_SETUP_CONTROLS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x81A, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_ALLOC_HOST_STACK   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x820, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_FREE_HOST_STACK    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x821, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_ALLOC_GUEST_REGIONS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x825, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_FREE_GUEST_REGIONS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x826, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_SETUP_REAL_STATE   CTL_CODE(FILE_DEVICE_UNKNOWN, 0x823, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMCS_DUMP_CONTROLS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x829, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMLAUNCH_TEST_SAFE CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82A, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE0 CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82B, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_STAGE0_READ_BREADCRUMBS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82E, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define BC_STAGE0_BEGIN              0xB0000001ULL
#define BC_STAGE0_VMCS_READY         0xB0000002ULL
#define BC_STAGE0_HOST_READY         0xB0000003ULL
#define BC_STAGE0_GUEST_READY        0xB0000004ULL
#define BC_STAGE0_BEFORE_VMLAUNCH    0xB0000005ULL
#define BC_STAGE0_AFTER_VMEXIT_STUB  0xB0000006ULL
#define BC_STAGE0_AFTER_VMXOFF       0xB0000007ULL
#define BC_STAGE0_AFTER_TRAMPOLINE   0xB0000008ULL
#define BC_STAGE0_RETURN_TO_C        0xB0000009ULL
#define BC_STAGE0_VMXOFF_SKIPPED     0xB000000AULL
#define BC_STAGE0_CR8_SAVED          0xB000000BULL
#define BC_STAGE0_CR8_RESTORED       0xB000000CULL
#define BC_STAGE0_RFLAGS_RESTORED    0xB000000DULL
#define BC_STAGE0_SAFE_TO_COMPLETE_IRP 0xB000000EULL
#define BC_STAGE0_FAIL_BEFORE_ENTRY  0xB00000F1ULL

typedef struct _APPEX_VMCS_CONTROLS {
    UINT64 PinBasedCtls;
    UINT64 CpuBasedCtls;
    UINT64 CpuBasedCtls2;
    UINT64 ExitCtls;
    UINT64 EntryCtls;
    UINT64 LinkPointer;
    NTSTATUS Status;
    UINT32 VmInstructionError;
    UINT32 Reserved;
} APPEX_VMCS_CONTROLS;

typedef struct _APPEX_REAL_STATE_INFO {
    UINT64 HostCr0, HostCr3, HostCr4;
    USHORT HostCsSelector, HostSsSelector, HostDsSelector;
    USHORT HostEsSelector, HostFsSelector, HostGsSelector;
    USHORT HostTrSelector;
    UINT64 HostFsBase, HostGsBase, HostTrBase;
    UINT64 HostGdtrBase;
    UINT32 HostGdtrLimit;
    UINT64 HostIdtrBase;
    UINT32 HostIdtrLimit;
    UINT64 HostSysenterCs, HostSysenterEsp, HostSysenterEip;
    UINT64 HostRsp, HostRip;
    UINT64 GuestCr0, GuestCr3, GuestCr4;
    UINT64 GuestRip, GuestRsp, GuestRflags;
    NTSTATUS DriverStatus;
    UINT32 VmInstructionError;
    UINT32 Reserved;
} APPEX_REAL_STATE_INFO;

typedef struct _APPEX_HOST_STACK_STATE {
    UINT64 StackBase;
    UINT64 StackTop;
    UINT32 StackSize;
    NTSTATUS Status;
} APPEX_HOST_STACK_STATE;

typedef struct _APPEX_GUEST_REGION_STATE {
    UINT64 GuestCodeBase;
    UINT64 GuestCodeRip;
    UINT64 GuestStackBase;
    UINT64 GuestStackTop;
    UINT32 CodeSize;
    UINT32 StackSize;
    NTSTATUS Status;
} APPEX_GUEST_REGION_STATE;

typedef struct _APPEX_VMCS_CONTROL_DUMP {
    UINT64 CurrentValue;
    UINT64 Allowed0;
    UINT64 Allowed1;
    UINT64 MustBeZero;
    UINT64 MustBeOne;
    UINT64 InvalidZeroBits;
    UINT64 InvalidOneBits;
    UINT32 NameIndex;
    UINT32 Valid;
} APPEX_VMCS_CONTROL_DUMP;

#define APPEX_DUMP_CONTROL_COUNT 5
typedef struct _APPEX_VMCS_DUMP_RESULT {
    NTSTATUS DriverStatus;
    UINT32 VmInstructionError;
    UINT32 TotalValid;
    APPEX_VMCS_CONTROL_DUMP Controls[APPEX_DUMP_CONTROL_COUNT];
} APPEX_VMCS_DUMP_RESULT;

typedef struct _APPEX_STAGE0_BREADCRUMBS {
    UINT64 Breadcrumb;
    UINT64 LastCpu;
    UINT64 LaunchStatus;
    UINT64 VmxoffStatus;
    UINT64 HostRip;
    UINT64 HostRsp;
    UINT64 GuestRip;
    UINT64 GuestRsp;
} APPEX_STAGE0_BREADCRUMBS;

typedef struct _APPEX_VMLAUNCH_RESULT {
    NTSTATUS DriverStatus;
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
    APPEX_STAGE0_BREADCRUMBS Stage0Breadcrumbs;
    UINT64  SavedCr8;
    UINT64  Cr8BeforeReturn;
    UINT64  Cr8AfterRestore;
    UINT64  CurrentCr8InC;
    UINT64  SavedRflags;
    UINT64  RflagsBeforeRestore;
    UINT64  RflagsAfterRestore;
    UINT64  Cr8GuardFixed;
} APPEX_VMLAUNCH_RESULT;

static const char* BreadcrumbName(UINT64 value) {
    switch (value) {
    case BC_STAGE0_BEGIN: return "BC_STAGE0_BEGIN";
    case BC_STAGE0_VMCS_READY: return "BC_STAGE0_VMCS_READY";
    case BC_STAGE0_HOST_READY: return "BC_STAGE0_HOST_READY";
    case BC_STAGE0_GUEST_READY: return "BC_STAGE0_GUEST_READY";
    case BC_STAGE0_BEFORE_VMLAUNCH: return "BC_STAGE0_BEFORE_VMLAUNCH";
    case BC_STAGE0_AFTER_VMEXIT_STUB: return "BC_STAGE0_AFTER_VMEXIT_STUB";
    case BC_STAGE0_AFTER_VMXOFF: return "BC_STAGE0_AFTER_VMXOFF";
    case BC_STAGE0_AFTER_TRAMPOLINE: return "BC_STAGE0_AFTER_TRAMPOLINE";
    case BC_STAGE0_RETURN_TO_C: return "BC_STAGE0_RETURN_TO_C";
    case BC_STAGE0_VMXOFF_SKIPPED: return "BC_STAGE0_VMXOFF_SKIPPED";
    case BC_STAGE0_CR8_SAVED: return "BC_STAGE0_CR8_SAVED";
    case BC_STAGE0_CR8_RESTORED: return "BC_STAGE0_CR8_RESTORED";
    case BC_STAGE0_RFLAGS_RESTORED: return "BC_STAGE0_RFLAGS_RESTORED";
    case BC_STAGE0_SAFE_TO_COMPLETE_IRP: return "BC_STAGE0_SAFE_TO_COMPLETE_IRP";
    case BC_STAGE0_FAIL_BEFORE_ENTRY: return "BC_STAGE0_FAIL_BEFORE_ENTRY";
    default: return "UNKNOWN";
    }
}

static void PrintBreadcrumbs(const char* title, const APPEX_STAGE0_BREADCRUMBS& bc) {
    printf("\n--- %s ---\n", title);
    printf("  Breadcrumb   = 0x%llX (%s)\n", bc.Breadcrumb, BreadcrumbName(bc.Breadcrumb));
    printf("  LastCpu      = 0x%llX\n", bc.LastCpu);
    printf("  LaunchStatus = 0x%llX\n", bc.LaunchStatus);
    printf("  VmxoffStatus = 0x%llX\n", bc.VmxoffStatus);
    printf("  HostRip      = 0x%llX\n", bc.HostRip);
    printf("  HostRsp      = 0x%llX\n", bc.HostRsp);
    printf("  GuestRip     = 0x%llX\n", bc.GuestRip);
    printf("  GuestRsp     = 0x%llX\n", bc.GuestRsp);
}

static void ReadAndPrintBreadcrumbs(HANDLE hDriver, const char* title) {
    APPEX_STAGE0_BREADCRUMBS bc = {};
    DWORD bytesRet = 0;
    BOOL ok = DeviceIoControl(hDriver, IOCTL_APPEX_STAGE0_READ_BREADCRUMBS,
        NULL, 0, &bc, sizeof(bc), &bytesRet, NULL);
    printf("\nREAD_BREADCRUMBS %s: %s bytes=%lu", title, ok ? "OK" : "FAIL", bytesRet);
    if (!ok) {
        printf(" err=%lu\n", GetLastError());
        return;
    }
    printf("\n");
    PrintBreadcrumbs(title, bc);
}

static void PrintStatus(const char* label, BOOL ok, NTSTATUS st, DWORD err) {
    printf("  [%s] DeviceIoControl=%s", label, ok ? "OK" : "FAIL");
    if (!ok) printf(" err=%lu", err);
    if (st != STATUS_SUCCESS) printf(" (status=0x%08lX)", st);
    printf("\n");
}

int main() {
    printf("============================================\n");
    printf(" APPEX Stage0 CPUID smoke test\n");
    printf(" (CPUID VMEXIT trigger, no C call, no VMREAD)\n");
    printf("============================================\n\n");

    HANDLE hDriver = CreateFileW(L"\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL);
    if (hDriver == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        printf("ERROR: Cannot open driver (err=%lu)\n", err);
        return 1;
    }
    printf("[OK] Driver opened.\n\n");
    ReadAndPrintBreadcrumbs(hDriver, "before Stage0");

    DWORD bytesRet = 0;
    BOOL ok;
    APPEX_VMCS_CONTROLS ctls = {};
    APPEX_HOST_STACK_STATE hs = {};
    APPEX_GUEST_REGION_STATE gr = {};
    APPEX_REAL_STATE_INFO info = {};
    APPEX_VMCS_DUMP_RESULT dump = {};
    APPEX_VMLAUNCH_RESULT vla = {};
    NTSTATUS unloadResult = 0;
    NTSTATUS vmxoffResult = 0;

    printf("--- Phase 1: VMXON ---\n");
    NTSTATUS vmxResult = 0;
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMXON, NULL, 0, &vmxResult, sizeof(vmxResult), &bytesRet, NULL);
    PrintStatus("VMXON", ok, vmxResult, GetLastError());
    if (!ok || vmxResult != 0) { printf("ABORT: VMXON failed\n"); goto cleanup; }

    printf("\n--- Phase 2: VMCS_LOAD ---\n");
    NTSTATUS vmcsResult = 0;
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD, NULL, 0, &vmcsResult, sizeof(vmcsResult), &bytesRet, NULL);
    PrintStatus("VMCS_LOAD", ok, vmcsResult, GetLastError());
    if (!ok || vmcsResult != 0) { printf("ABORT: VMCS_LOAD failed\n"); goto cleanup_vmx; }

    printf("\n--- Phase 3: VMCS_SETUP_CONTROLS ---\n");
    ctls.PinBasedCtls = 0;
    ctls.CpuBasedCtls = 0;
    ctls.CpuBasedCtls2 = 0;
    ctls.ExitCtls = 0;
    ctls.EntryCtls = 0;
    ctls.LinkPointer = 0xFFFFFFFFFFFFFFFFULL;
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_SETUP_CONTROLS,
        &ctls, sizeof(ctls), &ctls, sizeof(ctls), &bytesRet, NULL);
    PrintStatus("SETUP_CONTROLS", ok, ctls.Status, GetLastError());
    if (!ok || ctls.Status != 0) { printf("ABORT: SETUP_CONTROLS failed\n"); goto cleanup_vmcs; }

    printf("\n--- Phase 4: ALLOC_HOST_STACK (64KB) ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_HOST_STACK, NULL, 0,
        &hs, sizeof(hs), &bytesRet, NULL);
    PrintStatus("ALLOC_HOST_STACK", ok, hs.Status, GetLastError());
    if (!ok || hs.Status != 0) { printf("ABORT: ALLOC_HOST_STACK failed\n"); goto cleanup_vmcs; }
    printf("         StackBase=0x%llX StackTop=0x%llX Size=%u\n", hs.StackBase, hs.StackTop, hs.StackSize);

    printf("\n--- Phase 5: ALLOC_GUEST_REGIONS ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_GUEST_REGIONS, NULL, 0,
        &gr, sizeof(gr), &bytesRet, NULL);
    PrintStatus("ALLOC_GUEST_REGIONS", ok, gr.Status, GetLastError());
    if (!ok || gr.Status != 0) { printf("ABORT: ALLOC_GUEST_REGIONS failed\n"); goto cleanup_hs; }
    printf("         CodeBase=0x%llX CodeRip=0x%llX StackBase=0x%llX StackTop=0x%llX\n",
        gr.GuestCodeBase, gr.GuestCodeRip, gr.GuestStackBase, gr.GuestStackTop);

    printf("\n--- Phase 6: SETUP_REAL_STATE ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_SETUP_REAL_STATE, NULL, 0,
        &info, sizeof(info), &bytesRet, NULL);
    PrintStatus("SETUP_REAL_STATE", ok, info.DriverStatus, GetLastError());
    if (!ok || info.DriverStatus != 0) { printf("ABORT: SETUP_REAL_STATE failed\n"); goto cleanup_gr; }

    printf("\n--- Phase 7: VMCS_DUMP_CONTROLS (diagnostic) ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_DUMP_CONTROLS, NULL, 0,
        &dump, sizeof(dump), &bytesRet, NULL);
    PrintStatus("DUMP_CONTROLS", ok, dump.DriverStatus, GetLastError());
    if (ok && dump.DriverStatus == 0) {
        printf("         TotalValid=%u\n", dump.TotalValid);
        for (UINT32 j = 0; j < APPEX_DUMP_CONTROL_COUNT; j++) {
            printf("         Ctrl[%u] Valid=%u Current=0x%llX\n",
                j, dump.Controls[j].Valid, dump.Controls[j].CurrentValue);
        }
    }

    printf("\n--- Phase 8: VMLAUNCH_TEST_STAGE0 (CPUID smoke test) ---\n");
    printf("  (CPUID -> VMEXIT minimo: marker + VMXOFF + retorno)\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE0,
        NULL, 0, &vla, sizeof(vla), &bytesRet, NULL);
    printf("\n=== VMLAUNCH STAGE0 RESULT ===\n");
    printf("DeviceIoControl returned: %s\n", ok ? "TRUE" : "FALSE");
    if (!ok) printf("  GetLastError = %lu\n", GetLastError());
    printf("Bytes returned: %lu\n", bytesRet);
    printf("  DriverStatus       = 0x%08lX (%ld)\n", vla.DriverStatus, vla.DriverStatus);
    printf("  VmInstructionError = %u\n", vla.VmInstructionError);
    printf("  VmlaunchStatus     = 0x%llX  (0=success, !=0=VMfail)\n", vla.VmlaunchStatus);
    printf("  DidVmlaunchEnter   = %u     (1=guest executou)\n", vla.DidVmlaunchEnter);
    printf("  SafeExitSeen       = %u     (1=g_SafeStageMarker==0xE1000001)\n", vla.SafeExitSeen);
    printf("  StageMarker        = 0x%llX (g_SafeStageMarker)\n", vla.SafeExitReason);
    printf("  StageVmxoffStatus  = 0x%llX (g_SafeStageVmxoffStatus)\n", vla.ExitQualification);
    printf("  VmxoffStatus       = 0x%llX (0=VMXOFF ok)\n", vla.VmxoffStatus);
    printf("  GuestRipBefore     = 0x%llX\n", vla.GuestRipBefore);
    printf("  GuestRspBefore     = 0x%llX\n", vla.GuestRspBefore);
    PrintBreadcrumbs("Stage0 result snapshot", vla.Stage0Breadcrumbs);
    printf("=============================\n");
    ReadAndPrintBreadcrumbs(hDriver, "after Stage0");

    printf("\n--- Verificacao do Stage0 CPUID smoke test ---\n");
    if (ok && vla.DriverStatus == 0 && vla.VmlaunchStatus == 0 &&
        vla.SafeExitSeen && vla.SafeExitReason == 0xE1000001 &&
        vla.ExitQualification == 0 && vla.VmxoffStatus == 0) {
        printf("  >>> STAGE0 CPUID PASS: IOCTL retornou, marker=0xE1000001, VMXOFF status=0\n");
        printf("  >>> Stage0 nao le nem valida ExitReason nesta fase.\n");
    } else if (vla.DidVmlaunchEnter && vla.ExitQualification != 0) {
        printf("  >>> VMXOFF FAILED with status 0x%llX\n", vla.ExitQualification);
    } else if (!vla.DidVmlaunchEnter) {
        printf("  >>> VMLAUNCH NAO entrou no guest (VMfail)\n");
    }

cleanup_gr:
    printf("\n--- Cleanup: FREE_GUEST_REGIONS ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_FREE_GUEST_REGIONS, NULL, 0, NULL, 0, NULL, NULL);
    PrintStatus("FREE_GUEST_REGIONS", ok, 0, GetLastError());

cleanup_hs:
    printf("\n--- Cleanup: FREE_HOST_STACK ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_FREE_HOST_STACK, NULL, 0, NULL, 0, NULL, NULL);
    PrintStatus("FREE_HOST_STACK", ok, 0, GetLastError());

cleanup_vmcs:
    printf("\n--- Cleanup: VMCS_UNLOAD ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD, NULL, 0,
        &unloadResult, sizeof(unloadResult), &bytesRet, NULL);
    PrintStatus("VMCS_UNLOAD", ok, unloadResult, GetLastError());

cleanup_vmx:
    printf("\n--- Cleanup: VMXOFF ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF, NULL, 0, &vmxoffResult, sizeof(vmxoffResult), &bytesRet, NULL);
    PrintStatus("VMXOFF", ok, vmxoffResult, GetLastError());

cleanup:
    CloseHandle(hDriver);
    printf("\n=== TEST FINISHED ===\n");
    printf("IMPORTANTE: Driver parado. Execute: sc stop APPEXHyper\n");
    return 0;
}
