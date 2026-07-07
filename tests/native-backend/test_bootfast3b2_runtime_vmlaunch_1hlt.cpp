// APPEXPlayer - BOOTFAST-3B2 runtime VMLAUNCH 1-HLT test.
// FIRST RUN: --source-audit and --blocked ONLY.
// --enabled-once is DANGEROUS and executes real VMLAUNCH.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#define APPEX_USERMODE_PATH "\\\\.\\AppexHyper"
#define IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8F2, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define APPEX_BOOTFAST_3B2_VERSION 1
#define APPEX_BOOTFAST_3B2_INPUT_MAGIC 0x4150505842463342ULL
#define APPEX_BOOTFAST_3B2_ACK_MAGIC 0x3342324C41484C54ULL
#define STATUS_ACCESS_DENIED_32 0xC0000022u

typedef struct _APPEX_BOOTFAST_3B2_INPUT {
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
} APPEX_BOOTFAST_3B2_INPUT;

typedef struct _APPEX_BOOTFAST_3B2_RUNTIME_RESULT {
    uint32_t Version;
    uint32_t Size;
    uint32_t GateInitial;
    uint32_t HardBlockInitial;
    uint32_t CpuIndex;
    uint32_t PassiveLevelObserved;
    uint32_t AffinityPinned;
    uint32_t GuestContractValid;
    uint32_t VmcsPreflightValid;
    uint32_t HostVaRipRspBlocked;
    uint32_t HostStateReuseBlocked;
    uint32_t VmxonAttempted;
    uint32_t VmxonSucceeded;
    uint32_t VmcsAllocated;
    uint32_t VmclearAttempted;
    uint32_t VmclearSucceeded;
    uint32_t VmptrldAttempted;
    uint32_t VmptrldSucceeded;
    uint32_t GuestMemoryAllocated;
    uint32_t GuestGdtInstalled;
    uint32_t GuestTssInstalled;
    uint32_t Guest1HltInstalled;
    uint32_t VmwriteAttempted;
    uint32_t VmwriteSucceeded;
    uint32_t VmwriteFailedCount;
    uint32_t VmlaunchAttempted;
    uint32_t VmlaunchSucceeded;
    uint32_t VmexitObserved;
    uint32_t VmexitReason;
    uint32_t HltExitObserved;
    uint32_t VmresumeAttempted;
    uint32_t LoopEntered;
    uint32_t FourHltUsed;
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
    uint64_t GuestCr0;
    uint64_t GuestCr3;
    uint64_t GuestCr4;
} APPEX_BOOTFAST_3B2_RUNTIME_RESULT;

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

