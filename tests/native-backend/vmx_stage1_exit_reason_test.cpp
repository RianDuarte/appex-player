#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;
#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0L)
#endif

#include "../../driver/appexhyper/inc/appexhyper.h"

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

static void PrintStatus(const char* label, BOOL ok, NTSTATUS st, DWORD err) {
    std::printf("  [%s] DeviceIoControl=%s", label, ok ? "OK" : "FAIL");
    if (!ok) std::printf(" err=%lu", err);
    if (st != STATUS_SUCCESS) std::printf(" status=0x%08lX", st);
    std::printf("\n");
}

static void PrintBreadcrumbs(const APPEX_STAGE0_BREADCRUMBS& bc) {
    std::printf("  Breadcrumb   = 0x%llX (%s)\n", bc.Breadcrumb, BreadcrumbName(bc.Breadcrumb));
    std::printf("  LastCpu      = 0x%llX\n", bc.LastCpu);
    std::printf("  LaunchStatus = 0x%llX\n", bc.LaunchStatus);
    std::printf("  VmxoffStatus = 0x%llX\n", bc.VmxoffStatus);
    std::printf("  HostRip      = 0x%llX\n", bc.HostRip);
    std::printf("  HostRsp      = 0x%llX\n", bc.HostRsp);
    std::printf("  GuestRip     = 0x%llX\n", bc.GuestRip);
    std::printf("  GuestRsp     = 0x%llX\n", bc.GuestRsp);
}

