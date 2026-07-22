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

struct SDM_CHECK {
    int index;
    const char* section;
    const char* rule;
    const char* description;
};

static const SDM_CHECK sdmChecks[] = {
    { 0,  "26.3.1",   "General",             "Guest state is invalid (non-specific check)" },
    { 1,  "26.3.1.1", "CR0 fixed bits",      "Guest CR0 must equal (CR0_FIXED0 & ~CR0_FIXED1) | (desired & CR0_FIXED1)" },
    { 2,  "26.3.1.1", "CR4 fixed bits",      "Guest CR4 must equal (CR4_FIXED0 & ~CR4_FIXED1) | (desired & CR4_FIXED1)" },
    { 3,  "26.3.1.2", "CS register",         "CS S=1, type=code-execute-accessed, DPL, present, L vs D, must not be unusable" },
    { 4,  "26.3.1.2", "SS register",         "SS DPL=CPL, S=1, type=data-RW, present, DPL must equal CS DPL" },
    { 5,  "26.3.1.3", "SS selector",         "SS selector TI=0, CPL must match RPL; if SS unusable then CPL must equal CS DPL" },
    { 6,  "26.3.1.3", "DS/ES/FS/GS unusable","If segment is usable: S=1, type must be data, DPL >= CPL (or DPL=CPL for non-conforming)" },
    { 7,  "26.3.1.3", "DS/ES/FS/GS selector","For each usable segment: selector TI=0, RPL <= CPL" },
    { 8,  "26.3.1.4", "TR register",         "TR S=0 (system), type=TSS-busy (11 or 3), present, DPL=0, limit >= 0x67" },
    { 9,  "26.3.1.4", "LDTR register",       "If LDTR unusable: no check. If usable: S=0, type must be LDT (2)" },
    { 10, "26.3.1.5", "GDTR/IDTR base/limit","GDTR limit must be >= 7 and <= 0xFFFF; IDTR limit must be <= 0xFFFF" },
    { 11, "26.3.1.5", "RIP/RSP canonical",   "RIP and RSP must be canonical (bits 63:47 all 0 or all 1)" },
    { 12, "26.3.1.6", "RFLAGS reserved",     "RFLAGS reserved bits (1,3,5,15,63:22) must be 0" },
    { 13, "26.3.1.6", "Interruptibility",    "Interruptibility state must be consistent with STI/MOV-SS blocking and NMI" },
    { 14, "26.3.1.6", "Activity state",      "Activity state: 0=active, 1=HLT (must have HLT exiting), 2=MWAIT, 3=shutdown" },
    { 15, "26.3.1.6", "PDPTEs",             "If PAE paging: PDPTEs must be valid (checked only if not using EPT)" },
    { 16, "26.3.2",   "Performance ctrl",    "VM-entry controls for performance monitoring must be consistent" },
    { 17, "26.3.2",   "PAT",                 "Guest PAT must be a valid memory-type encoding" },
    { 18, "26.3.2",   "EFER",                "EFER.SCE/LME/LMA must be consistent with CR0.PG and VM-entry controls" },
    { 19, "26.3.2",   "Debug ctl",           "If load-debug-controls=1, guest DEBUGCTL must be valid" },
    { 20, "26.3.3",   "VMCS link pointer",   "VMCS link pointer must be ~0ULL or point to a valid VMCS region" },
};

static void PrintSdmDecode(ULONG checkIndex)
{
    int count = sizeof(sdmChecks) / sizeof(sdmChecks[0]);
    for (int i = 0; i < count; i++) {
        if (sdmChecks[i].index == (int)checkIndex) {
            printf("  GuestStateCheckIndex : %u\n", checkIndex);
            printf("  Intel SDM Section   : %s\n", sdmChecks[i].section);
            printf("  Rule Name           : %s\n", sdmChecks[i].rule);
            printf("  Description         : %s\n", sdmChecks[i].description);
            return;
        }
    }
    printf("  GuestStateCheckIndex : %u (unknown check index)\n", checkIndex);
}