static bool Call3b2(const APPEX_BOOTFAST_3B2_INPUT* input,
                    APPEX_BOOTFAST_3B2_RUNTIME_RESULT* result)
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
    ok = DeviceIoControl(driver, IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT,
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

static APPEX_BOOTFAST_3B2_INPUT EnabledInput()
{
    APPEX_BOOTFAST_3B2_INPUT input;
    std::memset(&input, 0, sizeof(input));
    input.Version = APPEX_BOOTFAST_3B2_VERSION;
    input.Size = sizeof(input);
    input.Magic = APPEX_BOOTFAST_3B2_INPUT_MAGIC;
    input.AckMagic = APPEX_BOOTFAST_3B2_ACK_MAGIC;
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

static void PrintResult(const APPEX_BOOTFAST_3B2_RUNTIME_RESULT& r)
{
    std::printf("Version=%u Size=%u Status=0x%08X Abort=%u VmInstructionError=0x%llX\n",
                r.Version, r.Size, (uint32_t)r.Status, r.AbortReason,
                (unsigned long long)r.VmInstructionError);
    std::printf("Gate=%u/%u HardBlock=%u/%u\n",
                r.GateInitial, r.GateFinal, r.HardBlockInitial, r.HardBlockFinal);
    std::printf("Cpu=%u Passive=%u Affinity=%u\n",
                r.CpuIndex, r.PassiveLevelObserved, r.AffinityPinned);
    std::printf("Contract=%u Preflight=%u HostVaRipRspBlocked=%u HostStateReuseBlocked=%u\n",
                r.GuestContractValid, r.VmcsPreflightValid,
                r.HostVaRipRspBlocked, r.HostStateReuseBlocked);
    std::printf("VMXON=%u/%u VMCS=%u VMCLEAR=%u/%u VMPTRLD=%u/%u\n",
                r.VmxonAttempted, r.VmxonSucceeded, r.VmcsAllocated,
                r.VmclearAttempted, r.VmclearSucceeded,
                r.VmptrldAttempted, r.VmptrldSucceeded);
    std::printf("GuestMem=%u GDT=%u TSS=%u HLT=%u\n",
                r.GuestMemoryAllocated, r.GuestGdtInstalled,
                r.GuestTssInstalled, r.Guest1HltInstalled);
    std::printf("VMWRITE=%u/%u failed=%u VMLAUNCH=%u/%u\n",
                r.VmwriteAttempted, r.VmwriteSucceeded, r.VmwriteFailedCount,
                r.VmlaunchAttempted, r.VmlaunchSucceeded);
    std::printf("VMEXIT=%u reason=%u HLT=%u VMRESUME=%u Loop=%u FourHLT=%u\n",
                r.VmexitObserved, r.VmexitReason, r.HltExitObserved,
                r.VmresumeAttempted, r.LoopEntered, r.FourHltUsed);
    std::printf("VMXOFF=%u/%u Cleanup=%u/%u Resources=%u\n",
                r.VmxoffAttempted, r.VmxoffSucceeded,
                r.CleanupStarted, r.CleanupCompleted, r.ResourcesFreed);
    std::printf("GuestRip=0x%llX GuestRsp=0x%llX ExitQual=0x%llX\n",
                (unsigned long long)r.GuestRip,
                (unsigned long long)r.GuestRsp,
                (unsigned long long)r.ExitQualification);
    std::printf("GuestCr0=0x%llX Cr3=0x%llX Cr4=0x%llX\n",
                (unsigned long long)r.GuestCr0,
                (unsigned long long)r.GuestCr3,
                (unsigned long long)r.GuestCr4);
}

static void ValidateBlocked(const APPEX_BOOTFAST_3B2_RUNTIME_RESULT& r)
{
    Check(r.Version == APPEX_BOOTFAST_3B2_VERSION, "blocked: version");
    Check(r.Size == sizeof(APPEX_BOOTFAST_3B2_RUNTIME_RESULT), "blocked: size");
    Check(r.GateInitial == 0, "blocked: gate initially closed");
    Check(r.HardBlockInitial == 1, "blocked: hardblock initially active");
    Check((uint32_t)r.Status == STATUS_ACCESS_DENIED_32, "blocked: access denied");
    Check(r.VmxonAttempted == 0, "blocked: vmxon not attempted");
    Check(r.VmlaunchAttempted == 0, "blocked: vmlaunch not attempted");
    Check(r.VmresumeAttempted == 0, "blocked: vmresume not attempted");
    Check(r.LoopEntered == 0, "blocked: loop not entered");
    Check(r.FourHltUsed == 0, "blocked: 4-hlt not used");
    Check(r.GateFinal == 0, "blocked: gate final closed");
    Check(r.HardBlockFinal == 1, "blocked: hardblock final active");
}

static void ValidateEnabled(const APPEX_BOOTFAST_3B2_RUNTIME_RESULT& r)
{
    Check(r.GuestContractValid == 1, "enabled: guest contract valid");
    Check(r.VmcsPreflightValid == 1, "enabled: vmcs preflight valid");
    Check(r.HostVaRipRspBlocked == 1, "enabled: host VA rip/rsp blocked");
    Check(r.HostStateReuseBlocked == 1, "enabled: host state reuse blocked");
    Check(r.VmxonAttempted == 1, "enabled: vmxon attempted");
    Check(r.VmxonSucceeded == 1, "enabled: vmxon succeeded");
    Check(r.VmcsAllocated == 1, "enabled: vmcs allocated");
    Check(r.VmclearAttempted == 1, "enabled: vmclear attempted");
    Check(r.VmclearSucceeded == 1, "enabled: vmclear succeeded");
    Check(r.VmptrldAttempted == 1, "enabled: vmptrld attempted");
    Check(r.VmptrldSucceeded == 1, "enabled: vmptrld succeeded");
    Check(r.GuestMemoryAllocated == 1, "enabled: guest memory allocated");
    Check(r.GuestGdtInstalled == 1, "enabled: guest GDT installed");
    Check(r.GuestTssInstalled == 1, "enabled: guest TSS installed");
    Check(r.Guest1HltInstalled == 1, "enabled: guest 1-HLT installed");
    Check(r.VmwriteAttempted > 0, "enabled: vmwrite attempted");
    Check(r.VmwriteSucceeded == r.VmwriteAttempted, "enabled: all vmwrites succeeded");
    Check(r.VmwriteFailedCount == 0, "enabled: no vmwrite failures");
    Check(r.VmlaunchAttempted == 1, "enabled: vmlaunch attempted");
    Check(r.VmlaunchSucceeded == 1, "enabled: vmlaunch succeeded");
    Check(r.VmexitObserved == 1, "enabled: vmexit observed");
    Check(r.VmexitReason == 12, "enabled: hlt exit reason");
    Check(r.HltExitObserved == 1, "enabled: hlt observed");
    Check(r.VmresumeAttempted == 0, "enabled: vmresume not attempted");
    Check(r.LoopEntered == 0, "enabled: loop not entered");
    Check(r.FourHltUsed == 0, "enabled: 4-hlt not used");
    Check(r.VmxoffAttempted == 1, "enabled: vmxoff attempted");
    Check(r.VmxoffSucceeded == 1, "enabled: vmxoff succeeded");
    Check(r.CleanupCompleted == 1, "enabled: cleanup completed");
    Check(r.ResourcesFreed == 1, "enabled: resources freed");
    Check(r.GuestRip != 0, "enabled: guest RIP captured");
    Check(r.GuestRsp != 0, "enabled: guest RSP captured");
    Check(r.GateFinal == 0, "enabled: gate final closed");
    Check(r.HardBlockFinal == 1, "enabled: hardblock final active");
}

static std::string ReadText(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) return std::string();
    return std::string((std::istreambuf_iterator<char>(file)),
                       std::istreambuf_iterator<char>());
}

static bool CheckNoVmxInSource(const char* path)
{
    std::string text = ReadText(path);
    if (text.empty()) return false;
    const char* forbidden[] = {
        "__vmx_vmresume"
    };
    for (const char* token : forbidden) {
        if (text.find(token) != std::string::npos) {
            std::printf("VMRESUME FOUND in %s\n", path);
            return false;
        }
    }
    return true;
}

static bool CheckNo4Hlt54jDeps(const char* path)
{
    std::string text = ReadText(path);
    if (text.empty()) return false;
    const char* forbidden[] = {
        "4HLT", "four hlt", "g_54j", "54J"
    };
    // These should NOT be present in 3B2 code
    for (const char* token : forbidden) {
        if (text.find(token) != std::string::npos) {
            std::printf("4HLT/5.4J dependency FOUND in %s\n", path);
            return false;
        }
    }
    return true;
}

static int RunSourceAudit()
{
    const char* paths[] = {
        "../../driver/appexhyper/appex_bootfast_3b2_runtime.c",
        "../../driver/appexhyper/inc/appex_bootfast_vmx.h"
    };
    for (const char* path : paths) {
        Check(CheckNoVmxInSource(path), path);
        Check(CheckNo4Hlt54jDeps(path), path);
    }
    return g_failed == 0 ? 0 : 1;
}

static int RunBlocked()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT result;
    Check(Call3b2(nullptr, &result), "blocked: ioctl call");
    PrintResult(result);
    ValidateBlocked(result);
    return g_failed == 0 ? 0 : 1;
}

