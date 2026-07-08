#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <windows.h>

#include "../../driver/appexhyper/inc/appex_5a_vmxonoff.h"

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

static bool
CheckBlockedResult(const APPEX_5A_VMXONOFF_RESULT* r)
{
    bool pass = true;

    pass = pass && (r->VmxonAttempted == 0);
    pass = pass && (r->VmxonSucceeded == 0);
    pass = pass && (r->VmxoffAttempted == 0);
    pass = pass && (r->VmxoffSucceeded == 0);

    pass = pass && (r->VmlaunchAttempted == 0);
    pass = pass && (r->VmresumeAttempted == 0);
    pass = pass && (r->VmreadAttempted == 0);
    pass = pass && (r->VmcsConfigured == 0);

    pass = pass && (r->FinalAllow == 0);
    pass = pass && (r->FinalHardBlock == 1);

    return pass;
}

static bool
CheckEnabledResult(const APPEX_5A_VMXONOFF_RESULT* r)
{
    bool pass = true;

    pass = pass && (r->VmxonAttempted == 1);
    pass = pass && (r->VmxonSucceeded == 1);
    pass = pass && (r->VmxoffAttempted == 1);
    pass = pass && (r->VmxoffSucceeded == 1);

    pass = pass && (r->VmlaunchAttempted == 0);
    pass = pass && (r->VmresumeAttempted == 0);
    pass = pass && (r->VmreadAttempted == 0);
    pass = pass && (r->VmcsConfigured == 0);

    pass = pass && (r->CleanupAttempted == 1);
    pass = pass && (r->CleanupSucceeded == 1);

    pass = pass && (r->FinalAllow == 0);
    pass = pass && (r->FinalHardBlock == 1);

    return pass;
}

static bool
RunBlockedFirst()
{
    HANDLE h = OpenDevice();
    if (h == INVALID_HANDLE_VALUE) return false;

    APPEX_5A_VMXONOFF_INPUT input;
    memset(&input, 0, sizeof(input));
    input.Version = 1;
    input.Size = sizeof(input);
    input.RuntimeEnableOnce = 0;

    APPEX_5A_VMXONOFF_RESULT result;
    memset(&result, 0, sizeof(result));

    DWORD bytesReturned = 0;
    BOOL success = DeviceIoControl(h, IOCTL_APPEX_5A_VMXONOFF,
        &input, sizeof(input),
        &result, sizeof(result),
        &bytesReturned, NULL);

    if (!success) {
        std::printf("BLOCKED_FIRST: DeviceIoControl FAILED (code=%lu)\n", GetLastError());
        CloseHandle(h);
        return false;
    }

    bool pass = CheckBlockedResult(&result);

    std::printf("BLOCKED_FIRST: req=%u enabled=%u blocked=%u "
                "vmxon=%u/%u vmxoff=%u/%u "
                "vmlaunch=%u vmresume=%u vmread=%u vmcs=%u "
                "cleanup=%u/%u final=%u/%u err=%u/%u\n",
                result.RuntimeRequested, result.RuntimeEnabled, result.BlockedByGate,
                result.VmxonAttempted, result.VmxonSucceeded,
                result.VmxoffAttempted, result.VmxoffSucceeded,
                result.VmlaunchAttempted, result.VmresumeAttempted,
                result.VmreadAttempted, result.VmcsConfigured,
                result.CleanupAttempted, result.CleanupSucceeded,
                result.FinalAllow, result.FinalHardBlock,
                result.ErrorStage, result.ErrorCode);

    CloseHandle(h);
    std::printf("BLOCKED_FIRST: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

static bool
RunEnabledOnce()
{
    HANDLE h = OpenDevice();
    if (h == INVALID_HANDLE_VALUE) return false;

    APPEX_5A_VMXONOFF_INPUT input;
    memset(&input, 0, sizeof(input));
    input.Version = 1;
    input.Size = sizeof(input);
    input.RuntimeEnableOnce = 1;

    APPEX_5A_VMXONOFF_RESULT result;
    memset(&result, 0, sizeof(result));

    DWORD bytesReturned = 0;
    BOOL success = DeviceIoControl(h, IOCTL_APPEX_5A_VMXONOFF,
        &input, sizeof(input),
        &result, sizeof(result),
        &bytesReturned, NULL);

    if (!success) {
        std::printf("ENABLED_ONCE: DeviceIoControl FAILED (code=%lu)\n", GetLastError());
        CloseHandle(h);
        return false;
    }

    bool pass = CheckEnabledResult(&result);

    std::printf("ENABLED_ONCE: req=%u enabled=%u blocked=%u "
                "vmxon=%u/%u vmxoff=%u/%u "
                "vmlaunch=%u vmresume=%u vmread=%u vmcs=%u "
                "cleanup=%u/%u final=%u/%u err=%u/%u\n",
                result.RuntimeRequested, result.RuntimeEnabled, result.BlockedByGate,
                result.VmxonAttempted, result.VmxonSucceeded,
                result.VmxoffAttempted, result.VmxoffSucceeded,
                result.VmlaunchAttempted, result.VmresumeAttempted,
                result.VmreadAttempted, result.VmcsConfigured,
                result.CleanupAttempted, result.CleanupSucceeded,
                result.FinalAllow, result.FinalHardBlock,
                result.ErrorStage, result.ErrorCode);

    CloseHandle(h);
    std::printf("ENABLED_ONCE: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

static void
PrintUsage()
{
    std::printf("Usage: test_appex_5a_vmxonoff_runtime.exe [--blocked-first|--enabled-once|--full]\n");
    std::printf("  --blocked-first  : Test with RuntimeEnabled=0 (safe, no VMXON)\n");
    std::printf("  --enabled-once   : Test VMXON+VMXOFF once\n");
    std::printf("  --full           : Run blocked-first only (safe default)\n");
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
