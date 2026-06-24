#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver() {
    return CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE,
                       0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

static bool CallIoctl(HANDLE d, DWORD code, void* out, DWORD outLen, const char* label) {
    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(d, code, NULL, 0, out, outLen, &bytes, NULL);
    std::printf("%-52s ok=%s err=%lu bytes=%lu/%lu\n",
                label, ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), bytes, outLen);
    return ok && bytes == outLen;
}

int main() {
    DWORD ioctl = IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION;
    std::printf("============================================================\n");
    std::printf(" APPEX 4.8G CPUID Multi-Leaf Emulation Test\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION\n", ioctl >> 2 & 0xFFF);
    std::printf(" GuestCodeBytes: B8 00 00 00 00 31 C9 0F A2 B8 01 00 00 00 31 C9 0F A2 F4\n");
    std::printf(" Max VMLAUNCH=1 Max VMRESUME=2\n");
    std::printf("============================================================\n\n");

    if (((ioctl >> 2) & 0xFFF) != 0x848 || ((IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH >> 2) & 0xFFF) == 0x848) {
        std::printf("FAIL: unexpected IOCTL encoding\n");
        return 2;
    }

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver err=%lu\n", GetLastError());
        return 1;
    }

    bool pass = true;
    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};
    pass = CallIoctl(d, IOCTL_APPEX_GET_VERSION, &ver, sizeof(ver), "GET_VERSION") && pass;
    pass = CallIoctl(d, IOCTL_APPEX_GET_CAPABILITIES, &caps, sizeof(caps), "GET_CAPABILITIES") && pass;

    APPEX_48G_CPUID_MULTI_LEAF_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48G_CPUID_MULTI_LEAF_EMULATION");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu CpuidExitCount=%llu VmresumeCount=%llu\n",
                r.ExitCount, r.CpuidExitCount, r.VmresumeCount);
    for (int i = 0; i < 4; ++i) {
        std::printf("  Exit[%d]: Reason=0x%llX Basic=0x%llX RIP=0x%llX Len=%llu Target=0x%llX Readback=0x%llX Match=%llu\n",
                    i, r.ExitReason[i], r.ExitReasonBasic[i], r.ExitRip[i],
                    r.ExitInstructionLength[i], r.RipTarget[i], r.RipReadback[i],
                    r.RipReadbackMatchesTarget[i]);
        std::printf("           CPUID in EAX=0x%llX ECX=0x%llX out EAX=0x%llX EBX=0x%llX ECX=0x%llX EDX=0x%llX\n",
                    r.CpuidInputEax[i], r.CpuidInputEcx[i],
                    r.CpuidOutputEax[i], r.CpuidOutputEbx[i],
                    r.CpuidOutputEcx[i], r.CpuidOutputEdx[i]);
    }
    std::printf("  FinalExitReason=0x%llX Basic=0x%llX FinalGuestRip=0x%llX\n",
                r.FinalExitReason, r.FinalExitReasonBasic, r.FinalGuestRip);
    std::printf("  VmErrLaunch=%llu VmErrResume=%llu\n",
                r.VmInstructionErrorAfterLaunch, r.VmInstructionErrorAfterResume);
    std::printf("  VmxoffExecuted=%llu VmxoffSucceeded=%llu\n", r.VmxoffExecuted, r.VmxoffSucceeded);
    std::printf("  Cr4Original=0x%llX Cr4Restored=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    std::printf("\n--- Validations ---\n");
    bool v1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
    std::printf("  VMLAUNCH succeeded: %s\n", v1 ? "PASS" : "FAIL"); pass = v1 && pass;
    bool v2 = r.ExitCount == 3 && r.CpuidExitCount == 2;
    std::printf("  ExitCount=3 and CpuidExitCount=2: %s\n", v2 ? "PASS" : "FAIL"); pass = v2 && pass;
    bool v3 = r.VmresumeCount == 2;
    std::printf("  VMRESUME count exactly 2: %s\n", v3 ? "PASS" : "FAIL"); pass = v3 && pass;
    bool v4 = r.ExitReasonBasic[0] == 0xA && r.CpuidInputEax[0] == 0 && r.CpuidInputEcx[0] == 0;
    std::printf("  CPUID[0] leaf0 input controlled: %s\n", v4 ? "PASS" : "FAIL"); pass = v4 && pass;
    bool v5 = r.CpuidOutputEax[0] == 1 && r.CpuidOutputEbx[0] == 0x45505041 &&
              r.CpuidOutputEcx[0] == 0x21565245 && r.CpuidOutputEdx[0] == 0x50594858;
    std::printf("  CPUID[0] APPEXHYPERV! output: %s\n", v5 ? "PASS" : "FAIL"); pass = v5 && pass;
    bool v6 = r.ExitReasonBasic[1] == 0xA && r.CpuidInputEax[1] == 1 && r.CpuidInputEcx[1] == 0;
    std::printf("  CPUID[1] leaf1 input controlled: %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;
    bool v7 = r.CpuidOutputEax[1] == 0x000306A9 && r.CpuidOutputEbx[1] == 0 &&
              r.CpuidOutputEcx[1] == 0 && r.CpuidOutputEdx[1] == 0;
    std::printf("  CPUID[1] fixed minimal output: %s\n", v7 ? "PASS" : "FAIL"); pass = v7 && pass;
    bool v8 = r.FinalExitReasonBasic == 0xC;
    std::printf("  Final exit HLT: %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;
    bool v9 = r.RipReadbackMatchesTarget[0] == 1 && r.RipReadbackMatchesTarget[1] == 1;
    std::printf("  RIP readbacks match targets: %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;
    bool v10 = r.VmInstructionErrorAfterLaunch == 0 && r.VmInstructionErrorAfterResume == 0;
    std::printf("  VmInstructionError=0: %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;
    bool v11 = r.VmxoffSucceeded == 1 && r.Cr4Restored == r.Cr4Original;
    std::printf("  VMXOFF succeeded and CR4 restored: %s\n", v11 ? "PASS" : "FAIL"); pass = v11 && pass;
    bool v12 = r.FailureMask == 0;
    std::printf("  FailureMask=0: %s\n", v12 ? "PASS" : "FAIL"); pass = v12 && pass;

    CloseHandle(d);
    std::printf("\n=== 4.8G CPUID MULTI-LEAF EMULATION %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
