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
    DWORD ioctl = IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8L Basic EPT Violation Handler Test\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER\n", functionCode);
    std::printf(" GuestCodeBytes: 48 B8 00 50 00 00 00 00 00 00 48 8B 00 F4\n");
    std::printf(" EPT PT[5] zeroed (stack GPA 0x5000 unmapped in EPT)\n");
    std::printf(" Expected flow: mov rax, 0x5000 -> mov rax, [rax] -> EPT violation -> controlled stop\n");
    std::printf(" Host CR4 real write: disabled\n");
    std::printf(" Max VMLAUNCH=1 Max VMRESUME=0\n");
    std::printf("============================================================\n\n");

    if (functionCode != 0x84E || ((IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT >> 2) & 0xFFF) == 0x84E) {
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

    APPEX_48L_BASIC_EPT_VIOLATION_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48L_BASIC_EPT_VIOLATION_HANDLER");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);
    std::printf("  FirstExitReason=0x%llX Basic=%llu Qual=0x%llX Len=%llu\n",
                r.FirstExitReason, r.FirstExitReasonBasic, r.FirstExitQualification,
                r.FirstExitInstructionLength);
    std::printf("  EPT violation: read=%llu write=%llu exec=%llu\n",
                r.EptViolationRead, r.EptViolationWrite, r.EptViolationExecute);
    std::printf("  EPT permissions: readable=%llu writable=%llu executable=%llu\n",
                r.EptReadable, r.EptWritable, r.EptExecutable);
    std::printf("  GPA=0x%llX GLA=0x%llX GLAvalid=%llu\n",
                r.GuestPhysicalAddress, r.GuestLinearAddress, r.GuestLinearAddressValid);
    std::printf("  GuestRip=0x%llX\n", r.GuestRip);
    std::printf("  ExpectedViolation=%llu ControlledStop=%llu\n",
                r.ExpectedViolation, r.ControlledStop);
    std::printf("  VmErrLaunch=%llu VmErrResume=%llu\n",
                r.VmInstructionErrorAfterLaunch, r.VmInstructionErrorAfterResume);
    std::printf("  VmxoffExecuted=%llu VmxoffSucceeded=%llu\n", r.VmxoffExecuted, r.VmxoffSucceeded);
    std::printf("  Cr4Original=0x%llX Cr4Restored=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    std::printf("\n--- Validations ---\n");
    bool v1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
    std::printf("  VMLAUNCH succeeded: %s\n", v1 ? "PASS" : "FAIL"); pass = v1 && pass;
    bool v2 = r.FirstExitReasonBasic == 48;
    std::printf("  First exit EPT violation: %s\n", v2 ? "PASS" : "FAIL"); pass = v2 && pass;
    bool v3 = r.EptViolationRead == 1 && r.EptViolationWrite == 0 && r.EptViolationExecute == 0;
    std::printf("  Access type read (not write/exec): %s\n", v3 ? "PASS" : "FAIL"); pass = v3 && pass;
    bool v4 = r.GuestPhysicalAddress == 0x5000;
    std::printf("  GPA=0x5000: %s\n", v4 ? "PASS" : "FAIL"); pass = v4 && pass;
    bool v5 = r.GuestLinearAddress == 0x5000;
    std::printf("  GLA=0x5000 matched GPA: %s\n", v5 ? "PASS" : "FAIL"); pass = v5 && pass;
    bool v6 = r.ExpectedViolation == 1 && r.ControlledStop == 1;
    std::printf("  Expected violation + controlled stop: %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;
    bool v7 = r.VmresumeCount == 0;
    std::printf("  VMRESUME=0 (no loop): %s\n", v7 ? "PASS" : "FAIL"); pass = v7 && pass;
    bool v8 = r.VmInstructionErrorAfterLaunch == 0 && r.VmInstructionErrorAfterResume == 0;
    std::printf("  VmInstructionError=0: %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;
    bool v9 = r.VmxoffSucceeded == 1 && r.Cr4Restored == r.Cr4Original;
    std::printf("  VMXOFF succeeded and CR4 restored: %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;
    bool v10 = r.FailureMask == 0;
    std::printf("  FailureMask=0: %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;

    CloseHandle(d);
    std::printf("\n=== 4.8L BASIC EPT VIOLATION HANDLER %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
