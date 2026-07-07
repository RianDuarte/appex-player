// APPEXPlayer - BOOTFAST-3A VMXON/VMXOFF minimal runtime test.
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#define APPEX_USERMODE_PATH "\\\\.\\AppexHyper"
#define IOCTL_APPEX_BOOTFAST_3A_VMXON_VMXOFF CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8F0, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define APPEX_BOOTFAST_3A_VERSION 1
#define APPEX_BOOTFAST_3A_INPUT_MAGIC 0x4150505842463341ULL
#define APPEX_BOOTFAST_3A_ACK_MAGIC 0x3341564D584F4E21ULL

typedef struct _APPEX_BOOTFAST_3A_INPUT {
    uint32_t Version;
    uint32_t Size;
    uint64_t Magic;
    uint64_t AckMagic;
    uint32_t EnableOnce;
    uint32_t AcknowledgeRisk;
    uint32_t RequireCpu0Only;
    uint32_t RequireNoVmlaunch;
    uint32_t RequireNoVmresume;
    uint32_t RequireNoVmwrite;
} APPEX_BOOTFAST_3A_INPUT;

typedef struct _APPEX_BOOTFAST_3A_RESULT {
    uint32_t Version;
    uint32_t Size;
    uint32_t GateInitial;
    uint32_t HardBlockInitial;
    uint32_t CpuIndex;
    uint32_t PassiveLevelObserved;
    uint32_t AffinityPinned;
    uint32_t VmxonAttempted;
    uint32_t VmxonSucceeded;
    uint32_t VmxoffAttempted;
    uint32_t VmxoffSucceeded;
    uint32_t VmlaunchAttempted;
    uint32_t VmresumeAttempted;
    uint32_t VmwriteAttempted;
    uint32_t VmexitObserved;
    uint32_t CleanupStarted;
    uint32_t CleanupCompleted;
    uint32_t ResourcesFreed;
    uint32_t GateFinal;
    uint32_t HardBlockFinal;
    int32_t Status;
    uint32_t AbortReason;
} APPEX_BOOTFAST_3A_RESULT;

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

