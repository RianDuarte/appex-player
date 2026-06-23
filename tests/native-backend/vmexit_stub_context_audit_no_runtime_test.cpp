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
    std::printf(" APPEX 4.8F VMEXIT Stub Context Audit - NO RUNTIME\n");
    std::printf(" This test must not execute VMXON, VMLAUNCH, or VMRESUME.\n");
    std::printf("============================================================\n\n");

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    DWORD ioctl = IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;
    std::printf("Using IOCTL: 0x%03lX / IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME\n",
                static_cast<unsigned long>(functionCode));
    if (functionCode != 0x849 || functionCode == 0x847) {
        std::printf("FAIL: refusing to call DeviceIoControl because audit IOCTL is not 0x849\n");
        CloseHandle(driver);
        return 9;
    }

    bool pass = true;
    DWORD bytes = 0;
    APPEX_DRIVER_VERSION version = {};
    APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT audit = {};

    pass = CallIoctl(driver, IOCTL_APPEX_GET_VERSION,
                     &version, sizeof(version), &bytes, "GET_VERSION") && pass;
    pass = CallIoctl(driver,
                     ioctl,
                     &audit,
                     sizeof(audit),
                     &bytes,
                     "48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME") && pass;

    std::printf("  Size=%lu Version=%lu\n", audit.Size, audit.Version);
    std::printf("  Runtime=%llu VMXON=%llu VMLAUNCH=%llu VMRESUME=%llu\n",
                audit.RuntimeExecuted,
                audit.VmxonExecuted,
                audit.VmlaunchExecuted,
                audit.VmresumeExecuted);
    std::printf("  ContextSize=%llu\n", audit.ContextSize);
    std::printf("  Offsets: RAX=%llu RCX=%llu RDX=%llu RBX=%llu RSP=%llu RBP=%llu RSI=%llu RDI=%llu\n",
                audit.OffsetRax, audit.OffsetRcx, audit.OffsetRdx, audit.OffsetRbx,
                audit.OffsetRsp, audit.OffsetRbp, audit.OffsetRsi, audit.OffsetRdi);
    std::printf("           R8=%llu R9=%llu R10=%llu R11=%llu R12=%llu R13=%llu R14=%llu R15=%llu RFLAGS=%llu\n",
                audit.OffsetR8, audit.OffsetR9, audit.OffsetR10, audit.OffsetR11,
                audit.OffsetR12, audit.OffsetR13, audit.OffsetR14, audit.OffsetR15,
                audit.OffsetRflags);
    std::printf("  Stub=0x%llX LaunchTrampoline=0x%llX\n",
                audit.StubAddress,
                audit.LaunchTrampolineAddress);
    std::printf("  SavesAllGuestGprs=%llu RestoresGuestNonCpuid=%llu SeparateGuestContext=%llu CallsC=%llu ShadowSpaceRequired=%llu\n",
                audit.SavesAllGuestGprs,
                audit.RestoresGuestNonCpuidGprsBeforeVmresume,
                audit.UsesSeparateGuestContext,
                audit.CallsCFromStub,
                audit.ShadowSpaceRequired);
    std::printf("  Cleanup: HostNonvolatileByTrampoline=%llu Rsp=%llu Cr8=%llu RflagsCld=%llu\n",
                audit.HostNonvolatileRestoredByTrampoline,
                audit.CleanupRestoresRspFromTrampoline,
                audit.CleanupRestoresCr8,
                audit.CleanupRestoresRflagsAndCld);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n",
                audit.FailureMask,
                audit.Flags);

    bool auditPass =
        audit.RuntimeExecuted == 0 &&
        audit.VmxonExecuted == 0 &&
        audit.VmlaunchExecuted == 0 &&
        audit.VmresumeExecuted == 0 &&
        audit.ContextSize == 17 * sizeof(UINT64) &&
        audit.OffsetRax == 0 &&
        audit.OffsetRcx == 8 &&
        audit.OffsetRdx == 16 &&
        audit.OffsetRbx == 24 &&
        audit.OffsetRsp == 32 &&
        audit.OffsetRbp == 40 &&
        audit.OffsetRsi == 48 &&
        audit.OffsetRdi == 56 &&
        audit.OffsetR8 == 64 &&
        audit.OffsetR9 == 72 &&
        audit.OffsetR10 == 80 &&
        audit.OffsetR11 == 88 &&
        audit.OffsetR12 == 96 &&
        audit.OffsetR13 == 104 &&
        audit.OffsetR14 == 112 &&
        audit.OffsetR15 == 120 &&
        audit.OffsetRflags == 128 &&
        audit.StubAddress != 0 &&
        audit.LaunchTrampolineAddress != 0 &&
        audit.SavesAllGuestGprs == 1 &&
        audit.RestoresGuestNonCpuidGprsBeforeVmresume == 1 &&
        audit.UsesSeparateGuestContext == 1 &&
        audit.CallsCFromStub == 0 &&
        audit.ShadowSpaceRequired == 0 &&
        audit.HostNonvolatileRestoredByTrampoline == 1 &&
        audit.CleanupRestoresRspFromTrampoline == 1 &&
        audit.CleanupRestoresCr8 == 1 &&
        audit.CleanupRestoresRflagsAndCld == 1 &&
        audit.FailureMask == 0;

    if (!auditPass) {
        std::printf("  FAIL: 4.8F no-runtime context audit criteria did not pass\n");
    }

    pass = auditPass && pass;
    CloseHandle(driver);

    std::printf("\n=== 4.8F VMEXIT STUB CONTEXT AUDIT %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
