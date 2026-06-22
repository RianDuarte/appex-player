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
    case BC_STAGE0_BEGIN:
        return "BC_STAGE0_BEGIN";
    case BC_STAGE0_VMCS_READY:
        return "BC_STAGE0_VMCS_READY";
    case BC_STAGE0_HOST_READY:
        return "BC_STAGE0_HOST_READY";
    case BC_STAGE0_GUEST_READY:
        return "BC_STAGE0_GUEST_READY";
    case BC_STAGE0_BEFORE_VMLAUNCH:
        return "BC_STAGE0_BEFORE_VMLAUNCH";
    case BC_STAGE0_AFTER_VMEXIT_STUB:
        return "BC_STAGE0_AFTER_VMEXIT_STUB";
    case BC_STAGE0_AFTER_VMXOFF:
        return "BC_STAGE0_AFTER_VMXOFF";
    case BC_STAGE0_AFTER_TRAMPOLINE:
        return "BC_STAGE0_AFTER_TRAMPOLINE";
    case BC_STAGE0_RETURN_TO_C:
        return "BC_STAGE0_RETURN_TO_C";
    case BC_STAGE0_VMXOFF_SKIPPED:
        return "BC_STAGE0_VMXOFF_SKIPPED";
    case BC_STAGE0_CR8_SAVED:
        return "BC_STAGE0_CR8_SAVED";
    case BC_STAGE0_CR8_RESTORED:
        return "BC_STAGE0_CR8_RESTORED";
    case BC_STAGE0_RFLAGS_RESTORED:
        return "BC_STAGE0_RFLAGS_RESTORED";
    case BC_STAGE0_SAFE_TO_COMPLETE_IRP:
        return "BC_STAGE0_SAFE_TO_COMPLETE_IRP";
    case BC_STAGE0_FAIL_BEFORE_ENTRY:
        return "BC_STAGE0_FAIL_BEFORE_ENTRY";
    default:
        return "UNKNOWN";
    }
}

static void PrintBreadcrumbs(const APPEX_STAGE0_BREADCRUMBS& bc) {
    std::printf("  Breadcrumb   = 0x%016llX (%s)\n", bc.Breadcrumb, BreadcrumbName(bc.Breadcrumb));
    std::printf("  LastCpu      = 0x%016llX\n", bc.LastCpu);
    std::printf("  LaunchStatus = 0x%016llX\n", bc.LaunchStatus);
    std::printf("  VmxoffStatus = 0x%016llX\n", bc.VmxoffStatus);
    std::printf("  HostRip      = 0x%016llX\n", bc.HostRip);
    std::printf("  HostRsp      = 0x%016llX\n", bc.HostRsp);
    std::printf("  GuestRip     = 0x%016llX\n", bc.GuestRip);
    std::printf("  GuestRsp     = 0x%016llX\n", bc.GuestRsp);
}

int main() {
    std::printf("============================================\n");
    std::printf(" APPEX STAGE0 READ BREADCRUMBS ONLY\n");
    std::printf(" no VMXON, no VMLAUNCH, no VMRESUME\n");
    std::printf("============================================\n\n");

    HANDLE hDriver = CreateFileW(L"\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hDriver == INVALID_HANDLE_VALUE) {
        std::printf("ERROR: Cannot open driver (GetLastError=%lu)\n", GetLastError());
        return 1;
    }

    APPEX_STAGE0_BREADCRUMBS bc = {};
    DWORD bytesRet = 0;
    BOOL ok = DeviceIoControl(hDriver,
        IOCTL_APPEX_STAGE0_READ_BREADCRUMBS,
        nullptr, 0,
        &bc, sizeof(bc),
        &bytesRet,
        nullptr);

    DWORD lastError = ok ? 0 : GetLastError();
    CloseHandle(hDriver);

    std::printf("IOCTL returned       : %s\n", ok ? "TRUE" : "FALSE");
    std::printf("GetLastError         : %lu\n", lastError);
    std::printf("Bytes returned       : %lu\n", bytesRet);
    PrintBreadcrumbs(bc);

    return ok ? 0 : 2;
}
