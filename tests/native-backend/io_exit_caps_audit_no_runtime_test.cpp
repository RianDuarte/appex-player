#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver() {
    return CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE,
                       0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

static bool CallIoctl(HANDLE d, DWORD code, void* out, DWORD outLen, const char* label) {
    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(d, code, NULL, 0, out, outLen, &bytes, NULL);
    std::printf("%-48s ok=%s err=%lu bytes=%lu/%lu\n",
                label, ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), bytes, outLen);
    return ok && bytes == outLen;
}

int main() {
    DWORD ioctl = IOCTL_APPEX_48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8N I/O Exit Caps Audit - NO RUNTIME\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME\n", functionCode);
    std::printf("============================================================\n\n");

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver err=%lu\n", GetLastError());
        return 1;
    }

    APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME");
    if (!ok) { CloseHandle(d); return 1; }

    std::printf("\n--- Results ---\n");
    std::printf("  TrueProcBasedCtlsRaw=0x%llX\n", r.TrueProcBasedCtlsRaw);
    std::printf("  Allowed0=0x%llX Allowed1=0x%llX\n", r.Allowed0, r.Allowed1);
    std::printf("  Requested=0x%llX Adjusted=0x%llX\n", r.RequestedPrimaryControls, r.AdjustedPrimaryControls);
    std::printf("  UncondIoRequested=%llu IoBitmapRequested=%llu\n",
                r.UnconditionalIoExitingRequested, r.IoBitmapRequested);
    std::printf("  UncondIoAllowed=%llu IoBitmapAllowed=%llu\n",
                r.UnconditionalIoExitingAllowed, r.IoBitmapAllowed);
    std::printf("  UncondIoEnabled=%llu IoBitmapEnabled=%llu\n",
                r.UnconditionalIoExitingEnabledAfterAdjust, r.IoBitmapEnabledAfterAdjust);
    std::printf("  HltExitingEnabled=%llu\n", r.HltExitingEnabledAfterAdjust);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    bool pass = true;
    std::printf("\n--- Validations ---\n");

    // Check bit 24 (Unconditional I/O exiting) - this is what 4.8N needs
    bool v1 = r.UnconditionalIoExitingAllowed == 1;
    std::printf("  Unconditional I/O exiting (bit 24) allowed: %s\n", v1 ? "PASS" : "FAIL");
    pass = v1 && pass;

    if (!v1) {
        bool v2 = r.IoBitmapAllowed == 1;
        std::printf("  I/O bitmap (bit 25) allowed: %s\n", v2 ? "PASS" : "FAIL");
        pass = v2 && pass;
    }

    bool v3 = (r.Flags & APPEX_48N_IOEXIT_AUDIT_FLAG_UNCOND_ENABLED) != 0 ||
              (r.Flags & APPEX_48N_IOEXIT_AUDIT_FLAG_IOBM_ENABLED) != 0;
    std::printf("  I/O exiting enabled after adjust: %s\n", v3 ? "PASS" : "FAIL");
    pass = v3 && pass;

    std::printf("  Old (wrong) bits: bit24=%s bit25=%s\n",
                (r.Allowed1 & (1ULL << 24)) ? "ALLOWED" : "NOT_ALLOWED",
                (r.Allowed1 & (1ULL << 25)) ? "ALLOWED" : "NOT_ALLOWED");

    CloseHandle(d);
    std::printf("\n=== 4.8N IO EXIT CAPS AUDIT %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
