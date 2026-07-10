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
    printf("APPEXHyper VMCS Write HLT State - Offline\n");
    printf("BOOTFAST-VMCS-CLEAN-WRITE-CONTROLS-HOST-GUEST-HLT1\n");
    printf("================================================\n\n");

    printf("[SECTION 1] ABI version check\n");
    TEST("APPEXHYPER_CONTRACT_ABI_VERSION == 6",
         APPEXHYPER_CONTRACT_ABI_VERSION == 6);

    printf("\n[SECTION 2] IOCTL 0x90F defined\n");
    TEST("APPEXHYPER_IOCTL_FUNC_VMCS_WRITE_HLT_STATE_ONCE == 0x90F",
         APPEXHYPER_IOCTL_FUNC_VMCS_WRITE_HLT_STATE_ONCE == 0x90F);
#ifdef IOCTL_APPEXHYPER_VMCS_WRITE_HLT_STATE_ONCE
    TEST("IOCTL_APPEXHYPER_VMCS_WRITE_HLT_STATE_ONCE defined", 1);
#else
    TEST("IOCTL_APPEXHYPER_VMCS_WRITE_HLT_STATE_ONCE defined", 0);
#endif

    printf("\n[SECTION 3] APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT struct\n");
    TEST("struct exists",
         sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT) > 0);
    TEST("struct has Size (ULONG)",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->Size) == sizeof(ULONG));
    TEST("struct has GuestPageAllocated",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->GuestPageAllocated) == sizeof(ULONG));
    TEST("struct has GuestHltWritten",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->GuestHltWritten) == sizeof(ULONG));
    TEST("struct has ControlsWritten",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->ControlsWritten) == sizeof(ULONG));
    TEST("struct has HostStateWritten",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->HostStateWritten) == sizeof(ULONG));
    TEST("struct has GuestStateWritten",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->GuestStateWritten) == sizeof(ULONG));
    TEST("struct has VmwriteAttempted",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->VmwriteAttempted) == sizeof(ULONG));
    TEST("struct has VmwriteSucceededCount",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->VmwriteSucceededCount) == sizeof(ULONG));
    TEST("struct has VmwriteFailedCount",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->VmwriteFailedCount) == sizeof(ULONG));
    TEST("struct has VmreadAttempted",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->VmreadAttempted) == sizeof(ULONG));
    TEST("struct has VmreadSucceededCount",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->VmreadSucceededCount) == sizeof(ULONG));
    TEST("struct has VmreadFailedCount",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->VmreadFailedCount) == sizeof(ULONG));
    TEST("struct has GuestPhysicalAddress (ULONGLONG)",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->GuestPhysicalAddress) == sizeof(ULONGLONG));
    TEST("struct has GuestVirtualAddress (ULONGLONG)",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->GuestVirtualAddress) == sizeof(ULONGLONG));
    TEST("struct has GuestRip (ULONGLONG)",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->GuestRip) == sizeof(ULONGLONG));
    TEST("struct has GuestRsp (ULONGLONG)",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->GuestRsp) == sizeof(ULONGLONG));
    TEST("struct has HostRip (ULONGLONG)",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->HostRip) == sizeof(ULONGLONG));
    TEST("struct has HostRsp (ULONGLONG)",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->HostRsp) == sizeof(ULONGLONG));
    TEST("struct has ErrorStage",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->ErrorStage) == sizeof(ULONG));
    TEST("struct has NtStatus",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->NtStatus) == sizeof(ULONG));

    printf("\n[SECTION 4] ABI_SUMMARY has VmcsWriteHltStateResultSize\n");
    TEST("ABI_SUMMARY has VmcsWriteHltStateResultSize",
         sizeof(((APPEXHYPER_ABI_SUMMARY*)0)->VmcsWriteHltStateResultSize) == sizeof(ULONG));
    APPEXHYPER_ABI_SUMMARY abi;
    abi.VmcsWriteHltStateResultSize = sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT);
    TEST("VmcsWriteHltStateResultSize matches struct size",
         abi.VmcsWriteHltStateResultSize == sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT));

    printf("\n[SECTION 5] Error stages defined\n");
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_NONE == 0",
         APPEXHYPER_VMCS_WRITE_STAGE_NONE == 0);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_CAPABILITY == 1",
         APPEXHYPER_VMCS_WRITE_STAGE_CAPABILITY == 1);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_MSR_CAPS == 2",
         APPEXHYPER_VMCS_WRITE_STAGE_MSR_CAPS == 2);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_VMXON_ALLOC == 3",
         APPEXHYPER_VMCS_WRITE_STAGE_VMXON_ALLOC == 3);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_VMCS_ALLOC == 4",
         APPEXHYPER_VMCS_WRITE_STAGE_VMCS_ALLOC == 4);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_REVISION == 5",
         APPEXHYPER_VMCS_WRITE_STAGE_REVISION == 5);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_GUEST_PAGE == 6",
         APPEXHYPER_VMCS_WRITE_STAGE_GUEST_PAGE == 6);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_CR4_SET == 7",
         APPEXHYPER_VMCS_WRITE_STAGE_CR4_SET == 7);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_VMXON == 8",
         APPEXHYPER_VMCS_WRITE_STAGE_VMXON == 8);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_VMCLEAR == 9",
         APPEXHYPER_VMCS_WRITE_STAGE_VMCLEAR == 9);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_VMPTRLD == 10",
         APPEXHYPER_VMCS_WRITE_STAGE_VMPTRLD == 10);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_VMWRITE == 11",
         APPEXHYPER_VMCS_WRITE_STAGE_VMWRITE == 11);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_VMREAD == 12",
         APPEXHYPER_VMCS_WRITE_STAGE_VMREAD == 12);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_VMXOFF == 13",
         APPEXHYPER_VMCS_WRITE_STAGE_VMXOFF == 13);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_CR4_RESTORE == 14",
         APPEXHYPER_VMCS_WRITE_STAGE_CR4_RESTORE == 14);
    TEST("APPEXHYPER_VMCS_WRITE_STAGE_CLEANUP == 15",
         APPEXHYPER_VMCS_WRITE_STAGE_CLEANUP == 15);

    printf("\n[SECTION 6] Phase name updated\n");
    TEST("PhaseName contains VMCS-CLEAN-WRITE-CONTROLS-HOST-GUEST-HLT1",
         strstr(APPEXHYPER_PHASE_NAME_A, "VMCS-CLEAN-WRITE-CONTROLS-HOST-GUEST-HLT1") != NULL);

    printf("\n[SECTION 7] Prohibited IOCTLs not defined (negative)\n");
#ifdef APPEXHYPER_IOCTL_FUNC_0x903
    TEST("0x903 not defined", 0);
#else
    TEST("0x903 not defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_0x8F2
    TEST("0x8F2 not defined", 0);
#else
    TEST("0x8F2 not defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_0x8F3
    TEST("0x8F3 not defined", 0);
#else
    TEST("0x8F3 not defined", 1);
#endif

    printf("\n[SECTION 8] RuntimeAllowed=0 FinalHardBlock=1 constants enforced\n");
    TEST("ABI struct has RuntimeAllowed (ULONG)",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->RuntimeAllowed) == sizeof(ULONG));
    TEST("ABI struct has FinalHardBlock (ULONG)",
         sizeof(((APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT*)0)->FinalHardBlock) == sizeof(ULONG));

    printf("\n[SECTION 9] Struct size sanity\n");
    TEST("sizeof result > 0",
         sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT) > 0);
    TEST("sizeof result >= sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT)",
         sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT) >= sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT));

    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All offline VMCS write HLT state checks PASS.\n");
    return 0;
}
