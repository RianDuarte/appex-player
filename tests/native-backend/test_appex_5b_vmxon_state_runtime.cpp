#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <windows.h>

#include "../../driver/appexhyper/inc/appex_5b_vmxon_state.h"

static const char* g_DevicePath = "\\\\.\\AppexHyper";

static HANDLE OpenDevice()
{
    HANDLE h = CreateFileA(g_DevicePath, GENERIC_READ | GENERIC_WRITE,
                           0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        std::printf("ERROR: Cannot open device (code=%lu)\n", GetLastError());
    }
    return h;
}

static void
PrintResult(const char* label, const APPEX_5B_VMXON_STATE_RESULT* r)
{
    std::printf("%s: req=%u en=%u blk=%u "
                "cyc=%u/%u/%u "
                "vmxon=%u/%u vmxoff=%u/%u "
                "vml=%u vmr=%u vmptr=%u vmclr=%u vmrd=%u "
                "vmcsa=%u vmcs=%u "
                "cpuidB=%u cpuidA=%u vmxBit=%u hypBit=%u "
                "fcR=%u fcL=%u fcVmx=%u "
                "vbR=%u vbRev=%08x vbMem=%u vbMemV=%u "
                "cln=%u/%u fin=%u/%u err=%u/%u\n",
                label,
                r->RuntimeRequested, r->RuntimeEnabled, r->BlockedByGate,
                r->CyclesRequested, r->CyclesAttempted, r->CyclesSucceeded,
                r->VmxonAttempted, r->VmxonSucceeded,
                r->VmxoffAttempted, r->VmxoffSucceeded,
                r->VmlaunchAttempted, r->VmresumeAttempted,
                r->VmptrldAttempted, r->VmclearAttempted, r->VmreadAttempted,
                r->VmcsAllocated, r->VmcsConfigured,
                r->CpuidBeforeChecked, r->CpuidAfterChecked,
                r->VmxCpuidBitPresent, r->HypervisorBitUnexpected,
                r->FeatureControlRead, r->FeatureControlLocked,
                r->FeatureControlVmxOutsideSmx,
                r->VmxBasicRead, r->VmxBasicRevisionId,
                r->VmxBasicMemoryType, r->VmxBasicMemoryTypeValid,
                r->CleanupAttempted, r->CleanupSucceeded,
                r->FinalAllow, r->FinalHardBlock,
                r->ErrorStage, r->ErrorCode);
}

static bool
CheckBlockedResult(const APPEX_5B_VMXON_STATE_RESULT* r)
{
    return r->VmxonAttempted == 0 && r->VmxonSucceeded == 0 &&
           r->VmxoffAttempted == 0 && r->VmxoffSucceeded == 0 &&
           r->VmlaunchAttempted == 0 && r->VmresumeAttempted == 0 &&
           r->VmptrldAttempted == 0 && r->VmclearAttempted == 0 &&
           r->VmreadAttempted == 0 &&
           r->VmcsAllocated == 0 && r->VmcsConfigured == 0 &&
           r->FinalAllow == 0 && r->FinalHardBlock == 1;
}

