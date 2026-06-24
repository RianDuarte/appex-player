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
    std::printf("%-48s ok=%s err=%lu bytes=%lu/%lu\n",
                label, ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), bytes, outLen);
    return ok && bytes == outLen;
}

int main() {
    DWORD ioctl = IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8I Basic WRMSR Emulation Test\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION\n", functionCode);
    std::printf(" GuestCodeBytes: B9 80 00 00 C0 B8 01 0D 00 00 31 D2 0F 30 F4\n");
    std::printf(" Target MSR: IA32_EFER / 0xC0000080, written value 0xD01\n");
    std::printf(" Host WRMSR real write: disabled\n");
    std::printf(" Max VMLAUNCH=1 Max VMRESUME=1\n");
    std::printf("============================================================\n\n");

    if (functionCode != 0x84B || ((IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH >> 2) & 0xFFF) == 0x84B) {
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

    APPEX_48I_BASIC_WRMSR_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48I_BASIC_WRMSR_EMULATION");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);
    std::printf("  FirstExitReason=0x%llX Basic=0x%llX Len=%llu\n",
                r.FirstExitReason, r.FirstExitReasonBasic, r.FirstExitInstructionLength);
    std::printf("  MsrIndex=0x%llX EAX=0x%llX EDX=0x%llX Written=0x%llX\n",
                r.MsrIndex, r.MsrInputEax, r.MsrInputEdx, r.MsrWrittenValue);
    std::printf("  GuestRip before=0x%llX target=0x%llX readback=0x%llX match=%llu\n",
                r.GuestRipBeforeAdvance, r.GuestRipTarget,
                r.GuestRipReadback, r.GuestRipReadbackMatchesTarget);
    std::printf("  VmresumeExecuted=%llu VmresumeSucceeded=%llu\n",
                r.VmresumeExecuted, r.VmresumeSucceeded);
    std::printf("  SecondExitReason=0x%llX Basic=0x%llX FinalGuestRip=0x%llX\n",
                r.SecondExitReason, r.SecondExitReasonBasic, r.FinalGuestRip);
    std::printf("  VmErrLaunch=%llu VmErrResume=%llu\n",
                r.VmInstructionErrorAfterLaunch, r.VmInstructionErrorAfterResume);
    std::printf("  VmxoffExecuted=%llu VmxoffSucceeded=%llu\n", r.VmxoffExecuted, r.VmxoffSucceeded);
    std::printf("  Cr4Original=0x%llX Cr4Restored=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    std::printf("\n--- Validations ---\n");
    bool v1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
    std::printf("  VMLAUNCH succeeded: %s\n", v1 ? "PASS" : "FAIL"); pass = v1 && pass;
    bool v2 = r.FirstExitReasonBasic == 0x20;
    std::printf("  First exit WRMSR: %s\n", v2 ? "PASS" : "FAIL"); pass = v2 && pass;
    bool v3 = r.MsrIndex == 0xC0000080ULL;
    std::printf("  MSR index IA32_EFER: %s\n", v3 ? "PASS" : "FAIL"); pass = v3 && pass;
    bool v4 = r.MsrInputEax == 0xD01 && r.MsrInputEdx == 0 && r.MsrWrittenValue == 0xD01;
    std::printf("  WRMSR input EDX:EAX = 0x00000000:00000D01: %s\n", v4 ? "PASS" : "FAIL"); pass = v4 && pass;
    bool v5 = r.GuestRipBeforeAdvance == 12 && r.GuestRipTarget == 14 &&
              r.GuestRipReadback == 14 && r.GuestRipReadbackMatchesTarget == 1;
    std::printf("  Guest RIP advanced 12 -> 14: %s\n", v5 ? "PASS" : "FAIL"); pass = v5 && pass;
    bool v6 = r.VmresumeCount == 1 && r.VmresumeExecuted == 1 && r.VmresumeSucceeded == 1;
    std::printf("  VMRESUME x1 succeeded: %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;
    bool v7 = r.SecondExitReasonBasic == 0xC && r.FinalGuestRip == 14;
    std::printf("  Final exit HLT: %s\n", v7 ? "PASS" : "FAIL"); pass = v7 && pass;
    bool v8 = r.VmInstructionErrorAfterLaunch == 0 && r.VmInstructionErrorAfterResume == 0;
    std::printf("  VmInstructionError=0: %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;
    bool v9 = r.VmxoffSucceeded == 1 && r.Cr4Restored == r.Cr4Original;
    std::printf("  VMXOFF succeeded and CR4 restored: %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;
    bool v10 = r.FailureMask == 0;
    std::printf("  FailureMask=0: %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;

    CloseHandle(d);
    std::printf("\n=== 4.8I BASIC WRMSR EMULATION %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
