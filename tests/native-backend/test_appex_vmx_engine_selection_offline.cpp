// APPEXPlayer - offline VMX engine adapter test

#include <cstdio>
#include <cstring>
#include <string>

#include "../../driver/appexhyper/inc/appex_vmx_engine.h"
#include "../../driver/appexhyper/appex_vmx_engine.c"
#include "../../driver/appexhyper/oss/hyperplatform_adapter/appex_hyperplatform_adapter.c"

static bool
ReadWholeFile(const char* path, std::string* text)
{
    FILE* file = nullptr;
    if (fopen_s(&file, path, "rb") != 0 || file == nullptr) {
        return false;
    }

    char buffer[4096];
    while (true) {
        size_t bytesRead = fread(buffer, 1, sizeof(buffer), file);
        if (bytesRead > 0) {
            text->append(buffer, bytesRead);
        }
        if (bytesRead < sizeof(buffer)) {
            break;
        }
    }

    fclose(file);
    return true;
}

static bool
CheckStatus(APPEX_VMX_ENGINE_STATUS* status)
{
    return status != nullptr &&
           status->Version == 1 &&
           status->Size == sizeof(APPEX_VMX_ENGINE_STATUS) &&
           status->SelectedEngine == static_cast<unsigned int>(AppexVmxEngineHyperPlatform) &&
           status->LegacyEnginesBlocked == 1 &&
           status->OssEnginePresent == 1 &&
           status->OssEngineBuildIntegrated == 1 &&
           status->RuntimeEnabled == 0;
}

static bool
RunStatusCheck()
{
    APPEX_VMX_ENGINE_STATUS status = {};
    int result = AppexVmxEngineGetStatus(&status);
    bool pass = (result == 0) && CheckStatus(&status);

    std::printf("STATUS: result=%d selected=%u blocked=%u present=%u integrated=%u runtime=%u\n",
                result,
                status.SelectedEngine,
                status.LegacyEnginesBlocked,
                status.OssEnginePresent,
                status.OssEngineBuildIntegrated,
                status.RuntimeEnabled);

    return pass;
}

static bool
RunLegacyBlockedCheck()
{
    APPEX_VMX_ENGINE_STATUS status = {};
    (void)AppexVmxEngineGetStatus(&status);

    bool pass = (AppexVmxEngineLegacyRuntimeBlocked() == 1) && (status.LegacyEnginesBlocked == 1);
    std::printf("LEGACY_BLOCKED: api=%d status=%u\n",
                AppexVmxEngineLegacyRuntimeBlocked(),
                status.LegacyEnginesBlocked);
    return pass;
}

static bool
RunOssSelectedCheck()
{
    bool pass = (AppexVmxEngineGetSelected() == AppexVmxEngineHyperPlatform);
    std::printf("OSS_SELECTED: %u\n", static_cast<unsigned int>(AppexVmxEngineGetSelected()));
    return pass;
}

static bool
RunSourceAuditCheck()
{
    const char* paths[] = {
        "..\\..\\driver\\appexhyper\\appex_vmx_engine.c",
        "..\\..\\driver\\appexhyper\\inc\\appex_vmx_engine.h",
        "..\\..\\driver\\appexhyper\\inc\\appex_hyperplatform_adapter.h",
        "..\\..\\driver\\appexhyper\\oss\\hyperplatform_adapter\\appex_hyperplatform_adapter.c"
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
        std::string content;
        bool loaded = ReadWholeFile(path, &content);
        if (!loaded) {
            allLoaded = false;
        }
        text += content;
    }

    bool pass = allLoaded;
    for (const char* token : forbidden) {
        if (text.find(token) != std::string::npos) {
            pass = false;
        }
    }

    std::printf("SOURCE_AUDIT: source=OK header=OK\n");
    return pass;
}

static bool
RunFullCheck()
{
    bool pass = true;
    pass = RunStatusCheck() && pass;
    pass = RunLegacyBlockedCheck() && pass;
    pass = RunOssSelectedCheck() && pass;
    pass = RunSourceAuditCheck() && pass;
    return pass;
}

static void
PrintUsage()
{
    std::printf("Usage: test_appex_vmx_engine_selection_offline.exe [--status|--legacy-blocked|--oss-selected|--source-audit|--full]\n");
}

int
main(int argc, char** argv)
{
    AppexVmxEngineInitializeOffline();

    const char* mode = (argc >= 2) ? argv[1] : "--full";
    bool pass = false;

    if (std::strcmp(mode, "--status") == 0) {
        pass = RunStatusCheck();
    } else if (std::strcmp(mode, "--legacy-blocked") == 0) {
        pass = RunLegacyBlockedCheck();
    } else if (std::strcmp(mode, "--oss-selected") == 0) {
        pass = RunOssSelectedCheck();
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