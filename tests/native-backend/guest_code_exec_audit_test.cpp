#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;
#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0L)
#endif

#include "../../driver/appexhyper/inc/appexhyper.h"

static const char* SourceName(UINT32 source) {
    switch (source) {
    case APPEX_GUEST_CODE_SOURCE_NONE:
        return "NONE";
    case APPEX_GUEST_CODE_SOURCE_POOL_NX:
        return "POOL_NX";
    case APPEX_GUEST_CODE_SOURCE_DRIVER_TEXT:
        return "DRIVER_TEXT";
    default:
        return "UNKNOWN";
    }
}

static void PrintHex64(const char* name, UINT64 value) {
    std::printf("  %-32s = 0x%016llX\n", name, value);
}

static void PrintCheck(const char* name, bool ok) {
    std::printf("  [%-4s] %s\n", ok ? "PASS" : "FAIL", name);
}

int main() {
    std::printf("================================================\n");
    std::printf(" APPEX GUEST_CODE_EXEC_AUDIT_NO_LAUNCH\n");
    std::printf(" one IOCTL, no VMLAUNCH, no VMRESUME\n");
    std::printf("================================================\n\n");

    HANDLE hDriver = CreateFileW(L"\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hDriver == INVALID_HANDLE_VALUE) {
        std::printf("ERROR: Cannot open driver (GetLastError=%lu)\n", GetLastError());
        return 1;
    }

    APPEX_GUEST_CODE_EXEC_AUDIT audit = {};
    DWORD bytesRet = 0;
    BOOL ok = DeviceIoControl(hDriver,
        IOCTL_APPEX_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH,
        nullptr, 0,
        &audit, sizeof(audit),
        &bytesRet,
        nullptr);

    DWORD lastError = ok ? 0 : GetLastError();
    CloseHandle(hDriver);

    std::printf("IOCTL returned       : %s\n", ok ? "TRUE" : "FALSE");
    std::printf("GetLastError         : %lu\n", lastError);
    std::printf("Bytes returned       : %lu\n", bytesRet);
    std::printf("DriverStatus         : 0x%08lX (%ld)\n", audit.DriverStatus, audit.DriverStatus);
    std::printf("VmInstructionError   : %u\n", audit.VmInstructionError);
    std::printf("TargetProcessor      : %u\n", audit.TargetProcessor);
    std::printf("CurrentSource        : %s (%u)\n", SourceName(audit.CurrentSource), audit.CurrentSource);
    std::printf("PreviousSource       : %s (%u)\n", SourceName(audit.PreviousSource), audit.PreviousSource);

    std::printf("\nCurrent guest code:\n");
    PrintHex64("CurrentGuestCodeVa", audit.CurrentGuestCodeVa);
    PrintHex64("CurrentGuestCodePa", audit.CurrentGuestCodePa);
    PrintHex64("CurrentGuestCodeSize", audit.CurrentGuestCodeSize);
    PrintHex64("CurrentGuestCodeAlignment", audit.CurrentGuestCodeAlignment);
    PrintHex64("CurrentGuestCodeBytes", audit.CurrentGuestCodeBytes);

    std::printf("\nPrevious pool template:\n");
    PrintHex64("PreviousPoolCodeVa", audit.PreviousPoolCodeVa);
    PrintHex64("PreviousPoolCodePa", audit.PreviousPoolCodePa);
    PrintHex64("PreviousPoolCodeSize", audit.PreviousPoolCodeSize);
    PrintHex64("PreviousPoolCodeAlignment", audit.PreviousPoolCodeAlignment);
    PrintHex64("PreviousPoolCodeBytes", audit.PreviousPoolCodeBytes);

    std::printf("\nDriver image:\n");
    PrintHex64("DriverTextStubVa", audit.DriverTextStubVa);
    PrintHex64("DriverTextStubPa", audit.DriverTextStubPa);
    PrintHex64("DriverTextStubBytes", audit.DriverTextStubBytes);
    PrintHex64("DriverImageBase", audit.DriverImageBase);
    PrintHex64("DriverImageSize", audit.DriverImageSize);
    PrintHex64("ExceptionBitmap", audit.ExceptionBitmap);

    std::printf("\nValidation:\n");
    PrintCheck("current source is driver .text", audit.IsCurrentDriverText != 0);
    PrintCheck("current source is not pool NX", audit.IsCurrentPoolNx == 0);
    PrintCheck("executable with host CR3", audit.IsExecutableForHostCr3 != 0);
    PrintCheck("stub inside driver image", audit.StubInsideDriverImage != 0);
    PrintCheck("CPUID opcode present", (audit.CurrentGuestCodeBytes & 0xFFFFULL) == 0xA20FULL);
    PrintCheck("#PF diagnostic bit present", (audit.ExceptionBitmap & (1ULL << 14)) != 0);
    PrintCheck("guest CR3 == host CR3 risk tracked", audit.GuestCr3EqualsHostCr3Risk != 0);

    bool pass = ok &&
        audit.DriverStatus == STATUS_SUCCESS &&
        audit.IsCurrentDriverText != 0 &&
        audit.IsCurrentPoolNx == 0 &&
        audit.IsExecutableForHostCr3 != 0 &&
        audit.StubInsideDriverImage != 0 &&
        ((audit.CurrentGuestCodeBytes & 0xFFFFULL) == 0xA20FULL) &&
        ((audit.ExceptionBitmap & (1ULL << 14)) != 0);

    std::printf("\nAUDIT RESULT: %s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 2;
}
