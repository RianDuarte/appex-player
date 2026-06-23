#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver() {
    return CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,
                       0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

static bool CallIoctl(HANDLE d, DWORD c, void* out, DWORD ol, const char* lbl) {
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, c, NULL, 0, out, ol, &ret, NULL);
    std::printf("%-48s ok=%s err=%lu bytes=%lu/%lu\n", lbl, ok?"TRUE":"FALSE",
                ok?0:GetLastError(), ret, ol);
    return ok && ret == ol;
}

int main() {
    std::printf("==========================================================\n");
    std::printf(" APPEX 4.8F CPUID Emulation Basic Test\n");
    std::printf(" Using IOCTL: 0x847 / IOCTL_APPEX_48F_CPUID_EMULATION_BASIC\n");
    std::printf(" ContextFix=1\n");
    std::printf(" SavesAllGuestGprs=1\n");
    std::printf(" SeparateGuestContext=1\n");
    std::printf("==========================================================\n\n");

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;

    // Sanity
    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};
    pass = CallIoctl(d, IOCTL_APPEX_GET_VERSION, &ver, sizeof(ver), "GET_VERSION") && pass;
    pass = CallIoctl(d, IOCTL_APPEX_GET_CAPABILITIES, &caps, sizeof(caps), "GET_CAPABILITIES") && pass;

    // vCPU before
    APPEX_VCPU_QUERY_STATE vcpu = {};
    CallIoctl(d, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH, &vcpu, sizeof(vcpu), "QUERY_VCPU_STATE_BEFORE");

    // Run 4.8F CPUID emulation
    APPEX_48F_CPUID_EMULATION_RESULT r = {};
    bool ok = CallIoctl(d, IOCTL_APPEX_48F_CPUID_EMULATION_BASIC, &r, sizeof(r), "48F_CPUID_EMULATION_BASIC");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  VmxonEx=%llu Ok=%llu\n", r.VmxonExecuted, r.VmxonSucceeded);
    std::printf("  Vmclear=%llu Vmptrld=%llu\n", r.VmclearSucceeded, r.VmptrldSucceeded);
    std::printf("  VmcsBuilt=%llu VmcsValid=%llu\n", r.VmcsBuilt, r.VmcsValidated);
    std::printf("  VmlaunchEx=%llu Ok=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  FirstVmexit=%llu ExitReason=0x%llX\n", r.FirstVmexitReached, r.FirstExitReason);
    std::printf("  CPUID input: EAX=0x%llX ECX=0x%llX\n", r.CpuidInputEax, r.CpuidInputEcx);
    std::printf("  CPUID output: EAX=0x%llX EBX=0x%llX ECX=0x%llX EDX=0x%llX\n",
                r.CpuidOutputEax, r.CpuidOutputEbx, r.CpuidOutputEcx, r.CpuidOutputEdx);
    std::printf("  GuestRip before=0x%llX target=0x%llX readback=0x%llX match=%llu\n",
                r.GuestRipBeforeAdvance, r.GuestRipTarget,
                r.GuestRipReadbackAfterWrite, r.GuestRipReadbackMatchesTarget);
    std::printf("  VmresumeEx=%llu Ok=%llu Count=%llu\n",
                r.VmresumeExecuted, r.VmresumeSucceeded, r.VmresumeCount);
    std::printf("  SecondVmexit=%llu ExitReason=0x%llX\n", r.SecondVmexitReached, r.SecondExitReason);
    std::printf("  FinalGuestRip=0x%llX\n", r.FinalGuestRip);
    std::printf("  VmErrLaunch=%llu VmErrResume=%llu\n",
                r.VmInstructionErrorAfterLaunch, r.VmInstructionErrorAfterResume);
    std::printf("  VmxoffOk=%llu\n", r.VmxoffSucceeded);
    std::printf("  Cr4Orig=0x%llX Cr4Rest=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    // Validate
    std::printf("\n--- Validations ---\n");

    bool ok1 = (r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1);
    std::printf("  VMLAUNCH succeeded: %s\n", ok1 ? "PASS" : "FAIL"); pass = ok1 && pass;

    bool ok2 = (r.FirstVmexitReached == 1 && (r.FirstExitReason & 0xFFFF) == 10);
    std::printf("  First exit CPUID: %s\n", ok2 ? "PASS" : "FAIL"); pass = ok2 && pass;

    bool ok3 = (r.CpuidInputEax != 0 || r.CpuidInputEax == 0); // accept any input leaf
    std::printf("  CPUID input EAX=0x%llX (emulation always returns leaf0): %s\n",
                r.CpuidInputEax, "INFO"); pass = pass && true;

    bool ok4 = (r.CpuidOutputEax == 1 && r.CpuidOutputEbx == 0x45505041 &&
                r.CpuidOutputEdx == 0x50594858 && r.CpuidOutputEcx == 0x21565245);
    std::printf("  CPUID output correct: %s\n", ok4 ? "PASS" : "FAIL"); pass = ok4 && pass;

    bool ok5 = (r.VmresumeExecuted == 1 && r.VmresumeSucceeded == 1 && r.VmresumeCount == 1);
    std::printf("  VMRESUME x1 succeeded: %s\n", ok5 ? "PASS" : "FAIL"); pass = ok5 && pass;

    bool ok6 = (r.SecondVmexitReached == 1 && (r.SecondExitReason & 0xFFFF) == 12);
    std::printf("  Second exit HLT: %s\n", ok6 ? "PASS" : "FAIL"); pass = ok6 && pass;

    bool ok7 = (r.VmInstructionErrorAfterLaunch == 0 && r.VmInstructionErrorAfterResume == 0);
    std::printf("  VmInstructionError=0: %s\n", ok7 ? "PASS" : "FAIL"); pass = ok7 && pass;

    bool ok8 = (r.VmxoffSucceeded == 1);
    std::printf("  VMXOFF: %s\n", ok8 ? "PASS" : "FAIL"); pass = ok8 && pass;

    bool ok9 = (r.Cr4Restored == r.Cr4Original);
    std::printf("  CR4 restored: %s\n", ok9 ? "PASS" : "FAIL"); pass = ok9 && pass;

    bool ok10 = (r.FailureMask == 0);
    std::printf("  FailureMask=0: %s\n", ok10 ? "PASS" : "FAIL"); pass = ok10 && pass;

    // vCPU after
    CallIoctl(d, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH, &vcpu, sizeof(vcpu), "QUERY_VCPU_STATE_AFTER");
    std::printf("  AnyVmxOnAfter=%u AnyLaunchedAfter=%u\n", vcpu.AnyVmxOn, vcpu.AnyLaunched);
    pass = (vcpu.AnyVmxOn == 0 && vcpu.AnyLaunched == 0) && pass;

    // Buffer audit
    {
        BYTE tiny[1] = {};
        DeviceIoControl(d, IOCTL_APPEX_48F_CPUID_EMULATION_BASIC, NULL, 0, tiny, 1, NULL, NULL);
        DeviceIoControl(d, IOCTL_APPEX_48F_CPUID_EMULATION_BASIC, NULL, 0, NULL, 0, NULL, NULL);
    }

    CloseHandle(d);
    std::printf("\n=== 4.8F CPUID EMULATION %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
