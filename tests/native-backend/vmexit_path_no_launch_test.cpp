#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

// Local definition of APPEX_VMEXIT_CONTEXT and APPEX_VMEXIT_PATH_PLAN
// (mirrors inc/appex_vmexit.h without WDK-only includes)
#define APPEX_VMEXIT_CONTEXT_SIZE 272
typedef struct _APPEX_VMEXIT_CONTEXT {
    UINT64 Rax, Rbx, Rcx, Rdx, Rsi, Rdi, Rbp;
    UINT64 R8, R9, R10, R11, R12, R13, R14, R15;
    UINT64 ExitReason, ExitQualification, GuestRip, GuestRsp, GuestRflags, InstructionLength;
    UINT64 HostRspBeforeLaunch, HostRspAfterExit, ReturnStatus, CpuIndex;
} APPEX_VMEXIT_CONTEXT;

typedef struct _APPEX_VMEXIT_PATH_PLAN {
    UINT32  ContextStructSize;
    UINT32  PlanStructSize;
    UINT32  MaxDispatchHandlers;
    UINT64  LaunchEnterAsmAddr;
    UINT64  LaunchReturnAsmAddr;
    UINT64  NewExitStubAsmAddr;
    UINT64  ExitDispatchAddr;
    UINT64  LegacyExitStubAddr;
    UINT64  LegacySafeStubAddr;
    UINT64  LegacyStage0StubAddr;
    UINT64  LegacyStage0AStubAddr;
    UINT64  LegacyStage0BStubAddr;
    UINT64  LegacyStage0CStubAddr;
    UINT64  LegacyStage1StubAddr;
    UINT64  LegacyStage2StubAddr;
    UINT64  LegacyLaunchEnterAddr;
    UINT64  GuestCpuidCodeAddr;
    UINT64  PerCpuHostStackBase;
    UINT32  PerCpuHostStackCount;
    UINT32  AvailableProcessorCount;
    UINT64  Flags;
    UINT64  LegacyResultPtrAddr;
    UINT64  LegacyOrigRspAddr;
    UINT64  LegacyContRipAddr;
    UINT64  PlannedNewStubAddr;
    UINT64  PlannedNewDispatchAddr;
    UINT64  PlannedTeardownAddr;
} APPEX_VMEXIT_PATH_PLAN;

// VM-exit path plan flags (from inc/appex_vmexit.h)
#define APPEX_VMEXIT_PLAN_FLAG_NEW_EXIT_PATH_PREPARED   0x00000001ULL
#define APPEX_VMEXIT_PLAN_FLAG_USES_PER_CPU_VCPU_STATE  0x00000002ULL
#define APPEX_VMEXIT_PLAN_FLAG_USES_VMCS_PLAN           0x00000004ULL
#define APPEX_VMEXIT_PLAN_FLAG_USES_GLOBAL_BREADCRUMB   0x00000008ULL
#define APPEX_VMEXIT_PLAN_FLAG_NO_RUNTIME_EXECUTED      0x00000010ULL
#define APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0A_BLOCKED   0x00000020ULL
#define APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0B_BLOCKED   0x00000040ULL
#define APPEX_VMEXIT_PLAN_FLAG_LEGACY_VMLAUNCH_BLOCKED  0x00000080ULL
#define APPEX_VMEXIT_PLAN_FLAG_HAS_PER_CPU_HOST_STACK   0x00000100ULL
#define APPEX_VMEXIT_PLAN_FLAG_HAS_GUEST_CODE_REGION    0x00000200ULL
#define APPEX_VMEXIT_PLAN_FLAG_NEW_STUB_NEEDED          0x00000400ULL
#define APPEX_VMEXIT_PLAN_FLAG_NEW_DISPATCH_NEEDED      0x00000800ULL
#define APPEX_VMEXIT_PLAN_FLAG_NEW_TEARDOWN_NEEDED      0x00001000ULL

