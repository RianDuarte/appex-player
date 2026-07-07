// APPEXPlayer - BOOTFAST-3C runtime preflight test.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <string>

#include "../../driver/appexhyper/inc/appex_bootfast_3c_runtime_preflight_result.h"

#define APPEX_USERMODE_PATH "\\\\.\\AppexHyper"
#define IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8F4, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_VERSION 1U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT_MAGIC 0x4150505842463343ULL
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_ACK_MAGIC 0x3343505245464C54ULL
#define STATUS_SUCCESS_32 0x00000000u
#define STATUS_ACCESS_DENIED_32 0xC0000022u

#pragma pack(push, 4)
typedef struct _APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT {
    uint32_t Version;
    uint32_t Size;
    uint64_t Magic;
    uint64_t AckMagic;
    uint32_t EnableOnce;
    uint32_t AcknowledgeRisk;
    uint32_t RequireNoVmlaunch;
    uint32_t RequireNoVmresume;
    uint32_t RequireNoVmread;
    uint32_t RequireNoVmxon;
} APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT;
#pragma pack(pop)

static_assert(sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_SIZE, "result size");
static_assert(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GateInitial) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GATE_INITIAL, "gate offset");
static_assert(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, HostCr0) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_HOST_CR0, "host cr0 offset");
static_assert(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GuestCr0Desired) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GUEST_CR0_DESIRED, "guest cr0 offset");
static_assert(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, Plan3cBuilt) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_PLAN3C_BUILT, "plan offset");
static_assert(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, VmlaunchAttempted) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_VMLAUNCH_ATTEMPTED, "launch offset");
static_assert(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, CleanupCompleted) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_CLEANUP_COMPLETED, "cleanup offset");
static_assert(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GateFinal) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GATE_FINAL, "gate final offset");
static_assert(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, Status) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_STATUS, "status offset");

static int g_passed = 0;
static int g_failed = 0;

static void Check(bool condition, const char* name)
{
    if (condition) {
        ++g_passed;
    } else {
        ++g_failed;
        std::printf("FAIL: %s\n", name);
    }
}

static HANDLE OpenDriver()
{
    return CreateFileA(APPEX_USERMODE_PATH, GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                       OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
}

static bool CallPreflight(const APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT* input,
                          APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT* result)
{
    HANDLE driver = OpenDriver();
    DWORD bytesReturned = 0;
    DWORD inputSize = input != nullptr ? sizeof(*input) : 0;
    BOOL ok;

    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("CreateFile failed: %lu\n", GetLastError());
        return false;
    }

    std::memset(result, 0, sizeof(*result));
    ok = DeviceIoControl(driver, IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT,
                         (LPVOID)input, inputSize,
                         result, sizeof(*result), &bytesReturned, nullptr);
    CloseHandle(driver);

    if (!ok) {
        std::printf("DeviceIoControl failed: %lu\n", GetLastError());
        return false;
    }

    Check(bytesReturned == sizeof(*result), "result size returned");
    return true;
}

static APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT EnabledInput()
{
    APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT input;
    std::memset(&input, 0, sizeof(input));
    input.Version = APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_VERSION;
    input.Size = sizeof(input);
    input.Magic = APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT_MAGIC;
    input.AckMagic = APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_ACK_MAGIC;
    input.EnableOnce = 1;
    input.AcknowledgeRisk = 1;
    input.RequireNoVmlaunch = 1;
    input.RequireNoVmresume = 1;
    input.RequireNoVmread = 1;
    input.RequireNoVmxon = 1;
    return input;
}

