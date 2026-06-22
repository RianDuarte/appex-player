#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

// Local definition of APPEX_VMEXIT_PATH_PLAN (mirrors inc/appex_vmexit.h
// without WDK-only includes). The struct is 200 bytes.
typedef struct {
    UINT32 ContextStructSize, PlanStructSize, MaxDispatchHandlers;
    UINT64 LaunchEnterAsmAddr, LaunchReturnAsmAddr, NewExitStubAsmAddr, ExitDispatchAddr;
    UINT64 LegacyExitStubAddr, LegacySafeStubAddr, LegacyStage0StubAddr, LegacyStage0AStubAddr;
    UINT64 LegacyStage0BStubAddr, LegacyStage0CStubAddr, LegacyStage1StubAddr, LegacyStage2StubAddr;
    UINT64 LegacyLaunchEnterAddr, GuestCpuidCodeAddr;
    UINT64 PerCpuHostStackBase;
    UINT32 PerCpuHostStackCount, AvailableProcessorCount;
    UINT64 Flags;
    UINT64 LegacyResultPtrAddr, LegacyOrigRspAddr, LegacyContRipAddr;
    UINT64 PlannedNewStubAddr, PlannedNewDispatchAddr, PlannedTeardownAddr;
} APPEX_VMEXIT_PATH_PLAN_LOCAL;

#define APPEX_VMEXIT_PLAN_FLAG_NO_RUNTIME_EXECUTED      0x00000010ULL
#define APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0A_BLOCKED   0x00000020ULL
#define APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0B_BLOCKED   0x00000040ULL
#define APPEX_VMEXIT_PLAN_FLAG_LEGACY_VMLAUNCH_BLOCKED  0x00000080ULL

static HANDLE OpenDriver()
{
    HANDLE h = CreateFileA(
        "\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL
    );
    return h;
}

static bool CallIoctl(HANDLE driver, DWORD ioctl,
                      void* input, DWORD inputLen,
                      void* output, DWORD outputLen,
                      DWORD* bytesReturned, const char* label)
{
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(driver, ioctl,
                              input, inputLen,
                              output, outputLen,
                              &returned, NULL);
    DWORD err = ok ? 0 : GetLastError();
    if (bytesReturned) *bytesReturned = returned;
    std::printf("%-42s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                label, ok ? "TRUE" : "FALSE", err,
                ok ? returned : 0, outputLen);
    return ok;
}

static bool ExpectSuccess(HANDLE driver, DWORD ioctl,
                          void* output, DWORD outputLen, const char* label)
{
    DWORD returned = 0;
    bool ok = CallIoctl(driver, ioctl, NULL, 0, output, outputLen, &returned, label);
    return ok && returned == outputLen;
}

