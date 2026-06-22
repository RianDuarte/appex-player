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
    std::printf(" APPEX Final Pre-Launch VMCS With EPT Enabled No-Launch\n");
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

    // Test 2: vCPU state before prelaunch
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

    // Test 3: FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH (the new IOCTL for 4.7E)
    {
        APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT pre = {};
        bool qryOk = CallIoctl(driver,
                                IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH,
                                NULL, 0,
                                &pre, sizeof(pre),
                                NULL,
                                "FINAL_PRELAUNCH_VMCS_EPT");
        pass = qryOk && pass;

        std::printf("  Size=%lu Ver=%lu TargetCpu=%llu\n",
                    pre.Size, pre.Version, pre.TargetCpu);
        std::printf("  VmxonEx=%llu Ok=%llu VmxoffEx=%llu Ok=%llu\n",
                    pre.VmxonExecuted, pre.VmxonSucceeded,
                    pre.VmxoffExecuted, pre.VmxoffSucceeded);
        std::printf("  VmclearEx=%llu Ok=%llu VmptrldEx=%llu Ok=%llu\n",
                    pre.VmclearExecuted, pre.VmclearSucceeded,
                    pre.VmptrldExecuted, pre.VmptrldSucceeded);
        std::printf("  FinalVmcEx=%llu Ok=%llu\n",
                    pre.FinalVmclearExecuted, pre.FinalVmclearSucceeded);
        std::printf("  FullVmcsW=%llu V=%llu\n",
                    pre.FullVmcsWritten, pre.FullVmcsValidated);
        std::printf("  EptSupported=%llu\n", pre.EptSupported);
        std::printf("  EptEnabledInCtrls=%llu ActivateSecondary=%llu\n",
                    pre.EptEnabledInControls, pre.ActivateSecondaryControls);
        std::printf("  EptpWritten=%llu Readback=0x%llX Value=0x%llX\n",
                    pre.EptpWritten, pre.EptpReadback, pre.EptpValue);
        std::printf("  GuestBackingAlloc=%llu GuestCodePrep=%llu\n",
                    pre.GuestBackingAllocated, pre.GuestCodePrepared);
        std::printf("  GuestRip=0x%llX GPA=0x%llX BackingPa=0x%llX\n",
                    pre.GuestRip, pre.GuestPhysicalAddress, pre.GuestHostBackingPa);
        std::printf("  EptMapsGuestCode=%llu CodeIsNotEptTable=%llu\n",
                    pre.EptMapsGuestCode, pre.GuestCodeIsNotEptTable);
        std::printf("  VmwriteCnt=%llu VmreadCnt=%llu\n",
                    pre.VmwriteCount, pre.VmreadCount);
        std::printf("  VmInstErr=%llu VmlaunchEx=%llu VmresumeEx=%llu\n",
                    pre.VmInstructionError, pre.VmlaunchExecuted, pre.VmresumeExecuted);
        std::printf("  Cr4Orig=0x%llX Cr4Rest=0x%llX\n",
                    pre.Cr4Original, pre.Cr4Restored);
        std::printf("  VmxonPa=0x%llX VmcsPa=0x%llX RevId=%llu\n",
                    pre.VmxonRegionPa, pre.VmcsRegionPa, pre.VmcsRevisionId);
        std::printf("  FailMask=0x%llX Flags=0x%llX\n",
                    pre.FailureMask, pre.Flags);

        // Subtest A: struct size and version
        bool sa = (pre.Size == sizeof(APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT));
        if (!sa) std::printf("  FAIL-A: Size %lu != %zu\n", pre.Size, sizeof(APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT));
        pass = sa && pass;

        // Subtest B: no runtime, no VMLAUNCH, no VMRESUME
        bool sb = (pre.RuntimeExecuted == 0) && (pre.VmlaunchExecuted == 0) && (pre.VmresumeExecuted == 0);
        if (!sb) std::printf("  FAIL-B: Runtime=%llu VMLAUNCH=%llu VMRESUME=%llu\n", pre.RuntimeExecuted, pre.VmlaunchExecuted, pre.VmresumeExecuted);
        pass = sb && pass;

        // Subtest C: VMXON must have been attempted and succeeded
        bool sc = (pre.VmxonExecuted == 1) && (pre.VmxonSucceeded == 1);
        if (!sc) std::printf("  FAIL-C: VmxonEx=%llu VmxonOk=%llu\n", pre.VmxonExecuted, pre.VmxonSucceeded);
        pass = sc && pass;

        // Subtest D: VMXOFF must have been attempted and succeeded
        bool sd = (pre.VmxoffExecuted == 1) && (pre.VmxoffSucceeded == 1);
        if (!sd) std::printf("  FAIL-D: VmxoffEx=%llu VmxoffOk=%llu\n", pre.VmxoffExecuted, pre.VmxoffSucceeded);
        pass = sd && pass;

        // Subtest E: VMCLEAR (initial) must have succeeded
        bool se = (pre.VmclearExecuted == 1) && (pre.VmclearSucceeded == 1);
        if (!se) std::printf("  FAIL-E: VmclearEx=%llu VmclearOk=%llu\n", pre.VmclearExecuted, pre.VmclearSucceeded);
        pass = se && pass;

        // Subtest F: VMPTRLD must have succeeded
        bool sf = (pre.VmptrldExecuted == 1) && (pre.VmptrldSucceeded == 1);
        if (!sf) std::printf("  FAIL-F: VmptrldEx=%llu VmptrldOk=%llu\n", pre.VmptrldExecuted, pre.VmptrldSucceeded);
        pass = sf && pass;

        // Subtest G: Full VMCS written and validated
        bool sg = (pre.FullVmcsWritten == 1) && (pre.FullVmcsValidated == 1);
        if (!sg) std::printf("  FAIL-G: FullVmcsW=%llu V=%llu\n", pre.FullVmcsWritten, pre.FullVmcsValidated);
        pass = sg && pass;

        // Subtest H: EPT supported = 1
        bool sh = (pre.EptSupported == 1);
        if (!sh) std::printf("  FAIL-H: EptSupported=%llu\n", pre.EptSupported);
        pass = sh && pass;

        // Subtest I: EPT enabled in controls = 1
        bool si = (pre.EptEnabledInControls == 1);
        if (!si) std::printf("  FAIL-I: EptEnabledInControls=%llu\n", pre.EptEnabledInControls);
        pass = si && pass;

        // Subtest J: ActivateSecondaryControls = 1
        bool sj = (pre.ActivateSecondaryControls == 1);
        if (!sj) std::printf("  FAIL-J: ActivateSecondaryControls=%llu\n", pre.ActivateSecondaryControls);
        pass = sj && pass;

        // Subtest K: EPTP readback == EPTP value
        bool sk = (pre.EptpWritten == 1) && (pre.EptpReadback == pre.EptpValue);
        if (!sk) std::printf("  FAIL-K: EptpWritten=%llu Readback=0x%llX Value=0x%llX\n", pre.EptpWritten, pre.EptpReadback, pre.EptpValue);
        pass = sk && pass;

        // Subtest L: Guest backing allocated
        bool sl = (pre.GuestBackingAllocated == 1);
        if (!sl) std::printf("  FAIL-L: GuestBackingAllocated=%llu\n", pre.GuestBackingAllocated);
        pass = sl && pass;

        // Subtest M: Guest code prepared
        bool sm = (pre.GuestCodePrepared == 1);
        if (!sm) std::printf("  FAIL-M: GuestCodePrepared=%llu\n", pre.GuestCodePrepared);
        pass = sm && pass;

        // Subtest N: Guest RIP points to GPA (not EPT table)
        bool sn = (pre.EptMapsGuestCode == 1) && (pre.GuestCodeIsNotEptTable == 1);
        if (!sn) std::printf("  FAIL-N: EptMaps=%llu CodeIsNotEpt=%llu\n", pre.EptMapsGuestCode, pre.GuestCodeIsNotEptTable);
        pass = sn && pass;

        // Subtest O: CR4 restored
        bool so = (pre.Cr4Restored == pre.Cr4Original);
        if (!so) std::printf("  FAIL-O: Cr4Orig=0x%llX Rest=0x%llX\n", pre.Cr4Original, pre.Cr4Restored);
        pass = so && pass;

        // Subtest P: physical addresses valid
        bool sp = (pre.VmxonRegionPa != 0) && ((pre.VmxonRegionPa & 0xFFFULL) == 0) &&
                  (pre.VmcsRegionPa != 0) && ((pre.VmcsRegionPa & 0xFFFULL) == 0);
        if (!sp) std::printf("  FAIL-P: VmxonPa=0x%llX VmcsPa=0x%llX\n", pre.VmxonRegionPa, pre.VmcsRegionPa);
        pass = sp && pass;

        // Subtest Q: EPTP value non-zero with flags
        bool sq = (pre.EptpValue != 0) && ((pre.EptpValue & 0xFFFULL) != 0);
        if (!sq) std::printf("  FAIL-Q: EptpValue=0x%llX\n", pre.EptpValue);
        pass = sq && pass;

        // Subtest R: VmInstructionError = 0
        bool sr = (pre.VmInstructionError == 0);
        if (!sr) std::printf("  FAIL-R: VmInstructionError=%llu\n", pre.VmInstructionError);
        pass = sr && pass;

        // Subtest S: FailureMask = 0
        bool ss = (pre.FailureMask == 0);
        if (!ss) std::printf("  FAIL-S: FailureMask=0x%llX\n", pre.FailureMask);
        pass = ss && pass;

        // Subtest T: Flags have expected bits
        bool st = (pre.Flags & APPEX_PRELAUNCH_FLAG_NO_RUNTIME) != 0 &&
                  (pre.Flags & APPEX_PRELAUNCH_FLAG_NO_LAUNCH) != 0 &&
                  (pre.Flags & APPEX_PRELAUNCH_FLAG_NO_RESUME) != 0 &&
                  (pre.Flags & APPEX_PRELAUNCH_FLAG_EPT_ENABLED) != 0 &&
                  (pre.Flags & APPEX_PRELAUNCH_FLAG_PRELAUNCH_PASS) != 0;
        if (!st) std::printf("  FAIL-T: Flags=0x%llX\n", pre.Flags);
        pass = st && pass;

        std::printf("  Test3 final prelaunch: %s\n", pass ? "PASS" : "SOME FAILED");
    }

    // Test 4: vCPU state after prelaunch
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
        CallIoctl(driver, IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH,
                  NULL, 0, tiny, sizeof(tiny), NULL,
                  "FINAL_PRELAUNCH_BUFFER_SMALL");
        BYTE dummy[1] = {};
        CallIoctl(driver, IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH,
                  NULL, 0, dummy, 0, NULL,
                  "FINAL_PRELAUNCH_BUFFER_ZERO");
    }

    CloseHandle(driver);

    std::printf("\n=== FINAL PRE-LAUNCH VMCS EPT NO-LAUNCH %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