static void PrintResult(const APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT& r)
{
    std::printf("Version=%u Size=%u Status=0x%08X Abort=%u Abi=%u KernelSize=%u UserSize=%u\n",
                r.Version, r.Size, (uint32_t)r.Status, r.AbortReason,
                r.AbiLayoutOk, r.ExpectedStructSizeKernel, r.ExpectedStructSizeUser);
    std::printf("Gate=%u/%u HardBlock=%u/%u Cpu=%u Passive=%u Affinity=%u\n",
                r.GateInitial, r.GateFinal, r.HardBlockInitial, r.HardBlockFinal,
                r.CpuIndex, r.PassiveLevelObserved, r.AffinityPinned);
    std::printf("Caps: VmxBasic=%u True=%u Secondary=%u Unrestricted=%u\n",
                r.VmxBasicValid, r.TrueControlsAvailable,
                r.SecondaryControlsAvailable, r.UnrestrictedGuestAvailable);
    std::printf("MSR: Basic=0x%llX Pin=0x%llX Proc=0x%llX Exit=0x%llX Entry=0x%llX Proc2=0x%llX\n",
                (unsigned long long)r.MsrVmxBasic,
                (unsigned long long)r.MsrVmxPinbasedCtls,
                (unsigned long long)r.MsrVmxProcbasedCtls,
                (unsigned long long)r.MsrVmxExitCtls,
                (unsigned long long)r.MsrVmxEntryCtls,
                (unsigned long long)r.MsrVmxProcbasedCtls2);
    std::printf("Fixed: CR0=0x%llX/0x%llX CR4=0x%llX/0x%llX\n",
                (unsigned long long)r.Cr0Fixed0, (unsigned long long)r.Cr0Fixed1,
                (unsigned long long)r.Cr4Fixed0, (unsigned long long)r.Cr4Fixed1);
    std::printf("Host: CR0=0x%llX CR3=0x%llX CR4=0x%llX EFER=0x%llX PAT=0x%llX\n",
                (unsigned long long)r.HostCr0, (unsigned long long)r.HostCr3,
                (unsigned long long)r.HostCr4, (unsigned long long)r.HostEfer,
                (unsigned long long)r.HostPat);
    std::printf("Guest: CR0=0x%llX/0x%llX CR3=0x%llX CR4=0x%llX/0x%llX EFER=0x%llX PAT=0x%llX\n",
                (unsigned long long)r.GuestCr0Desired,
                (unsigned long long)r.GuestCr0Final,
                (unsigned long long)r.GuestCr3Final,
                (unsigned long long)r.GuestCr4Desired,
                (unsigned long long)r.GuestCr4Final,
                (unsigned long long)r.GuestEferFinal,
                (unsigned long long)r.GuestPatFinal);
    std::printf("Checks: CR0=%u CR4=%u Paging=%u Seg=%u TSS=%u Ctls=%u Plan=%u/%u fields=%u g=%u h=%u c=%u\n",
                r.GuestCr0FixedOk, r.GuestCr4FixedOk, r.GuestProtectedPagingOk,
                r.GuestSegmentsPlanOk, r.GuestTssPlanOk, r.GuestControlsPlanOk,
                r.Plan3cBuilt, r.Plan3cValid, r.Plan3cFieldCount,
                r.Plan3cGuestFields, r.Plan3cHostFields, r.Plan3cControlFields);
    std::printf("VMX: on=%u/%u off=%u/%u launch=%u resume=%u read=%u cleanup=%u/%u resources=%u\n",
                r.VmxonAttempted, r.VmxonSucceeded,
                r.VmxoffAttempted, r.VmxoffSucceeded,
                r.VmlaunchAttempted, r.VmresumeAttempted, r.VmreadAttempted,
                r.CleanupStarted, r.CleanupCompleted, r.ResourcesFreed);
}

static void ValidateAbiOnly()
{
    Check(sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_SIZE, "abi: sizeof");
    Check(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, HostCr0) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_HOST_CR0, "abi: host cr0");
    Check(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GuestCr0Desired) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GUEST_CR0_DESIRED, "abi: guest cr0");
    Check(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, VmlaunchAttempted) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_VMLAUNCH_ATTEMPTED, "abi: launch");
    Check(offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GateFinal) == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GATE_FINAL, "abi: gate final");
}

static void ValidateBlocked(const APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT& r)
{
    Check(r.Version == APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_VERSION, "blocked: version");
    Check(r.Size == sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT), "blocked: size");
    Check(r.GateInitial == 0, "blocked: gate initial");
    Check(r.HardBlockInitial == 1, "blocked: hardblock initial");
    Check((uint32_t)r.Status == STATUS_ACCESS_DENIED_32, "blocked: status access denied");
    Check(r.VmxonAttempted == 0, "blocked: vmxon not attempted");
    Check(r.VmlaunchAttempted == 0, "blocked: launch not attempted");
    Check(r.VmresumeAttempted == 0, "blocked: resume not attempted");
    Check(r.VmreadAttempted == 0, "blocked: read not attempted");
    Check(r.GateFinal == 0, "blocked: gate final");
    Check(r.HardBlockFinal == 1, "blocked: hardblock final");
}

static void ValidateEnabled(const APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT& r)
{
    Check((uint32_t)r.Status == STATUS_SUCCESS_32, "enabled: status success");
    Check(r.AbiLayoutOk == 1, "enabled: abi layout");
    Check(r.VmxBasicValid == 1, "enabled: vmx basic");
    Check(r.Cr0Fixed0 != 0 && r.Cr0Fixed1 != 0, "enabled: cr0 fixed collected");
    Check(r.Cr4Fixed1 != 0, "enabled: cr4 fixed collected");
    Check(r.HostCr0 != 0, "enabled: host cr0");
    Check(r.HostCr3 != 0, "enabled: host cr3");
    Check(r.HostCr4 != 0, "enabled: host cr4");
    Check(r.HostEfer != 0, "enabled: host efer");
    Check(r.HostPat != 0, "enabled: host pat");
    Check(r.GuestCr0FixedOk == 1, "enabled: guest cr0 fixed");
    Check(r.GuestCr4FixedOk == 1, "enabled: guest cr4 fixed");
    Check(r.GuestProtectedPagingOk == 1, "enabled: protected paging");
    Check(r.GuestSegmentsPlanOk == 1, "enabled: segments");
    Check(r.GuestTssPlanOk == 1, "enabled: tss");
    Check(r.GuestControlsPlanOk == 1, "enabled: controls");
    Check(r.Plan3cBuilt == 1, "enabled: plan built");
    Check(r.Plan3cValid == 1, "enabled: plan valid");
    Check(r.Plan3cFieldCount == 75, "enabled: field count");
    Check(r.Plan3cGuestFields == 45, "enabled: guest fields");
    Check(r.Plan3cHostFields == 21, "enabled: host fields");
    Check(r.Plan3cControlFields == 9, "enabled: control fields");
    Check(r.VmxonAttempted == 0, "enabled: vmxon not attempted");
    Check(r.VmlaunchAttempted == 0, "enabled: launch not attempted");
    Check(r.VmresumeAttempted == 0, "enabled: resume not attempted");
    Check(r.VmreadAttempted == 0, "enabled: read not attempted");
    Check(r.CleanupCompleted == 1, "enabled: cleanup completed");
    Check(r.ResourcesFreed == 1, "enabled: resources freed");
    Check(r.GateFinal == 0, "enabled: gate final");
    Check(r.HardBlockFinal == 1, "enabled: hardblock final");
}