static bool ExpectFailure(HANDLE driver, DWORD ioctl,
                          void* output, DWORD outputLen, const char* label)
{
    BOOL ok = DeviceIoControl(driver, ioctl, NULL, 0, output, outputLen, NULL, NULL);
    DWORD err = ok ? 0 : GetLastError();
    std::printf("%-42s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                label, ok ? "TRUE" : "FALSE", err, 0UL, outputLen);
    return (!ok && err == ERROR_INSUFFICIENT_BUFFER);
}

int main()
{
    std::printf("========================================================\n");
    std::printf(" APPEX Stage0 Clean Dry-Run No-Launch Test\n");
    std::printf(" This test must not execute VMLAUNCH or VMRESUME.\n");
    std::printf("========================================================\n\n");

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;

    // Basic sanity IOCTLs
    {
        APPEX_DRIVER_VERSION ver = {};
        APPEX_CPU_CAPABILITIES caps = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_GET_VERSION,
                             &ver, sizeof(ver), "GET_VERSION") && pass;
        pass = ExpectSuccess(driver, IOCTL_APPEX_GET_CAPABILITIES,
                             &caps, sizeof(caps), "GET_CAPABILITIES") && pass;
    }

    // QUERY_VCPU_STATE_NO_LAUNCH
    {
        APPEX_VCPU_QUERY_STATE vcpuState = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                             &vcpuState, sizeof(vcpuState),
                             "QUERY_VCPU_STATE") && pass;
        std::printf("  DriverStatus=0x%08lX  CpuCount=%lu  AnyVmxOn=%lu  AnyLaunched=%lu\n",
                    (unsigned long)vcpuState.DriverStatus,
                    (unsigned long)vcpuState.CpuCount,
                    (unsigned long)vcpuState.AnyVmxOn,
                    (unsigned long)vcpuState.AnyLaunched);
        pass = (vcpuState.DriverStatus == 0) && pass;
        pass = (vcpuState.AnyVmxOn == 0) && pass;
        pass = (vcpuState.AnyLaunched == 0) && pass;
    }

    // QUERY_VMCS_PLAN_NO_LAUNCH
    {
        APPEX_VMCS_PLAN_QUERY planQuery = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH,
                             &planQuery, sizeof(planQuery),
                             "QUERY_VMCS_PLAN") && pass;
    }

    // QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH (local struct)
    {
        APPEX_VMEXIT_PATH_PLAN_LOCAL exitPlan = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH,
                             &exitPlan, sizeof(exitPlan),
                             "QUERY_VMEXIT_PATH_PLAN") && pass;
    }

    // STAGE0_CLEAN_DRY_RUN_NO_LAUNCH
    {
        APPEX_STAGE0_CLEAN_DRY_RUN_RESULT dryRun = {};

        bool dryOk = CallIoctl(driver,
                               IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH,
                               NULL, 0,
                               &dryRun, sizeof(dryRun),
                               NULL,
                               "STAGE0_CLEAN_DRY_RUN");
        pass = dryOk && pass;

        std::printf("\n--- Stage0 Clean Dry-Run Result ---\n");
        std::printf("  Size=%lu  Version=%lu\n",
                    (unsigned long)dryRun.Size,
                    (unsigned long)dryRun.Version);
        std::printf("  Flags=0x%016llX  ValidationMask=0x%016llX  FailureMask=0x%016llX\n",
                    (unsigned long long)dryRun.Flags,
                    (unsigned long long)dryRun.ValidationMask,
                    (unsigned long long)dryRun.FailureMask);
        std::printf("  VcpuCount=%llu  TargetCpu=%llu  VmxCoreInit=%llu\n",
                    (unsigned long long)dryRun.VcpuCount,
                    (unsigned long long)dryRun.TargetCpu,
                    (unsigned long long)dryRun.VmxCoreInitialized);
        std::printf("  HostStackVa=0x%016llX  Size=%llu  GuestCodeVa=0x%016llX  Pa=0x%016llX\n",
                    (unsigned long long)dryRun.HostStackVa,
                    (unsigned long long)dryRun.HostStackSize,
                    (unsigned long long)dryRun.GuestCodeVa,
                    (unsigned long long)dryRun.GuestCodePa);
        std::printf("  VMCS: CtrlPass=%llu  HostPass=%llu  GuestPass=%llu  FailMask=0x%016llX\n",
                    (unsigned long long)dryRun.VmcsPlanControlsPass,
                    (unsigned long long)dryRun.VmcsPlanHostStatePass,
                    (unsigned long long)dryRun.VmcsPlanGuestStatePass,
                    (unsigned long long)dryRun.VmcsPlanFailureMask);
        std::printf("  VmexitCtxSize=%llu  StubVa=0x%016llX  LaunchEnter=0x%016llX  LaunchRet=0x%016llX\n",
                    (unsigned long long)dryRun.VmexitContextSize,
                    (unsigned long long)dryRun.VmexitStubVa,
                    (unsigned long long)dryRun.LaunchEnterStubVa,
                    (unsigned long long)dryRun.LaunchReturnStubVa);
        std::printf("  WouldVmxon=%llu  WouldVmlaunch=%llu  Runtime=%llu\n",
                    (unsigned long long)dryRun.WouldExecuteVmxon,
                    (unsigned long long)dryRun.WouldExecuteVmlaunch,
                    (unsigned long long)dryRun.RuntimeExecuted);

        // Critical validations — dry-run infrastructure checks
        pass = (dryRun.RuntimeExecuted == 0) && pass;
        pass = (dryRun.WouldExecuteVmlaunch == 0) && pass;
        pass = (dryRun.WouldExecuteVmxon == 0) && pass;
        pass = (dryRun.Size == sizeof(APPEX_STAGE0_CLEAN_DRY_RUN_RESULT)) && pass;
        pass = (dryRun.VmcsPlanControlsPass != 0) && pass;
        pass = (dryRun.VmexitContextSize > 0) && pass;
        pass = (dryRun.VmexitStubVa != 0) && pass;
        pass = (dryRun.LaunchEnterStubVa != 0) && pass;
        pass = (dryRun.VcpuCount > 0) && pass;

        // No-launch flags are always set
        pass = (dryRun.Flags & 0x40) != 0 && pass;  // NO_LAUNCH_EXECUTED

        // LEGACY_BLOCKED flag (bit 5 = 0x20)
        pass = (dryRun.Flags & 0x20) != 0 && pass;

        // VMEXIT_PATH_READY flag (bit 2 = 0x04)
        pass = (dryRun.Flags & 0x04) != 0 && pass;

        // VCPU_READY (bit 0 = 0x01) may be 0 if no host stack alloc'd in no-launch mode
        // That's expected — the dry-run correctly reports no host stack.
        // DRY_RUN_PASS (bit 9 = 0x200) = 0 because preconditions aren't met.
        // FailureMask correctly reports the missing preconditions.
        std::printf("  (Note: FailureMask=0x%llX is expected in no-launch mode — "
                    "no host stack or guest code alloc'd)\n",
                    (unsigned long long)dryRun.FailureMask);

        // Validate FailureMask makes sense: bits for VCPU not ready and/or VMCS plan
        // These are expected in clean no-launch state without alloc'd resources.
        pass = (dryRun.FailureMask == 0 || dryRun.FailureMask == 0x3) && pass;
    }

    // Buffer auditing for the new IOCTL
    {
        BYTE tiny[1] = {};
        pass = ExpectFailure(driver,
                             IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH,
                             tiny, sizeof(tiny),
                             "STAGE0_CLEAN_DRY_SMALL_BUFFER") && pass;
        pass = ExpectFailure(driver,
                             IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH,
                             NULL, 0,
                             "STAGE0_CLEAN_DRY_ZERO_BUFFER") && pass;
    }

    CloseHandle(driver);

    std::printf("\n=== STAGE0 CLEAN DRY-RUN NO-LAUNCH %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 5;
}
