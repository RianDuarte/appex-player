#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

// Local VMEXIT_PATH_PLAN struct (mirrors inc/appex_vmexit.h without WDK includes)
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
    std::printf("%-48s ok=%s err=%lu bytes=%lu outLen=%lu\n",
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
    std::printf("%-48s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                label, ok ? "TRUE" : "FALSE", err, 0UL, outputLen);
    return (!ok && err == ERROR_INSUFFICIENT_BUFFER);
}

int main()
{
    std::printf("============================================================\n");
    std::printf(" APPEX AEHD Import Model No-Launch Test\n");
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

    // QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH
    {
        APPEX_AEHD_IMPORT_QUERY aehdQuery = {};

        bool qryOk = CallIoctl(driver,
                               IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH,
                               NULL, 0,
                               &aehdQuery, sizeof(aehdQuery),
                               NULL,
                               "QUERY_AEHD_IMPORT_MODEL");
        pass = qryOk && pass;

        std::printf("\n--- AEHD Import Model Query ---\n");
        std::printf("  Size=%lu  Version=%lu\n",
                    (unsigned long)aehdQuery.Size,
                    (unsigned long)aehdQuery.Version);
        std::printf("  Flags=0x%016llX\n",
                    (unsigned long long)aehdQuery.Flags);
        std::printf("  ReferenceCommit=%s\n", aehdQuery.ReferenceCommit);
        std::printf("  License=%s\n", aehdQuery.License);
        std::printf("  AEHD: MaxVcpus=%llu  MaxMemSlots=%llu  MaxVcpuId=%llu  SlotGran=0x%llX\n",
                    (unsigned long long)aehdQuery.AehdMaxVcpus,
                    (unsigned long long)aehdQuery.AehdMaxMemorySlots,
                    (unsigned long long)aehdQuery.AehdMaxVcpuId,
                    (unsigned long long)aehdQuery.AehdMemSlotGranularity);
        std::printf("  APPEX: VcpuCount=%llu  MaxProcessors=%llu  MemSlotCount=%llu\n",
                    (unsigned long long)aehdQuery.AppexVcpuCount,
                    (unsigned long long)aehdQuery.AppexMaxProcessors,
                    (unsigned long long)aehdQuery.AppexMemSlotCount);
        std::printf("  VmModel=%llu  VcpuModel=%llu  MemSlotModel=%llu  RunModel=%llu\n",
                    (unsigned long long)aehdQuery.VmModelExists,
                    (unsigned long long)aehdQuery.VcpuModelExists,
                    (unsigned long long)aehdQuery.MemorySlotModelExists,
                    (unsigned long long)aehdQuery.RunModelExists);
        std::printf("  RuntimeExecuted=%llu  VmxonExecuted=%llu  VmlaunchExecuted=%llu\n",
                    (unsigned long long)aehdQuery.RuntimeExecuted,
                    (unsigned long long)aehdQuery.VmxonExecuted,
                    (unsigned long long)aehdQuery.VmlaunchExecuted);

        // Critical validations
        pass = (aehdQuery.Size == sizeof(APPEX_AEHD_IMPORT_QUERY)) && pass;
        pass = (aehdQuery.RuntimeExecuted == 0) && pass;
        pass = (aehdQuery.VmxonExecuted == 0) && pass;
        pass = (aehdQuery.VmlaunchExecuted == 0) && pass;
        pass = (aehdQuery.Flags & APPEX_AEHD_IMPORT_FLAG_NO_RUNTIME_EXECUTED) != 0 && pass;
        pass = (aehdQuery.Flags & APPEX_AEHD_IMPORT_FLAG_NO_VMXON_EXECUTED) != 0 && pass;
        pass = (aehdQuery.Flags & APPEX_AEHD_IMPORT_FLAG_NO_VMLAUNCH_EXECUTED) != 0 && pass;
        pass = (aehdQuery.Flags & APPEX_AEHD_IMPORT_FLAG_APPEX_IS_PRIMARY) != 0 && pass;
        pass = (aehdQuery.Flags & APPEX_AEHD_IMPORT_FLAG_ATTRIBUTION_PRESERVED) != 0 && pass;
        pass = (aehdQuery.VmModelExists != 0) && pass;
        pass = (aehdQuery.VcpuModelExists != 0) && pass;
        pass = (aehdQuery.AehdMaxVcpus == 288) && pass;
        pass = (aehdQuery.AehdMaxMemorySlots == 512) && pass;
        pass = (aehdQuery.AehdMaxVcpuId == 1023) && pass;
        pass = (aehdQuery.AppexMaxProcessors == 64) && pass;
        pass = (aehdQuery.AppexVcpuCount > 0) && pass;
        pass = (strcmp(aehdQuery.ReferenceCommit,
                       "84d47bedf13301d7ed73a8e46ca2576a96f3c64e") == 0) && pass;
        pass = (strcmp(aehdQuery.License, "GPL-2.0") == 0) && pass;
    }

    // Buffer auditing
    {
        BYTE tiny[1] = {};
        pass = ExpectFailure(driver,
                             IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH,
                             tiny, sizeof(tiny),
                             "AEHD_IMPORT_SMALL_BUFFER") && pass;
        pass = ExpectFailure(driver,
                             IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH,
                             NULL, 0,
                             "AEHD_IMPORT_ZERO_BUFFER") && pass;
    }

    CloseHandle(driver);

    std::printf("\n=== AEHD IMPORT MODEL NO-LAUNCH %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 6;
}
