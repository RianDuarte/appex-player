#include <cstdio>
#include <cstring>
#include <string>

#include "../../driver/appexhyper/inc/appex_hyperplatform_adapter.h"
#include "../../driver/appexhyper/oss/hyperplatform_adapter/appex_hyperplatform_adapter.c"

static bool
CheckStatus(APPEX_HYPERPLATFORM_ADAPTER_STATUS* s)
{
    return s != nullptr &&
           s->UpstreamPresent == 1 &&
           s->UpstreamPreserved == 1 &&
           s->UpstreamCommitKnown == 1 &&
           s->UpstreamLicenseKnown == 1 &&
           s->PureBuildKnown == 1 &&
           s->PureBuildSysKnown == 1 &&
           s->FlowMapped == 1 &&
           s->AdapterCompiled == 1 &&
           s->RuntimeLinked == 0 &&
           s->RuntimeEnabled == 0;
}

static bool
RunStatusCheck()
{
    APPEX_HYPERPLATFORM_ADAPTER_STATUS st = {};
    int rc = AppexHyperPlatformAdapterGetStatus(&st);
    bool pass = (rc == 0) && CheckStatus(&st);

    std::printf("STATUS: rc=%d upstream=%u preserved=%u commit=%u license=%u "
                "build=%u sys=%u flow=%u adapter=%u linked=%u enabled=%u\n",
                rc,
                st.UpstreamPresent, st.UpstreamPreserved,
                st.UpstreamCommitKnown, st.UpstreamLicenseKnown,
                st.PureBuildKnown, st.PureBuildSysKnown, st.FlowMapped,
                st.AdapterCompiled, st.RuntimeLinked, st.RuntimeEnabled);
    return pass;
}

static bool
RunSafeOfflineCheck()
{
    bool safe = AppexHyperPlatformAdapterIsSafeOfflineOnly() != 0;
    APPEX_HYPERPLATFORM_ADAPTER_STATUS st = {};
    AppexHyperPlatformAdapterGetStatus(&st);
    bool pass = safe &&
                st.VmxonCallable == 0 &&
                st.VmlaunchCallable == 0 &&
                st.VmreadCallable == 0 &&
                st.VmresumeCallable == 0;

    std::printf("SAFE_OFFLINE: safe=%d vmxon=%u vmlaunch=%u vmread=%u vmresume=%u\n",
                safe ? 1 : 0,
                st.VmxonCallable, st.VmlaunchCallable,
                st.VmreadCallable, st.VmresumeCallable);
    return pass;
}

static bool
RunRuntimeDisabledCheck()
{
    bool linked = AppexHyperPlatformAdapterRuntimeLinked() != 0;
    bool enabled = AppexHyperPlatformAdapterRuntimeEnabled() != 0;
    bool pass = !linked && !enabled;

    std::printf("RUNTIME_DISABLED: linked=%d enabled=%d\n",
                linked ? 1 : 0, enabled ? 1 : 0);
    return pass;
}

static bool
RunLegacyBlockedCheck()
{
    APPEX_HYPERPLATFORM_ADAPTER_STATUS st = {};
    AppexHyperPlatformAdapterGetStatus(&st);
    bool pass = st.LegacyVmxBlocked == 1 &&
                st.ReadbackBlocked == 1 &&
                st.Runtime1HltBlocked == 1;

    std::printf("LEGACY_BLOCKED: vmx=%u readback=%u runtime1hlt=%u\n",
                st.LegacyVmxBlocked, st.ReadbackBlocked, st.Runtime1HltBlocked);
    return pass;
}

static bool
RunSourceAuditCheck()
{
    const char* paths[] = {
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
    pass = RunSafeOfflineCheck() && pass;
    pass = RunRuntimeDisabledCheck() && pass;
    pass = RunLegacyBlockedCheck() && pass;
    pass = RunSourceAuditCheck() && pass;
    return pass;
}

static void
PrintUsage()
{
    std::printf("Usage: test_appex_hyperplatform_adapter_offline.exe "
                "[--status|--safe-offline|--runtime-disabled|--legacy-blocked|--source-audit|--full]\n");
}

int
main(int argc, char** argv)
{
    AppexHyperPlatformAdapterInitializeOffline();

    const char* mode = (argc >= 2) ? argv[1] : "--full";
    bool pass = false;

    if (std::strcmp(mode, "--status") == 0) {
        pass = RunStatusCheck();
    } else if (std::strcmp(mode, "--safe-offline") == 0) {
        pass = RunSafeOfflineCheck();
    } else if (std::strcmp(mode, "--runtime-disabled") == 0) {
        pass = RunRuntimeDisabledCheck();
    } else if (std::strcmp(mode, "--legacy-blocked") == 0) {
        pass = RunLegacyBlockedCheck();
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
