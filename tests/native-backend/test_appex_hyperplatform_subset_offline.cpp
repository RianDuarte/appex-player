#include <cstdio>
#include <cstring>
#include <string>

#include "../../driver/appexhyper/inc/appex_hyperplatform_subset.h"
#include "../../driver/appexhyper/oss/hyperplatform_subset/appex_hyperplatform_subset.c"

static bool
CheckStatus(APPEX_HYPERPLATFORM_SUBSET_STATUS* s)
{
    return s != nullptr &&
           s->SubsetCompiled == 1 &&
           s->Ia32TypesAvailable == 1 &&
           s->CommonDefinitionsAvailable == 1 &&
           s->VmxConstantsAvailable == 1 &&
           s->MsrConstantsAvailable == 1;
}

static bool
CheckDefinitionsOnly(APPEX_HYPERPLATFORM_SUBSET_STATUS* s)
{
    return s->IncludesAsmHeader == 0 &&
           s->IncludesRuntimeSource == 0 &&
           s->IncludesDriverEntry == 0 &&
           s->IncludesVmxInstructions == 0 &&
           s->RuntimeLinked == 0 &&
           s->RuntimeEnabled == 0;
}

static bool
CheckLicense(APPEX_HYPERPLATFORM_SUBSET_STATUS* s)
{
    return s->LicenseNoticePreserved == 1 &&
           s->UpstreamUnmodified == 1;
}

static bool
RunStatusCheck()
{
    APPEX_HYPERPLATFORM_SUBSET_STATUS st = {};
    int rc = AppexHyperPlatformSubsetGetStatus(&st);
    bool pass = (rc == 0) && CheckStatus(&st);

    std::printf("STATUS: rc=%d compiled=%u ia32=%u common=%u vmx=%u msr=%u\n",
                rc,
                st.SubsetCompiled, st.Ia32TypesAvailable,
                st.CommonDefinitionsAvailable, st.VmxConstantsAvailable,
                st.MsrConstantsAvailable);
    return pass;
}

static bool
RunDefinitionsOnlyCheck()
{
    APPEX_HYPERPLATFORM_SUBSET_STATUS st = {};
    AppexHyperPlatformSubsetGetStatus(&st);
    bool defsOnly = (AppexHyperPlatformSubsetIsDefinitionsOnly() != 0);
    bool pass = defsOnly && CheckDefinitionsOnly(&st);

    std::printf("DEFINITIONS_ONLY: safe=%d asm=%u runtime=%u driver=%u vmxinstr=%u linked=%u enabled=%u\n",
                defsOnly ? 1 : 0,
                st.IncludesAsmHeader, st.IncludesRuntimeSource,
                st.IncludesDriverEntry, st.IncludesVmxInstructions,
                st.RuntimeLinked, st.RuntimeEnabled);
    return pass;
}

static bool
RunLicenseCheck()
{
    APPEX_HYPERPLATFORM_SUBSET_STATUS st = {};
    AppexHyperPlatformSubsetGetStatus(&st);
    bool pass = CheckLicense(&st);

    std::printf("LICENSE: upstream=%u license=%u\n",
                st.UpstreamUnmodified, st.LicenseNoticePreserved);
    return pass;
}

static bool
RunSourceAuditCheck()
{
    const char* paths[] = {
        "..\\..\\driver\\appexhyper\\inc\\appex_hyperplatform_subset.h",
        "..\\..\\driver\\appexhyper\\oss\\hyperplatform_subset\\appex_hyperplatform_subset.c",
        "..\\..\\driver\\appexhyper\\oss\\hyperplatform_subset\\include\\hp_common_subset.h",
        "..\\..\\driver\\appexhyper\\oss\\hyperplatform_subset\\include\\hp_ia32_type_subset.h"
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
    pass = RunDefinitionsOnlyCheck() && pass;
    pass = RunLicenseCheck() && pass;
    pass = RunSourceAuditCheck() && pass;
    return pass;
}

static void
PrintUsage()
{
    std::printf("Usage: test_appex_hyperplatform_subset_offline.exe "
                "[--status|--definitions-only|--license|--source-audit|--full]\n");
}

int
main(int argc, char** argv)
{
    AppexHyperPlatformSubsetInitializeOffline();

    const char* mode = (argc >= 2) ? argv[1] : "--full";
    bool pass = false;

    if (std::strcmp(mode, "--status") == 0) {
        pass = RunStatusCheck();
    } else if (std::strcmp(mode, "--definitions-only") == 0) {
        pass = RunDefinitionsOnlyCheck();
    } else if (std::strcmp(mode, "--license") == 0) {
        pass = RunLicenseCheck();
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
