#define APPEX_BOOTFAST_USERMODE_TEST 1

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "../../driver/appexhyper/appex_bootfast_vmx.c"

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

static bool StatusOk(NTSTATUS status)
{
    return status >= 0;
}

static APPEX_BOOTFAST_VCPU MakeInitialized()
{
    APPEX_BOOTFAST_VCPU vcpu;
    NTSTATUS status = AppexBootfastVcpuInitialize(&vcpu, 0);
    Check(StatusOk(status), "initialize status");
    Check(AppexBootfastVcpuValidate(&vcpu) == TRUE, "validate initialized vcpu");
    Check(vcpu.CpuIndex == 0, "cpu index retained");
    Check(vcpu.VmxonAttempted == 0, "init vmxon attempted zero");
    Check(vcpu.VmlaunchAttempted == 0, "init vmlaunch attempted zero");
    Check(vcpu.VmresumeAttempted == 0, "init vmresume attempted zero");
    return vcpu;
}

static void Cleanup(APPEX_BOOTFAST_VCPU* vcpu)
{
    AppexBootfastVcpuCleanupOffline(vcpu);
}

static void TestInit()
{
    APPEX_BOOTFAST_VCPU vcpu = MakeInitialized();
    Check(vcpu.Magic == APPEX_BOOTFAST_VMX_MAGIC, "magic");
    Check(vcpu.Version == APPEX_BOOTFAST_VMX_VERSION, "version");
    Check(vcpu.Initialized == 1, "initialized flag");
    Check(vcpu.ReadyForVmxon == 0, "not ready before region");
    Cleanup(&vcpu);
}

static void TestVmxonRegion()
{
    APPEX_BOOTFAST_VCPU vcpu = MakeInitialized();
    Check(!StatusOk(AppexBootfastPrepareVmxonRegionOffline(&vcpu, 0)), "revision id required");
    Check(StatusOk(AppexBootfastPrepareVmxonRegionOffline(&vcpu, 0x1234)), "vmxon region prep");
    Check(vcpu.VmxonPrepared == 1, "vmxon prepared");
    Check(vcpu.Vmxon.Valid == 1, "vmxon valid");
    Check(vcpu.Vmxon.Va != nullptr, "vmxon va");
    Check(vcpu.Vmxon.Pa.QuadPart != 0, "vmxon pa");
    Check(vcpu.ReadyForVmxon == 1, "ready for vmxon");
    Check(vcpu.ReadyForVmcsSetup == 0, "not ready for vmcs setup");
    Cleanup(&vcpu);
}

static void TestVmcsRegion()
{
    APPEX_BOOTFAST_VCPU vcpu = MakeInitialized();
    Check(StatusOk(AppexBootfastPrepareVmxonRegionOffline(&vcpu, 0x1234)), "vmxon first");
    Check(!StatusOk(AppexBootfastPrepareVmcsRegionOffline(&vcpu, 0)), "vmcs revision id required");
    Check(StatusOk(AppexBootfastPrepareVmcsRegionOffline(&vcpu, 0x1234)), "vmcs region prep");
    Check(vcpu.VmcsPrepared == 1, "vmcs prepared");
    Check(vcpu.Vmcs.Valid == 1, "vmcs valid");
    Check(vcpu.ReadyForVmcsSetup == 0, "host state still required");
    Cleanup(&vcpu);
}

static void TestHostState()
{
    APPEX_BOOTFAST_VCPU vcpu = MakeInitialized();
    Check(StatusOk(AppexBootfastPrepareVmxonRegionOffline(&vcpu, 0x1234)), "vmxon first");
    Check(StatusOk(AppexBootfastPrepareVmcsRegionOffline(&vcpu, 0x1234)), "vmcs second");
    Check(StatusOk(AppexBootfastPrepareHostStateOffline(&vcpu)), "host state prep");
    Check(vcpu.HostStatePrepared == 1, "host prepared");
    Check(vcpu.HostStackVa != nullptr, "host stack allocated");
    Check(vcpu.HostStackSize == APPEX_BOOTFAST_HOST_STACK_SIZE, "host stack size");
    Check(vcpu.HostRsp != 0, "host rsp");
    Check(vcpu.ReadyForVmcsSetup == 1, "ready for vmcs setup");
    Check(vcpu.ReadyForVmlaunch == 0, "not ready for launch");
    Cleanup(&vcpu);
}

