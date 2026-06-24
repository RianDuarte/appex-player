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
    SetLastError(0);
    BOOL ok = DeviceIoControl(d, code, NULL, 0, out, outLen, &bytes, NULL);
    DWORD err = GetLastError();
    std::printf("%-48s ok=%s err=%lu bytes=%lu/%lu\n",
                label, ok ? "TRUE" : "FALSE", err, bytes, outLen);
    return ok && bytes == outLen;
}

int main() {
    DWORD ioctl = IOCTL_APPEX_48Q_BASIC_PF_INJECTION;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8Q Basic Page Fault Injection Test\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48Q_BASIC_PF_INJECTION\n", functionCode);
    std::printf(" GuestMainBytes: 48 B8 00 70 00 00 00 00 00 00 48 8B 00 F4\n");
    std::printf(" HandlerBytes:   48 B8 44 DD 33 CC 55 AA 22 11 F4\n");
    std::printf(" Expected flow: #PF VMEXIT -> inject #PF -> VMRESUME -> handler magic RAX -> HLT\n");
    std::printf(" Max VMLAUNCH=1 Max VMRESUME=1\n");
    std::printf("============================================================\n\n");

    if (functionCode != 0x856 || ((IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT >> 2) & 0xFFF) == 0x856) {
        std::printf("FAIL: unexpected IOCTL encoding 0x%lX (expected 0x856)\n", functionCode);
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

    APPEX_48Q_BASIC_PF_INJECTION_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48Q_BASIC_PF_INJECTION");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);
    std::printf("  FirstExitReason=0x%llX Basic=%llu IntrInfo=0x%llX vector=%llu type=%llu error=0x%llX\n",
                r.FirstExitReason, r.FirstExitReasonBasic, r.FirstVmExitIntrInfo,
                r.FirstVector, r.FirstType, r.FirstErrorCode);
    std::printf("  FirstExitQualification=0x%llX PfLinearAddress=0x%llX GuestRipAtPf=0x%llX PfExpected=%llu\n",
                r.FirstExitQualification, r.PfLinearAddress, r.GuestRipAtPf, r.PfExpected);
    std::printf("  InjectionPrepared=%llu VmEntryIntrInfo=0x%llX VmEntryExceptionErrorCode=0x%llX VmEntryControlsValid=%llu\n",
                r.InjectionPrepared, r.VmEntryIntrInfo,
                r.VmEntryExceptionErrorCode, r.VmEntryControlsValid);
    std::printf("  VmresumeExecuted=%llu VmresumeSucceeded=%llu VmErrResume=%llu\n",
                r.VmresumeExecuted, r.VmresumeSucceeded, r.VmInstructionErrorAfterResume);
    std::printf("  SecondExitReason=0x%llX Basic=%llu FinalGuestRip=0x%llX\n",
                r.SecondExitReason, r.SecondExitReasonBasic, r.FinalGuestRip);
    std::printf("  SecondIntrInfo=0x%llX vector=%llu type=%llu error=0x%llX qual=0x%llX\n",
                r.SecondVmExitIntrInfo, r.SecondVector, r.SecondType,
                r.SecondErrorCode, r.SecondExitQualification);
    std::printf("  HandlerReached=%llu HandlerMagicRax=0x%llX ExpectedMagicRax=0x%llX MagicMatches=%llu\n",
                r.HandlerReached, r.HandlerMagicRax, r.ExpectedMagicRax, r.MagicMatches);
    std::printf("  VmErrLaunch=%llu VmxoffSucceeded=%llu\n",
                r.VmInstructionErrorAfterLaunch, r.VmxoffSucceeded);
    std::printf("  Cr4Original=0x%llX Cr4Restored=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    std::printf("\n--- Validations ---\n");
    bool v1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
    std::printf("  VMLAUNCH succeeded: %s\n", v1 ? "PASS" : "FAIL"); pass = v1 && pass;
    bool v2 = r.FirstExitReasonBasic == 0;
    std::printf("  First exit exception/NMI: %s\n", v2 ? "PASS" : "FAIL"); pass = v2 && pass;
    bool v3 = r.FirstVector == 14 && r.FirstType == 3 && r.PfExpected == 1;
    std::printf("  First vector/type is #PF: %s\n", v3 ? "PASS" : "FAIL"); pass = v3 && pass;
    bool v4 = r.FirstErrorCode == 0;
    std::printf("  First error code=0: %s\n", v4 ? "PASS" : "FAIL"); pass = v4 && pass;
    bool v5 = r.PfLinearAddress == 0x7000;
    std::printf("  PfLinearAddress=0x7000: %s\n", v5 ? "PASS" : "FAIL"); pass = v5 && pass;
    bool v6 = r.GuestRipAtPf == 0xA;
    std::printf("  GuestRipAtPf=0xA: %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;
    bool v7 = r.InjectionPrepared == 1 &&
              r.VmEntryIntrInfo == 0x80000B0EULL &&
              r.VmEntryExceptionErrorCode == 0 &&
              r.VmEntryControlsValid == 1;
    std::printf("  VM-entry injection prepared: %s\n", v7 ? "PASS" : "FAIL"); pass = v7 && pass;
    bool v8 = r.VmresumeCount == 1 && r.VmresumeExecuted == 1 && r.VmresumeSucceeded == 1;
    std::printf("  VMRESUME count=1 and succeeded: %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;
    bool v9 = r.SecondExitReasonBasic == 12;
    std::printf("  Second exit HLT: %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;
    bool v10 = r.HandlerReached == 1;
    std::printf("  HandlerReached=1: %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;
    bool v11 = r.MagicMatches == 1 && r.HandlerMagicRax == r.ExpectedMagicRax;
    std::printf("  MagicMatches=1: %s\n", v11 ? "PASS" : "FAIL"); pass = v11 && pass;
    bool v12 = r.VmxoffSucceeded == 1 && r.Cr4Restored == r.Cr4Original;
    std::printf("  VMXOFF succeeded and CR4 restored: %s\n", v12 ? "PASS" : "FAIL"); pass = v12 && pass;
    bool v13 = r.FailureMask == 0;
    std::printf("  FailureMask=0: %s\n", v13 ? "PASS" : "FAIL"); pass = v13 && pass;
    bool v14 = (r.Flags & APPEX_48Q_FLAG_FINAL_PASS) != 0;
    std::printf("  FLAG_FINAL_PASS set: %s\n", v14 ? "PASS" : "FAIL"); pass = v14 && pass;

    CloseHandle(d);
    std::printf("\n=== 4.8Q BASIC PF INJECTION %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
