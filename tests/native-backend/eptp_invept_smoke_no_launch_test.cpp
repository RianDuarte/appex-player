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
    std::printf(" APPEX EPTP/INVEPT Smoke Test No-Launch\n");
    std::printf(" This test must not execute VMLAUNCH, VMRESUME, or guest code.\n");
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

    // Test 2: vCPU state before EPTP/INVEPT smoke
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

    // Test 3: EPTP_INVEPT_SMOKE_NO_LAUNCH (the new IOCTL for 4.7D)
    {
        APPEX_EPTP_INVEPT_SMOKE_RESULT smoke = {};
        bool qryOk = CallIoctl(driver,
                                IOCTL_APPEX_EPTP_INVEPT_SMOKE_NO_LAUNCH,
                                NULL, 0,
                                &smoke, sizeof(smoke),
                                NULL,
                                "EPTP_INVEPT_SMOKE");
        pass = qryOk && pass;

        std::printf("  Size=%lu Ver=%lu TargetCpu=%llu\n",
                    smoke.Size, smoke.Version, smoke.TargetCpu);
        std::printf("  VmxonEx=%llu Ok=%llu VmxoffEx=%llu Ok=%llu\n",
                    smoke.VmxonExecuted, smoke.VmxonSucceeded,
                    smoke.VmxoffExecuted, smoke.VmxoffSucceeded);
        std::printf("  VmclearEx=%llu Ok=%llu VmptrldEx=%llu Ok=%llu\n",
                    smoke.VmclearExecuted, smoke.VmclearSucceeded,
                    smoke.VmptrldExecuted, smoke.VmptrldSucceeded);
        std::printf("  EptpWritten=%llu Readback=0x%llX InveptEx=%llu Ok=%llu\n",
                    smoke.EptpWritten, smoke.EptpReadback,
                    smoke.InveptExecuted, smoke.InveptSucceeded);
        std::printf("  EptpValue=0x%llX\n", smoke.EptpValue);
        std::printf("  EptSupported=%llu InveptSupported=%llu\n",
                    smoke.EptSupported, smoke.InveptSupported);
        std::printf("  Ia32VmxEptVpidCap=0x%llX\n", smoke.Ia32VmxEptVpidCap);
        std::printf("  Cr4Orig=0x%llX Cr4Rest=0x%llX\n",
                    smoke.Cr4Original, smoke.Cr4Restored);
        std::printf("  VmxonPa=0x%llX VmcsPa=0x%llX VmInstErr=%llu\n",
                    smoke.VmxonRegionPa, smoke.VmcsRegionPa, smoke.VmInstructionError);
        std::printf("  FailMask=0x%llX Flags=0x%llX\n",
                    smoke.FailureMask, smoke.Flags);

        bool test3pass = true;

        // Subtest A: struct size and version
        bool sa = (smoke.Size == sizeof(APPEX_EPTP_INVEPT_SMOKE_RESULT));
        if (!sa) std::printf("  FAIL-A: Size %lu != %zu\n", smoke.Size, sizeof(APPEX_EPTP_INVEPT_SMOKE_RESULT));
        test3pass = sa && test3pass;

        // Subtest B: no runtime, no VMLAUNCH, no VMRESUME
        bool sb = (smoke.RuntimeExecuted == 0);
        if (!sb) std::printf("  FAIL-B: RuntimeExecuted=%llu\n", smoke.RuntimeExecuted);
        test3pass = sb && test3pass;

        // Subtest C: VMXON must have been attempted and succeeded
        bool sc = (smoke.VmxonExecuted == 1) && (smoke.VmxonSucceeded == 1);
        if (!sc) std::printf("  FAIL-C: VmxonEx=%llu VmxonOk=%llu\n", smoke.VmxonExecuted, smoke.VmxonSucceeded);
        test3pass = sc && test3pass;

        // Subtest D: VMXOFF must have been attempted and succeeded
        bool sd = (smoke.VmxoffExecuted == 1) && (smoke.VmxoffSucceeded == 1);
        if (!sd) std::printf("  FAIL-D: VmxoffEx=%llu VmxoffOk=%llu\n", smoke.VmxoffExecuted, smoke.VmxoffSucceeded);
        test3pass = sd && test3pass;

        // Subtest E: VMCLEAR (initial) must have been attempted and succeeded
        bool se = (smoke.VmclearExecuted == 1) && (smoke.VmclearSucceeded == 1);
        if (!se) std::printf("  FAIL-E: VmclearEx=%llu VmclearOk=%llu\n", smoke.VmclearExecuted, smoke.VmclearSucceeded);
        test3pass = se && test3pass;

        // Subtest F: VMPTRLD must have been attempted and succeeded
        bool sf = (smoke.VmptrldExecuted == 1) && (smoke.VmptrldSucceeded == 1);
        if (!sf) std::printf("  FAIL-F: VmptrldEx=%llu VmptrldOk=%llu\n", smoke.VmptrldExecuted, smoke.VmptrldSucceeded);
        test3pass = sf && test3pass;

        // Subtest G: EPTP must have been written and read back
        bool sg = (smoke.EptpWritten == 1) && (smoke.EptpReadback == smoke.EptpValue);
        if (!sg) std::printf("  FAIL-G: EptpWritten=%llu Readback=0x%llX Value=0x%llX\n", smoke.EptpWritten, smoke.EptpReadback, smoke.EptpValue);
        test3pass = sg && test3pass;

        // Subtest H: INVEPT - if supported, must have been attempted and succeeded;
        // if not supported, must not have been attempted (not a failure).
        bool sh = true;
        if (smoke.InveptSupported != 0) {
            sh = (smoke.InveptExecuted == 1) && (smoke.InveptSucceeded == 1);
            if (!sh) std::printf("  FAIL-H: INVEPT supported but Ex=%llu Ok=%llu\n", smoke.InveptExecuted, smoke.InveptSucceeded);
        } else {
            sh = (smoke.InveptExecuted == 0) && (smoke.InveptSucceeded == 0);
            if (!sh) std::printf("  FAIL-H: INVEPT unsupported but Ex=%llu\n", smoke.InveptExecuted);
        }
        test3pass = sh && test3pass;

        // Subtest I: CR4 must be restored to original
        bool si = (smoke.Cr4Restored == smoke.Cr4Original);
        if (!si) std::printf("  FAIL-I: Cr4Orig=0x%llX Rest=0x%llX\n", smoke.Cr4Original, smoke.Cr4Restored);
        test3pass = si && test3pass;

        // Subtest J: physical addresses must be valid and page-aligned
        bool sj = (smoke.VmxonRegionPa != 0) && ((smoke.VmxonRegionPa & 0xFFFULL) == 0) &&
                  (smoke.VmcsRegionPa != 0) && ((smoke.VmcsRegionPa & 0xFFFULL) == 0);
        if (!sj) std::printf("  FAIL-J: VmxonPa=0x%llX VmcsPa=0x%llX\n", smoke.VmxonRegionPa, smoke.VmcsRegionPa);
        test3pass = sj && test3pass;

        // Subtest K: EPTP value must be non-zero (valid physical address + flags)
        bool sk = (smoke.EptpValue != 0) && ((smoke.EptpValue & 0xFFFULL) != 0);
        if (!sk) std::printf("  FAIL-K: EptpValue=0x%llX\n", smoke.EptpValue);
        test3pass = sk && test3pass;

        // Subtest L: VmcsRevisionId must be non-zero
        bool sl = (smoke.VmcsRevisionId != 0);
        if (!sl) std::printf("  FAIL-L: VmcsRevId=%llu\n", smoke.VmcsRevisionId);
        test3pass = sl && test3pass;

        // Subtest M: Target CPU must be valid (0..63)
        bool sm = (smoke.TargetCpu < 64);
        if (!sm) std::printf("  FAIL-M: TargetCpu=%llu\n", smoke.TargetCpu);
        test3pass = sm && test3pass;

        // Subtest N: FailureMask must be 0 for PASS
        bool sn = (smoke.FailureMask == 0);
        if (!sn) std::printf("  FAIL-N: FailMask=0x%llX\n", smoke.FailureMask);
        test3pass = sn && test3pass;

        // Subtest O: Flags must have expected bits
        bool so = (smoke.Flags & APPEX_EPTP_INVEPT_SMOKE_FLAG_NO_RUNTIME) != 0 &&
                  (smoke.Flags & APPEX_EPTP_INVEPT_SMOKE_FLAG_NO_LAUNCH) != 0 &&
                  (smoke.Flags & APPEX_EPTP_INVEPT_SMOKE_FLAG_EPTP_LOAD_PASS) != 0;
        if (smoke.InveptSupported != 0) {
            so = so && ((smoke.Flags & APPEX_EPTP_INVEPT_SMOKE_FLAG_INVEPT_PASS) != 0);
        }
        if (!so) std::printf("  FAIL-O: Flags=0x%llX\n", smoke.Flags);
        test3pass = so && test3pass;

        // Subtest P: VmInstructionError should be 0
        bool sp = (smoke.VmInstructionError == 0);
        if (!sp) std::printf("  FAIL-P: VmInstErr=%llu\n", smoke.VmInstructionError);
        test3pass = sp && test3pass;

        // Subtest Q: Final VMCLEAR must have been attempted and succeeded
        bool sq = (smoke.FinalVmclearExecuted == 1) && (smoke.FinalVmclearSucceeded == 1);
        if (!sq) std::printf("  FAIL-Q: FinalVmcEx=%llu Ok=%llu\n", smoke.FinalVmclearExecuted, smoke.FinalVmclearSucceeded);
        test3pass = sq && test3pass;

        pass = test3pass && pass;
        std::printf("  Test3 EPTP/INVEPT smoke: %s\n", test3pass ? "PASS" : "SOME FAILED");
    }

    // Test 4: vCPU state after EPTP/INVEPT smoke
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
        CallIoctl(driver, IOCTL_APPEX_EPTP_INVEPT_SMOKE_NO_LAUNCH,
                  NULL, 0, tiny, sizeof(tiny), NULL,
                  "EPTP_INVEPT_BUFFER_SMALL");
        BYTE dummy[1] = {};
        CallIoctl(driver, IOCTL_APPEX_EPTP_INVEPT_SMOKE_NO_LAUNCH,
                  NULL, 0, dummy, 0, NULL,
                  "EPTP_INVEPT_BUFFER_ZERO");
    }

    CloseHandle(driver);

    std::printf("\n=== EPTP/INVEPT SMOKE NO-LAUNCH %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
