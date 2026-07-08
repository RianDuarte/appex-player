#include <cstdio>
#include <cstring>
#include <string>

#include "../../driver/appexhyper/inc/appex_vmx_metadata.h"
#include "../../driver/appexhyper/appex_vmx_metadata.c"

static bool
RunAllowedMaskCheck()
{
    unsigned long long result;
    bool pass = true;

    result = AppexVmxApplyAllowedMask(0, 0, 0);
    pass = pass && (result == 0);
    std::printf("ALLOWED_MASK(0,0,0)=%llx\n", result);

    result = AppexVmxApplyAllowedMask(0xFFFFFFFFFFFFFFFFull, 0, 0xFFFFFFFFFFFFFFFFull);
    pass = pass && (result == 0xFFFFFFFFFFFFFFFFull);
    std::printf("ALLOWED_MASK(all1,0,all1)=%llx\n", result);

    result = AppexVmxApplyAllowedMask(0xFFFF, 0xFF00, 0xFFFF);
    pass = pass && (result == 0xFFFF);
    std::printf("ALLOWED_MASK(ffff,ff00,ffff)=%llx\n", result);

    result = AppexVmxApplyAllowedMask(0xFFFF, 0, 0xFF00);
    pass = pass && (result == 0xFF00);
    std::printf("ALLOWED_MASK(ffff,0,ff00)=%llx\n", result);

    result = AppexVmxApplyAllowedMask(0xFF00, 0x00FF, 0xFFFF);
    pass = pass && (result == 0xFFFF);
    std::printf("ALLOWED_MASK(ff00,00ff,ffff)=%llx\n", result);

    std::printf("ALLOWED_MASK: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

static bool
RunBitHelperCheck()
{
    bool pass = true;

    pass = pass && (AppexVmxBitIsSet64(1, 0) == 1);
    pass = pass && (AppexVmxBitIsSet64(2, 1) == 1);
    pass = pass && (AppexVmxBitIsSet64(0x8000000000000000ull, 63) == 1);
    pass = pass && (AppexVmxBitIsSet64(0, 0) == 0);
    pass = pass && (AppexVmxBitIsSet64(0xFFFFFFFFFFFFFFFFull, 64) == 0);
    pass = pass && (AppexVmxBitIsSet64(0xFFFFFFFFFFFFFFFFull, 100) == 0);

    std::printf("BIT_HELPER: %s\n", pass ? "PASS" : "FAIL");
    return pass;
}

static bool
RunFieldMetaCheck()
{
    unsigned int count = AppexVmxGetFieldMetaCount();
    bool pass = (count > 90);

    const APPEX_VMX_FIELD_META* f;

    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingGuestCr0);
    pass = pass && (f != 0) && (std::strcmp(f->Name, "GuestCr0") == 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingHostRip);
    pass = pass && (f != 0) && (std::strcmp(f->Name, "HostRip") == 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingVmExitReason);
    pass = pass && (f != 0) && (std::strcmp(f->Name, "VmExitReason") == 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingGuestRip);
    pass = pass && (f != 0) && (std::strcmp(f->Name, "GuestRip") == 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingGuestRsp);
    pass = pass && (f != 0) && (std::strcmp(f->Name, "GuestRsp") == 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingGuestRflags);
    pass = pass && (f != 0) && (std::strcmp(f->Name, "GuestRflags") == 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingHostCr0);
    pass = pass && (f != 0) && (std::strcmp(f->Name, "HostCr0") == 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingHostCr3);
    pass = pass && (f != 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingHostCr4);
    pass = pass && (f != 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingPinBasedVmExecCtrl);
    pass = pass && (f != 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingCpuBasedVmExecCtrl);
    pass = pass && (f != 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingSecondaryCpuExecCtrl);
    pass = pass && (f != 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingVmExitControls);
    pass = pass && (f != 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingVmEntryControls);
    pass = pass && (f != 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingEptPointer);
    pass = pass && (f != 0);
    f = AppexVmxFindFieldMeta(AppexVmxFieldEncodingGuestIa32Efer);
    pass = pass && (f != 0);
    f = AppexVmxFindFieldMeta(0xDEADBEEF);
    pass = pass && (f == 0);

    std::printf("FIELD_META: count=%u %s\n", count, pass ? "PASS" : "FAIL");
    return pass;
}

static bool
RunMsrMetaCheck()
{
    unsigned int count = AppexVmxGetMsrMetaCount();
    bool pass = (count > 30);

    const APPEX_VMX_MSR_META* m;

    m = AppexVmxFindMsrMeta(0x0480);
    pass = pass && (m != 0);
    m = AppexVmxFindMsrMeta(0x0486);
    pass = pass && (m != 0);
    m = AppexVmxFindMsrMeta(0xC0000080);
    pass = pass && (m != 0);
    m = AppexVmxFindMsrMeta(0x003A);
    pass = pass && (m != 0);
    m = AppexVmxFindMsrMeta(0xFFFF);
    pass = pass && (m == 0);

    std::printf("MSR_META: count=%u %s\n", count, pass ? "PASS" : "FAIL");
    return pass;
}

static bool
RunExitReasonMetaCheck()
{
    unsigned int count = AppexVmxGetExitReasonMetaCount();
    bool pass = (count > 50);

    const APPEX_VMX_EXIT_REASON_META* e;

    e = AppexVmxFindExitReasonMeta(10);
    pass = pass && (e != 0) && (std::strcmp(e->Name, "Cpuid") == 0);
    e = AppexVmxFindExitReasonMeta(12);
    pass = pass && (e != 0) && (std::strcmp(e->Name, "Hlt") == 0);
    e = AppexVmxFindExitReasonMeta(48);
    pass = pass && (e != 0) && (std::strcmp(e->Name, "EptViolation") == 0);
    e = AppexVmxFindExitReasonMeta(18);
    pass = pass && (e != 0) && (std::strcmp(e->Name, "Vmcall") == 0);
    e = AppexVmxFindExitReasonMeta(28);
    pass = pass && (e != 0);
    e = AppexVmxFindExitReasonMeta(31);
    pass = pass && (e != 0);
    e = AppexVmxFindExitReasonMeta(2);
    pass = pass && (e != 0) && (e->FatalIfUnexpected == 1);
    e = AppexVmxFindExitReasonMeta(0);
    pass = pass && (e != 0) && (e->ExpectedIn1Hlt == 1);
    e = AppexVmxFindExitReasonMeta(0xFF);
    pass = pass && (e == 0);

    std::printf("EXIT_REASON_META: count=%u %s\n", count, pass ? "PASS" : "FAIL");
    return pass;
}

static bool
RunSourceAuditCheck()
{
    const char* paths[] = {
        "..\\..\\driver\\appexhyper\\appex_vmx_metadata.c",
        "..\\..\\driver\\appexhyper\\inc\\appex_vmx_metadata.h"
    };
    const char* forbidden[] = {
        "__vmx_on",
        "__vmx_vmlaunch",
        "__vmx_vmread",
        "__vmx_vmresume",
        "__readmsr",
        "__writemsr",
        "VmInitialization(",
        "VmLaunch(",
        "VmmVmExitHandler(",
        "DriverEntry",
        "DriverUnload",
        "0x8F3",
        "0x8F5"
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
    pass = RunAllowedMaskCheck() && pass;
    pass = RunBitHelperCheck() && pass;
    pass = RunFieldMetaCheck() && pass;
    pass = RunMsrMetaCheck() && pass;
    pass = RunExitReasonMetaCheck() && pass;
    pass = RunSourceAuditCheck() && pass;
    return pass;
}

static void
PrintUsage()
{
    std::printf("Usage: test_appex_vmx_metadata_offline.exe "
                "[--allowed-mask|--bit-helper|--field-meta|--msr-meta|--exit-meta|--source-audit|--full]\n");
}

int
main(int argc, char** argv)
{
    const char* mode = (argc >= 2) ? argv[1] : "--full";
    bool pass = false;

    if (std::strcmp(mode, "--allowed-mask") == 0) {
        pass = RunAllowedMaskCheck();
    } else if (std::strcmp(mode, "--bit-helper") == 0) {
        pass = RunBitHelperCheck();
    } else if (std::strcmp(mode, "--field-meta") == 0) {
        pass = RunFieldMetaCheck();
    } else if (std::strcmp(mode, "--msr-meta") == 0) {
        pass = RunMsrMetaCheck();
    } else if (std::strcmp(mode, "--exit-meta") == 0) {
        pass = RunExitReasonMetaCheck();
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