static void TestGuestState()
{
    APPEX_BOOTFAST_VCPU vcpu = MakeInitialized();
    Check(!StatusOk(AppexBootfastPrepareGuestStateOffline(&vcpu, 0, 0x3000)), "guest rip required");
    Check(StatusOk(AppexBootfastPrepareGuestStateOffline(&vcpu, 0x2000, 0x3000)), "guest state prep");
    Check(vcpu.GuestStatePrepared == 1, "guest prepared");
    Check(vcpu.Guest.Rip == 0x2000, "guest rip");
    Check(vcpu.Guest.Rsp == 0x3000, "guest rsp");
    Check(vcpu.Guest.Rflags == 0x2, "guest rflags");
    Check(vcpu.GuestMemoryVa != nullptr, "guest memory allocated");
    Check(vcpu.GuestMemorySize == APPEX_BOOTFAST_GUEST_MEM_SIZE, "guest memory size");
    Cleanup(&vcpu);
}

static void PrepareFull(APPEX_BOOTFAST_VCPU* vcpu)
{
    Check(StatusOk(AppexBootfastPrepareVmxonRegionOffline(vcpu, 0x1234)), "prep vmxon");
    Check(StatusOk(AppexBootfastPrepareVmcsRegionOffline(vcpu, 0x1234)), "prep vmcs");
    Check(StatusOk(AppexBootfastPrepareHostStateOffline(vcpu)), "prep host");
    Check(StatusOk(AppexBootfastPrepareGuestStateOffline(vcpu, 0x2000, 0x3000)), "prep guest");
}

static void TestControls()
{
    APPEX_BOOTFAST_VCPU vcpu = MakeInitialized();
    Check(!StatusOk(AppexBootfastPrepareControlsOffline(&vcpu)), "controls require state");
    PrepareFull(&vcpu);
    Check(StatusOk(AppexBootfastPrepareControlsOffline(&vcpu)), "controls prep");
    Check(vcpu.ControlsPrepared == 1, "controls prepared");
    Check(vcpu.ReadyForVmlaunch == 1, "ready for launch");
    Cleanup(&vcpu);
}

static void TestReadiness()
{
    APPEX_BOOTFAST_VCPU vcpu = MakeInitialized();
    Check(AppexBootfastIsReadyForVmxon(&vcpu) == FALSE, "initial not ready vmxon");
    Check(StatusOk(AppexBootfastPrepareVmxonRegionOffline(&vcpu, 0x1234)), "prep vmxon");
    Check(AppexBootfastIsReadyForVmxon(&vcpu) == TRUE, "ready vmxon after region");
    Check(AppexBootfastIsReadyForVmcsSetup(&vcpu) == FALSE, "vmcs setup waits");
    Check(StatusOk(AppexBootfastPrepareVmcsRegionOffline(&vcpu, 0x1234)), "prep vmcs");
    Check(AppexBootfastIsReadyForVmcsSetup(&vcpu) == FALSE, "host waits");
    Check(StatusOk(AppexBootfastPrepareHostStateOffline(&vcpu)), "prep host");
    Check(AppexBootfastIsReadyForVmcsSetup(&vcpu) == TRUE, "ready vmcs setup");
    Check(AppexBootfastIsReadyForVmlaunch(&vcpu) == FALSE, "launch waits");
    Check(StatusOk(AppexBootfastPrepareGuestStateOffline(&vcpu, 0x2000, 0x3000)), "prep guest");
    Check(AppexBootfastIsReadyForVmlaunch(&vcpu) == FALSE, "controls wait");
    Check(StatusOk(AppexBootfastPrepareControlsOffline(&vcpu)), "prep controls");
    Check(AppexBootfastIsReadyForVmlaunch(&vcpu) == TRUE, "ready launch");
    Cleanup(&vcpu);
}

static void TestCleanup()
{
    APPEX_BOOTFAST_VCPU vcpu = MakeInitialized();
    PrepareFull(&vcpu);
    Check(StatusOk(AppexBootfastPrepareControlsOffline(&vcpu)), "controls");
    Cleanup(&vcpu);
    Check(vcpu.CleanupStarted == 1, "cleanup started");
    Check(vcpu.CleanupCompleted == 1, "cleanup completed");
    Check(vcpu.ResourcesFreed == 1, "resources freed");
    Check(vcpu.Vmxon.Va == nullptr, "vmxon freed");
    Check(vcpu.Vmcs.Va == nullptr, "vmcs freed");
    Check(vcpu.HostStackVa == nullptr, "host stack freed");
    Check(vcpu.GuestMemoryVa == nullptr, "guest memory freed");
    Cleanup(&vcpu);
    Check(vcpu.CleanupCompleted == 1, "cleanup idempotent");
}

