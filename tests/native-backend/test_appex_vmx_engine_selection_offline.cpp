// APPEXPlayer - offline VMX engine adapter test

#include <cstdio>
#include <cstring>
#include <string>

#include "../../driver/appexhyper/inc/appex_vmx_engine.h"
#include "../../driver/appexhyper/appex_vmx_engine.c"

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
           status->OssEngineBuildIntegrated == 0 &&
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
    const char* sourcePath = "..\\..\\driver\\appexhyper\\appex_vmx_engine.c";
    const char* headerPath = "..\\..\\driver\\appexhyper\\inc\\appex_vmx_engine.h";
    const char* forbidden[] = {
        "__vmx_",
        "VMXON",
        "VMLAUNCH",
        "VMREAD",
        "VMRESUME",
        "0x8F3"
    };

    std::string sourceText;
    std::string headerText;
    bool sourceLoaded = ReadWholeFile(sourcePath, &sourceText);
    bool headerLoaded = ReadWholeFile(headerPath, &headerText);
    bool pass = sourceLoaded && headerLoaded;

    for (const char* token : forbidden) {
        if (sourceText.find(token) != std::string::npos || headerText.find(token) != std::string::npos) {
            pass = false;
        }
    }

    std::printf("SOURCE_AUDIT: source=%s header=%s\n",
                sourceLoaded ? "OK" : "FAIL",
                headerLoaded ? "OK" : "FAIL");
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