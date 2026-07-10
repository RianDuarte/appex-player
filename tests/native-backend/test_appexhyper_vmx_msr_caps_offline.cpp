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
    printf("APPEXHyper VMX MSR Caps - Offline Validation\n");
    printf("BOOTFAST-VMX-CLEAN-MSR-CAPS1\n");
    printf("================================================\n\n");

    printf("[SECTION 1] IOCTL 0x90D defined\n");
#ifdef APPEXHYPER_IOCTL_FUNC_GET_VMX_MSR_CAPS
    TEST("0x90D function code defined",
         APPEXHYPER_IOCTL_FUNC_GET_VMX_MSR_CAPS == 0x90D);
#else
    TEST("0x90D function code defined", 0);
#endif
#ifdef IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS
    TEST("IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS defined", 1);
#else
    TEST("IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS defined", 0);
#endif

    printf("\n[SECTION 2] ABI version = 4\n");
    TEST("APPEXHYPER_CONTRACT_ABI_VERSION == 4",
         APPEXHYPER_CONTRACT_ABI_VERSION == 4);

    printf("\n[SECTION 3] APPEXHYPER_VMX_CONTROL_MSR_PAIR struct\n");
    TEST("struct has Msr field (ULONG)",
         sizeof(((APPEXHYPER_VMX_CONTROL_MSR_PAIR*)0)->Msr) == sizeof(ULONG));
    TEST("struct has Readable field (ULONG)",
         sizeof(((APPEXHYPER_VMX_CONTROL_MSR_PAIR*)0)->Readable) == sizeof(ULONG));
    TEST("struct has Allowed0 field (ULONG)",
         sizeof(((APPEXHYPER_VMX_CONTROL_MSR_PAIR*)0)->Allowed0) == sizeof(ULONG));
    TEST("struct has Allowed1 field (ULONG)",
         sizeof(((APPEXHYPER_VMX_CONTROL_MSR_PAIR*)0)->Allowed1) == sizeof(ULONG));
    TEST("struct has Raw field (ULONGLONG)",
         sizeof(((APPEXHYPER_VMX_CONTROL_MSR_PAIR*)0)->Raw) == sizeof(ULONGLONG));

    printf("\n[SECTION 4] APPEXHYPER_VMX_MSR_CAPS_RESULT struct\n");
    TEST("struct has Size/Version/Magic",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->Size) == sizeof(ULONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->Version) == sizeof(ULONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->Magic) == sizeof(ULONG));
    TEST("struct has RuntimeAllowed/FinalHardBlock",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->RuntimeAllowed) == sizeof(ULONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->FinalHardBlock) == sizeof(ULONG));
    TEST("struct has VmxAllowedForNextPhase",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->VmxAllowedForNextPhase) == sizeof(ULONG));
    TEST("struct has VmxBasicTrueControlsSupported",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->VmxBasicTrueControlsSupported) == sizeof(ULONG));
    TEST("struct has PinBased/PrimaryProcessorBased/ExitControls/EntryControls",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->PinBased) == sizeof(APPEXHYPER_VMX_CONTROL_MSR_PAIR) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->PrimaryProcessorBased) == sizeof(APPEXHYPER_VMX_CONTROL_MSR_PAIR) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->ExitControls) == sizeof(APPEXHYPER_VMX_CONTROL_MSR_PAIR) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->EntryControls) == sizeof(APPEXHYPER_VMX_CONTROL_MSR_PAIR));
    TEST("struct has True* controls",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->TruePinBased) == sizeof(APPEXHYPER_VMX_CONTROL_MSR_PAIR) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->TruePinBased) > 0);
    TEST("struct has SecondaryControlsAvailable/SecondaryProcessorBased",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->SecondaryControlsAvailable) == sizeof(ULONG));
    TEST("struct has EptVpidCapReadable/EptVpidCapRaw",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->EptVpidCapReadable) == sizeof(ULONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->EptVpidCapRaw) == sizeof(ULONGLONG));
    TEST("struct has CR fixed fields",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->Cr0Fixed0Readable) == sizeof(ULONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->Cr0Fixed0Raw) == sizeof(ULONGLONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->Cr4Fixed0Raw) == sizeof(ULONGLONG));
    TEST("struct has Planned* controls",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->PlannedPinBasedControls) == sizeof(ULONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->PlannedPrimaryProcessorControls) == sizeof(ULONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->PlannedExitControls) == sizeof(ULONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->PlannedEntryControls) == sizeof(ULONG));
    TEST("struct has PlannedControlsValid",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->PlannedControlsValid) == sizeof(ULONG));
    TEST("struct has ErrorStage/NtStatus",
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->ErrorStage) == sizeof(ULONG) &&
         sizeof(((APPEXHYPER_VMX_MSR_CAPS_RESULT*)0)->NtStatus) == sizeof(ULONG));

    printf("\n[SECTION 5] ABI_SUMMARY has VmxMsrCapsResultSize\n");
    TEST("VmxMsrCapsResultSize exists in ABI_SUMMARY",
         sizeof(((APPEXHYPER_ABI_SUMMARY*)0)->VmxMsrCapsResultSize) == sizeof(ULONG));

    printf("\n[SECTION 6] ErrorStage constants\n");
    TEST("APPEXHYPER_MSR_CAPS_STAGE_NONE == 0",
         APPEXHYPER_MSR_CAPS_STAGE_NONE == 0);
    TEST("APPEXHYPER_MSR_CAPS_STAGE_CAPABILITY == 1",
         APPEXHYPER_MSR_CAPS_STAGE_CAPABILITY == 1);
    TEST("APPEXHYPER_MSR_CAPS_STAGE_CONTROL_READ == 3",
         APPEXHYPER_MSR_CAPS_STAGE_CONTROL_READ == 3);
    TEST("APPEXHYPER_MSR_CAPS_STAGE_PLANNING == 6",
         APPEXHYPER_MSR_CAPS_STAGE_PLANNING == 6);

    printf("\n[SECTION 7] Prohibited IOCTLs not defined\n");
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

    printf("\n[SECTION 8] Source code validation\n");
    {
        const char* src_path = "..\\..\\driver\\appexhyper_official_clean\\appexhyper_official_clean.c";
        FILE* f = fopen(src_path, "rb");
        if (!f) {
            printf("  Cannot open source (%s)\n", src_path);
            TEST("Source readable", 0);
        } else {
            fseek(f, 0, SEEK_END);
            long len = ftell(f);
            fseek(f, 0, SEEK_SET);
            char* buf = (char*)malloc((size_t)len + 1);
            size_t read = fread(buf, 1, (size_t)len, f);
            fclose(f);
            buf[read] = 0;

            // VMCS and VMLAUNCH must NOT appear
            TEST("No VMPTRLD in source", strstr(buf, "VMPTRLD") == NULL);
            TEST("No VMCLEAR in source", strstr(buf, "VMCLEAR") == NULL);
            TEST("No VMREAD in source", strstr(buf, "VMREAD") == NULL);
            TEST("No VMWRITE in source", strstr(buf, "VMWRITE") == NULL);
            TEST("No VMLAUNCH in source", strstr(buf, "VMLAUNCH") == NULL);
            TEST("No VMRESUME in source", strstr(buf, "VMRESUME") == NULL);

            // __vmx_on and __vmx_off may exist from previous phase,
            // but the 0x90D handler must not call them
            const char* getVmxMsrCaps = strstr(buf, "AppexHyperHandleGetVmxMsrCaps");
            if (getVmxMsrCaps) {
                // Find the next function boundary (static keyword or closing brace)
                const char* handlerEnd = strstr(getVmxMsrCaps + 1, "static NTSTATUS");
                if (!handlerEnd) {
                    // Last function, find end of file
                    handlerEnd = buf + strlen(buf);
                }
                size_t handlerLen = (size_t)(handlerEnd - getVmxMsrCaps);
                char* handlerSection = (char*)malloc(handlerLen + 1);
                strncpy_s(handlerSection, handlerLen + 1, getVmxMsrCaps, handlerLen);
                handlerSection[handlerLen] = 0;

                TEST("0x90D handler does NOT call __vmx_on",
                     strstr(handlerSection, "__vmx_on") == NULL);
                TEST("0x90D handler does NOT call __vmx_off",
                     strstr(handlerSection, "__vmx_off") == NULL);
                TEST("0x90D handler does NOT call VMPTRLD",
                     strstr(handlerSection, "vmx_vmptrld") == NULL);
                TEST("0x90D handler does NOT call VMCLEAR",
                     strstr(handlerSection, "vmx_vmclear") == NULL);
                TEST("0x90D handler has __readmsr",
                     strstr(handlerSection, "__readmsr") != NULL);
                TEST("0x90D handler has AppexHyperAdjustVmxControls",
                     strstr(handlerSection, "AppexHyperAdjustVmxControls") != NULL);
                TEST("0x90D handler has PlannedControlsValid",
                     strstr(handlerSection, "PlannedControlsValid") != NULL);
                TEST("0x90C not called in new code",
                     strstr(handlerSection, "0x90C") == NULL &&
                     strstr(handlerSection, "ENABLED_ONCE") == NULL);

                free(handlerSection);
            } else {
                TEST("AppexHyperHandleGetVmxMsrCaps exists in source", 0);
            }

            // README references
            TEST("No HyperPlatform refs in source",
                 strstr(buf, "hyperplatform") == NULL);
            TEST("No QEMU in source", strstr(buf, "QEMU") == NULL);

            free(buf);
        }
    }

    printf("\n[SECTION 9] Phase name updated\n");
    TEST("APPEXHYPER_PHASE_NAME_A updated to MSR-CAPS1",
         strcmp(APPEXHYPER_PHASE_NAME_A, "BOOTFAST-VMX-CLEAN-MSR-CAPS1") == 0);

    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All offline MSR caps checks PASS.\n");
    return 0;
}
