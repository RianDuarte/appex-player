// APPEXPlayer - BOOTFAST-3B VMCS + VMLAUNCH + one HLT exit test.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#define APPEX_USERMODE_PATH "\\\\.\\AppexHyper"
#define IOCTL_APPEX_BOOTFAST_3B_VMCS_VMLAUNCH_1HLT CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8F1, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define APPEX_BOOTFAST_3B_VERSION 1
#define APPEX_BOOTFAST_3B_INPUT_MAGIC 0x4150505842463342ULL
#define APPEX_BOOTFAST_3B_ACK_MAGIC 0x33424C41484C5421ULL
#define STATUS_ACCESS_DENIED_32 0xC0000022u

typedef struct _APPEX_BOOTFAST_3B_INPUT {
    uint32_t Version;
    uint32_t Size;
    uint64_t Magic;
    uint64_t AckMagic;
    uint32_t EnableOnce;
    uint32_t AcknowledgeRisk;
    uint32_t RequireCpu0Only;
    uint32_t RequireOneVmlaunch;
    uint32_t RequireOneHltExit;
    uint32_t RequireNoVmresume;
    uint32_t RequireNoLoop;
    uint32_t RequireNo4Hlt;
} APPEX_BOOTFAST_3B_INPUT;

typedef struct _APPEX_BOOTFAST_3B_RESULT {
    uint32_t Version;
    uint32_t Size;
    uint32_t GateInitial;
    uint32_t HardBlockInitial;
    uint32_t CpuIndex;
    uint32_t PassiveLevelObserved;
    uint32_t AffinityPinned;
    uint32_t VmxonAttempted;
    uint32_t VmxonSucceeded;
    uint32_t VmcsAllocated;
    uint32_t VmclearAttempted;
    uint32_t VmclearSucceeded;
    uint32_t VmptrldAttempted;
    uint32_t VmptrldSucceeded;
    uint32_t VmwriteAttempted;
    uint32_t VmwriteSucceeded;
    uint32_t VmwriteFailedCount;
    uint32_t VmlaunchAttempted;
    uint32_t VmlaunchSucceeded;
    uint32_t VmexitObserved;
    uint32_t VmexitReason;
    uint32_t HltExitObserved;
    uint32_t VmresumeAttempted;
    uint32_t VmxoffAttempted;
    uint32_t VmxoffSucceeded;
    uint32_t CleanupStarted;
    uint32_t CleanupCompleted;
    uint32_t ResourcesFreed;
    uint32_t GateFinal;
    uint32_t HardBlockFinal;
    int32_t Status;
    uint32_t AbortReason;
    uint64_t VmInstructionError;
    uint64_t ExitQualification;
    uint64_t GuestRip;
    uint64_t GuestRsp;
} APPEX_BOOTFAST_3B_RESULT;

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

