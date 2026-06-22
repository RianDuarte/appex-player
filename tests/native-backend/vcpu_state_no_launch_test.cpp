#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

static bool CallIoctl(HANDLE driver,
                      DWORD ioctl,
                      void* input,
                      DWORD inputLen,
                      void* output,
                      DWORD outputLen,
                      DWORD* bytesOut,
                      const char* name)
{
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(driver,
                              ioctl,
                              input,
                              inputLen,
                              output,
                              outputLen,
                              &bytes,
                              nullptr);
    DWORD err = GetLastError();
    std::printf("%-34s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                name,
                ok ? "TRUE" : "FALSE",
                err,
                bytes,
                outputLen);
    if (bytesOut) {
        *bytesOut = bytes;
    }
    return ok != FALSE;
}

static bool ExpectFailure(HANDLE driver, DWORD ioctl, void* output, DWORD outputLen, const char* name)
{
    DWORD bytes = 0;
    bool ok = CallIoctl(driver, ioctl, nullptr, 0, output, outputLen, &bytes, name);
    return !ok && bytes == 0;
}

int main()
{
    std::printf("====================================================\n");
    std::printf(" APPEX vCPU state no-launch test\n");
    std::printf(" This test must not execute VMLAUNCH or VMRESUME.\n");
    std::printf("====================================================\n\n");

    HANDLE driver = CreateFileW(L"\\\\.\\AppexHyper",
                                GENERIC_READ | GENERIC_WRITE,
                                0,
                                nullptr,
                                OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL,
                                nullptr);
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("ERROR: Cannot open driver, err=%lu\n", GetLastError());
        return 1;
    }

    bool pass = true;
    DWORD bytes = 0;
    APPEX_DRIVER_VERSION version = {};
    APPEX_CPU_CAPABILITIES caps = {};
    APPEX_PING_INPUT pingIn = {};
    APPEX_PING_OUTPUT pingOut = {};
    APPEX_VCPU_QUERY_STATE state = {};
    BYTE tiny[1] = {};

    pingIn.Magic = 0x41505045;
    GetSystemTimeAsFileTime(reinterpret_cast<FILETIME*>(&pingIn.Timestamp));

    pass = CallIoctl(driver,
                     IOCTL_APPEX_GET_VERSION,
                     nullptr,
                     0,
                     &version,
                     sizeof(version),
                     &bytes,
                     "GET_VERSION") && bytes == sizeof(version) && pass;

    pass = CallIoctl(driver,
                     IOCTL_APPEX_GET_CAPABILITIES,
                     nullptr,
                     0,
                     &caps,
                     sizeof(caps),
                     &bytes,
                     "GET_CAPABILITIES") && bytes == sizeof(caps) && pass;

    pass = CallIoctl(driver,
                     IOCTL_APPEX_PING,
                     &pingIn,
                     sizeof(pingIn),
                     &pingOut,
                     sizeof(pingOut),
                     &bytes,
                     "PING") && bytes == sizeof(pingOut) && pingOut.Magic == 0x41505045 && pass;

    pass = CallIoctl(driver,
                     IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                     nullptr,
                     0,
                     &state,
                     sizeof(state),
                     &bytes,
                     "QUERY_VCPU_STATE") && bytes == sizeof(state) && pass;

    std::printf("DriverStatus=0x%08lX\n", static_cast<unsigned long>(state.DriverStatus));
    std::printf("CpuCount=%lu\n", static_cast<unsigned long>(state.CpuCount));
    std::printf("VcpuStructSize=%lu\n", static_cast<unsigned long>(state.VcpuStructSize));
    std::printf("VmxCoreInitialized=%lu\n", static_cast<unsigned long>(state.VmxCoreInitialized));
    std::printf("AnyVmxOn=%lu\n", static_cast<unsigned long>(state.AnyVmxOn));
    std::printf("AnyLaunched=%lu\n", static_cast<unsigned long>(state.AnyLaunched));
    std::printf("SnapshotCount=%lu\n", static_cast<unsigned long>(state.SnapshotCount));

    if (state.SnapshotCount > 0) {
        const APPEX_VCPU_SNAPSHOT& first = state.Snapshots[0];
        std::printf("Snapshot[0]: Cpu=%lu VmxOn=%lu VmcsLoaded=%lu Launched=%lu HostStack=0x%llX GuestRip=0x%llX\n",
                    static_cast<unsigned long>(first.CpuIndex),
                    static_cast<unsigned long>(first.VmxOn),
                    static_cast<unsigned long>(first.VmcsLoaded),
                    static_cast<unsigned long>(first.Launched),
                    static_cast<unsigned long long>(first.HostStackVa),
                    static_cast<unsigned long long>(first.GuestRip));
    }

    pass = (state.DriverStatus == 0) && pass;
    pass = (state.CpuCount > 0) && pass;
    pass = (state.VcpuStructSize > 0) && pass;
    pass = (state.VmxCoreInitialized == 1) && pass;
    pass = (state.AnyLaunched == 0) && pass;

    pass = ExpectFailure(driver,
                         IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                         tiny,
                         sizeof(tiny),
                         "QUERY_SMALL_BUFFER") && pass;
    pass = ExpectFailure(driver,
                         IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                         nullptr,
                         0,
                         "QUERY_ZERO_BUFFER") && pass;

    CloseHandle(driver);

    std::printf("\n=== VCPU STATE NO-LAUNCH %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 2;
}
