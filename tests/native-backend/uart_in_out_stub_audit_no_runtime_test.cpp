#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver()
{
    return CreateFileA("\\\\.\\AppexHyper",
                       GENERIC_READ | GENERIC_WRITE,
                       0,
                       NULL,
                       OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL,
                       NULL);
}

static bool CallIoctl(HANDLE driver,
                      DWORD ioctl,
                      void* output,
                      DWORD outputLen,
                      DWORD* bytesReturned,
                      const char* label)
{
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(driver,
                              ioctl,
                              NULL,
                              0,
                              output,
                              outputLen,
                              &returned,
                              NULL);
    DWORD err = ok ? 0 : GetLastError();
    if (bytesReturned) *bytesReturned = returned;
    std::printf("%-58s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                label,
                ok ? "TRUE" : "FALSE",
                err,
                ok ? returned : 0,
                outputLen);
    return ok && returned == outputLen;
}

int main()
{
    std::printf("============================================================\n");
    std::printf(" APPEX 4.8O-BSOD1 COM1 IN OUT Stub Audit - NO RUNTIME\n");
    std::printf(" This test must not execute VMXON, VMLAUNCH, or VMRESUME.\n");
    std::printf("============================================================\n\n");

    DWORD ioctl = IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;
    std::printf("Using IOCTL: 0x%03lX / IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME\n",
                static_cast<unsigned long>(functionCode));
    if (functionCode != 0x854 || functionCode == 0x853 || functionCode == 0x841) {
        std::printf("FAIL: refusing to call DeviceIoControl because audit IOCTL is not 0x854\n");
        return 9;
    }

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;
    DWORD bytes = 0;
    APPEX_DRIVER_VERSION version = {};
    APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT audit = {};

    pass = CallIoctl(driver, IOCTL_APPEX_GET_VERSION,
                     &version, sizeof(version), &bytes, "GET_VERSION") && pass;
    pass = CallIoctl(driver,
                     ioctl,
                     &audit,
                     sizeof(audit),
                     &bytes,
                     "48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME") && pass;

    std::printf("  Size=%lu Version=%lu\n", audit.Size, audit.Version);
    std::printf("  Runtime=%llu VMXON=%llu VMLAUNCH=%llu VMRESUME=%llu\n",
                audit.RuntimeExecuted,
                audit.VmxonExecuted,
                audit.VmlaunchExecuted,
                audit.VmresumeExecuted);
    std::printf("  SavesAllGuestGprs=%llu SeparateGuestContext=%llu\n",
                audit.SavesAllGuestGprs,
                audit.SeparateGuestContext);
    std::printf("  InPathWritesGuestAlOnly=%llu DoesNotTouchHostRaxOnIn=%llu\n",
                audit.InPathWritesGuestAlOnly,
                audit.DoesNotTouchHostRaxOnIn);
    std::printf("  NonvolatilePreserved=%llu CleanupSafe=%llu ResultStructSizeOk=%llu RuntimeBlocked=%llu\n",
                audit.NonvolatilePreserved,
                audit.CleanupSafe,
                audit.ResultStructSizeOk,
                audit.RuntimeBlocked);
    std::printf("  StubBasedOnKnownGood48N=%llu OnlyDeltaFrom48NIsInAlWriteback=%llu\n",
                audit.StubBasedOnKnownGood48N,
                audit.OnlyDeltaFrom48NIsInAlWriteback);
    std::printf("  NoGuestRestoreOnHostCleanup=%llu AllCleanupPathsRestoreHostNonvolatile=%llu\n",
                audit.NoGuestRestoreOnHostCleanup,
                audit.AllCleanupPathsRestoreHostNonvolatile);
    std::printf("  Stub=0x%llX LaunchTrampoline=0x%llX\n",
                audit.StubAddress,
                audit.LaunchTrampolineAddress);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n",
                audit.FailureMask,
                audit.Flags);

    bool auditPass =
        audit.RuntimeExecuted == 0 &&
        audit.VmxonExecuted == 0 &&
        audit.VmlaunchExecuted == 0 &&
        audit.VmresumeExecuted == 0 &&
        audit.SavesAllGuestGprs == 1 &&
        audit.SeparateGuestContext == 1 &&
        audit.InPathWritesGuestAlOnly == 1 &&
        audit.DoesNotTouchHostRaxOnIn == 1 &&
        audit.NonvolatilePreserved == 1 &&
        audit.CleanupSafe == 1 &&
        audit.ResultStructSizeOk == 1 &&
        audit.StubBasedOnKnownGood48N == 1 &&
        audit.OnlyDeltaFrom48NIsInAlWriteback == 1 &&
        audit.NoGuestRestoreOnHostCleanup == 1 &&
        audit.AllCleanupPathsRestoreHostNonvolatile == 1 &&
        audit.FailureMask == 0;

    if (!auditPass) {
        std::printf("  FAIL: 4.8O no-runtime stub audit criteria did not pass\n");
    }

    CloseHandle(driver);

    pass = auditPass && pass;
    std::printf("\n=== 4.8O-BSOD1 COM1 IN OUT STUB AUDIT %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