static bool Call3b(const APPEX_BOOTFAST_3B_INPUT* input, APPEX_BOOTFAST_3B_RESULT* result)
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
    ok = DeviceIoControl(driver, IOCTL_APPEX_BOOTFAST_3B_VMCS_VMLAUNCH_1HLT,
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

static APPEX_BOOTFAST_3B_INPUT EnabledInput()
{
    APPEX_BOOTFAST_3B_INPUT input;
    std::memset(&input, 0, sizeof(input));
    input.Version = APPEX_BOOTFAST_3B_VERSION;
    input.Size = sizeof(input);
    input.Magic = APPEX_BOOTFAST_3B_INPUT_MAGIC;
    input.AckMagic = APPEX_BOOTFAST_3B_ACK_MAGIC;
    input.EnableOnce = 1;
    input.AcknowledgeRisk = 1;
    input.RequireCpu0Only = 1;
    input.RequireOneVmlaunch = 1;
    input.RequireOneHltExit = 1;
    input.RequireNoVmresume = 1;
    input.RequireNoLoop = 1;
    input.RequireNo4Hlt = 1;
    return input;
}

static void PrintResult(const APPEX_BOOTFAST_3B_RESULT& r)
{
    std::printf("Version=%u Size=%u Status=0x%08X Abort=%u VmInstructionError=0x%llX\n",
                r.Version, r.Size, (uint32_t)r.Status, r.AbortReason,
                (unsigned long long)r.VmInstructionError);
    std::printf("GateInitial=%u HardBlockInitial=%u GateFinal=%u HardBlockFinal=%u\n",
                r.GateInitial, r.HardBlockInitial, r.GateFinal, r.HardBlockFinal);
    std::printf("CpuIndex=%u Passive=%u AffinityPinned=%u\n",
                r.CpuIndex, r.PassiveLevelObserved, r.AffinityPinned);
    std::printf("VMXON=%u/%u VMCS=%u VMCLEAR=%u/%u VMPTRLD=%u/%u\n",
                r.VmxonAttempted, r.VmxonSucceeded, r.VmcsAllocated,
                r.VmclearAttempted, r.VmclearSucceeded,
                r.VmptrldAttempted, r.VmptrldSucceeded);
    std::printf("VMWRITE=%u/%u failed=%u VMLAUNCH=%u/%u\n",
                r.VmwriteAttempted, r.VmwriteSucceeded, r.VmwriteFailedCount,
                r.VmlaunchAttempted, r.VmlaunchSucceeded);
    std::printf("VMEXIT=%u reason=%u HLT=%u VmresumeAttempted=%u\n",
                r.VmexitObserved, r.VmexitReason, r.HltExitObserved,
                r.VmresumeAttempted);
    std::printf("VMXOFF=%u/%u Cleanup=%u/%u ResourcesFreed=%u\n",
                r.VmxoffAttempted, r.VmxoffSucceeded,
                r.CleanupStarted, r.CleanupCompleted, r.ResourcesFreed);
    std::printf("GuestRip=0x%llX GuestRsp=0x%llX ExitQualification=0x%llX\n",
                (unsigned long long)r.GuestRip,
                (unsigned long long)r.GuestRsp,
                (unsigned long long)r.ExitQualification);
}

static void ValidateBlocked(const APPEX_BOOTFAST_3B_RESULT& r)
{
    Check(r.Version == APPEX_BOOTFAST_3B_VERSION, "version");
    Check(r.Size == sizeof(APPEX_BOOTFAST_3B_RESULT), "size");
    Check(r.GateInitial == 0, "gate initially closed");
    Check(r.HardBlockInitial == 1, "hardblock initially active");
    Check((uint32_t)r.Status == STATUS_ACCESS_DENIED_32, "blocked access denied");
    Check(r.VmxonAttempted == 0, "blocked vmxon not attempted");
    Check(r.VmlaunchAttempted == 0, "blocked vmlaunch not attempted");
    Check(r.VmresumeAttempted == 0, "blocked vmresume not attempted");
    Check(r.GateFinal == 0, "blocked gate final closed");
    Check(r.HardBlockFinal == 1, "blocked hardblock final active");
}

static void ValidateEnabled(const APPEX_BOOTFAST_3B_RESULT& r)
{
    Check(r.VmxonAttempted == 1, "vmxon attempted");
    Check(r.VmxonSucceeded == 1, "vmxon succeeded");
    Check(r.VmcsAllocated == 1, "vmcs allocated");
    Check(r.VmclearAttempted == 1, "vmclear attempted");
    Check(r.VmclearSucceeded == 1, "vmclear succeeded");
    Check(r.VmptrldAttempted == 1, "vmptrld attempted");
    Check(r.VmptrldSucceeded == 1, "vmptrld succeeded");
    Check(r.VmwriteAttempted > 0, "vmwrite attempted");
    Check(r.VmwriteSucceeded == r.VmwriteAttempted, "all vmwrites succeeded");
    Check(r.VmwriteFailedCount == 0, "no vmwrite failures");
    Check(r.VmlaunchAttempted == 1, "vmlaunch attempted");
    Check(r.VmlaunchSucceeded == 1, "vmlaunch succeeded");
    Check(r.VmexitObserved == 1, "vmexit observed");
    Check(r.VmexitReason == 12, "hlt exit reason");
    Check(r.HltExitObserved == 1, "hlt observed");
    Check(r.VmresumeAttempted == 0, "vmresume not attempted");
    Check(r.VmxoffAttempted == 1, "vmxoff attempted");
    Check(r.VmxoffSucceeded == 1, "vmxoff succeeded");
    Check(r.CleanupCompleted == 1, "cleanup completed");
    Check(r.ResourcesFreed == 1, "resources freed");
    Check(r.GateFinal == 0, "enabled gate final closed");
    Check(r.HardBlockFinal == 1, "enabled hardblock final active");
}

static int RunBlocked()
{
    APPEX_BOOTFAST_3B_RESULT result;
    Check(Call3b(nullptr, &result), "blocked ioctl call");
    PrintResult(result);
    ValidateBlocked(result);
    return g_failed == 0 ? 0 : 1;
}

static int RunEnabledOnce()
{
    APPEX_BOOTFAST_3B_INPUT input = EnabledInput();
    APPEX_BOOTFAST_3B_RESULT result;
    DWORD_PTR previousAffinity = SetThreadAffinityMask(GetCurrentThread(), 1);
    Check(previousAffinity != 0, "thread pinned to cpu0");
    Check(Call3b(&input, &result), "enabled ioctl call");
    PrintResult(result);
    ValidateEnabled(result);
    if (previousAffinity != 0) {
        SetThreadAffinityMask(GetCurrentThread(), previousAffinity);
    }
    return g_failed == 0 ? 0 : 1;
}

static int RunPostState()
{
    APPEX_BOOTFAST_3B_RESULT result;
    Check(Call3b(nullptr, &result), "post-state ioctl call");
    PrintResult(result);
    ValidateBlocked(result);
    return g_failed == 0 ? 0 : 1;
}

static std::string ReadText(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::string();
    }
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

static int RunSourceAudit()
{
    const char* paths[] = {
        "../../driver/appexhyper/appex_bootfast_vmx.c",
        "../../driver/appexhyper/inc/appex_bootfast_vmx.h",
        "test_bootfast3b_vmcs_vmlaunch_1hlt.cpp"
    };
    const std::string forbidden[] = {
        std::string("__vmx") + "_vmresume",
        std::string("g_") + "54j",
        std::string("54") + "J",
        std::string("4") + "HLT",
        std::string("four ") + "hlt"
    };

    for (const char* path : paths) {
        std::string text = ReadText(path);
        Check(!text.empty(), "source readable");
        for (const auto& token : forbidden) {
            Check(text.find(token) == std::string::npos, "forbidden dependency absent");
        }
    }
    return g_failed == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    int rc = 2;

    if (argc != 2) {
        std::printf("usage: test_bootfast3b_vmcs_vmlaunch_1hlt.exe --blocked|--enabled-once|--post-state|--source-audit|--full\n");
        return 2;
    }

    if (std::strcmp(argv[1], "--blocked") == 0) rc = RunBlocked();
    else if (std::strcmp(argv[1], "--enabled-once") == 0) rc = RunEnabledOnce();
    else if (std::strcmp(argv[1], "--post-state") == 0) rc = RunPostState();
    else if (std::strcmp(argv[1], "--source-audit") == 0) rc = RunSourceAudit();
    else if (std::strcmp(argv[1], "--full") == 0) {
        std::printf("--full intentionally runs source audit only; enabled runtime stays manual and one-shot.\n");
        rc = RunSourceAudit();
    } else {
        std::printf("unknown mode: %s\n", argv[1]);
        rc = 2;
    }

    std::printf("passed=%d failed=%d\n", g_passed, g_failed);
    std::printf("RESULT: %s\n", (rc == 0 && g_failed == 0) ? "PASS" : "FAIL");
    return (rc == 0 && g_failed == 0) ? 0 : rc;
}
