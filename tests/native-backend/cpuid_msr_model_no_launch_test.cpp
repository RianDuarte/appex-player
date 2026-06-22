#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

// Local VMEXIT_PATH_PLAN struct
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
    std::printf("%-52s ok=%s err=%lu bytes=%lu outLen=%lu\n",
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
    std::printf("%-52s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                label, ok ? "TRUE" : "FALSE", err, 0UL, outputLen);
    return (!ok && err == ERROR_INSUFFICIENT_BUFFER);
}

int main()
{
    std::printf("============================================================\n");
    std::printf(" APPEX CPUID+MSR Model No-Launch Test\n");
    std::printf(" This test must not execute VMLAUNCH or VMRESUME.\n");
    std::printf("============================================================\n\n");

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

    // QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH
    {
        APPEX_VMEXIT_PATH_PLAN_LOCAL exitPlan = {};
        pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH,
                             &exitPlan, sizeof(exitPlan),
                             "QUERY_VMEXIT_PATH_PLAN") && pass;
    }

    // QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH
    {
        APPEX_AEHD_IMPORT_QUERY aehdQuery = {};
        pass = ExpectSuccess(driver,
                             IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH,
                             &aehdQuery, sizeof(aehdQuery),
                             "QUERY_AEHD_IMPORT_MODEL") && pass;
    }

    // QUERY_CPUID_MSR_MODEL_NO_LAUNCH (new IOCTL for 4.6H)
    {
        APPEX_CPUID_MSR_QUERY cpuidMsrQuery = {};
        bool qryOk = CallIoctl(driver,
                               IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH,
                               NULL, 0,
                               &cpuidMsrQuery, sizeof(cpuidMsrQuery),
                               NULL,
                               "QUERY_CPUID_MSR_MODEL");
        pass = qryOk && pass;
        pass = (cpuidMsrQuery.Size == sizeof(APPEX_CPUID_MSR_QUERY)) && pass;
        pass = (cpuidMsrQuery.RuntimeExecuted == 0) && pass;
        pass = (cpuidMsrQuery.VmxonExecuted == 0) && pass;
        pass = (cpuidMsrQuery.VmlaunchExecuted == 0) && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_NO_RUNTIME_EXECUTED) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_NO_VMXON_EXECUTED) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_NO_VMLAUNCH_EXECUTED) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_APPEX_IS_PRIMARY) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_ATTRIBUTION_PRESERVED) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_REIMPLEMENTED_NOT_COPIED) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_AEHD_INSPIRED_CPUID_MODEL) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_AEHD_INSPIRED_MSR_MODEL) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_CPUID_MODEL_READY) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_MSR_MODEL_READY) != 0 && pass;
        pass = (cpuidMsrQuery.Flags & APPEX_CPUID_MSR_FLAG_MSR_BITMAP_PLAN_READY) != 0 && pass;
        pass = (cpuidMsrQuery.CpuidLeafCount > 0) && pass;
        pass = (cpuidMsrQuery.CpuidFeaturePolicyVersion == 1) && pass;
        pass = (cpuidMsrQuery.MsrModelCount > 0) && pass;
        pass = (cpuidMsrQuery.MsrBitmapPlanReady != 0) && pass;
        pass = (strcmp(cpuidMsrQuery.ReferenceCommit,
                        "84d47bedf13301d7ed73a8e46ca2576a96f3c64e") == 0) && pass;
        pass = (strstr(cpuidMsrQuery.License, "GPL") != NULL) && pass;
        pass = (strstr(cpuidMsrQuery.Origin, "Reimplemented") != NULL) && pass;
    }

    // Buffer auditing for the new IOCTL (use non-null pointer to avoid STATUS_INVALID_USER_BUFFER)
    {
        BYTE tiny[1] = {};
        pass = ExpectFailure(driver,
                             IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH,
                             tiny, sizeof(tiny),
                             "CPUID_MSR_SMALL_BUFFER") && pass;
        // For zero buffer, we need a non-null pointer but zero length
        // to properly test AppexGetBufferedOutput
        BYTE dummy[1] = {};
        pass = ExpectFailure(driver,
                             IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH,
                             dummy, 0,
                             "CPUID_MSR_ZERO_BUFFER") && pass;
    }

    CloseHandle(driver);

    std::printf("\n=== CPUID+MSR MODEL NO-LAUNCH %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
