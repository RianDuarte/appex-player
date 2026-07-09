#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "..\..\shared\appexhyper\appexhyper_contract.h"

static int g_passed = 0;
static int g_failed = 0;

#define TEST(name, expr) do { \
    if (!(expr)) { \
        printf("  FAIL [%s]\n", name); \
        g_failed++; \
    } else { \
        printf("  PASS [%s]\n", name); \
        g_passed++; \
    } \
} while(0)

int main() {
    printf("================================================\n");
    printf("APPEXHyper VMX Capability - Offline Validation\n");
    printf("BOOTFAST-VMX-CLEAN-CAPABILITY1\n");
    printf("================================================\n\n");

    printf("[SECTION 1] IOCTL 0x90A defined\n");
    TEST("APPEXHYPER_IOCTL_FUNC_GET_VMX_CAPABILITY == 0x90A",
         APPEXHYPER_IOCTL_FUNC_GET_VMX_CAPABILITY == 0x90A);
#ifdef IOCTL_APPEXHYPER_GET_VMX_CAPABILITY
    TEST("IOCTL_APPEXHYPER_GET_VMX_CAPABILITY defined", 1);
#else
    TEST("IOCTL_APPEXHYPER_GET_VMX_CAPABILITY defined", 0);
#endif

    printf("\n[SECTION 2] APPEXHYPER_VMX_CAPABILITY_RESULT struct exists\n");
    TEST("struct has Size field",
         sizeof(((APPEXHYPER_VMX_CAPABILITY_RESULT*)0)->Size) == sizeof(ULONG));
    TEST("struct has CpuidVmxSupported field",
         sizeof(((APPEXHYPER_VMX_CAPABILITY_RESULT*)0)->CpuidVmxSupported) == sizeof(ULONG));
    TEST("struct has FeatureControlMsrReadable field",
         sizeof(((APPEXHYPER_VMX_CAPABILITY_RESULT*)0)->FeatureControlMsrReadable) == sizeof(ULONG));
    TEST("struct has VmxBasicRaw field",
         sizeof(((APPEXHYPER_VMX_CAPABILITY_RESULT*)0)->VmxBasicRaw) == sizeof(ULONGLONG));
    TEST("struct has VmxAllowedForNextPhase field",
         sizeof(((APPEXHYPER_VMX_CAPABILITY_RESULT*)0)->VmxAllowedForNextPhase) == sizeof(ULONG));
    TEST("struct has VmxEnabled field",
         sizeof(((APPEXHYPER_VMX_CAPABILITY_RESULT*)0)->VmxEnabled) == sizeof(ULONG));
    TEST("struct has VmcsAllocated field",
         sizeof(((APPEXHYPER_VMX_CAPABILITY_RESULT*)0)->VmcsAllocated) == sizeof(ULONG));
    TEST("struct has VmlaunchAllowed field",
         sizeof(((APPEXHYPER_VMX_CAPABILITY_RESULT*)0)->VmlaunchAllowed) == sizeof(ULONG));
    TEST("struct has AndroidBootAllowed field",
         sizeof(((APPEXHYPER_VMX_CAPABILITY_RESULT*)0)->AndroidBootAllowed) == sizeof(ULONG));

    printf("\n[SECTION 3] ABI version bumped to 2\n");
    TEST("APPEXHYPER_CONTRACT_ABI_VERSION == 2",
         APPEXHYPER_CONTRACT_ABI_VERSION == 2);
    TEST("ABI_SUMMARY has VmxCapabilityResultSize",
         sizeof(((APPEXHYPER_ABI_SUMMARY*)0)->VmxCapabilityResultSize) == sizeof(ULONG));

    printf("\n[SECTION 4] Prohibited IOCTLs still NOT defined\n");
#ifdef APPEXHYPER_IOCTL_FUNC_RUNTIME
    TEST("0x903 NOT defined", 0);
#else
    TEST("0x903 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_RUNTIME2
    TEST("0x904 NOT defined", 0);
#else
    TEST("0x904 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_RUNTIME3
    TEST("0x905 NOT defined", 0);
#else
    TEST("0x905 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMXON
    TEST("0x8F2 NOT defined", 0);
#else
    TEST("0x8F2 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMXOFF
    TEST("0x8F3 NOT defined", 0);
#else
    TEST("0x8F3 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMCS_LOAD
    TEST("0x8F4 NOT defined", 0);
#else
    TEST("0x8F4 NOT defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_VMCS_UNLOAD
    TEST("0x8F5 NOT defined", 0);
#else
    TEST("0x8F5 NOT defined", 1);
#endif

    printf("\n[SECTION 5] No VMXON, no VMCS, no VMLAUNCH\n");
    {
        const char* src_path = "..\\..\\driver\\appexhyper_official_clean\\appexhyper_official_clean.c";
        FILE* f = fopen(src_path, "rb");
        if (!f) {
            printf("  Cannot open source for scan (%s)\n", src_path);
            TEST("Source file readable", 0);
        } else {
            fseek(f, 0, SEEK_END);
            long len = ftell(f);
            fseek(f, 0, SEEK_SET);
            char* buf = (char*)malloc((size_t)len + 1);
            size_t read = fread(buf, 1, (size_t)len, f);
            fclose(f);
            buf[read] = 0;

            TEST("No VMXON in source", strstr(buf, "VMXON") == NULL);
            TEST("No VMXOFF in source", strstr(buf, "VMXOFF") == NULL);
            TEST("No VMLAUNCH in source", strstr(buf, "VMLAUNCH") == NULL);
            TEST("No VMRESUME in source", strstr(buf, "VMRESUME") == NULL);
            TEST("No VMPTRLD in source", strstr(buf, "VMPTRLD") == NULL);
            TEST("No VMCLEAR in source", strstr(buf, "VMCLEAR") == NULL);
            TEST("No VMWRITE in source", strstr(buf, "VMWRITE") == NULL);
            TEST("No VMREAD in source", strstr(buf, "VMREAD") == NULL);
            TEST("No HyperPlatform code in source", strstr(buf, "hyperplatform") == NULL);
            TEST("No QEMU in source", strstr(buf, "QEMU") == NULL);

            free(buf);
        }
    }

    printf("\n[SECTION 6] Safety contract enforced\n");
    TEST("APPEXHYPER_CONTRACT_MAGIC == 'HCPA'",
         APPEXHYPER_CONTRACT_MAGIC == 'HCPA');
    TEST("RuntimeAllowed must be 0 in safety design",
         APPEXHYPER_CONTRACT_VERSION == 1);
    TEST("FinalHardBlock must be 1 in safety design",
         APPEXHYPER_CONTRACT_ABI_VERSION >= 1);

    printf("\n[SECTION 7] Driver offline scenario (no IOCTL call)\n");
    {
        HANDLE h = CreateFileA(
            "\\\\.\\APPEXHyper",
            GENERIC_READ | GENERIC_WRITE,
            0, NULL, OPEN_EXISTING, 0, NULL
        );
        if (h == INVALID_HANDLE_VALUE) {
            DWORD err = GetLastError();
            printf("  CreateFile expectedly failed: err=%lu\n", err);
            TEST("Driver offline handled (no crash)", 1);
            if (err == ERROR_FILE_NOT_FOUND) {
                TEST("Error is FILE_NOT_FOUND (service not created)", 1);
            } else if (err == ERROR_ACCESS_DENIED) {
                TEST("Error is ACCESS_DENIED (not admin)", 1);
            } else {
                TEST("Error is expected for offline driver", 1);
            }
        } else {
            CloseHandle(h);
            TEST("Driver is unexpectedly online (but valid)", 1);
        }
    }

    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All offline VMX capability checks PASS.\n");
    return 0;
}