static std::string ReadText(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return std::string();
    return std::string((std::istreambuf_iterator<char>(file)),
                       std::istreambuf_iterator<char>());
}

static void BuildForbiddenTokens(std::string* tokens)
{
    tokens[0] = std::string("__vmx") + "_vmlaunch";
    tokens[1] = std::string("__vmx") + "_vmresume";
    tokens[2] = std::string("__vmx") + "_vmread";
    tokens[3] = std::string("VM") + "READ loop";
    tokens[4] = std::string("0x") + "8F3";
    tokens[5] = std::string("READ") + "BACK runtime";
    tokens[6] = std::string("4") + "HLT";
    tokens[7] = std::string("5.4") + "J";
}

static int RunSourceAudit()
{
    const char* paths[] = {
        "../../driver/appexhyper/inc/appex_bootfast_3c_runtime_preflight.h",
        "../../driver/appexhyper/inc/appex_bootfast_3c_runtime_preflight_result.h",
        "../../driver/appexhyper/appex_bootfast_3c_runtime_preflight.c"
    };
    std::string tokens[8];
    BuildForbiddenTokens(tokens);

    for (const char* path : paths) {
        std::string text = ReadText(path);
        Check(!text.empty(), "source readable");
        for (const auto& token : tokens) {
            Check(text.find(token) == std::string::npos, "forbidden token absent");
        }
    }
    return g_failed == 0 ? 0 : 1;
}

static int RunAbi()
{
    ValidateAbiOnly();
    std::printf("sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT)=%zu\n",
                sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT));
    std::printf("HostCr0=%zu GuestCr0Desired=%zu Plan3cBuilt=%zu Launch=%zu GateFinal=%zu Status=%zu\n",
                offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, HostCr0),
                offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GuestCr0Desired),
                offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, Plan3cBuilt),
                offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, VmlaunchAttempted),
                offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, GateFinal),
                offsetof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT, Status));
    return g_failed == 0 ? 0 : 1;
}

static int RunBlocked()
{
    APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT result;
    Check(CallPreflight(nullptr, &result), "blocked ioctl call");
    PrintResult(result);
    ValidateBlocked(result);
    return g_failed == 0 ? 0 : 1;
}

static int RunEnabledOnce()
{
    APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT input = EnabledInput();
    APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT result;
    DWORD_PTR previousAffinity = SetThreadAffinityMask(GetCurrentThread(), 1);
    Check(previousAffinity != 0, "thread pinned to cpu0");
    Check(CallPreflight(&input, &result), "enabled ioctl call");
    PrintResult(result);
    ValidateEnabled(result);
    if (previousAffinity != 0) {
        SetThreadAffinityMask(GetCurrentThread(), previousAffinity);
    }
    return g_failed == 0 ? 0 : 1;
}

static int RunPostState()
{
    APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT result;
    Check(CallPreflight(nullptr, &result), "post-state ioctl call");
    PrintResult(result);
    ValidateBlocked(result);
    return g_failed == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    int rc = 2;

    if (argc != 2) {
        std::printf("usage: test_bootfast3c_runtime_preflight.exe --abi|--source-audit|--blocked|--enabled-once|--post-state|--full\n");
        return 2;
    }

    if (std::strcmp(argv[1], "--abi") == 0) rc = RunAbi();
    else if (std::strcmp(argv[1], "--source-audit") == 0) rc = RunSourceAudit();
    else if (std::strcmp(argv[1], "--blocked") == 0) rc = RunBlocked();
    else if (std::strcmp(argv[1], "--enabled-once") == 0) rc = RunEnabledOnce();
    else if (std::strcmp(argv[1], "--post-state") == 0) rc = RunPostState();
    else if (std::strcmp(argv[1], "--full") == 0) {
        std::printf("--full intentionally excludes enabled-once; run explicit modes for runtime.\n");
        ValidateAbiOnly();
        rc = RunSourceAudit();
    } else {
        std::printf("unknown mode: %s\n", argv[1]);
        rc = 2;
    }

    std::printf("passed=%d failed=%d\n", g_passed, g_failed);
    std::printf("RESULT: %s\n", (rc == 0 && g_failed == 0) ? "PASS" : "FAIL");
    return (rc == 0 && g_failed == 0) ? 0 : rc;
}
