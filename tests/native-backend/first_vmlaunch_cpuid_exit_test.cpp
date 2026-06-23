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
    std::printf(" APPEX 4.8C Open-Source Guided First VMLAUNCH CPUID Exit Test\n");
    std::printf(" This test must not execute VMRESUME or loop VMEXIT.\n");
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

    // Test 2: vCPU state before launch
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

    // Test 3: FIRST VMLAUNCH CPUID EXIT
    {
        APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT launch = {};
        DWORD launchIoctl = IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH;
        DWORD launchFunction = (launchIoctl >> 2) & 0xFFF;
        std::printf("Using IOCTL: 0x%03lX / IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH\n",
                    static_cast<unsigned long>(launchFunction));
        if (launchFunction != 0x844) {
            std::printf("FAIL: refusing to call DeviceIoControl because launch IOCTL is not 0x844\n");
            CloseHandle(driver);
            return 9;
        }
        bool qryOk = CallIoctl(driver,
                                launchIoctl,
                                NULL, 0,
                                &launch, sizeof(launch),
                                NULL,
                                "48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH");
        pass = qryOk && pass;

        std::printf("  Size=%lu Ver=%lu TargetCpu=%llu\n",
                    launch.Size, launch.Version, launch.TargetCpu);
        std::printf("  VmxonEx=%llu Ok=%llu\n",
                    launch.VmxonExecuted, launch.VmxonSucceeded);
        std::printf("  VmclearEx=%llu Ok=%llu VmptrldEx=%llu Ok=%llu\n",
                    launch.VmclearExecuted, launch.VmclearSucceeded,
                    launch.VmptrldExecuted, launch.VmptrldSucceeded);
        std::printf("  FullVmcsW=%llu V=%llu\n",
                    launch.FullVmcsWritten, launch.FullVmcsValidated);
        std::printf("  Validation OpenSource=%llu Segment=%llu Controls=%llu EptPlan=%llu EptEncoding=%llu\n",
                    launch.OpenSourceGuidedValidationPass,
                    launch.SegmentValidationPass,
                    launch.ControlsValidationPass,
                    launch.EptTranslationPlanValid,
                    launch.EptPointerEncodingValid);
        std::printf("  EptEncoding=0x%llX EptEnabled=%llu Eptp=0x%llX Readback=0x%llX ActivateSecondary=%llu\n",
                    launch.EptPointerEncoding,
                    launch.EptEnabledInControls, launch.Eptp,
                    launch.EptpReadback,
                    launch.ActivateSecondaryControls);
        std::printf("  CpuBased=0x%llX CpuBased2=0x%llX CpuidExiting=%llu HltExiting=%llu\n",
                    launch.CpuBasedControls,
                    launch.SecondaryControls,
                    launch.CpuidExiting,
                    launch.HltExiting);
        std::printf("  GuestBackingPa=0x%llX GuestRip=0x%llX CodeBytes=0x%llX\n",
                    launch.GuestBackingPa, launch.GuestRip, launch.GuestCodeBytes);
        std::printf("  GuestDr7=0x%llX Debugctl=0x%llX PAT=0x%llX EFER=0x%llX\n",
                    launch.GuestDr7, launch.GuestIa32Debugctl,
                    launch.GuestIa32Pat, launch.GuestIa32Efer);
        std::printf("  EntryCtls=0x%llX (bit2=load_debug=%llu bit9=IA-32e=%llu bit14=load_PAT=%llu bit15=load_EFER=%llu)\n",
                    launch.EntryControls,
                    (launch.EntryControls >> 2) & 1,
                    (launch.EntryControls >> 9) & 1,
                    (launch.EntryControls >> 14) & 1,
                    (launch.EntryControls >> 15) & 1);
        std::printf("  VmlaunchEx=%llu Ok=%llu VmexitReached=%llu\n",
                    launch.VmlaunchExecuted, launch.VmlaunchSucceeded,
                    launch.VmexitReached);
        std::printf("  ExitReason=%llu ExitQual=0x%llX InsLen=%llu\n",
                    launch.ExitReason, launch.ExitQualification,
                    launch.InstructionLength);
        std::printf("  GuestRipAfter=0x%llX GuestRspAfter=0x%llX\n",
                    launch.GuestRipAfterExit, launch.GuestRspAfterExit);
        std::printf("  GuestRflagsAfter=0x%llX\n",
                    launch.GuestRflagsAfterExit);
        std::printf("  VmInstErr=%llu\n",
                    launch.VmInstructionError);
        std::printf("  VmxoffEx=%llu Ok=%llu\n",
                    launch.VmxoffExecuted, launch.VmxoffSucceeded);
        std::printf("  Cr4Orig=0x%llX Cr4Rest=0x%llX\n",
                    launch.Cr4Original, launch.Cr4Restored);
        std::printf("  FailMask=0x%llX Flags=0x%llX\n",
                    launch.FailureMask, launch.Flags);

        // Check all required validations
        bool test3pass = true;

        // A: VMXON must succeed
        bool sa = (launch.VmxonExecuted == 1 && launch.VmxonSucceeded == 1);
        if (!sa) std::printf("  FAIL-A: VMXON Ex=%llu Ok=%llu\n", launch.VmxonExecuted, launch.VmxonSucceeded);
        test3pass = sa && test3pass;

        // B: VMCLEAR/VMPTRLD must succeed
        bool sb = (launch.VmclearExecuted == 1 && launch.VmclearSucceeded == 1 &&
                   launch.VmptrldExecuted == 1 && launch.VmptrldSucceeded == 1);
        if (!sb) std::printf("  FAIL-B: VMCLEAR/VMPTRLD failed\n");
        test3pass = sb && test3pass;

        // C: Full VMCS written and validated
        bool sc = (launch.FullVmcsWritten == 1 && launch.FullVmcsValidated == 1);
        if (!sc) std::printf("  FAIL-C: FullVmcsW=%llu V=%llu\n", launch.FullVmcsWritten, launch.FullVmcsValidated);
        test3pass = sc && test3pass;

        // C2: open-source guided audit must have passed before launch.
        bool sc2 = (launch.OpenSourceGuidedValidationPass == 1);
        if (!sc2) std::printf("  FAIL-C2: OpenSourceGuidedValidationPass=%llu\n",
                              launch.OpenSourceGuidedValidationPass);
        test3pass = sc2 && test3pass;

        // D: VMLAUNCH executed and succeeded
        bool sd = (launch.VmlaunchExecuted == 1 && launch.VmlaunchSucceeded == 1);
        if (!sd) std::printf("  FAIL-D: VMLAUNCH Ex=%llu Ok=%llu\n", launch.VmlaunchExecuted, launch.VmlaunchSucceeded);
        test3pass = sd && test3pass;

        // E: VMEXIT reached
        bool se = (launch.VmexitReached == 1);
        if (!se) std::printf("  FAIL-E: VMEXIT not reached\n");
        test3pass = se && test3pass;

        // F: Exit reason == CPUID (10)
        bool sf = ((launch.ExitReason & 0xFFFFULL) == 10);
        if (!sf) std::printf("  FAIL-F: ExitReason=0x%llX (expected basic 10 = CPUID)\n", launch.ExitReason);
        test3pass = sf && test3pass;

        // G: Instruction length > 0 (CPUID is 2 bytes)
        bool sg = (launch.InstructionLength > 0);
        if (!sg) std::printf("  FAIL-G: InstructionLength=%llu\n", launch.InstructionLength);
        test3pass = sg && test3pass;

        // H: VMXOFF succeeded
        bool sh = (launch.VmxoffExecuted == 1 && launch.VmxoffSucceeded == 1);
        if (!sh) std::printf("  FAIL-H: VMXOFF Ex=%llu Ok=%llu\n", launch.VmxoffExecuted, launch.VmxoffSucceeded);
        test3pass = sh && test3pass;

        // I: CR4 restored
        bool si = (launch.Cr4Restored == launch.Cr4Original);
        if (!si) std::printf("  FAIL-I: Cr4Orig=0x%llX Rest=0x%llX\n", launch.Cr4Original, launch.Cr4Restored);
        test3pass = si && test3pass;

        // J: VmInstructionError must be 0
        bool sj = (launch.VmInstructionError == 0);
        if (!sj) std::printf("  FAIL-J: VmInstructionError=%llu\n", launch.VmInstructionError);
        test3pass = sj && test3pass;

        // K: FailureMask must be 0
        bool sk = (launch.FailureMask == 0);
        if (!sk) std::printf("  FAIL-K: FailureMask=0x%llX\n", launch.FailureMask);
        test3pass = sk && test3pass;

        // L: Flags - confirm pass bits
        bool sl = (launch.Flags & APPEX_48C_FLAG_VMLAUNCH_OK) != 0 &&
                  (launch.Flags & APPEX_48C_FLAG_VMEXIT_OK) != 0 &&
                  (launch.Flags & APPEX_48C_FLAG_CPUID_EXIT) != 0 &&
                  (launch.Flags & APPEX_48C_FLAG_FIRST_LAUNCH_PASS) != 0;
        if (!sl) std::printf("  FAIL-L: Flags=0x%llX\n", launch.Flags);
        test3pass = sl && test3pass;

        // M0: Guest debug state is explicit and valid.
        bool sm0 = (launch.GuestDr7 == 0x400 && launch.GuestIa32Debugctl == 0);
        if (!sm0) std::printf("  FAIL-M0: GuestDr7=0x%llX Debugctl=0x%llX\n",
                              launch.GuestDr7, launch.GuestIa32Debugctl);
        test3pass = sm0 && test3pass;

        // M: 4.8C intentionally uses EPT with the Intel VMCS EPTP encoding 0x201A.
        bool sm = (launch.EptEnabledInControls == 1 &&
                   launch.ActivateSecondaryControls == 1 &&
                   launch.EptPointerEncoding == 0x201A &&
                   launch.Eptp != 0 &&
                   launch.EptpReadback == launch.Eptp);
        if (!sm) std::printf("  FAIL-M: EPT state invalid, Encoding=0x%llX EptEnabled=%llu Eptp=0x%llX Readback=0x%llX ActivateSecondary=%llu\n",
                             launch.EptPointerEncoding,
                             launch.EptEnabledInControls,
                             launch.Eptp,
                             launch.EptpReadback,
                             launch.ActivateSecondaryControls);
        test3pass = sm && test3pass;

        // O: Guest RIP is GLA/GPA 0, backed by EPT-mapped CPUID;HLT code.
        bool so = (launch.GuestRip == 0 && launch.GuestCr3 == 0x1000);
        if (!so) std::printf("  FAIL-O: GuestRip=0x%llX GuestCr3=0x%llX\n",
                             launch.GuestRip, launch.GuestCr3);
        test3pass = so && test3pass;

        // P: GuestCodeBytes matches CPUID;HLT;JMP $
        bool sp = (launch.GuestCodeBytes == 0xFEEBF4A20FULL);
        if (!sp) std::printf("  FAIL-P: GuestCodeBytes=0x%llX\n", launch.GuestCodeBytes);
        test3pass = sp && test3pass;

        pass = test3pass && pass;
        std::printf("  Test3 first VMLAUNCH: %s\n", test3pass ? "PASS" : "SOME FAILED");
    }

    // Test 4: vCPU state after launch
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

    CloseHandle(driver);

    std::printf("\n=== FIRST VMLAUNCH CPUID EXIT %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
