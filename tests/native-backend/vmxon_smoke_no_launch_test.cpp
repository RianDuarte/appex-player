#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver()
{
    HANDLE h = CreateFileA(
        "\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL
    );
    return h;
}

static bool CallIoctl(HANDLE driver, DWORD ioctl,
                      void* input, DWORD inputLen,
                      void* output, DWORD outputLen,
                      DWORD* bytesReturned, const char* label)
{
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(driver, ioctl,
                              input, inputLen,
                              output, outputLen,
                              &returned, NULL);
    DWORD err = ok ? 0 : GetLastError();
    if (bytesReturned) *bytesReturned = returned;
    std::printf("%-52s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                label, ok ? "TRUE" : "FALSE", err,
                ok ? returned : 0, outputLen);
    return ok;
}

static bool ExpectSuccess(HANDLE driver, DWORD ioctl,
                          void* output, DWORD outputLen, const char* label)
{
    DWORD returned = 0;
    bool ok = CallIoctl(driver, ioctl, NULL, 0, output, outputLen, &returned, label);
    return ok && returned == outputLen;
}

int main()
{
    std::printf("============================================================\n");
    std::printf(" APPEX VMXON Smoke Test No-Launch\n");
    std::printf(" This test must not execute VMLAUNCH or VMRESUME.\n");
    std::printf("============================================================\n\n");

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;

    // Basic sanity IOCTLs
    {
        APPEX_DRIVER_VERSION ver = {};
        APPEX_CPU_CAPABILITIES caps = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_GET_VERSION,
                             &ver, sizeof(ver), "GET_VERSION") && pass;
        pass = ExpectSuccess(driver, IOCTL_APPEX_GET_CAPABILITIES,
                             &caps, sizeof(caps), "GET_CAPABILITIES") && pass;
    }

    // QUERY_VCPU_STATE_NO_LAUNCH before smoke test
    {
        APPEX_VCPU_QUERY_STATE vcpuBefore = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                             &vcpuBefore, sizeof(vcpuBefore),
                             "QUERY_VCPU_STATE_BEFORE") && pass;
        pass = (vcpuBefore.DriverStatus == 0) && pass;
        pass = (vcpuBefore.AnyVmxOn == 0) && pass;
        pass = (vcpuBefore.AnyLaunched == 0) && pass;
    }

    // VMXON_SMOKE_TEST_NO_LAUNCH (the new IOCTL for 4.7A)
    {
        APPEX_VMXON_SMOKE_TEST_RESULT smoke = {};
        bool qryOk = CallIoctl(driver,
                               IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH,
                               NULL, 0,
                               &smoke, sizeof(smoke),
                               NULL,
                               "VMXON_SMOKE_TEST");
        pass = qryOk && pass;

        std::printf("  Size=%lu Ver=%lu TargetCpu=%llu\n",
                    smoke.Size, smoke.Version, smoke.TargetCpu);
        std::printf("  VmxonEx=%llu VmxonOk=%llu VmxoffEx=%llu VmxoffOk=%llu "
                    "VmxSt=%llu\n",
                    smoke.VmxonExecuted, smoke.VmxonSucceeded,
                    smoke.VmxoffExecuted, smoke.VmxoffSucceeded,
                    smoke.VmxonStatus);
        std::printf("  Cr4Orig=0x%llX Cr4Vmxe=0x%llX Cr4Rest=0x%llX\n",
                    smoke.Cr4Original, smoke.Cr4WithVmxe, smoke.Cr4Restored);
        std::printf("  VmxBasic=0x%llX RevId=0x%llX Pa=0x%llX\n",
                    smoke.Ia32VmxBasic, smoke.VmxRevisionId, smoke.VmxonRegionPa);
        std::printf("  FailMask=0x%llX Flags=0x%llX\n",
                    smoke.FailureMask, smoke.Flags);

        // Validate struct size
        pass = (smoke.Size == sizeof(APPEX_VMXON_SMOKE_TEST_RESULT)) && pass;
        pass = (smoke.Version == 1) && pass;

        // Validate no runtime, no VMLAUNCH, no VMRESUME, no INVEPT
        pass = (smoke.RuntimeExecuted == 0) && pass;
        pass = (smoke.VmlaunchExecuted == 0) && pass;
        pass = (smoke.VmresumeExecuted == 0) && pass;
        pass = (smoke.InveptExecuted == 0) && pass;

        // VMXON must have been attempted
        pass = (smoke.VmxonExecuted == 1) && pass;

        // VMXON should succeed on a VMX-capable CPU
        pass = (smoke.VmxonSucceeded == 1) && pass;

        // If VMXON succeeded, VMXOFF must have been attempted
        pass = (smoke.VmxoffExecuted == 1) && pass;
        pass = (smoke.VmxoffSucceeded == 1) && pass;

        // CR4 must be restored to original
        pass = (smoke.Cr4Restored == smoke.Cr4Original) && pass;

        // Physical address must be valid and page-aligned
        pass = (smoke.VmxonRegionPa != 0) && pass;
        pass = ((smoke.VmxonRegionPa & 0xFFFULL) == 0) && pass;

        // MSR reading must be non-zero
        pass = (smoke.Ia32VmxBasic != 0) && pass;

        // Target CPU must be valid (0..63)
        pass = (smoke.TargetCpu < 64) && pass;

        // FailureMask must be 0 for PASS
        pass = (smoke.FailureMask == 0) && pass;

        // Flags must have the expected bits
        pass = (smoke.Flags & APPEX_VMXON_SMOKE_FLAG_NO_RUNTIME) != 0 && pass;
        pass = (smoke.Flags & APPEX_VMXON_SMOKE_FLAG_NO_LAUNCH) != 0 && pass;
        pass = (smoke.Flags & APPEX_VMXON_SMOKE_FLAG_NO_RESUME) != 0 && pass;
        pass = (smoke.Flags & APPEX_VMXON_SMOKE_FLAG_NO_INVEPT) != 0 && pass;
        pass = (smoke.Flags & APPEX_VMXON_SMOKE_FLAG_VMXON_PASS) != 0 && pass;
    }

    // QUERY_VCPU_STATE_NO_LAUNCH after smoke test
    {
        APPEX_VCPU_QUERY_STATE vcpuAfter = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                             &vcpuAfter, sizeof(vcpuAfter),
                             "QUERY_VCPU_STATE_AFTER") && pass;
        pass = (vcpuAfter.DriverStatus == 0) && pass;
        pass = (vcpuAfter.AnyVmxOn == 0) && pass;
        pass = (vcpuAfter.AnyLaunched == 0) && pass;
    }

    // Buffer auditing for the new IOCTL (small/zero only)
    {
        BYTE tiny[1] = {};
        CallIoctl(driver, IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH,
                  NULL, 0, tiny, sizeof(tiny), NULL,
                  "VMXON_BUFFER_SMALL");
        BYTE dummy[1] = {};
        CallIoctl(driver, IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH,
                  NULL, 0, dummy, 0, NULL,
                  "VMXON_BUFFER_ZERO");
    }

    CloseHandle(driver);

    std::printf("\n=== VMXON SMOKE NO-LAUNCH %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
