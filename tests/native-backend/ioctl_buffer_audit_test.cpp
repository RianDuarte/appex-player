#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

// Local struct definitions (mirrors driver structs without WDK-only includes)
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

typedef struct {
    UINT32 Size;
    UINT32 Version;
    UINT64 Flags;
    UINT64 ValidationMask;
    UINT64 FailureMask;
    UINT64 VcpuCount;
    UINT64 TargetCpu;
    UINT64 VmxCoreInitialized;
    UINT64 HostStackVa;
    UINT64 HostStackSize;
    UINT64 GuestCodeVa;
    UINT64 GuestCodePa;
    UINT64 VmcsPlanControlsPass;
    UINT64 VmcsPlanHostStatePass;
    UINT64 VmcsPlanGuestStatePass;
    UINT64 VmcsPlanFailureMask;
    UINT64 VmexitContextSize;
    UINT64 VmexitStubVa;
    UINT64 LaunchEnterStubVa;
    UINT64 LaunchReturnStubVa;
    UINT64 WouldExecuteVmxon;
    UINT64 WouldExecuteVmlaunch;
    UINT64 RuntimeExecuted;
} APPEX_STAGE0_CLEAN_DRY_RUN_RESULT_LOCAL;

static constexpr DWORD IOCTL_APPEX_INVALID_NO_LAUNCH =
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8FF, METHOD_BUFFERED, FILE_ANY_ACCESS);

static const char* IoctlName(DWORD code) {
    switch (code) {
    case IOCTL_APPEX_GET_VERSION: return "GET_VERSION";
    case IOCTL_APPEX_GET_CAPABILITIES: return "GET_CAPABILITIES";
    case IOCTL_APPEX_STAGE0_READ_BREADCRUMBS: return "STAGE0_READ_BREADCRUMBS";
    case IOCTL_APPEX_VMLAUNCH_TEST: return "VMLAUNCH_TEST_BLOCKED";
    case IOCTL_APPEX_VMLAUNCH_TEST_SAFE: return "VMLAUNCH_TEST_SAFE_SMALL_ONLY";
    case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0: return "STAGE0_SMALL_ONLY";
    case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB: return "STAGE0A_DISABLED";
    case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB: return "STAGE0B_DISABLED";
    case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS: return "STAGE0C_SMALL_ONLY";
    case IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON: return "STAGE1_SMALL_ONLY";
    case IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME: return "STAGE2_SMALL_ONLY";
    case IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH: return "QUERY_VCPU_STATE_NO_LAUNCH";
    case IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH: return "QUERY_VMCS_PLAN_NO_LAUNCH";
    case IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH: return "QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH";
    case IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH: return "STAGE0_CLEAN_DRY_RUN";
    case IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH: return "AEHD_IMPORT_MODEL";
    case IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH: return "CPUID_MSR_MODEL";
    case IOCTL_APPEX_QUERY_GUEST_MEMORY_EPT_MODEL_NO_LAUNCH: return "GUEST_MEMORY_EPT_MODEL";
    case IOCTL_APPEX_EPT_BUILD_DRY_RUN_NO_LAUNCH: return "EPT_BUILD_DRY_RUN";
    case IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH: return "VMXON_SMOKE_SMALL_ONLY";
    case IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH: return "VMCS_SMOKE_SMALL_ONLY";
    case IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH: return "FULL_VMCS_SETUP_SMALL_ONLY";
    case IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH: return "FINAL_PRELAUNCH_SMALL_ONLY";
    case IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT: return "FIRST_VMLAUNCH_SMALL_ONLY";
    case IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH: return "48C_OPEN_SOURCE_AUDIT_SMALL_ONLY";
    case IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH: return "48C_OPEN_SOURCE_FIRST_SMALL_ONLY";
    case IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT: return "48D_FIRST_VMRESUME_SMALL_ONLY";
    case IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT: return "48E_LIMITED_LOOP_SMALL_ONLY";
    case IOCTL_APPEX_48F_CPUID_EMULATION_BASIC: return "48F_CPUID_EMULATION_SMALL_ONLY";
    case IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION: return "48G_CPUID_MULTI_SMALL_ONLY";
    case IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME: return "48F_CONTEXT_AUDIT_SMALL_ONLY";
    case IOCTL_APPEX_48H_BASIC_RDMSR_EMULATION: return "48H_RDMSR_SMALL_ONLY";
    case IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION: return "48I_WRMSR_SMALL_ONLY";
    case IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION: return "48J_CR3_ACCESS_SMALL_ONLY";
    case IOCTL_APPEX_48K_BASIC_CR0_CR4_ACCESS_EMULATION: return "48K_CR0_CR4_ACCESS_SMALL_ONLY";
    case IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER: return "48L_EPT_VIOLATION_SMALL_ONLY";
    case IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME: return "48M_EPT_MAP_ON_DEMAND_SMALL_ONLY";
    case IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1: return "48N_IO_PORT_SERIAL_SMALL_ONLY";
    case IOCTL_APPEX_48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME: return "48N_IO_EXIT_CAPS_SMALL_ONLY";
    case IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT: return "48O_COM1_IN_OUT_SMALL_ONLY";
    case IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME: return "48O_STUB_AUDIT_SMALL_ONLY";
    case IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE: return "48P_EXCEPTION_PF_SMALL_ONLY";
    case IOCTL_APPEX_48Q_BASIC_PF_INJECTION: return "48Q_PF_INJECTION_SMALL_ONLY";
    case IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS: return "48R_MINIMAL_GUEST_KERNEL_SMALL_ONLY";
    case IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME: return "48R_AUTOFORENSICS_AUDIT_SMALL_ONLY";
    case IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY: return "RUNTIME_FLIGHT_RECORDER_SMALL_ONLY";
    case IOCTL_APPEX_INVALID_NO_LAUNCH: return "INVALID_IOCTL";
    default: return "UNKNOWN";
    }
}

