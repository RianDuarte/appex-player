#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

// Validation mask constants (from inc/appex_vmcs.h)
#define APPEX_VMCS_PLAN_VALIDATION_HOST_CR       0x00000001ULL
#define APPEX_VMCS_PLAN_VALIDATION_HOST_SELECTORS 0x00000002ULL
#define APPEX_VMCS_PLAN_VALIDATION_HOST_BASES    0x00000004ULL
#define APPEX_VMCS_PLAN_VALIDATION_HOST_EFER     0x00000008ULL
#define APPEX_VMCS_PLAN_VALIDATION_HOST_RSP_RIP  0x00000010ULL
#define APPEX_VMCS_PLAN_VALIDATION_GUEST_CR      0x00000020ULL
#define APPEX_VMCS_PLAN_VALIDATION_GUEST_RIP_RSP 0x00000040ULL
#define APPEX_VMCS_PLAN_VALIDATION_GUEST_EFER    0x00000080ULL
#define APPEX_VMCS_PLAN_VALIDATION_GUEST_CODE    0x00000100ULL
#define APPEX_VMCS_PLAN_VALIDATION_CONTROLS      0x00000200ULL
#define APPEX_VMCS_PLAN_VALIDATION_MISC          0x00000400ULL
#define APPEX_VMCS_PLAN_VALIDATION_NO_LAUNCH     0x80000000ULL

static bool CallIoctl(HANDLE driver,
                      DWORD ioctl,
                      void* input,
                      DWORD inputLen,
                      void* output,
                      DWORD outputLen,
                      DWORD* bytesOut,
                      const char* name)
{
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(driver,
                              ioctl,
                              input,
                              inputLen,
                              output,
                              outputLen,
                              &bytes,
                              nullptr);
    DWORD err = GetLastError();
    std::printf("%-34s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                name,
                ok ? "TRUE" : "FALSE",
                err,
                bytes,
                outputLen);
    if (bytesOut) {
        *bytesOut = bytes;
    }
    return ok != FALSE;
}

static bool ExpectFailure(HANDLE driver, DWORD ioctl, void* output, DWORD outputLen, const char* name)
{
    DWORD bytes = 0;
    bool ok = CallIoctl(driver, ioctl, nullptr, 0, output, outputLen, &bytes, name);
    return !ok && bytes == 0;
}

