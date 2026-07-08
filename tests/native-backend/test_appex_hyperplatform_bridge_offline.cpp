#include <cstdio>
#include <cstring>
#include <string>

#include "../../driver/appexhyper/inc/appex_hyperplatform_bridge.h"
#include "../../driver/appexhyper/oss/hyperplatform_adapter/appex_hyperplatform_bridge.c"

static bool
RunStatusCheck()
{
    int compiled = AppexHyperPlatformBridgeIsCompiled();
    int linked = AppexHyperPlatformBridgeRuntimeLinked();
    bool pass = (compiled == 1) && (linked == 0);

    std::printf("STATUS: compiled=%d linked=%d\n", compiled, linked);
    return pass;
}

static bool
RunStrategyCheck()
{
    int strategy = AppexHyperPlatformBridgeGetPlannedStrategy();
    bool pass = (strategy == APPEX_HP_BRIDGE_STRATEGY_C);

    std::printf("STRATEGY: strategy=%d (C=%d)\n", strategy, APPEX_HP_BRIDGE_STRATEGY_C);
    return pass;
}

static bool
RunRuntimeDisabledCheck()
{
    int vmxon = AppexHyperPlatformBridgeCanCallVmxon();
    int vmlaunch = AppexHyperPlatformBridgeCanCallVmlaunch();
    int linked = AppexHyperPlatformBridgeRuntimeLinked();
    bool pass = (vmxon == 0) && (vmlaunch == 0) && (linked == 0);

    std::printf("RUNTIME_DISABLED: vmxon=%d vmlaunch=%d linked=%d\n",
                vmxon, vmlaunch, linked);
    return pass;
}

static bool
RunSourceAuditCheck()
{
    const char* paths[] = {
        "..\\..\\driver\\appexhyper\\inc\\appex_hyperplatform_bridge.h",
        "..\\..\\driver\\appexhyper\\oss\\hyperplatform_adapter\\appex_hyperplatform_bridge.c"
    };
    const char* forbidden[] = {
        "__vmx_on",
        "__vmx_vmlaunch",
        "__vmx_vmread",
        "__vmx_vmresume",
        "VmInitialization(",
        "VmLaunch(",
        "VmTermination(",
        "VmmVmExitHandler(",
        "0x8F3",
        "0x8F5",
        "runtime_1hlt",
        "__vmx_vmcall"
    };

    bool allLoaded = true;
    std::string text;
    for (const char* path : paths) {
        FILE* file = nullptr;
        if (fopen_s(&file, path, "rb") != 0 || file == nullptr) {
            allLoaded = false;
            continue;
        }
        char buf[4096];
        while (true) {
            size_t n = fread(buf, 1, sizeof(buf), file);
            if (n > 0) text.append(buf, n);
            if (n < sizeof(buf)) break;
        }
        fclose(file);
    }

    bool pass = allLoaded;
    for (const char* token : forbidden) {
        if (text.find(token) != std::string::npos) {
            pass = false;
        }
    }

    std::printf("SOURCE_AUDIT: allLoaded=%d pass=%d\n", allLoaded ? 1 : 0, pass ? 1 : 0);
    return pass;
}

static bool
RunFullCheck()
{
    bool pass = true;
    pass = RunStatusCheck() && pass;
    pass = RunStrategyCheck() && pass;
    pass = RunRuntimeDisabledCheck() && pass;
    pass = RunSourceAuditCheck() && pass;
    return pass;
}

static void
PrintUsage()
{
    std::printf("Usage: test_appex_hyperplatform_bridge_offline.exe "
                "[--status|--strategy|--runtime-disabled|--source-audit|--full]\n");
}

int
main(int argc, char** argv)
{
    const char* mode = (argc >= 2) ? argv[1] : "--full";
    bool pass = false;

    if (std::strcmp(mode, "--status") == 0) {
        pass = RunStatusCheck();
    } else if (std::strcmp(mode, "--strategy") == 0) {
        pass = RunStrategyCheck();
    } else if (std::strcmp(mode, "--runtime-disabled") == 0) {
        pass = RunRuntimeDisabledCheck();
    } else if (std::strcmp(mode, "--source-audit") == 0) {
        pass = RunSourceAuditCheck();
    } else if (std::strcmp(mode, "--full") == 0) {
        pass = RunFullCheck();
    } else {
        PrintUsage();
        return 1;
    }

    std::printf("%s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