static bool
CheckEnabledResult(const APPEX_5B_VMXON_STATE_RESULT* r)
{
    bool pass = true;

    pass = pass && (r->CyclesAttempted == 1);
    pass = pass && (r->CyclesSucceeded == 1);

    pass = pass && (r->VmxonAttempted == 1);
    pass = pass && (r->VmxonSucceeded == 1);
    pass = pass && (r->VmxoffAttempted == 1);
    pass = pass && (r->VmxoffSucceeded == 1);

    pass = pass && (r->VmlaunchAttempted == 0);
    pass = pass && (r->VmresumeAttempted == 0);
    pass = pass && (r->VmptrldAttempted == 0);
    pass = pass && (r->VmclearAttempted == 0);
    pass = pass && (r->VmreadAttempted == 0);
    pass = pass && (r->VmcsAllocated == 0);
    pass = pass && (r->VmcsConfigured == 0);

    pass = pass && (r->CpuidBeforeChecked == 1);
    pass = pass && (r->CpuidAfterChecked == 1);
    pass = pass && (r->VmxCpuidBitPresent == 1);
    pass = pass && (r->HypervisorBitUnexpected == 0);

    pass = pass && (r->FeatureControlRead == 1);
    pass = pass && (r->FeatureControlLocked == 1);
    pass = pass && (r->FeatureControlVmxOutsideSmx == 1);

    pass = pass && (r->VmxBasicRead == 1);
    pass = pass && (r->VmxBasicRevisionId != 0);
    pass = pass && (r->VmxBasicMemoryTypeValid == 1);

    pass = pass && (r->CleanupAttempted == 1);
    pass = pass && (r->CleanupSucceeded == 1);

    pass = pass && (r->FinalAllow == 0);
    pass = pass && (r->FinalHardBlock == 1);

    pass = pass && (r->ErrorStage == 0);

    return pass;
}

static bool
RunBlockedFirst()
{
    HANDLE h = OpenDevice();
    if (h == INVALID_HANDLE_VALUE) return false;

    APPEX_5B_VMXON_STATE_INPUT input;
    memset(&input, 0, sizeof(input));
    input.Version = 1;
    input.Size = sizeof(input);
    input.RuntimeEnableOnce = 0;

    APPEX_5B_VMXON_STATE_RESULT result;
    memset(&result, 0, sizeof(result));
    DWORD bytesReturned = 0;

    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_5B_VMXON_STATE,
        &input, sizeof(input),
        &result, sizeof(result),
        &bytesReturned, NULL);
    CloseHandle(h);

    if (!ok) {
        std::printf("BLOCKED_FIRST: DeviceIoControl FAILED (code=%lu)\n", GetLastError());
        return false;
    }

    bool pass = CheckBlockedResult(&result);
    PrintResult("BLOCKED_FIRST", &result);
    std::printf("BLOCKED_FIRST: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

static bool
RunEnabledOnce()
{
    HANDLE h = OpenDevice();
    if (h == INVALID_HANDLE_VALUE) return false;

    APPEX_5B_VMXON_STATE_INPUT input;
    memset(&input, 0, sizeof(input));
    input.Version = 1;
    input.Size = sizeof(input);
    input.RuntimeEnableOnce = 1;
    input.RequestedCycles = 1;

    APPEX_5B_VMXON_STATE_RESULT result;
    memset(&result, 0, sizeof(result));
    DWORD bytesReturned = 0;

    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_5B_VMXON_STATE,
        &input, sizeof(input),
        &result, sizeof(result),
        &bytesReturned, NULL);
    CloseHandle(h);

    if (!ok) {
        std::printf("ENABLED_ONCE: DeviceIoControl FAILED (code=%lu)\n", GetLastError());
        return false;
    }

    bool pass = CheckEnabledResult(&result);
    PrintResult("ENABLED_ONCE", &result);
    std::printf("ENABLED_ONCE: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

static void
PrintUsage()
{
    std::printf("Usage: test_appex_5b_vmxon_state_runtime.exe [--blocked-first|--enabled-once|--full]\n");
    std::printf("  --blocked-first  : Safe test, no VMXON\n");
    std::printf("  --enabled-once   : VMXON+state validation+VMXOFF\n");
    std::printf("  --full           : Runs blocked-first only\n");
}

int
main(int argc, char** argv)
{
    const char* mode = (argc >= 2) ? argv[1] : "--full";
    bool pass = false;

    if (std::strcmp(mode, "--blocked-first") == 0) {
        pass = RunBlockedFirst();
    } else if (std::strcmp(mode, "--enabled-once") == 0) {
        pass = RunEnabledOnce();
    } else if (std::strcmp(mode, "--full") == 0) {
        pass = RunBlockedFirst();
    } else {
        PrintUsage();
        return 1;
    }

    std::printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