int main()
{
    std::printf("====================================================\n");
    std::printf(" APPEX VMCS plan no-launch test\n");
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
    DWORD bytes = 0;
    APPEX_DRIVER_VERSION version = {};
    APPEX_CPU_CAPABILITIES caps = {};
    APPEX_PING_INPUT pingIn = {};
    APPEX_PING_OUTPUT pingOut = {};
    APPEX_VCPU_QUERY_STATE vcpuState = {};
    APPEX_VMCS_PLAN_QUERY planQuery = {};
    BYTE tiny[1] = {};

    pingIn.Magic = 0x41505045;
    GetSystemTimeAsFileTime(reinterpret_cast<FILETIME*>(&pingIn.Timestamp));

    pass = CallIoctl(driver,
                     IOCTL_APPEX_GET_VERSION,
                     nullptr,
                     0,
                     &version,
                     sizeof(version),
                     &bytes,
                     "GET_VERSION") && bytes == sizeof(version) && pass;

    pass = CallIoctl(driver,
                     IOCTL_APPEX_GET_CAPABILITIES,
                     nullptr,
                     0,
                     &caps,
                     sizeof(caps),
                     &bytes,
                     "GET_CAPABILITIES") && bytes == sizeof(caps) && pass;

    pass = CallIoctl(driver,
                     IOCTL_APPEX_PING,
                     &pingIn,
                     sizeof(pingIn),
                     &pingOut,
                     sizeof(pingOut),
                     &bytes,
                     "PING") && bytes == sizeof(pingOut) && pingOut.Magic == 0x41505045 && pass;

    pass = CallIoctl(driver,
                     IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH,
                     nullptr,
                     0,
                     &vcpuState,
                     sizeof(vcpuState),
                     &bytes,
                     "QUERY_VCPU_STATE") && bytes == sizeof(vcpuState) && pass;

    pass = CallIoctl(driver,
                     IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH,
                     nullptr,
                     0,
                     &planQuery,
                     sizeof(planQuery),
                     &bytes,
                     "QUERY_VMCS_PLAN") && bytes == sizeof(planQuery) && pass;

    const auto& plan = planQuery.Plan;

    std::printf("\n--- Plan flags ---\n");
    std::printf("DriverStatus=0x%08lX\n", static_cast<unsigned long>(planQuery.DriverStatus));
    std::printf("HostStatePass=%lu\n", static_cast<unsigned long>(plan.HostStatePass));
    std::printf("GuestStatePass=%lu\n", static_cast<unsigned long>(plan.GuestStatePass));
    std::printf("ControlsPass=%lu\n", static_cast<unsigned long>(plan.ControlsPass));
    std::printf("GuestCodeExecutablePass=%lu\n", static_cast<unsigned long>(plan.GuestCodeExecutablePass));
    std::printf("NoLaunchExecuted=%lu\n", static_cast<unsigned long>(plan.NoLaunchExecuted));
    std::printf("ValidationMask=0x%016llX\n", static_cast<unsigned long long>(plan.ValidationMask));
    std::printf("FailureMask=0x%016llX\n", static_cast<unsigned long long>(plan.FailureMask));

    std::printf("\n--- Control fields ---\n");
    std::printf("PinBasedCtls=0x%016llX\n", static_cast<unsigned long long>(plan.PinBasedControls));
    std::printf("PrimaryProcCtls=0x%016llX\n", static_cast<unsigned long long>(plan.PrimaryProcessorControls));
    std::printf("SecondaryProcCtls=0x%016llX\n", static_cast<unsigned long long>(plan.SecondaryProcessorControls));
    std::printf("VmExitCtls=0x%016llX\n", static_cast<unsigned long long>(plan.VmExitControls));
    std::printf("VmEntryCtls=0x%016llX\n", static_cast<unsigned long long>(plan.VmEntryControls));
    std::printf("ExceptionBitmap=0x%016llX\n", static_cast<unsigned long long>(plan.ExceptionBitmap));

    std::printf("\n--- Host state ---\n");
    std::printf("HostCR0=0x%016llX\n", static_cast<unsigned long long>(plan.HostCr0));
    std::printf("HostCR3=0x%016llX\n", static_cast<unsigned long long>(plan.HostCr3));
    std::printf("HostCR4=0x%016llX\n", static_cast<unsigned long long>(plan.HostCr4));
    std::printf("HostRSP=0x%016llX\n", static_cast<unsigned long long>(plan.HostRsp));
    std::printf("HostRIP=0x%016llX\n", static_cast<unsigned long long>(plan.HostRip));
    std::printf("HostCsSel=0x%04hX\n", plan.HostCsSelector);
    std::printf("HostSsSel=0x%04hX\n", plan.HostSsSelector);
    std::printf("HostTrSel=0x%04hX\n", plan.HostTrSelector);

    std::printf("\n--- Guest state ---\n");
    std::printf("GuestCR0=0x%016llX\n", static_cast<unsigned long long>(plan.GuestCr0));
    std::printf("GuestCR3=0x%016llX\n", static_cast<unsigned long long>(plan.GuestCr3));
    std::printf("GuestCR4=0x%016llX\n", static_cast<unsigned long long>(plan.GuestCr4));
    std::printf("GuestRIP=0x%016llX\n", static_cast<unsigned long long>(plan.GuestRip));
    std::printf("GuestRSP=0x%016llX\n", static_cast<unsigned long long>(plan.GuestRsp));
    std::printf("GuestRFLAGS=0x%016llX\n", static_cast<unsigned long long>(plan.GuestRflags));
    std::printf("GuestCodePA=0x%016llX\n", static_cast<unsigned long long>(plan.GuestCodePa));
    std::printf("GuestCodeBytes=0x%016llX\n", static_cast<unsigned long long>(plan.GuestCodeBytes));

    std::printf("\n--- CR fixed masks ---\n");
    std::printf("FixedCR0Must1=0x%016llX\n", static_cast<unsigned long long>(plan.FixedCr0Must1));
    std::printf("FixedCR0Allowed1=0x%016llX\n", static_cast<unsigned long long>(plan.FixedCr0Allowed1));
    std::printf("FixedCR4Must1=0x%016llX\n", static_cast<unsigned long long>(plan.FixedCr4Must1));
    std::printf("FixedCR4Allowed1=0x%016llX\n", static_cast<unsigned long long>(plan.FixedCr4Allowed1));

    std::printf("\n--- Available CPUs ---\n");
    std::printf("AvailableProcessorCount=%lu\n", static_cast<unsigned long>(plan.AvailableProcessorCount));

    // Validate plan — no-launch environment without VMXON means CR4.VMXE is
    // not set, so Host_CR / Guest_CR fragments fail as expected.
    pass = (planQuery.DriverStatus == 0) && pass;
    pass = (plan.NoLaunchExecuted == 1) && pass;
    pass = (plan.AvailableProcessorCount > 0) && pass;
    pass = (plan.HostCr0 != 0) && pass;
    pass = (plan.HostCr3 != 0) && pass;
    pass = (plan.HostCr4 != 0) && pass;
    pass = (plan.GuestCr3 != 0) && pass;
    pass = (plan.GuestRflags == 0x2) && pass;
    pass = (plan.FixedCr0Must1 != 0) && pass;
    pass = (plan.FixedCr4Must1 != 0) && pass;
    pass = ((plan.VmEntryControls & (1ULL << 9)) != 0) && pass;
    pass = ((plan.VmExitControls & (1ULL << 9)) != 0) && pass;
    pass = (plan.ExceptionBitmap != 0) && pass;

    // In a no-launch state (no VMXON), CR4.VMXE is not set, so host CR
    // validation fails. Verify the expected failure bits:
    //
    //   FailureMask bit 0 (HOST_CR)      = set because CR4.VMXE missing
    //   FailureMask bit 3 (HOST_EFER)    = passes if LME/LMA/SCE set
    //   FailureMask bit 4 (HOST_RSP_RIP) = set because HostRsp==0 (no stack)
    //   FailureMask bit 5 (GUEST_CR)     = same as Host CR
    //   FailureMask bit 6 (GUEST_RIP_RSP)= set because GuestRsp==0
    //   FailureMask bit 7 (GUEST_EFER)   = same as Host EFER
    //
    // Bits 1 (HOST_SELECTORS) and 2 (HOST_BASES) may pass if the
    // underlying CPU state has valid selectors/bases.
    pass = (plan.FailureMask != 0) && pass;
    pass = ((plan.FailureMask & APPEX_VMCS_PLAN_VALIDATION_HOST_CR) != 0) && pass;
    pass = ((plan.FailureMask & APPEX_VMCS_PLAN_VALIDATION_HOST_RSP_RIP) != 0) && pass;
    pass = ((plan.FailureMask & APPEX_VMCS_PLAN_VALIDATION_GUEST_CR) != 0) && pass;
    pass = ((plan.FailureMask & APPEX_VMCS_PLAN_VALIDATION_GUEST_RIP_RSP) != 0) && pass;
    pass = ((plan.FailureMask & APPEX_VMCS_PLAN_VALIDATION_CONTROLS) == 0) && pass;

    // Buffer auditing
    pass = ExpectFailure(driver,
                         IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH,
                         tiny,
                         sizeof(tiny),
                         "QUERY_SMALL_BUFFER") && pass;
    pass = ExpectFailure(driver,
                         IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH,
                         nullptr,
                         0,
                         "QUERY_ZERO_BUFFER") && pass;

    CloseHandle(driver);

    std::printf("\n=== VMCS PLAN NO-LAUNCH %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 2;
}