static HANDLE OpenDriver()
{
    HANDLE h = CreateFileA(
        "\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );
    return h;
}

static bool CallIoctl(HANDLE driver,
                      DWORD ioctl,
                      void* input,
                      DWORD inputLen,
                      void* output,
                      DWORD outputLen,
                      DWORD* bytesReturned,
                      const char* label)
{
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(driver, ioctl,
                              input, inputLen,
                              output, outputLen,
                              &returned, NULL);
    DWORD err = ok ? 0 : GetLastError();
    if (bytesReturned) *bytesReturned = returned;
    std::printf("%-35s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                label,
                ok ? "TRUE" : "FALSE",
                err,
                ok ? returned : 0,
                outputLen);
    return ok;
}

static bool ExpectSuccess(HANDLE driver,
                          DWORD ioctl,
                          void* output,
                          DWORD outputLen,
                          const char* label)
{
    DWORD returned = 0;
    bool ok = CallIoctl(driver, ioctl, NULL, 0, output, outputLen, &returned, label);
    return ok && returned == outputLen;
}

static bool ExpectFailure(HANDLE driver,
                          DWORD ioctl,
                          void* output,
                          DWORD outputLen,
                          const char* label)
{
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(driver, ioctl,
                              NULL, 0,
                              output, outputLen,
                              &returned, NULL);
    DWORD err = ok ? 0 : GetLastError();
    std::printf("%-35s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                label,
                ok ? "TRUE" : "FALSE",
                err,
                ok ? returned : 0,
                outputLen);
    // Must fail with ERROR_INSUFFICIENT_BUFFER (122)
    return (!ok && err == ERROR_INSUFFICIENT_BUFFER);
}

int main()
{
    std::printf("====================================================\n");
    std::printf(" APPEX VM-exit path plan no-launch test\n");
    std::printf(" This test must not execute VMLAUNCH or VMRESUME.\n");
    std::printf("====================================================\n\n");

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;

    // Basic sanity IOCTLs
    {
        APPEX_DRIVER_VERSION ver = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_GET_VERSION,
                             &ver, sizeof(ver), "GET_VERSION") && pass;
    }
    {
        APPEX_CPU_CAPABILITIES caps = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_GET_CAPABILITIES,
                             &caps, sizeof(caps), "GET_CAPABILITIES") && pass;
    }
    {
        APPEX_PING_INPUT pingIn;
        APPEX_PING_OUTPUT pingOut;
        RtlZeroMemory(&pingIn, sizeof(pingIn));
        RtlZeroMemory(&pingOut, sizeof(pingOut));
        pingIn.Magic = 0x41505045;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(driver, IOCTL_APPEX_PING,
                                  &pingIn, sizeof(pingIn),
                                  &pingOut, sizeof(pingOut),
                                  &returned, NULL);
        std::printf("%-35s ok=%s err=%lu bytes=%lu\n",
                    "PING", ok ? "TRUE" : "FALSE",
                    ok ? 0 : GetLastError(), returned);
        pass = ok && pass;
    }

    // QUERY_VCPU_STATE_NO_LAUNCH
    {
        APPEX_VCPU_QUERY_STATE vcpuState = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                             &vcpuState, sizeof(vcpuState),
                             "QUERY_VCPU_STATE") && pass;
        std::printf("  DriverStatus=0x%08lX\n", (unsigned long)vcpuState.DriverStatus);
        std::printf("  CpuCount=%lu\n", (unsigned long)vcpuState.CpuCount);
        std::printf("  AnyVmxOn=%lu\n", (unsigned long)vcpuState.AnyVmxOn);
        std::printf("  AnyLaunched=%lu\n", (unsigned long)vcpuState.AnyLaunched);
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
        pass = (planQuery.DriverStatus == 0) && pass;
    }

    // QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH
    DWORD expectedPlanSize = 0;
    APPEX_VMEXIT_PATH_PLAN exitPlan = {};
    {
        // Use the raw struct size from what the header defines.
        // The driver returns sizeof(APPEX_VMEXIT_PATH_PLAN).
        expectedPlanSize = sizeof(APPEX_VMEXIT_PATH_PLAN);

        bool planOk = CallIoctl(driver,
                                IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH,
                                NULL, 0,
                                &exitPlan, sizeof(exitPlan),
                                NULL,
                                "QUERY_VMEXIT_PATH_PLAN");
        pass = planOk && pass;

        std::printf("\n--- VM-exit path plan ---\n");
        std::printf("ContextStructSize=%lu\n",
                    (unsigned long)exitPlan.ContextStructSize);
        std::printf("PlanStructSize=%lu\n",
                    (unsigned long)exitPlan.PlanStructSize);
        std::printf("Flags=0x%016llX\n",
                    (unsigned long long)exitPlan.Flags);

        // Validate plan
        pass = (exitPlan.ContextStructSize == sizeof(APPEX_VMEXIT_CONTEXT)) && pass;

        // Legacy stub addresses must be non-zero
        pass = (exitPlan.LegacyExitStubAddr != 0) && pass;
        pass = (exitPlan.LegacyLaunchEnterAddr != 0) && pass;
        pass = (exitPlan.GuestCpuidCodeAddr != 0) && pass;

        // New path stubs must be 0 (not yet written in this phase)
        pass = (exitPlan.LaunchEnterAsmAddr == 0) && pass;
        pass = (exitPlan.NewExitStubAsmAddr == 0) && pass;
        pass = (exitPlan.LaunchReturnAsmAddr == 0) && pass;
        pass = (exitPlan.ExitDispatchAddr == 0) && pass;

        // Validate flags
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_NO_RUNTIME_EXECUTED) != 0 && pass;
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_USES_PER_CPU_VCPU_STATE) != 0 && pass;
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_USES_VMCS_PLAN) != 0 && pass;
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0A_BLOCKED) != 0 && pass;
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0B_BLOCKED) != 0 && pass;
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_LEGACY_VMLAUNCH_BLOCKED) != 0 && pass;
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_NEW_STUB_NEEDED) != 0 && pass;
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_NEW_DISPATCH_NEEDED) != 0 && pass;
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_NEW_TEARDOWN_NEEDED) != 0 && pass;

        // New exit path NOT prepared
        pass = (exitPlan.Flags & APPEX_VMEXIT_PLAN_FLAG_NEW_EXIT_PATH_PREPARED) == 0 && pass;

        // Available processors
        pass = (exitPlan.AvailableProcessorCount > 0) && pass;
        std::printf("AvailableProcessorCount=%lu\n",
                    (unsigned long)exitPlan.AvailableProcessorCount);
    }

    // Buffer auditing
    {
        BYTE tiny[1] = {};
        pass = ExpectFailure(driver,
                             IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH,
                             tiny, sizeof(tiny),
                             "QUERY_VMEXIT_SMALL_BUFFER") && pass;
        pass = ExpectFailure(driver,
                             IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH,
                             NULL, 0,
                             "QUERY_VMEXIT_ZERO_BUFFER") && pass;
    }

    CloseHandle(driver);

    std::printf("\n=== VMEXIT PATH PLAN NO-LAUNCH %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 3;
}
