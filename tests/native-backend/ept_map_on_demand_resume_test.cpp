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
    DWORD ioctl = IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8M EPT Map-On-Demand Resume Test\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME\n", functionCode);
    std::printf(" GuestCodeBytes: 48 B8 00 50 00 00 00 00 00 00 48 8B 00 F4\n");
    std::printf(" EPT PT[5] zeroed -> violation -> map -> INVEPT -> VMRESUME -> HLT\n");
    std::printf(" Host CR4 real write: disabled\n");
    std::printf(" Max VMLAUNCH=1 Max VMRESUME=1\n");
    std::printf("============================================================\n\n");

    if (functionCode != 0x84F || ((IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT >> 2) & 0xFFF) == 0x84F) {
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

    APPEX_48M_EPT_MAP_ON_DEMAND_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48M_EPT_MAP_ON_DEMAND_RESUME");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);
    std::printf("  FirstExitReason=0x%llX Basic=%llu Qual=0x%llX\n",
                r.FirstExitReason, r.FirstExitReasonBasic, r.FirstExitQualification);
    std::printf("  EPT: read=%llu write=%llu exec=%llu\n",
                r.EptViolationRead, r.EptViolationWrite, r.EptViolationExecute);
    std::printf("  GPA=0x%llX GLA=0x%llX GLAvalid=%llu\n",
                r.GuestPhysicalAddress, r.GuestLinearAddress, r.GuestLinearAddressValid);
    std::printf("  GuestRipAtViolation=0x%llX\n", r.GuestRipAtViolation);
    std::printf("  EptEntryBefore=0x%llX EptEntryAfter=0x%llX\n",
                r.EptEntryBefore, r.EptEntryAfter);
    std::printf("  EptMappedOnDemand=%llu\n", r.EptMappedOnDemand);
    std::printf("  InveptAttempted=%llu InveptSucceeded=%llu\n",
                r.InveptAttempted, r.InveptSucceeded);
    std::printf("  VmresumeExecuted=%llu VmresumeSucceeded=%llu\n",
                r.VmresumeExecuted, r.VmresumeSucceeded);
    std::printf("  SecondExitReason=0x%llX Basic=%llu FinalGuestRip=0x%llX\n",
                r.SecondExitReason, r.SecondExitReasonBasic, r.FinalGuestRip);
    std::printf("  GuestRaxAfterResume=0x%llX Expected=0x%llX Match=%llu\n",
                r.GuestRaxAfterResume, r.ExpectedLoadedValue, r.LoadedValueMatches);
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
    bool v3 = r.GuestPhysicalAddress == 0x5000;
    std::printf("  GPA=0x5000: %s\n", v3 ? "PASS" : "FAIL"); pass = v3 && pass;
    bool v4 = r.EptEntryBefore == 0 && r.EptEntryAfter != 0 && r.EptMappedOnDemand == 1;
    std::printf("  EPT mapped on demand: %s\n", v4 ? "PASS" : "FAIL"); pass = v4 && pass;
    bool v5 = r.VmresumeCount == 1 && r.VmresumeSucceeded == 1;
    std::printf("  VMRESUME x1 succeeded: %s\n", v5 ? "PASS" : "FAIL"); pass = v5 && pass;
    bool v6 = r.SecondExitReasonBasic == 12 && r.FinalGuestRip == 0xD;
    std::printf("  Final exit HLT at RIP 0xD: %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;
    bool v7 = r.GuestRaxAfterResume == r.ExpectedLoadedValue && r.LoadedValueMatches == 1;
    std::printf("  RAX=%llX matches expected: %s\n", r.ExpectedLoadedValue, v7 ? "PASS" : "FAIL"); pass = v7 && pass;
    bool v8 = r.VmInstructionErrorAfterLaunch == 0 && r.VmInstructionErrorAfterResume == 0;
    std::printf("  VmInstructionError=0: %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;
    bool v9 = r.VmxoffSucceeded == 1 && r.Cr4Restored == r.Cr4Original;
    std::printf("  VMXOFF succeeded and CR4 restored: %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;
    bool v10 = r.FailureMask == 0;
    std::printf("  FailureMask=0: %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;

    CloseHandle(d);
    std::printf("\n=== 4.8M EPT MAP-ON-DEMAND RESUME %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