int main() {
    std::printf("============================================\n");
    std::printf(" APPEX Stage1 CPUID exit reason test\n");
    std::printf(" Stage1 only: VMREAD reason, no VMRESUME\n");
    std::printf("============================================\n\n");

    HANDLE hDriver = CreateFileW(L"\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hDriver == INVALID_HANDLE_VALUE) {
        std::printf("ERROR: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    DWORD bytesRet = 0;
    BOOL ok = FALSE;
    NTSTATUS vmxResult = 0, vmcsResult = 0, unloadResult = 0, vmxoffResult = 0;
    APPEX_VMCS_CONTROLS ctls = {};
    APPEX_HOST_STACK_STATE hs = {};
    APPEX_GUEST_REGION_STATE gr = {};
    APPEX_REAL_STATE_INFO info = {};
    APPEX_VMCS_DUMP_RESULT dump = {};
    APPEX_VMLAUNCH_RESULT vla = {};

    std::printf("--- Phase 1: VMXON ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMXON, nullptr, 0, &vmxResult, sizeof(vmxResult), &bytesRet, nullptr);
    PrintStatus("VMXON", ok, vmxResult, GetLastError());
    if (!ok || vmxResult != STATUS_SUCCESS) goto cleanup;

    std::printf("\n--- Phase 2: VMCS_LOAD ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_LOAD, nullptr, 0, &vmcsResult, sizeof(vmcsResult), &bytesRet, nullptr);
    PrintStatus("VMCS_LOAD", ok, vmcsResult, GetLastError());
    if (!ok || vmcsResult != STATUS_SUCCESS) goto cleanup_vmx;

    std::printf("\n--- Phase 3: VMCS_SETUP_CONTROLS ---\n");
    ctls.LinkPointer = 0xFFFFFFFFFFFFFFFFULL;
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_SETUP_CONTROLS, &ctls, sizeof(ctls), &ctls, sizeof(ctls), &bytesRet, nullptr);
    PrintStatus("SETUP_CONTROLS", ok, ctls.Status, GetLastError());
    if (!ok || ctls.Status != STATUS_SUCCESS) goto cleanup_vmcs;

    std::printf("\n--- Phase 4: ALLOC_HOST_STACK ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_HOST_STACK, nullptr, 0, &hs, sizeof(hs), &bytesRet, nullptr);
    PrintStatus("ALLOC_HOST_STACK", ok, hs.Status, GetLastError());
    if (!ok || hs.Status != STATUS_SUCCESS) goto cleanup_vmcs;

    std::printf("\n--- Phase 5: ALLOC_GUEST_REGIONS ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_ALLOC_GUEST_REGIONS, nullptr, 0, &gr, sizeof(gr), &bytesRet, nullptr);
    PrintStatus("ALLOC_GUEST_REGIONS", ok, gr.Status, GetLastError());
    if (!ok || gr.Status != STATUS_SUCCESS) goto cleanup_hs;

    std::printf("\n--- Phase 6: SETUP_REAL_STATE ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_SETUP_REAL_STATE, nullptr, 0, &info, sizeof(info), &bytesRet, nullptr);
    PrintStatus("SETUP_REAL_STATE", ok, info.DriverStatus, GetLastError());
    if (!ok || info.DriverStatus != STATUS_SUCCESS) goto cleanup_gr;

    std::printf("\n--- Phase 7: VMCS_DUMP_CONTROLS ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_DUMP_CONTROLS, nullptr, 0, &dump, sizeof(dump), &bytesRet, nullptr);
    PrintStatus("DUMP_CONTROLS", ok, dump.DriverStatus, GetLastError());

    std::printf("\n--- Phase 8: VMLAUNCH_TEST_STAGE1_EXIT_REASON ---\n");
    ok = DeviceIoControl(hDriver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON,
        nullptr, 0, &vla, sizeof(vla), &bytesRet, nullptr);

    std::printf("\n=== VMLAUNCH STAGE1 RESULT ===\n");
    std::printf("DeviceIoControl returned: %s\n", ok ? "TRUE" : "FALSE");
    if (!ok) std::printf("  GetLastError = %lu\n", GetLastError());
    std::printf("Bytes returned                = %lu\n", bytesRet);
    std::printf("DriverStatus                  = 0x%08lX\n", vla.DriverStatus);
    std::printf("VmlaunchStatus                = 0x%llX\n", vla.VmlaunchStatus);
    std::printf("SafeExitSeen                  = %u\n", vla.SafeExitSeen);
    std::printf("StageMarker                   = 0x%llX\n", vla.SafeExitReason);
    std::printf("VmxoffStatus                  = 0x%llX\n", vla.VmxoffStatus);
    std::printf("Stage1ExitReason              = 0x%llX\n", vla.Stage1ExitReason);
    std::printf("Stage1ExitReasonBasic         = 0x%llX\n", vla.Stage1ExitReason & 0xFFFFULL);
    std::printf("Stage1InstructionLen          = 0x%llX\n", vla.Stage1InstructionLen);
    std::printf("Stage1ExitQualification       = 0x%llX\n", vla.Stage1ExitQualification);
    std::printf("Stage1GuestRip                = 0x%llX\n", vla.Stage1GuestRip);
    std::printf("Stage1GuestRsp                = 0x%llX\n", vla.Stage1GuestRsp);
    std::printf("VmreadStatusExitReason        = 0x%llX\n", vla.VmreadStatusExitReason);
    std::printf("VmreadStatusInstructionLen    = 0x%llX\n", vla.VmreadStatusInstructionLen);
    std::printf("VmreadStatusExitQualification = 0x%llX\n", vla.VmreadStatusExitQualification);
    std::printf("VmreadStatusGuestRip          = 0x%llX\n", vla.VmreadStatusGuestRip);
    std::printf("VmreadStatusGuestRsp          = 0x%llX\n", vla.VmreadStatusGuestRsp);
    std::printf("SavedCr8                      = 0x%llX\n", vla.SavedCr8);
    std::printf("Cr8BeforeReturn               = 0x%llX\n", vla.Cr8BeforeReturn);
    std::printf("Cr8AfterRestore               = 0x%llX\n", vla.Cr8AfterRestore);
    std::printf("CurrentCr8InC                 = 0x%llX\n", vla.CurrentCr8InC);
    std::printf("Cr8GuardFixed                 = 0x%llX\n", vla.Cr8GuardFixed);
    std::printf("SavedRflags                   = 0x%llX\n", vla.SavedRflags);
    std::printf("RflagsBeforeRestore           = 0x%llX\n", vla.RflagsBeforeRestore);
    std::printf("RflagsAfterRestore            = 0x%llX\n", vla.RflagsAfterRestore);
    PrintBreadcrumbs(vla.Stage0Breadcrumbs);

cleanup_gr:
    DeviceIoControl(hDriver, IOCTL_APPEX_FREE_GUEST_REGIONS, nullptr, 0, nullptr, 0, nullptr, nullptr);
cleanup_hs:
    DeviceIoControl(hDriver, IOCTL_APPEX_FREE_HOST_STACK, nullptr, 0, nullptr, 0, nullptr, nullptr);
cleanup_vmcs:
    DeviceIoControl(hDriver, IOCTL_APPEX_VMCS_UNLOAD, nullptr, 0, &unloadResult, sizeof(unloadResult), &bytesRet, nullptr);
cleanup_vmx:
    DeviceIoControl(hDriver, IOCTL_APPEX_VMXOFF, nullptr, 0, &vmxoffResult, sizeof(vmxoffResult), &bytesRet, nullptr);
cleanup:
    CloseHandle(hDriver);
    std::printf("\n=== TEST FINISHED ===\n");
    return 0;
}