static bool ExpectSuccess(HANDLE driver, DWORD ioctl, void* out, DWORD outLen) {
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(driver, ioctl, nullptr, 0, out, outLen, &bytes, nullptr);
    DWORD err = GetLastError();
    std::printf("[SUCCESS] %-34s ok=%s err=%lu bytes=%lu outLen=%lu\n",
        IoctlName(ioctl), ok ? "TRUE" : "FALSE", err, bytes, outLen);
    return ok && bytes <= outLen;
}

static bool ExpectControlledFailure(HANDLE driver, DWORD ioctl, void* out, DWORD outLen) {
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(driver, ioctl, nullptr, 0, out, outLen, &bytes, nullptr);
    DWORD err = GetLastError();
    std::printf("[FAILURE] %-34s ok=%s err=%lu bytes=%lu outLen=%lu\n",
        IoctlName(ioctl), ok ? "TRUE" : "FALSE", err, bytes, outLen);
    return !ok && bytes == 0;
}

int main() {
    std::printf("====================================================\n");
    std::printf(" APPEX IOCTL buffer audit test - NO LAUNCH\n");
    std::printf(" This test must not execute VMLAUNCH or VMRESUME.\n");
    std::printf("====================================================\n\n");

    HANDLE driver = CreateFileW(L"\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("ERROR: Cannot open driver, err=%lu\n", GetLastError());
        return 1;
    }

    bool pass = true;

    APPEX_DRIVER_VERSION version = {};
    APPEX_CPU_CAPABILITIES caps = {};
    APPEX_STAGE0_BREADCRUMBS breadcrumbs = {};
    APPEX_VCPU_QUERY_STATE vcpuState = {};
    APPEX_VMCS_PLAN_QUERY vmcsPlan = {};
    APPEX_VMEXIT_PATH_PLAN_LOCAL vmexitPlan = {};
    APPEX_STAGE0_CLEAN_DRY_RUN_RESULT_LOCAL stage0DryRun = {};
    APPEX_AEHD_IMPORT_QUERY aehdQuery = {};
    APPEX_CPUID_MSR_QUERY cpuidMsrQuery = {};
    APPEX_GUEST_MEMORY_EPT_QUERY guestMemEptQuery = {};
    APPEX_EPT_BUILD_DRY_RUN eptBuildDryRun = {};
    APPEX_VMLAUNCH_RESULT launchResult = {};
    BYTE tiny[1] = {};
    BYTE dummy[1] = {};

    pass = ExpectSuccess(driver, IOCTL_APPEX_GET_VERSION,
                         &version, sizeof(version)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_GET_CAPABILITIES,
                         &caps, sizeof(caps)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_STAGE0_READ_BREADCRUMBS,
                         &breadcrumbs, sizeof(breadcrumbs)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                         &vcpuState, sizeof(vcpuState)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH,
                         &vmcsPlan, sizeof(vmcsPlan)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH,
                         &vmexitPlan, sizeof(vmexitPlan)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH,
                         &stage0DryRun, sizeof(stage0DryRun)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH,
                         &aehdQuery, sizeof(aehdQuery)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH,
                         &cpuidMsrQuery, sizeof(cpuidMsrQuery)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_QUERY_GUEST_MEMORY_EPT_MODEL_NO_LAUNCH,
                         &guestMemEptQuery, sizeof(guestMemEptQuery)) && pass;
    pass = ExpectSuccess(driver, IOCTL_APPEX_EPT_BUILD_DRY_RUN_NO_LAUNCH,
                         &eptBuildDryRun, sizeof(eptBuildDryRun)) && pass;

    pass = ExpectControlledFailure(driver, IOCTL_APPEX_GET_VERSION,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_STAGE0_READ_BREADCRUMBS,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_STAGE0_READ_BREADCRUMBS,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_GUEST_MEMORY_EPT_MODEL_NO_LAUNCH,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_QUERY_GUEST_MEMORY_EPT_MODEL_NO_LAUNCH,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_EPT_BUILD_DRY_RUN_NO_LAUNCH,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_EPT_BUILD_DRY_RUN_NO_LAUNCH,
                                    dummy, 0) && pass;
    // IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH: only buffer failure tests to avoid VMXON execution in audit.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH,
                                    dummy, 0) && pass;
    // IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH: only buffer failure tests to avoid VMCS smoke execution in audit.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH,
                                    dummy, 0) && pass;
    // IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH: only buffer failure tests to avoid full VMCS setup in audit.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH,
                                    dummy, 0) && pass;
    // IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH: only buffer failure tests to avoid VMXON/prelaunch in audit.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH,
                                    dummy, 0) && pass;
    // IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT: only buffer failure tests to avoid VMLAUNCH in audit.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT,
                                    dummy, 0) && pass;
    // 4.8C audit/launch paths: only buffer failure tests here. The dedicated
    // 4.8C tests control VMXON/no-launch and the single VMLAUNCH separately.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH,
                                    dummy, 0) && pass;
    // IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT: only buffer failure tests to avoid VMLAUNCH/VMRESUME in audit.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT,
                                    dummy, 0) && pass;
    // IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT: only buffer failure tests to avoid runtime here.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT,
                                    dummy, 0) && pass;
    // 4.8F/4.8G/4.8H runtimes: only buffer failure tests here.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48F_CPUID_EMULATION_BASIC,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48F_CPUID_EMULATION_BASIC,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48H_BASIC_RDMSR_EMULATION,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48H_BASIC_RDMSR_EMULATION,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48K_BASIC_CR0_CR4_ACCESS_EMULATION,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48K_BASIC_CR0_CR4_ACCESS_EMULATION,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48Q_BASIC_PF_INJECTION,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48Q_BASIC_PF_INJECTION,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY,
                                    dummy, 0) && pass;
    // 4.8F context audit is no-runtime, but buffer audit still uses tiny/zero only.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME,
                                    tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME,
                                    dummy, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_INVALID_NO_LAUNCH,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_INVALID_NO_LAUNCH,
                                   nullptr, 0) && pass;

    // Destructive runtime IOCTLs are tested only with too-small or zero output
    // buffers so the dispatcher must fail before any VMLAUNCH path is reached.
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_SAFE,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_SAFE,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE0,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE0,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB,
                                   nullptr, 0) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON,
                                   tiny, sizeof(tiny)) && pass;
    pass = ExpectControlledFailure(driver, IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME,
                                   tiny, sizeof(tiny)) && pass;

    CloseHandle(driver);

    std::printf("\n=== IOCTL BUFFER AUDIT %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 2;
}
