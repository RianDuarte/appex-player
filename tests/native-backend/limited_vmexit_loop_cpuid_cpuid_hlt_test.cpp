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
    std::printf(" APPEX 4.8E Limited VMEXIT Loop CPUID CPUID HLT Test\n");
    std::printf(" This test executes at most one VMLAUNCH and two VMRESUMEs.\n");
    std::printf("============================================================\n\n");

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;
    DWORD bytes = 0;
    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};

    pass = CallIoctl(driver, IOCTL_APPEX_GET_VERSION,
                     &ver, sizeof(ver), &bytes, "GET_VERSION") && pass;
    pass = CallIoctl(driver, IOCTL_APPEX_GET_CAPABILITIES,
                     &caps, sizeof(caps), &bytes, "GET_CAPABILITIES") && pass;

    DWORD ioctl = IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;
    std::printf("Using IOCTL: 0x%03lX / IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT\n",
                static_cast<unsigned long>(functionCode));
    if (functionCode != 0x846 || functionCode == 0x841) {
        std::printf("FAIL: refusing to call DeviceIoControl because runtime IOCTL is not 0x846\n");
        CloseHandle(driver);
        return 9;
    }

    APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT result = {};
    bool ok = CallIoctl(driver,
                        ioctl,
                        &result,
                        sizeof(result),
                        &bytes,
                        "48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT");
    pass = ok && pass;

    std::printf("  Size=%lu Version=%lu TargetCpu=%llu GuestCodeBytes=0x%llX\n",
                result.Size,
                result.Version,
                result.TargetCpu,
                result.GuestCodeBytes);
    std::printf("  VMXON Ex=%llu Ok=%llu VMCLEAR Ex=%llu Ok=%llu VMPTRLD Ex=%llu Ok=%llu\n",
                result.VmxonExecuted,
                result.VmxonSucceeded,
                result.VmclearExecuted,
                result.VmclearSucceeded,
                result.VmptrldExecuted,
                result.VmptrldSucceeded);
    std::printf("  VmcsBuilt=%llu VmcsValidated=%llu VMLAUNCH Ex=%llu Ok=%llu\n",
                result.VmcsBuilt,
                result.VmcsValidated,
                result.VmlaunchExecuted,
                result.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n",
                result.ExitCount,
                result.VmresumeCount);

    for (int i = 0; i < 4; ++i) {
        std::printf("  Exit[%d]: Reason=0x%llX Basic=0x%llX RIP=0x%llX Len=%llu Target=0x%llX Readback=0x%llX Match=%llu Vmwrite=%llu VmreadAfter=%llu\n",
                    i,
                    result.ExitReason[i],
                    result.ExitReasonBasic[i],
                    result.ExitRipBeforeAdvance[i],
                    result.ExitInstructionLength[i],
                    result.ExitRipTarget[i],
                    result.ExitRipReadbackAfterWrite[i],
                    result.ExitRipReadbackMatchesTarget[i],
                    result.VmwriteGuestRipStatus[i],
                    result.VmreadGuestRipAfterWriteStatus[i]);
    }

    std::printf("  FinalExitReason=0x%llX Basic=0x%llX FinalGuestRip=0x%llX\n",
                result.FinalExitReason,
                result.FinalExitReasonBasic,
                result.FinalGuestRip);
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
    std::printf("  Cr4Orig=0x%llX Cr4Rest=0x%llX AnyVmxOnAfter=%llu AnyVmcsLoadedAfter=%llu AnyLaunchedAfter=%llu\n",
                result.Cr4Original,
                result.Cr4Restored,
                result.AnyVmxOnAfter,
                result.AnyVmcsLoadedAfter,
                result.AnyLaunchedAfter);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n",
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
        result.GuestCodeBytes == 0xF4A20FA20FULL &&
        result.VmlaunchExecuted == 1 &&
        result.VmlaunchSucceeded == 1 &&
        result.ExitCount == 3 &&
        result.VmresumeCount == 2 &&
        result.ExitReasonBasic[0] == 0xA &&
        result.ExitReasonBasic[1] == 0xA &&
        result.ExitReasonBasic[2] == 0xC &&
        result.ExitRipBeforeAdvance[0] == 0 &&
        result.ExitInstructionLength[0] == 2 &&
        result.ExitRipTarget[0] == 2 &&
        result.ExitRipReadbackAfterWrite[0] == 2 &&
        result.ExitRipReadbackMatchesTarget[0] == 1 &&
        result.ExitRipBeforeAdvance[1] == 2 &&
        result.ExitInstructionLength[1] == 2 &&
        result.ExitRipTarget[1] == 4 &&
        result.ExitRipReadbackAfterWrite[1] == 4 &&
        result.ExitRipReadbackMatchesTarget[1] == 1 &&
        result.ExitRipBeforeAdvance[2] == 4 &&
        result.ExitInstructionLength[2] == 1 &&
        result.FinalExitReasonBasic == 0xC &&
        result.FinalGuestRip == 4 &&
        result.VmxoffExecuted == 1 &&
        result.VmxoffSucceeded == 1 &&
        result.Cr4Restored == result.Cr4Original &&
        result.AnyVmxOnAfter == 0 &&
        result.AnyVmcsLoadedAfter == 0 &&
        result.AnyLaunchedAfter == 0 &&
        result.FailureMask == 0;

    if (!testPass) {
        std::printf("  FAIL: 4.8E criteria did not pass\n");
    }

    pass = testPass && pass;
    CloseHandle(driver);

    std::printf("\n=== 4.8E LIMITED VMEXIT LOOP %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
