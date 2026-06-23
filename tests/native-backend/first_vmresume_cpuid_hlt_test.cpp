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
    std::printf(" APPEX 4.8D First Controlled VMRESUME CPUID-to-HLT Test\n");
    std::printf(" This test executes at most one VMLAUNCH and one VMRESUME.\n");
    std::printf("============================================================\n\n");

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;

    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};
    DWORD bytes = 0;
    pass = CallIoctl(driver, IOCTL_APPEX_GET_VERSION,
                     &ver, sizeof(ver), &bytes, "GET_VERSION") && pass;
    pass = CallIoctl(driver, IOCTL_APPEX_GET_CAPABILITIES,
                     &caps, sizeof(caps), &bytes, "GET_CAPABILITIES") && pass;

    APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT result = {};
    DWORD ioctl = IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;
    std::printf("Using IOCTL: 0x%03lX / IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT\n",
                static_cast<unsigned long>(functionCode));
    if (functionCode != 0x845) {
        std::printf("FAIL: refusing to call DeviceIoControl because launch/resume IOCTL is not 0x845\n");
        CloseHandle(driver);
        return 9;
    }

    bool ok = CallIoctl(driver,
                        ioctl,
                        &result,
                        sizeof(result),
                        &bytes,
                        "48D_FIRST_VMRESUME_CPUID_HLT");
    pass = ok && pass;

    std::printf("  Size=%lu Version=%lu TargetCpu=%llu\n",
                result.Size, result.Version, result.TargetCpu);
    std::printf("  VMXON Ex=%llu Ok=%llu VMCLEAR Ex=%llu Ok=%llu VMPTRLD Ex=%llu Ok=%llu\n",
                result.VmxonExecuted, result.VmxonSucceeded,
                result.VmclearExecuted, result.VmclearSucceeded,
                result.VmptrldExecuted, result.VmptrldSucceeded);
    std::printf("  VmcsBuilt=%llu VmcsValidated=%llu\n",
                result.VmcsBuilt, result.VmcsValidated);
    std::printf("  Pin=0x%llX Cpu=0x%llX Cpu2=0x%llX Exit=0x%llX Entry=0x%llX\n",
                result.PinBasedControls, result.CpuBasedControls,
                result.SecondaryControls, result.ExitControls,
                result.EntryControls);
    std::printf("  EPTP=0x%llX Readback=0x%llX\n",
                result.Eptp, result.EptpReadback);
    std::printf("  GuestCR0=0x%llX GuestCR3=0x%llX GuestCR4=0x%llX GuestEFER=0x%llX\n",
                result.GuestCr0, result.GuestCr3,
                result.GuestCr4, result.GuestIa32Efer);
    std::printf("  HostRIP=0x%llX HostRSP=0x%llX\n",
                result.HostRip, result.HostRsp);
    std::printf("  VMLAUNCH Ex=%llu Ok=%llu FirstExit=%llu Reason=0x%llX Basic=0x%llX Len=%llu\n",
                result.VmlaunchExecuted, result.VmlaunchSucceeded,
                result.FirstVmexitReached, result.FirstExitReason,
                result.FirstExitReasonBasic, result.FirstExitInstructionLength);
    std::printf("  RIP advance: before=0x%llX after=0x%llX target=0x%llX VmwriteStatus=%llu VmreadAfterWriteStatus=%llu\n",
                result.GuestRipBeforeAdvance,
                result.GuestRipAfterAdvance,
                result.GuestRipTarget,
                result.VmwriteGuestRipStatus,
                result.VmreadGuestRipAfterWriteStatus);
    std::printf("  Guest RIP advance verify: old=0x%llX len=%llu target=0x%llX readback=0x%llX match=%llu\n",
                result.GuestRipBeforeAdvance,
                result.FirstExitInstructionLength,
                result.GuestRipTarget,
                result.GuestRipReadbackAfterWrite,
                result.GuestRipReadbackMatchesTarget);
    std::printf("  VMRESUME Ex=%llu Ok=%llu Count=%llu\n",
                result.VmresumeExecuted,
                result.VmresumeSucceeded,
                result.VmresumeCount);
    std::printf("  SecondExit=%llu Reason=0x%llX Basic=0x%llX Len=%llu\n",
                result.SecondVmexitReached,
                result.SecondExitReason,
                result.SecondExitReasonBasic,
                result.SecondExitInstructionLength);
    std::printf("  FinalGuestRip=0x%llX FinalGuestRsp=0x%llX FinalGuestRflags=0x%llX\n",
                result.FinalGuestRip,
                result.FinalGuestRsp,
                result.FinalGuestRflags);
    std::printf("  VmInstErrLaunch=%llu VmInstErrResume=%llu\n",
                result.VmInstructionErrorAfterLaunch,
                result.VmInstructionErrorAfterResume);
    std::printf("  FinalVmclear Ex=%llu Ok=%llu Status=%llu Vmxoff Ex=%llu Ok=%llu Status=%llu\n",
                result.FinalVmclearExecuted,
                result.FinalVmclearSucceeded,
                result.FinalVmclearStatus,
                result.VmxoffExecuted,
                result.VmxoffSucceeded,
                result.VmxoffStatus);
    std::printf("  Cr4Orig=0x%llX Cr4Rest=0x%llX FailMask=0x%llX Flags=0x%llX\n",
                result.Cr4Original,
                result.Cr4Restored,
                result.FailureMask,
                result.Flags);

    bool testPass =
        result.VmxonExecuted == 1 &&
        result.VmxonSucceeded == 1 &&
        result.VmclearExecuted == 1 &&
        result.VmclearSucceeded == 1 &&
        result.VmptrldExecuted == 1 &&
        result.VmptrldSucceeded == 1 &&
        result.VmcsBuilt == 1 &&
        result.VmcsValidated == 1 &&
        result.VmlaunchExecuted == 1 &&
        result.VmlaunchSucceeded == 1 &&
        result.FirstVmexitReached == 1 &&
        result.FirstExitReasonBasic == 0xA &&
        result.FirstExitInstructionLength == 2 &&
        result.GuestRipBeforeAdvance == 0 &&
        result.GuestRipAfterAdvance == 2 &&
        result.GuestRipTarget == 2 &&
        result.GuestRipReadbackAfterWrite == 2 &&
        result.GuestRipReadbackMatchesTarget == 1 &&
        result.VmreadGuestRipAfterWriteStatus == 0 &&
        result.VmwriteGuestRipStatus == 0 &&
        result.VmresumeExecuted == 1 &&
        result.VmresumeSucceeded == 1 &&
        result.VmresumeCount == 1 &&
        result.SecondVmexitReached == 1 &&
        result.SecondExitReasonBasic == 0xC &&
        result.VmxoffExecuted == 1 &&
        result.VmxoffSucceeded == 1 &&
        result.Cr4Restored == result.Cr4Original &&
        result.FailureMask == 0;

    if (!testPass) {
        std::printf("  FAIL: 4.8D criteria did not pass\n");
    }

    pass = testPass && pass;
    CloseHandle(driver);

    std::printf("\n=== 4.8D FIRST CONTROLLED VMRESUME %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
