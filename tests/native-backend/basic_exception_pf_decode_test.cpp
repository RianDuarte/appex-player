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
    DWORD ioctl = IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8P Basic Exception Page Fault Decode Test\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE\n", functionCode);
    std::printf(" GuestCodeBytes: 48 B8 00 70 00 00 00 00 00 00 48 8B 00 F4\n");
    std::printf(" Guest: mov rax, 0x7000 -> mov rax, [rax] -> hlt\n");
    std::printf(" Expected flow: guest #PF vector 14 -> exception/NMI VMEXIT -> controlled stop\n");
    std::printf(" Max VMLAUNCH=1 Max VMRESUME=0\n");
    std::printf("============================================================\n\n");

    if (functionCode != 0x855 || ((IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT >> 2) & 0xFFF) == 0x855) {
        std::printf("FAIL: unexpected IOCTL encoding 0x%lX (expected 0x855)\n", functionCode);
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

    APPEX_48P_BASIC_EXCEPTION_PF_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48P_BASIC_EXCEPTION_PF_DECODE");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);
    std::printf("  FirstExitReason=0x%llX Basic=%llu ExitQualification=0x%llX\n",
                r.FirstExitReason, r.FirstExitReasonBasic, r.ExitQualification);
    std::printf("  VmExitIntrInfo=0x%llX valid=%llu vector=%llu type=%llu deliverErr=%llu\n",
                r.VmExitIntrInfo, r.IntrInfoValid, r.IntrInfoVector,
                r.IntrInfoType, r.IntrInfoDeliverErrorCode);
    std::printf("  VmExitIntrErrorCode=0x%llX valid=%llu PageFaultErrorCode=0x%llX\n",
                r.VmExitIntrErrorCode, r.VmExitIntrErrorCodeValid, r.PageFaultErrorCode);
    std::printf("  IsPageFault=%llu GuestRip=0x%llX\n", r.IsPageFault, r.GuestRip);
    std::printf("  GuestLinearExpected=0x%llX GuestLinear=0x%llX captured=%llu\n",
                r.GuestLinearAddressExpected, r.GuestLinearAddress, r.GuestLinearAddressCaptured);
    std::printf("  GuestCr2Value=0x%llX captured=%llu\n", r.GuestCr2Value, r.GuestCr2Captured);
    std::printf("  IdtVectoringInfo=0x%llX valid=%llu\n", r.IdtVectoringInfo, r.IdtVectoringValid);
    std::printf("  ExpectedException=%llu ControlledStop=%llu\n", r.ExpectedException, r.ControlledStop);
    std::printf("  VmErrLaunch=%llu\n", r.VmInstructionErrorAfterLaunch);
    std::printf("  VmxoffExecuted=%llu VmxoffSucceeded=%llu\n", r.VmxoffExecuted, r.VmxoffSucceeded);
    std::printf("  Cr4Original=0x%llX Cr4Restored=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    std::printf("\n--- Validations ---\n");
    bool v1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
    std::printf("  VMLAUNCH succeeded: %s\n", v1 ? "PASS" : "FAIL"); pass = v1 && pass;
    bool v2 = r.ExitCount == 1;
    std::printf("  ExitCount=1: %s\n", v2 ? "PASS" : "FAIL"); pass = v2 && pass;
    bool v3 = r.VmresumeCount == 0;
    std::printf("  VMRESUME=0 after exception: %s\n", v3 ? "PASS" : "FAIL"); pass = v3 && pass;
    bool v4 = r.FirstExitReasonBasic == 0;
    std::printf("  First exit exception/NMI: %s\n", v4 ? "PASS" : "FAIL"); pass = v4 && pass;
    bool v5 = r.IntrInfoValid == 1 && r.IntrInfoVector == 14;
    std::printf("  IntrInfo valid vector=14: %s\n", v5 ? "PASS" : "FAIL"); pass = v5 && pass;
    bool v6 = r.IntrInfoType == 3 && r.IsPageFault == 1;
    std::printf("  IntrInfo type=hardware exception and IsPageFault=1: %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;
    bool v7 = r.VmExitIntrErrorCodeValid == 1 && r.PageFaultErrorCode == 0;
    std::printf("  Page-fault error code captured and equals 0: %s\n", v7 ? "PASS" : "FAIL"); pass = v7 && pass;
    bool v8 = r.GuestRip == 0xA;
    std::printf("  GuestRip=0xA faulting mov rax,[rax]: %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;
    bool v9 = r.GuestLinearAddressExpected == 0x7000 &&
              r.GuestLinearAddressCaptured == 1 &&
              r.GuestLinearAddress == 0x7000;
    std::printf("  Fault linear address=0x7000: %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;
    bool v10 = r.GuestCr2Captured == 0 || r.GuestCr2Value == 0x7000;
    std::printf("  CR2 optional capture valid if present: %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;
    bool v11 = r.ExpectedException == 1 && r.ControlledStop == 1;
    std::printf("  Expected exception + controlled stop: %s\n", v11 ? "PASS" : "FAIL"); pass = v11 && pass;
    bool v12 = r.VmxoffSucceeded == 1 && r.Cr4Restored == r.Cr4Original;
    std::printf("  VMXOFF succeeded and CR4 restored: %s\n", v12 ? "PASS" : "FAIL"); pass = v12 && pass;
    bool v13 = r.FailureMask == 0;
    std::printf("  FailureMask=0: %s\n", v13 ? "PASS" : "FAIL"); pass = v13 && pass;
    bool v14 = (r.Flags & APPEX_48P_FLAG_FINAL_PASS) != 0;
    std::printf("  FLAG_FINAL_PASS set: %s\n", v14 ? "PASS" : "FAIL"); pass = v14 && pass;

    CloseHandle(d);
    std::printf("\n=== 4.8P BASIC EXCEPTION PF DECODE %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
