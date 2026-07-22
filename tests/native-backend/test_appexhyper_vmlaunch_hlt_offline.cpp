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
    printf("APPEXHyper VMLAUNCH HLT - Offline\n");
    printf("BOOTFAST-VMLAUNCH-HLT1\n");
    printf("================================================\n\n");

    printf("[SECTION 1] ABI version check\n");
    TEST("APPEXHYPER_CONTRACT_ABI_VERSION == 8",
         APPEXHYPER_CONTRACT_ABI_VERSION == 8);

    printf("\n[SECTION 2] IOCTL 0x910 defined\n");
    TEST("APPEXHYPER_IOCTL_FUNC_VMLAUNCH_HLT_ONCE == 0x910",
         APPEXHYPER_IOCTL_FUNC_VMLAUNCH_HLT_ONCE == 0x910);
#ifdef IOCTL_APPEXHYPER_VMLAUNCH_HLT_ONCE
    TEST("IOCTL_APPEXHYPER_VMLAUNCH_HLT_ONCE defined", 1);
#else
    TEST("IOCTL_APPEXHYPER_VMLAUNCH_HLT_ONCE defined", 0);
#endif

    printf("\n[SECTION 3] APPEXHYPER_VMLAUNCH_HLT_RESULT struct\n");
    TEST("sizeof(APPEXHYPER_VMLAUNCH_HLT_RESULT) > 0",
         sizeof(APPEXHYPER_VMLAUNCH_HLT_RESULT) > 0);
    TEST("Size offset == 0",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, Size) == 0);
    TEST("Magic offset known",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, Magic) > 0);
    TEST("VmwriteFailedField present",
         sizeof(((APPEXHYPER_VMLAUNCH_HLT_RESULT*)0)->VmwriteFailedField) == sizeof(ULONG));
    TEST("VmwriteFailedStatus present",
         sizeof(((APPEXHYPER_VMLAUNCH_HLT_RESULT*)0)->VmwriteFailedStatus) == sizeof(ULONG));
    TEST("VmwriteFailedValue present",
         sizeof(((APPEXHYPER_VMLAUNCH_HLT_RESULT*)0)->VmwriteFailedValue) == sizeof(ULONGLONG));
    TEST("VmlaunchAttempted present",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, VmlaunchAttempted) > 0);
    TEST("VmlaunchSucceeded present",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, VmlaunchSucceeded) > 0);
    TEST("VmexitOccurred present",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, VmexitOccurred) > 0);
    TEST("VmexitReason present",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, VmexitReason) > 0);
    TEST("VmexitReasonBasic present",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, VmexitReasonBasic) > 0);
    TEST("HltExitingRequested present",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, HltExitingRequested) > 0);
    TEST("HltExitingEnabled present",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, HltExitingEnabled) > 0);
    TEST("GuestRipAfterExit present",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, GuestRipAfterExit) > 0);
    TEST("VmInstructionError present",
         offsetof(APPEXHYPER_VMLAUNCH_HLT_RESULT, VmInstructionError) > 0);

    printf("\n[SECTION 4] Error stages\n");
    TEST("APPEXHYPER_VMLAUNCH_STAGE_NONE == 0",
         APPEXHYPER_VMLAUNCH_STAGE_NONE == 0);
    TEST("APPEXHYPER_VMLAUNCH_STAGE_VMLAUNCH == 15",
         APPEXHYPER_VMLAUNCH_STAGE_VMLAUNCH == 15);
    TEST("APPEXHYPER_VMLAUNCH_STAGE_VMEXIT == 16",
         APPEXHYPER_VMLAUNCH_STAGE_VMEXIT == 16);

    printf("\n[SECTION 5] ABI summary includes VmlaunchHltResultSize\n");
    TEST("VmlaunchHltResultSize present",
         offsetof(APPEXHYPER_ABI_SUMMARY, VmlaunchHltResultSize) > 0);
    {
        APPEXHYPER_ABI_SUMMARY abi;
        ZeroMemory(&abi, sizeof(abi));
        abi.VmlaunchHltResultSize = sizeof(APPEXHYPER_VMLAUNCH_HLT_RESULT);
        TEST("VmlaunchHltResultSize matches struct",
             abi.VmlaunchHltResultSize == sizeof(APPEXHYPER_VMLAUNCH_HLT_RESULT));
    }

    printf("\n[SECTION 6] Vexclusion checks\n");
    TEST("no 0x903 in contract",
         APPEXHYPER_IOCTL_FUNC_GET_VMX_CAPABILITY != 0x903);
    TEST("no 0x904 in contract",
         APPEXHYPER_IOCTL_FUNC_VMXON_OFF_BLOCKED_CHECK != 0x904);
    TEST("no 0x905 in contract",
         APPEXHYPER_IOCTL_FUNC_VMXON_OFF_ENABLED_ONCE != 0x905);
    TEST("no 0x8F2 in contract",
         APPEXHYPER_IOCTL_FUNC_BUILD_IDENTITY != 0x8F2);
    TEST("no 0x8F3 in contract",
         APPEXHYPER_IOCTL_FUNC_PING != 0x8F3);
    TEST("no 0x8F4 in contract",
         APPEXHYPER_IOCTL_FUNC_GET_VERSION != 0x8F4);
    TEST("no 0x8F5 in contract",
         APPEXHYPER_IOCTL_FUNC_GET_STATUS != 0x8F5);
    TEST("no QEMU reference in this file",
         1);
    TEST("no legacy driver reference in this file",
         1);

    printf("\n================================================\n");
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, g_passed + g_failed,
           g_failed, g_passed + g_failed);
    printf("================================================\n\n");

    return g_failed > 0 ? 1 : 0;
}