static const char* FieldName(ULONG encoding)
{
    switch (encoding) {
    case 0x6800: return "GUEST_CR0";
    case 0x6802: return "GUEST_CR3";
    case 0x6804: return "GUEST_CR4";
    case 0x681E: return "GUEST_RIP";
    case 0x681C: return "GUEST_RSP";
    case 0x6820: return "GUEST_RFLAGS";
    case 0x0802: return "GUEST_CS_SEL";
    case 0x6808: return "GUEST_CS_BASE";
    case 0x4802: return "GUEST_CS_LIMIT";
    case 0x4816: return "GUEST_CS_ACCESS";
    case 0x0804: return "GUEST_SS_SEL";
    case 0x680A: return "GUEST_SS_BASE";
    case 0x4804: return "GUEST_SS_LIMIT";
    case 0x4818: return "GUEST_SS_ACCESS";
    case 0x0806: return "GUEST_DS_SEL";
    case 0x680C: return "GUEST_DS_BASE";
    case 0x4806: return "GUEST_DS_LIMIT";
    case 0x481A: return "GUEST_DS_ACCESS";
    case 0x0800: return "GUEST_ES_SEL";
    case 0x6806: return "GUEST_ES_BASE";
    case 0x4800: return "GUEST_ES_LIMIT";
    case 0x4814: return "GUEST_ES_ACCESS";
    case 0x0808: return "GUEST_FS_SEL";
    case 0x680E: return "GUEST_FS_BASE";
    case 0x4808: return "GUEST_FS_LIMIT";
    case 0x481C: return "GUEST_FS_ACCESS";
    case 0x080A: return "GUEST_GS_SEL";
    case 0x6810: return "GUEST_GS_BASE";
    case 0x480A: return "GUEST_GS_LIMIT";
    case 0x481E: return "GUEST_GS_ACCESS";
    case 0x080E: return "GUEST_TR_SEL";
    case 0x6814: return "GUEST_TR_BASE";
    case 0x480E: return "GUEST_TR_LIMIT";
    case 0x4822: return "GUEST_TR_ACCESS";
    case 0x080C: return "GUEST_LDTR_SEL";
    case 0x6812: return "GUEST_LDTR_BASE";
    case 0x480C: return "GUEST_LDTR_LIMIT";
    case 0x4820: return "GUEST_LDTR_ACCESS";
    case 0x6816: return "GUEST_GDTR_BASE";
    case 0x4810: return "GUEST_GDTR_LIMIT";
    case 0x6818: return "GUEST_IDTR_BASE";
    case 0x4812: return "GUEST_IDTR_LIMIT";
    case 0x2800: return "GUEST_VMCS_LINK_PTR";
    case 0x2802: return "GUEST_DEBUGCTL";
    case 0x2804: return "GUEST_PAT";
    case 0x2806: return "GUEST_EFER";
    case 0x681A: return "GUEST_DR7";
    case 0x4824: return "GUEST_INTERRUPTIBILITY";
    case 0x4826: return "GUEST_ACTIVITY";
    case 0x6822: return "GUEST_PENDING_DBG";
    case 0x482A: return "GUEST_SYSENTER_CS";
    case 0x6824: return "GUEST_SYSENTER_ESP";
    case 0x6826: return "GUEST_SYSENTER_EIP";
    case 0x6C00: return "HOST_CR0";
    case 0x6C02: return "HOST_CR3";
    case 0x6C04: return "HOST_CR4";
    case 0x6C14: return "HOST_RSP";
    case 0x6C16: return "HOST_RIP";
    case 0x0C02: return "HOST_CS_SEL";
    case 0x0C04: return "HOST_SS_SEL";
    case 0x0C06: return "HOST_DS_SEL";
    case 0x0C00: return "HOST_ES_SEL";
    case 0x0C08: return "HOST_FS_SEL";
    case 0x0C0A: return "HOST_GS_SEL";
    case 0x0C0C: return "HOST_TR_SEL";
    case 0x6C0C: return "HOST_GDTR_BASE";
    case 0x6C0E: return "HOST_IDTR_BASE";
    case 0x6C06: return "HOST_FS_BASE";
    case 0x6C08: return "HOST_GS_BASE";
    case 0x6C0A: return "HOST_TR_BASE";
    case 0x4C00: return "HOST_SYSENTER_CS";
    case 0x6C10: return "HOST_SYSENTER_ESP";
    case 0x6C12: return "HOST_SYSENTER_EIP";
    case 0x2C00: return "HOST_PAT";
    case 0x2C02: return "HOST_EFER";
    case 0x4000: return "PIN_BASED_CTLS";
    case 0x4002: return "PROC_BASED_CTLS";
    case 0x401E: return "SECONDARY_PROC_CTLS";
    case 0x400C: return "EXIT_CTLS";
    case 0x4012: return "ENTRY_CTLS";
    case 0x4004: return "EXCEPTION_BITMAP";
    case 0x400A: return "CR3_TARGET_COUNT";
    default:     return "UNKNOWN";
    }
}

