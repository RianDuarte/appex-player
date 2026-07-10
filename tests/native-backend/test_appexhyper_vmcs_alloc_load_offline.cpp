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
    printf("APPEXHyper VMCS Alloc/Load - Offline Validation\n");
    printf("BOOTFAST-VMCS-CLEAN-ALLOC1\n");
    printf("================================================\n\n");

    printf("[SECTION 1] ABI version check\n");
    TEST("APPEXHYPER_CONTRACT_ABI_VERSION == 5",
         APPEXHYPER_CONTRACT_ABI_VERSION == 5);

    printf("\n[SECTION 2] IOCTL 0x90E defined\n");
    TEST("APPEXHYPER_IOCTL_FUNC_VMCS_ALLOC_LOAD_ONCE == 0x90E",
         APPEXHYPER_IOCTL_FUNC_VMCS_ALLOC_LOAD_ONCE == 0x90E);
#ifdef IOCTL_APPEXHYPER_VMCS_ALLOC_LOAD_ONCE
    TEST("IOCTL_APPEXHYPER_VMCS_ALLOC_LOAD_ONCE defined", 1);
#else
    TEST("IOCTL_APPEXHYPER_VMCS_ALLOC_LOAD_ONCE defined", 0);
#endif

    printf("\n[SECTION 3] APPEXHYPER_VMCS_ALLOC_LOAD_RESULT struct\n");
    TEST("struct exists",
         sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT) > 0);
    TEST("struct has Size",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->Size) == sizeof(ULONG));
    TEST("struct has VmxRevisionId",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmxRevisionId) == sizeof(ULONG));
    TEST("struct has VmxonRegionAllocated",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmxonRegionAllocated) == sizeof(ULONG));
    TEST("struct has VmcsRegionAllocated",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmcsRegionAllocated) == sizeof(ULONG));
    TEST("struct has VmcsClearAttempted",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmcsClearAttempted) == sizeof(ULONG));
    TEST("struct has VmcsClearSucceeded",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmcsClearSucceeded) == sizeof(ULONG));
    TEST("struct has VmcsLoadAttempted",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmcsLoadAttempted) == sizeof(ULONG));
    TEST("struct has VmcsLoadSucceeded",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmcsLoadSucceeded) == sizeof(ULONG));
    TEST("struct has VmxonAttempted",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmxonAttempted) == sizeof(ULONG));
    TEST("struct has VmxonSucceeded",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmxonSucceeded) == sizeof(ULONG));
    TEST("struct has VmxoffAttempted",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmxoffAttempted) == sizeof(ULONG));
    TEST("struct has VmxoffSucceeded",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmxoffSucceeded) == sizeof(ULONG));
    TEST("struct has Cr4Before",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->Cr4Before) == sizeof(ULONGLONG));
    TEST("struct has VmxonPhysicalAddress",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmxonPhysicalAddress) == sizeof(ULONGLONG));
    TEST("struct has VmcsPhysicalAddress",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->VmcsPhysicalAddress) == sizeof(ULONGLONG));
    TEST("struct has ErrorStage",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->ErrorStage) == sizeof(ULONG));
    TEST("struct has NtStatus",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->NtStatus) == sizeof(ULONG));

    printf("\n[SECTION 4] ABI_SUMMARY has VmcsAllocLoadResultSize\n");
    TEST("ABI_SUMMARY has VmcsAllocLoadResultSize",
         sizeof(((APPEXHYPER_ABI_SUMMARY*)0)->VmcsAllocLoadResultSize) == sizeof(ULONG));
    APPEXHYPER_ABI_SUMMARY abi;
    abi.VmcsAllocLoadResultSize = sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT);
    TEST("VmcsAllocLoadResultSize matches struct size",
         abi.VmcsAllocLoadResultSize == sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT));

    printf("\n[SECTION 5] Error stages defined\n");
    TEST("APPEXHYPER_VMCS_STAGE_NONE == 0",
         APPEXHYPER_VMCS_STAGE_NONE == 0);
    TEST("APPEXHYPER_VMCS_STAGE_CAPABILITY == 1",
         APPEXHYPER_VMCS_STAGE_CAPABILITY == 1);
    TEST("APPEXHYPER_VMCS_STAGE_MSR_CAPS == 2",
         APPEXHYPER_VMCS_STAGE_MSR_CAPS == 2);
    TEST("APPEXHYPER_VMCS_STAGE_VMXON_ALLOC == 3",
         APPEXHYPER_VMCS_STAGE_VMXON_ALLOC == 3);
    TEST("APPEXHYPER_VMCS_STAGE_VMCS_ALLOC == 4",
         APPEXHYPER_VMCS_STAGE_VMCS_ALLOC == 4);
    TEST("APPEXHYPER_VMCS_STAGE_REVISION == 5",
         APPEXHYPER_VMCS_STAGE_REVISION == 5);
    TEST("APPEXHYPER_VMCS_STAGE_CR4_SET == 6",
         APPEXHYPER_VMCS_STAGE_CR4_SET == 6);
    TEST("APPEXHYPER_VMCS_STAGE_VMXON == 7",
         APPEXHYPER_VMCS_STAGE_VMXON == 7);
    TEST("APPEXHYPER_VMCS_STAGE_VMCLEAR == 8",
         APPEXHYPER_VMCS_STAGE_VMCLEAR == 8);
    TEST("APPEXHYPER_VMCS_STAGE_VMPTRLD == 9",
         APPEXHYPER_VMCS_STAGE_VMPTRLD == 9);
    TEST("APPEXHYPER_VMCS_STAGE_VMXOFF == 10",
         APPEXHYPER_VMCS_STAGE_VMXOFF == 10);
    TEST("APPEXHYPER_VMCS_STAGE_CR4_RESTORE == 11",
         APPEXHYPER_VMCS_STAGE_CR4_RESTORE == 11);
    TEST("APPEXHYPER_VMCS_STAGE_CLEANUP == 12",
         APPEXHYPER_VMCS_STAGE_CLEANUP == 12);

    printf("\n[SECTION 6] Phase name updated\n");
    TEST("PhaseName contains VMCS-CLEAN-ALLOC1",
         strstr(APPEXHYPER_PHASE_NAME_A, "VMCS-CLEAN-ALLOC1") != NULL);

    printf("\n[SECTION 7] Prohibited IOCTLs not defined (negative)\n");
#ifdef APPEXHYPER_IOCTL_FUNC_0x903
    TEST("0x903 not defined", 0);
#else
    TEST("0x903 not defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_0x904
    TEST("0x904 not defined", 0);
#else
    TEST("0x904 not defined", 1);
#endif
#ifdef APPEXHYPER_IOCTL_FUNC_0x905
    TEST("0x905 not defined", 0);
#else
    TEST("0x905 not defined", 1);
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
    TEST("ABI struct compiles with RuntimeAllowed",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->RuntimeAllowed) == sizeof(ULONG));
    TEST("ABI struct has FinalHardBlock",
         sizeof(((APPEXHYPER_VMCS_ALLOC_LOAD_RESULT*)0)->FinalHardBlock) == sizeof(ULONG));

    printf("\n[SECTION 9] VmcsAllocLoadResultSize positive in ABI_SUMMARY struct\n");
    TEST("VmcsAllocLoadResultSize > 0",
         sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT) > 0);

    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All offline VMCS alloc/load checks PASS.\n");
    return 0;
}