static bool Call3a(const APPEX_BOOTFAST_3A_INPUT* input, APPEX_BOOTFAST_3A_RESULT* result)
{
    HANDLE driver = OpenDriver();
    DWORD bytesReturned = 0;
    BOOL ok;
    DWORD inputSize = input != nullptr ? sizeof(*input) : 0;

    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("CreateFile failed: %lu\n", GetLastError());
        return false;
    }

    std::memset(result, 0, sizeof(*result));
    ok = DeviceIoControl(driver, IOCTL_APPEX_BOOTFAST_3A_VMXON_VMXOFF,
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

static APPEX_BOOTFAST_3A_INPUT EnabledInput()
{
    APPEX_BOOTFAST_3A_INPUT input;
    std::memset(&input, 0, sizeof(input));
    input.Version = APPEX_BOOTFAST_3A_VERSION;
    input.Size = sizeof(input);
    input.Magic = APPEX_BOOTFAST_3A_INPUT_MAGIC;
    input.AckMagic = APPEX_BOOTFAST_3A_ACK_MAGIC;
    input.EnableOnce = 1;
    input.AcknowledgeRisk = 1;
    input.RequireCpu0Only = 1;
    input.RequireNoVmlaunch = 1;
    input.RequireNoVmresume = 1;
    input.RequireNoVmwrite = 1;
    return input;
}

static void PrintResult(const APPEX_BOOTFAST_3A_RESULT& r)
{
    std::printf("Version=%u Size=%u Status=0x%08X Abort=%u\n", r.Version, r.Size, (uint32_t)r.Status, r.AbortReason);
    std::printf("GateInitial=%u HardBlockInitial=%u GateFinal=%u HardBlockFinal=%u\n",
                r.GateInitial, r.HardBlockInitial, r.GateFinal, r.HardBlockFinal);
    std::printf("CpuIndex=%u Passive=%u AffinityPinned=%u\n", r.CpuIndex, r.PassiveLevelObserved, r.AffinityPinned);
    std::printf("VMXON=%u/%u VMXOFF=%u/%u\n", r.VmxonAttempted, r.VmxonSucceeded,
                r.VmxoffAttempted, r.VmxoffSucceeded);
    std::printf("VMLAUNCH=%u VMRESUME=%u VMWRITE=%u VMEXIT=%u\n",
                r.VmlaunchAttempted, r.VmresumeAttempted, r.VmwriteAttempted, r.VmexitObserved);
    std::printf("Cleanup=%u/%u ResourcesFreed=%u\n", r.CleanupStarted, r.CleanupCompleted, r.ResourcesFreed);
}

static void ValidateBlocked(const APPEX_BOOTFAST_3A_RESULT& r)
{
    Check(r.Version == APPEX_BOOTFAST_3A_VERSION, "version");
    Check(r.Size == sizeof(APPEX_BOOTFAST_3A_RESULT), "size");
    Check(r.GateInitial == 0, "gate initially closed");
    Check(r.HardBlockInitial == 1, "hardblock initially active");
    Check(r.VmxonAttempted == 0, "blocked vmxon not attempted");
    Check(r.VmlaunchAttempted == 0, "blocked vmlaunch not attempted");
    Check(r.VmresumeAttempted == 0, "blocked vmresume not attempted");
    Check(r.VmwriteAttempted == 0, "blocked vmwrite not attempted");
    Check(r.GateFinal == 0, "blocked gate final closed");
    Check(r.HardBlockFinal == 1, "blocked hardblock final active");
}

static void ValidateEnabled(const APPEX_BOOTFAST_3A_RESULT& r)
{
    Check(r.VmxonAttempted == 1, "vmxon attempted");
    Check(r.VmxonSucceeded == 1, "vmxon succeeded");
    Check(r.VmxoffAttempted == 1, "vmxoff attempted");
    Check(r.VmxoffSucceeded == 1, "vmxoff succeeded");
    Check(r.VmlaunchAttempted == 0, "vmlaunch not attempted");
    Check(r.VmresumeAttempted == 0, "vmresume not attempted");
    Check(r.VmwriteAttempted == 0, "vmwrite not attempted");
    Check(r.VmexitObserved == 0, "vmexit not observed");
    Check(r.CleanupCompleted == 1, "cleanup completed");
    Check(r.ResourcesFreed == 1, "resources freed");
    Check(r.GateFinal == 0, "enabled gate final closed");
    Check(r.HardBlockFinal == 1, "enabled hardblock final active");
}

static int RunBlocked()
{
    APPEX_BOOTFAST_3A_RESULT result;
    Check(Call3a(nullptr, &result), "blocked ioctl call");
    PrintResult(result);
    ValidateBlocked(result);
    return g_failed == 0 ? 0 : 1;
}

static int RunEnabledOnce()
{
    APPEX_BOOTFAST_3A_INPUT input = EnabledInput();
    APPEX_BOOTFAST_3A_RESULT result;
    DWORD_PTR previousAffinity = SetThreadAffinityMask(GetCurrentThread(), 1);
    Check(previousAffinity != 0, "thread pinned to cpu0");
    Check(Call3a(&input, &result), "enabled ioctl call");
    PrintResult(result);
    ValidateEnabled(result);
    if (previousAffinity != 0) {
        SetThreadAffinityMask(GetCurrentThread(), previousAffinity);
    }
    return g_failed == 0 ? 0 : 1;
}

static int RunPostState()
{
    APPEX_BOOTFAST_3A_RESULT result;
    Check(Call3a(nullptr, &result), "post-state ioctl call");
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
        "test_bootfast3a_vmxon_vmxoff.cpp"
    };
    const std::string forbiddenCalls[] = {
        std::string("__vmx") + "_vmlaunch",
        std::string("__vmx") + "_vmresume",
        std::string("__vmx") + "_vmwrite"
    };

    for (const char* path : paths) {
        std::string text = ReadText(path);
        Check(!text.empty(), "source readable");
        for (const auto& token : forbiddenCalls) {
            Check(text.find(token) == std::string::npos, "forbidden VMX call absent");
        }
    }
    return g_failed == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    int rc = 2;

    if (argc != 2) {
        std::printf("usage: test_bootfast3a_vmxon_vmxoff.exe --blocked|--enabled-once|--post-state|--source-audit|--full\n");
        return 2;
    }

    if (std::strcmp(argv[1], "--blocked") == 0) rc = RunBlocked();
    else if (std::strcmp(argv[1], "--enabled-once") == 0) rc = RunEnabledOnce();
    else if (std::strcmp(argv[1], "--post-state") == 0) rc = RunPostState();
    else if (std::strcmp(argv[1], "--source-audit") == 0) rc = RunSourceAudit();
    else if (std::strcmp(argv[1], "--full") == 0) {
        std::printf("--full is intentionally disabled for BOOTFAST-3A to avoid repeating enabled runtime.\n");
        rc = 0;
    } else {
        std::printf("unknown mode: %s\n", argv[1]);
        rc = 2;
    }

    std::printf("passed=%d failed=%d\n", g_passed, g_failed);
    std::printf("RESULT: %s\n", (rc == 0 && g_failed == 0) ? "PASS" : "FAIL");
    return (rc == 0 && g_failed == 0) ? 0 : rc;
}