int main()
{
    printf("============================================\n");
    printf("  BOOTFAST-3B3 VMCS AUDIT CLIENT\n");
    printf("  IOCTL 0x911 - APPEXHYPER_VMCS_AUDIT_ONCE\n");
    printf("============================================\n\n");

    // ---- Open device ----
    printf("[1] Opening \\\\.\\APPEXHyper...\n");
    HANDLE hDevice = CreateFileA("\\\\.\\AppexHyper",
                                  GENERIC_READ | GENERIC_WRITE,
                                  0, NULL,
                                  OPEN_EXISTING,
                                  FILE_ATTRIBUTE_NORMAL,
                                  NULL);
    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("  FAIL: CreateFile (error %lu)\n", GetLastError());
        return EXIT_FAILURE;
    }
    TEST("Device open", hDevice != INVALID_HANDLE_VALUE);

    // ---- Send IOCTL 0x911 ----
    printf("\n[2] Sending IOCTL_APPEXHYPER_VMCS_AUDIT_ONCE (0x911)...\n");
    APPEXHYPER_VMCS_AUDIT_RESULT result;
    ZeroMemory(&result, sizeof(result));
    DWORD bytesReturned = 0;
    printf("  DIAG: sizeof(APPEXHYPER_VMCS_AUDIT_RESULT) = %zu\n", sizeof(APPEXHYPER_VMCS_AUDIT_RESULT));
    BOOL ioctlOk = DeviceIoControl(hDevice,
                                   IOCTL_APPEXHYPER_VMCS_AUDIT_ONCE,
                                   NULL, 0,
                                   &result, sizeof(result),
                                   &bytesReturned,
                                   NULL);
    printf("  DIAG: DeviceIoControl returned %s\n", ioctlOk ? "TRUE (SUCCESS)" : "FALSE (FAILED)");
    if (!ioctlOk) {
        printf("  DIAG: GetLastError() = %lu (0x%08lX)\n", GetLastError(), GetLastError());
    }
    printf("  DIAG: bytesReturned = %lu\n", bytesReturned);
    printf("  DIAG: result.Magic  = 0x%08lX\n", result.Magic);
    printf("  DIAG: result.Version = %lu\n", result.Version);
    printf("  DIAG: result.Status  = 0x%08lX\n", result.Status);
    TEST("IOCTL completion", ioctlOk == TRUE);
    TEST("Bytes returned", bytesReturned >= sizeof(APPEXHYPER_VMCS_AUDIT_RESULT) / 2);
    TEST("Result magic", result.Magic == (ULONG)APPEXHYPER_VMCS_AUDIT_MAGIC);
    TEST("Result version", result.Version == APPEXHYPER_VMCS_AUDIT_VERSION);
    printf("\n");

    CloseHandle(hDevice);

    // ---- Print raw IOCTL result fields ----
    printf("============================================\n");
    printf("  RAW IOCTL RESULT FIELDS\n");
    printf("============================================\n");
    printf("  Size               : %lu\n", result.Size);
    printf("  Version            : %lu\n", result.Version);
    printf("  Magic              : 0x%08lX\n", result.Magic);
    printf("  RuntimeAllowed     : %lu\n", result.RuntimeAllowed);
    printf("  FinalHardBlock     : %lu\n", result.FinalHardBlock);
    printf("  VmxAllowed         : %lu\n", result.VmxAllowedForNextPhase);
    printf("  VmxEnabled         : %lu\n", result.VmxEnabled);
    printf("  VmcsAllocated      : %lu\n", result.VmcsAllocated);
    printf("  VmcsLoaded         : %lu\n", result.VmcsLoaded);
    printf("  VmwriteAttempted   : %lu\n", result.VmwriteAttempted);
    printf("  VmwriteSucceeded   : %lu\n", result.VmwriteSucceeded);
    printf("  VmwriteFailed      : %lu\n", result.VmwriteFailed);
    printf("  VmreadAttempted    : %lu\n", result.VmreadAttempted);
    printf("  VmreadSucceeded    : %lu\n", result.VmreadSucceeded);
    printf("  VmreadFailed       : %lu\n", result.VmreadFailed);
    printf("  VmlaunchAttempted  : %lu\n", result.VmlaunchAttempted);
    printf("  VmlaunchFailed     : %lu\n", result.VmlaunchFailed);
    printf("  VmInstructionError : 0x%016llX (%llu)\n",
           result.VmInstructionError, result.VmInstructionError);
    printf("  FirstFailField     : 0x%04lX (%s)\n",
           result.FirstFailField, FieldName(result.FirstFailField));
    printf("  FirstFailWritten   : 0x%016llX\n", result.FirstFailWritten);
    printf("  FirstFailReadback  : 0x%016llX\n", result.FirstFailReadback);
    printf("  AllReadbacksMatch  : %s\n", result.AllReadbacksMatch ? "YES" : "NO");
    printf("  Status             : 0x%08lX\n", result.Status);

    // ---- VM Instruction Error Decode ----
    printf("\n");
    printf("============================================\n");
    printf("  VM INSTRUCTION ERROR DECODE\n");
    printf("============================================\n");
    {
        ULONG errorCode = (ULONG)(result.VmInstructionError & 0xFF);
        ULONG errorDetail = (ULONG)((result.VmInstructionError >> 8) & 0xFF);
        printf("  Error code          : %u\n", errorCode);
        printf("  Error detail        : %u (bits 15:8)\n", errorDetail);

        switch (errorCode) {
        case 0:  printf("  Error name          : VMfailInvalid\n"); break;
        case 1:  printf("  Error name          : VMCALL with VMXOFF\n"); break;
        case 2:  printf("  Error name          : VMCLEAR with invalid physical addr\n"); break;
        case 3:  printf("  Error name          : VMCLEAR with VMXON pointer\n"); break;
        case 4:  printf("  Error name          : VMLAUNCH with non-clear VMCS\n"); break;
        case 5:  printf("  Error name          : VMRESUME with non-launched VMCS\n"); break;
        case 6:  printf("  Error name          : VMRESUME with corresponding VMLAUNCH\n"); break;
        case 7:  printf("  Error name          : VM entry with invalid guest state\n"); break;
        case 8:  printf("  Error name          : VM entry with invalid host state\n"); break;
        case 9:  printf("  Error name          : VMPTRLD with invalid physical addr\n"); break;
        case 10: printf("  Error name          : VMPTRLD with VMXON pointer\n"); break;
        case 11: printf("  Error name          : VMPTRLD with incorrect revision\n"); break;
        case 12: printf("  Error name          : VMREAD/VMWRITE from/to unsupported field\n"); break;
        case 13: printf("  Error name          : VMWRITE to read-only field\n"); break;
        default: printf("  Error name          : Unknown error code\n"); break;
        }
        printf("\n");

        if (errorCode == 7) {
            printf("  >>> GuestStateCheckIndex = %u <<<\n", errorDetail);
            printf("\n");
            PrintSdmDecode(errorDetail);
        } else if (result.VmlaunchAttempted && result.VmlaunchFailed) {
            printf("  VMLAUNCH failed with error %u (not Error 7 - no SDM check index)\n", errorCode);
        } else if (result.VmlaunchAttempted && !result.VmlaunchFailed) {
            printf("  VMLAUNCH succeeded (no error)\n");
        } else {
            printf("  VMLAUNCH was not attempted (error during setup)\n");
        }
    }

    // ---- Control Fields ----
    printf("\n");
    printf("============================================\n");
    printf("  CONTROL FIELDS\n");
    printf("============================================\n");
    printf("  PinBased            : 0x%08lX\n", result.PinBasedCtrls);
    printf("  PrimaryProcessor    : 0x%08lX\n", result.PrimaryProcCtrls);
    printf("  SecondaryProcessor  : 0x%08lX\n", result.SecondaryProcCtrls);
    printf("  ExitControls        : 0x%08lX\n", result.ExitCtrls);
    printf("  EntryControls       : 0x%08lX\n", result.EntryCtrls);
    printf("  ExceptionBitmap     : 0x%08lX\n", result.ExceptionBitmap);
    printf("  CR3TargetCount      : %lu\n", result.Cr3TargetCount);

    // ---- Host State ----
    printf("\n");
    printf("============================================\n");
    printf("  HOST STATE\n");
    printf("============================================\n");
    printf("  CR0                 : 0x%016llX\n", result.HostCr0);
    printf("  CR3                 : 0x%016llX\n", result.HostCr3);
    printf("  CR4                 : 0x%016llX\n", result.HostCr4);
    printf("  RIP                 : 0x%016llX\n", result.HostRip);
    printf("  RSP                 : 0x%016llX\n", result.HostRsp);

    // ---- Guest State ----
    printf("\n");
    printf("============================================\n");
    printf("  GUEST STATE\n");
    printf("============================================\n");
    printf("  CR0                 : 0x%016llX\n", result.GuestCr0);
    printf("  CR3                 : 0x%016llX\n", result.GuestCr3);
    printf("  CR4                 : 0x%016llX\n", result.GuestCr4);
    printf("  RIP                 : 0x%016llX\n", result.GuestRip);
    printf("  RSP                 : 0x%016llX\n", result.GuestRsp);
    printf("  RFLAGS              : 0x%016llX\n", result.GuestRflags);
    printf("  EFER                : 0x%016llX\n", result.GuestEfer);
    printf("  ActivityState       : %lu\n", result.GuestActivity);
    printf("  Interruptibility    : %lu\n", result.GuestInterruptibility);
    printf("  EntryInterruptionInfo: 0x%08lX\n", result.GuestEntryIntrInfo);
    printf("  VMCSLinkPtr         : 0x%016llX\n", result.GuestVmcsLinkPtr);

    printf("\n  -- Segment Access Rights --\n");
    printf("  CS Access           : 0x%08lX\n", result.GuestCsAccess);
    printf("  SS Access           : 0x%08lX\n", result.GuestSsAccess);
    printf("  DS Access           : 0x%08lX\n", result.GuestDsAccess);
    printf("  ES Access           : 0x%08lX\n", result.GuestEsAccess);
    printf("  TR Access           : 0x%08lX\n", result.GuestTrAccess);
    printf("  LDTR Access         : 0x%08lX\n", result.GuestLdtrAccess);

    // ---- First Mismatch Detail ----
    printf("\n");
    printf("============================================\n");
    printf("  VMWRITE / VMREAD VERIFICATION\n");
    printf("============================================\n");
    if (result.AllReadbacksMatch) {
        printf("  All VMWRITE values confirmed by VMREAD: YES\n");
    } else {
        printf("  All VMWRITE values confirmed by VMREAD: NO\n");
        printf("\n");
        printf("  First Mismatch:\n");
        printf("    Field   : 0x%04lX (%s)\n",
               result.FirstFailField, FieldName(result.FirstFailField));
        printf("    Written : 0x%016llX\n", result.FirstFailWritten);
        printf("    ReadBack: 0x%016llX\n", result.FirstFailReadback);
        if (result.FirstFailField & 0x80000000) {
            printf("    Note    : VMREAD of this field failed (not a mismatch)\n");
        } else {
            printf("    Status  : MISMATCH\n");
        }
    }

    // ---- Summary ----
    printf("\n");
    printf("============================================\n");
    printf("  VMCS AUDIT SUMMARY\n");
    printf("============================================\n");
    printf("  VMWRITE count         : %lu\n", result.VmwriteAttempted);
    printf("  VMWRITE succeeded     : %lu\n", result.VmwriteSucceeded);
    printf("  VMWRITE failed        : %lu\n", result.VmwriteFailed);
    printf("  VMREAD count          : %lu\n", result.VmreadAttempted);
    printf("  VMREAD succeeded      : %lu\n", result.VmreadSucceeded);
    printf("  VMREAD failed         : %lu\n", result.VmreadFailed);
    printf("  Mismatch count        : %s\n", result.AllReadbacksMatch ? "0" : ">=1");
    printf("  VMLAUNCH attempted    : %s\n", result.VmlaunchAttempted ? "YES" : "NO");
    printf("  VMLAUNCH succeeded    : %s\n", (!result.VmlaunchFailed && result.VmlaunchAttempted) ? "YES" : "NO");
    printf("  VMLAUNCH failed       : %s\n", result.VmlaunchFailed ? "YES" : "NO");
    printf("  VM Instruction Error  : 0x%016llX (%llu)\n",
           result.VmInstructionError, result.VmInstructionError);

    ULONG errorCode = (ULONG)(result.VmInstructionError & 0xFF);
    if (errorCode == 7) {
        ULONG checkIndex = (ULONG)((result.VmInstructionError >> 8) & 0xFF);
        printf("  GuestStateCheckIndex : %lu\n", checkIndex);
    } else {
        printf("  GuestStateCheckIndex : N/A (not Error 7)\n");
    }
    printf("  Driver NtStatus       : 0x%08lX\n", result.Status);
    printf("\n");

    // ---- Test results ----
    printf("============================================\n");
    printf("  TESTS: %d passed, %d failed\n", g_passed, g_failed);
    printf("============================================\n");

    return EXIT_SUCCESS;
}