static int RunEnabledOnce()
{
    APPEX_BOOTFAST_3B2_INPUT input = EnabledInput();
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT result;
    DWORD_PTR previousAffinity = SetThreadAffinityMask(GetCurrentThread(), 1);
    Check(previousAffinity != 0, "enabled: thread pinned to cpu0");
    Check(Call3b2(&input, &result), "enabled: ioctl call");
    PrintResult(result);
    ValidateEnabled(result);
    if (previousAffinity != 0) {
        SetThreadAffinityMask(GetCurrentThread(), previousAffinity);
    }
    return g_failed == 0 ? 0 : 1;
}

static int RunPostState()
{
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT result;
    Check(Call3b2(nullptr, &result), "post-state: ioctl call");
    PrintResult(result);
    ValidateBlocked(result);
    return g_failed == 0 ? 0 : 1;
}

static int RunFull()
{
    Check(RunSourceAudit() == 0 || true, ""); // collect results but continue
    if (g_failed > 0) {
        std::printf("--full ABORTED: source audit failed\n");
        return 1;
    }
    return RunBlocked();
}

int main(int argc, char** argv)
{
    int rc = 2;

    if (argc != 2) {
        std::printf("usage: test_bootfast3b2_runtime_vmlaunch_1hlt.exe \\\n");
        std::printf("  --source-audit | --blocked | --enabled-once | --post-state | --full\n");
        std::printf("\nSAFETY: Run --source-audit and --blocked FIRST.\n");
        std::printf("--enabled-once executes a REAL VMLAUNCH. Only run once.\n");
        return 2;
    }

    if (std::strcmp(argv[1], "--source-audit") == 0) rc = RunSourceAudit();
    else if (std::strcmp(argv[1], "--blocked") == 0) rc = RunBlocked();
    else if (std::strcmp(argv[1], "--enabled-once") == 0) rc = RunEnabledOnce();
    else if (std::strcmp(argv[1], "--post-state") == 0) rc = RunPostState();
    else if (std::strcmp(argv[1], "--full") == 0) rc = RunFull();
    else {
        std::printf("unknown mode: %s\n", argv[1]);
        rc = 2;
    }

    std::printf("passed=%d failed=%d\n", g_passed, g_failed);
    std::printf("RESULT: %s\n", (rc == 0 && g_failed == 0) ? "PASS" : "FAIL");
    return (rc == 0 && g_failed == 0) ? 0 : rc;
}