static void TestInvalidInputs()
{
    APPEX_BOOTFAST_VCPU vcpu;
    Check(!StatusOk(AppexBootfastVcpuInitialize(nullptr, 0)), "null init fails");
    std::memset(&vcpu, 0, sizeof(vcpu));
    Check(AppexBootfastVcpuValidate(nullptr) == FALSE, "null validate fails");
    Check(AppexBootfastVcpuValidate(&vcpu) == FALSE, "zero validate fails");
    Check(!StatusOk(AppexBootfastPrepareVmxonRegionOffline(nullptr, 1)), "null vmxon fails");
    Check(!StatusOk(AppexBootfastPrepareVmcsRegionOffline(nullptr, 1)), "null vmcs fails");
    Check(!StatusOk(AppexBootfastPrepareHostStateOffline(nullptr)), "null host fails");
    Check(!StatusOk(AppexBootfastPrepareGuestStateOffline(nullptr, 1, 1)), "null guest fails");
    Check(!StatusOk(AppexBootfastPrepareControlsOffline(nullptr)), "null controls fails");
}

static std::string ReadText(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::string();
    }
    return std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

static void CheckAbsentToken(const std::string& text, const std::string& token, const char* name)
{
    Check(text.find(token) == std::string::npos, name);
}

static void TestSourceAudit()
{
    const char* paths[] = {
        "../../driver/appexhyper/appex_bootfast_vmx.c",
        "../../driver/appexhyper/inc/appex_bootfast_vmx.h",
        "test_bootfast2_vmx_lifecycle_offline.cpp"
    };
    const std::string forbidden[] = {
        std::string("__vmx") + "_on",
        std::string("__vmx") + "_vmlaunch",
        std::string("__vmx") + "_vmresume",
        std::string("__vmx") + "_vmwrite",
        std::string("Device") + "IoControl",
        std::string("Create") + "File"
    };

    for (const char* path : paths) {
        std::string text = ReadText(path);
        Check(!text.empty(), "source file readable");
        for (const std::string& token : forbidden) {
            CheckAbsentToken(text, token, "forbidden source token absent");
        }
    }
}

static void TestFull()
{
    TestInit();
    TestVmxonRegion();
    TestVmcsRegion();
    TestHostState();
    TestGuestState();
    TestControls();
    TestReadiness();
    TestCleanup();
    TestInvalidInputs();
    TestSourceAudit();
}

static bool RunMode(const char* mode)
{
    if (std::strcmp(mode, "--init") == 0) TestInit();
    else if (std::strcmp(mode, "--vmxon-region") == 0) TestVmxonRegion();
    else if (std::strcmp(mode, "--vmcs-region") == 0) TestVmcsRegion();
    else if (std::strcmp(mode, "--host-state") == 0) TestHostState();
    else if (std::strcmp(mode, "--guest-state") == 0) TestGuestState();
    else if (std::strcmp(mode, "--controls") == 0) TestControls();
    else if (std::strcmp(mode, "--readiness") == 0) TestReadiness();
    else if (std::strcmp(mode, "--cleanup") == 0) TestCleanup();
    else if (std::strcmp(mode, "--invalid-inputs") == 0) TestInvalidInputs();
    else if (std::strcmp(mode, "--source-audit") == 0) TestSourceAudit();
    else if (std::strcmp(mode, "--full") == 0) TestFull();
    else return false;
    return true;
}

int main(int argc, char** argv)
{
    if (argc != 2 || !RunMode(argv[1])) {
        std::printf("usage: test_bootfast2_vmx_lifecycle_offline.exe --init|--vmxon-region|--vmcs-region|--host-state|--guest-state|--controls|--readiness|--cleanup|--invalid-inputs|--source-audit|--full\n");
        return 2;
    }

    std::printf("passed=%d failed=%d\n", g_passed, g_failed);
    std::printf("RESULT: %s\n", g_failed == 0 ? "PASS" : "FAIL");
    return g_failed == 0 ? 0 : 1;
}
