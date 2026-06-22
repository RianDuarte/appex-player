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
    std::printf(" APPEX Full VMCS Setup Smoke Test No-Launch\n");
    std::printf(" This test must not execute VMLAUNCH, VMRESUME, or INVEPT.\n");
    std::printf("============================================================\n\n");

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;

    // Test 1: Basic sanity IOCTLs
    {
        APPEX_DRIVER_VERSION ver = {};
        APPEX_CPU_CAPABILITIES caps = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_GET_VERSION,
                             &ver, sizeof(ver), "GET_VERSION") && pass;
        pass = ExpectSuccess(driver, IOCTL_APPEX_GET_CAPABILITIES,
                             &caps, sizeof(caps), "GET_CAPABILITIES") && pass;
    }

    // Test 2: vCPU state before full VMCS setup
    {
        APPEX_VCPU_QUERY_STATE vcpuBefore = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                             &vcpuBefore, sizeof(vcpuBefore),
                             "QUERY_VCPU_STATE_BEFORE") && pass;
        pass = (vcpuBefore.DriverStatus == 0) && pass;
        pass = (vcpuBefore.AnyVmxOn == 0) && pass;
        pass = (vcpuBefore.AnyLaunched == 0) && pass;
        if (!pass) std::printf("  FAIL-T2: before-state check\n");
    }

    // Test 3: FULL_VMCS_SETUP_SMOKE_NO_LAUNCH (the new IOCTL for 4.7C)
    {
        APPEX_FULL_VMCS_SETUP_SMOKE_RESULT smoke = {};
        bool qryOk = CallIoctl(driver,
                                IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH,
                                NULL, 0,
                                &smoke, sizeof(smoke),
                                NULL,
                                "FULL_VMCS_SETUP_SMOKE");
        pass = qryOk && pass;

        std::printf("  Size=%lu Ver=%lu TargetCpu=%llu\n",
                    smoke.Size, smoke.Version, smoke.TargetCpu);
        std::printf("  VmxonEx=%llu Ok=%llu VmxoffEx=%llu Ok=%llu\n",
                    smoke.VmxonExecuted, smoke.VmxonSucceeded,
                    smoke.VmxoffExecuted, smoke.VmxoffSucceeded);
        std::printf("  VmclearEx=%llu Ok=%llu VmptrldEx=%llu Ok=%llu\n",
                    smoke.VmclearExecuted, smoke.VmclearSucceeded,
                    smoke.VmptrldExecuted, smoke.VmptrldSucceeded);
        std::printf("  VmwriteCount=%llu Ok=%llu VmreadCount=%llu Ok=%llu\n",
                    smoke.VmwriteCount, smoke.VmwriteSucceededCount,
                    smoke.VmreadCount, smoke.VmreadSucceededCount);
        std::printf("  FullCtrlsW=%llu V=%llu HostW=%llu V=%llu GuestW=%llu V=%llu\n",
                    smoke.FullControlsWritten, smoke.FullControlsValidated,
                    smoke.FullHostStateWritten, smoke.FullHostStateValidated,
                    smoke.FullGuestStateWritten, smoke.FullGuestStateValidated);
        std::printf("  Cr4Orig=0x%llX Cr4Rest=0x%llX Ia32VmxBasic=0x%llX\n",
                    smoke.Cr4Original, smoke.Cr4Restored, smoke.Ia32VmxBasic);
        std::printf("  VmxonPa=0x%llX VmcsPa=0x%llX VmInstErr=%llu\n",
                    smoke.VmxonRegionPa, smoke.VmcsRegionPa, smoke.VmInstructionError);
        std::printf("  FailMask=0x%llX Flags=0x%llX\n",
                    smoke.FailureMask, smoke.Flags);

        // Subtest A: struct size and version
        pass = (smoke.Size == sizeof(APPEX_FULL_VMCS_SETUP_SMOKE_RESULT)) && pass;

        // Subtest B: no runtime, no VMLAUNCH, no VMRESUME, no INVEPT
        pass = (smoke.RuntimeExecuted == 0) && pass;
        pass = (smoke.VmlaunchExecuted == 0) && pass;
        pass = (smoke.VmresumeExecuted == 0) && pass;
        pass = (smoke.InveptExecuted == 0) && pass;

        // Subtest C: VMXON must have been attempted and succeeded
        pass = (smoke.VmxonExecuted == 1) && pass;
        pass = (smoke.VmxonSucceeded == 1) && pass;

        // Subtest D: VMXOFF must have been attempted and succeeded
        pass = (smoke.VmxoffExecuted == 1) && pass;
        pass = (smoke.VmxoffSucceeded == 1) && pass;

        // Subtest E: VMCLEAR (initial) must have been attempted and succeeded
        pass = (smoke.VmclearExecuted == 1) && pass;
        pass = (smoke.VmclearSucceeded == 1) && pass;

        // Subtest F: VMPTRLD must have been attempted and succeeded
        pass = (smoke.VmptrldExecuted == 1) && pass;
        pass = (smoke.VmptrldSucceeded == 1) && pass;

        // Subtest G: VMWRITE count > 0 and all succeeded
        pass = (smoke.VmwriteCount > 0) && pass;
        pass = (smoke.VmwriteSucceededCount == smoke.VmwriteCount) && pass;

        // Subtest H: VMREAD count > 0 and all succeeded
        pass = (smoke.VmreadCount > 0) && pass;
        pass = (smoke.VmreadSucceededCount == smoke.VmreadCount) && pass;

        // Subtest I: FullControls/FullHost/FullGuest written and validated
        pass = (smoke.FullControlsWritten == 1) && pass;
        pass = (smoke.FullHostStateWritten == 1) && pass;
        pass = (smoke.FullGuestStateWritten == 1) && pass;
        pass = (smoke.FullControlsValidated == 1) && pass;
        pass = (smoke.FullHostStateValidated == 1) && pass;
        pass = (smoke.FullGuestStateValidated == 1) && pass;

        // Subtest J: CR4 must be restored to original
        pass = (smoke.Cr4Restored == smoke.Cr4Original) && pass;

        // Subtest K: physical addresses must be valid and page-aligned
        pass = (smoke.VmxonRegionPa != 0) && pass;
        pass = ((smoke.VmxonRegionPa & 0xFFFULL) == 0) && pass;
        pass = (smoke.VmcsRegionPa != 0) && pass;
        pass = ((smoke.VmcsRegionPa & 0xFFFULL) == 0) && pass;

        // Subtest L: MSR reading must be non-zero
        pass = (smoke.Ia32VmxBasic != 0) && pass;
        pass = (smoke.VmcsRevisionId != 0) && pass;

        // Subtest M: Target CPU must be valid (0..63)
        pass = (smoke.TargetCpu < 64) && pass;

        // Subtest N: FailureMask must be 0 for PASS
        pass = (smoke.FailureMask == 0) && pass;

        // Subtest O: Flags must have expected bits
        pass = (smoke.Flags & APPEX_FULL_VMCS_SMOKE_FLAG_NO_RUNTIME) != 0 && pass;
        pass = (smoke.Flags & APPEX_FULL_VMCS_SMOKE_FLAG_NO_LAUNCH) != 0 && pass;
        pass = (smoke.Flags & APPEX_FULL_VMCS_SMOKE_FLAG_NO_RESUME) != 0 && pass;
        pass = (smoke.Flags & APPEX_FULL_VMCS_SMOKE_FLAG_NO_INVEPT) != 0 && pass;
        pass = (smoke.Flags & APPEX_FULL_VMCS_SMOKE_FLAG_FULL_SETUP_PASS) != 0 && pass;

        // Subtest P: VmInstructionError should be 0
        pass = (smoke.VmInstructionError == 0) && pass;

        std::printf("  Test3 full VMCS setup: %s\n", pass ? "PASS" : "SOME FAILED");
    }

    // Test 4: vCPU state after full VMCS setup
    {
        APPEX_VCPU_QUERY_STATE vcpuAfter = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                             &vcpuAfter, sizeof(vcpuAfter),
                             "QUERY_VCPU_STATE_AFTER") && pass;
        pass = (vcpuAfter.DriverStatus == 0) && pass;
        pass = (vcpuAfter.AnyVmxOn == 0) && pass;
        pass = (vcpuAfter.AnyLaunched == 0) && pass;
        if (!pass) std::printf("  FAIL-T4: after-state check\n");
    }

    // Test 5: Buffer auditing (small/zero only)
    {
        BYTE tiny[1] = {};
        CallIoctl(driver, IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH,
                  NULL, 0, tiny, sizeof(tiny), NULL,
                  "FULL_VMCS_BUFFER_SMALL");
        BYTE dummy[1] = {};
        CallIoctl(driver, IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH,
                  NULL, 0, dummy, 0, NULL,
                  "FULL_VMCS_BUFFER_ZERO");
    }

    CloseHandle(driver);

    std::printf("\n=== FULL VMCS SETUP SMOKE NO-LAUNCH %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
