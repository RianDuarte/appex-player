#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_final_prelaunch_vmcs_ept.h"
#include "inc/appexhyper.h"

#define IA32_VMX_BASIC              0x00000480
#define IA32_VMX_PINBASED_CTLS      0x00000481
#define IA32_VMX_PROCBASED_CTLS     0x00000482
#define IA32_VMX_EXIT_CTLS          0x00000483
#define IA32_VMX_ENTRY_CTLS         0x00000484
#define IA32_VMX_PROCBASED_CTLS2    0x0000048B
#define IA32_VMX_TRUE_PINBASED_CTLS  0x0000048D
#define IA32_VMX_TRUE_PROCBASED_CTLS 0x0000048E
#define IA32_VMX_TRUE_EXIT_CTLS      0x0000048F
#define IA32_VMX_TRUE_ENTRY_CTLS     0x00000490
#define IA32_VMX_EPT_VPID_CAP       0x0000048C
#define IA32_VMX_CR0_FIXED0         0x00000486
#define IA32_VMX_CR4_FIXED0         0x00000488
#define IA32_EFER                   0xC0000080
#define IA32_PAT                    0x00000277
#define MSR_FS_BASE                 0xC0000100
#define MSR_GS_BASE                 0xC0000101
#define IA32_SYSENTER_CS            0x00000174
#define IA32_SYSENTER_ESP           0x00000175
#define IA32_SYSENTER_EIP           0x00000176

#define CR4_VMXE                    (1ULL << 13)
#define POOL_TAG_VMXON              'XMVN'
#define POOL_TAG_VMCS               'SMVC'
#define POOL_TAG_EPT                'TPEA'
#define POOL_TAG_GUEST              'TSEG'

#define VMCS_VM_INSTRUCTION_ERROR   0x00004400
#define VMCS_GUEST_VMCS_LINK_PTR    0x00002800
#define VMCS_EXCEPTION_BITMAP       0x00004004
#define VMCS_PIN_BASED_CTLS         0x00004000
#define VMCS_CPU_BASED_CTLS         0x00004002
#define VMCS_CPU_BASED_CTLS2        0x0000401E
#define VMCS_EXIT_CTLS              0x0000400C
#define VMCS_ENTRY_CTLS             0x00004012
#define VMCS_EPTP                   0x00002C00

#define VMCS_HOST_CR0               0x00006C00
#define VMCS_HOST_CR3               0x00006C02
#define VMCS_HOST_CR4               0x00006C04
#define VMCS_HOST_FS_BASE           0x00006C06
#define VMCS_HOST_GS_BASE           0x00006C08
#define VMCS_HOST_TR_BASE           0x00006C0A
#define VMCS_HOST_GDTR_BASE         0x00006C0C
#define VMCS_HOST_IDTR_BASE         0x00006C0E
#define VMCS_HOST_SYSENTER_ESP      0x00006C10
#define VMCS_HOST_SYSENTER_EIP      0x00006C12
#define VMCS_HOST_RSP               0x00006C14
#define VMCS_HOST_RIP               0x00006C16
#define VMCS_HOST_CS_SELECTOR       0x00000C02
#define VMCS_HOST_SS_SELECTOR       0x00000C04
#define VMCS_HOST_DS_SELECTOR       0x00000C06
#define VMCS_HOST_ES_SELECTOR       0x00000C00
#define VMCS_HOST_FS_SELECTOR       0x00000C08
#define VMCS_HOST_GS_SELECTOR       0x00000C0A
#define VMCS_HOST_TR_SELECTOR       0x00000C0C
#define VMCS_HOST_SYSENTER_CS       0x00004C00
#define VMCS_HOST_IA32_EFER         0x00002C02

#define VMCS_GUEST_CR0              0x00006800
#define VMCS_GUEST_CR3              0x00006802
#define VMCS_GUEST_CR4              0x00006804
#define VMCS_GUEST_RSP              0x0000681C
#define VMCS_GUEST_RIP              0x0000681E
#define VMCS_GUEST_RFLAGS           0x00006820
#define VMCS_GUEST_GDTR_BASE        0x00006816
#define VMCS_GUEST_GDTR_LIMIT       0x00004810
#define VMCS_GUEST_IDTR_BASE        0x00006818
#define VMCS_GUEST_IDTR_LIMIT       0x00004812
#define VMCS_GUEST_IA32_DEBUGCTL    0x00002802
#define VMCS_GUEST_IA32_PAT         0x00002804
#define VMCS_GUEST_IA32_EFER        0x00002806
#define VMCS_GUEST_DR7              0x0000681A
#define VMCS_GUEST_INTERRUPTIBILITY 0x00004824
#define VMCS_GUEST_ACTIVITY         0x00004826
#define VMCS_GUEST_SYSENTER_CS      0x0000482A
#define VMCS_GUEST_SYSENTER_ESP     0x00006824
#define VMCS_GUEST_SYSENTER_EIP     0x00006826
#define VMCS_GUEST_PENDING_DBG      0x00006822
#define VMCS_GUEST_CS_SELECTOR      0x00000802
#define VMCS_GUEST_SS_SELECTOR      0x00000804
#define VMCS_GUEST_DS_SELECTOR      0x00000806
#define VMCS_GUEST_ES_SELECTOR      0x00000800
#define VMCS_GUEST_FS_SELECTOR      0x00000808
#define VMCS_GUEST_GS_SELECTOR      0x0000080A
#define VMCS_GUEST_TR_SELECTOR      0x0000080E
#define VMCS_GUEST_CS_BASE          0x00006808
#define VMCS_GUEST_SS_BASE          0x0000680A
#define VMCS_GUEST_DS_BASE          0x0000680C
#define VMCS_GUEST_ES_BASE          0x00006806
#define VMCS_GUEST_FS_BASE          0x0000680E
#define VMCS_GUEST_GS_BASE          0x00006810
#define VMCS_GUEST_TR_BASE          0x00006814
#define VMCS_GUEST_CS_LIMIT         0x00004802
#define VMCS_GUEST_SS_LIMIT         0x00004804
#define VMCS_GUEST_DS_LIMIT         0x00004806
#define VMCS_GUEST_ES_LIMIT         0x00004800
#define VMCS_GUEST_FS_LIMIT         0x00004808
#define VMCS_GUEST_GS_LIMIT         0x0000480A
#define VMCS_GUEST_TR_LIMIT         0x0000480E
#define VMCS_GUEST_CS_ACCESS_RIGHTS  0x00004816
#define VMCS_GUEST_SS_ACCESS_RIGHTS  0x00004818
#define VMCS_GUEST_DS_ACCESS_RIGHTS  0x0000481A
#define VMCS_GUEST_ES_ACCESS_RIGHTS  0x00004814
#define VMCS_GUEST_FS_ACCESS_RIGHTS  0x0000481C
#define VMCS_GUEST_GS_ACCESS_RIGHTS  0x0000481E
#define VMCS_GUEST_TR_ACCESS_RIGHTS  0x00004822

#define FULL_CTRL_COUNT   7
#define FULL_HOST_COUNT  21
#define FULL_GUEST_COUNT 45

#define GUEST_DR7_SAFE_VALUE        0x400ULL
#define GUEST_DEBUGCTL_SAFE_VALUE   0ULL

typedef struct _VMCS_FIELD_ENTRY {
    UINT64 Encoding;
    UINT64 Value;
} VMCS_FIELD_ENTRY;

static UINT64 ReadTrBase(UINT64 gdtrBase, UINT32 gdtrLimit, USHORT trSel)
{
    UINT64 descOffset;
    UINT64 trBase = 0;
    if (trSel == 0) return 0;
    descOffset = trSel & ~0x7ULL;
    if (descOffset + 15 > gdtrLimit) return 0;
    __try {
        PUCHAR entry = (PUCHAR)(gdtrBase + descOffset);
        trBase = (UINT64)entry[2] | ((UINT64)entry[3] << 8) |
                 ((UINT64)entry[4] << 16) | ((UINT64)entry[7] << 24);
        trBase |= ((UINT64)*(UINT32*)(entry + 8) << 32);
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return trBase;
}

static UINT64 ReadMsr(ULONG msr)
{
    return __readmsr(msr);
}

static PVOID GetAlignedVa(PVOID alloc)
{
    return (PVOID)(((ULONG_PTR)alloc + 0xFFF) & ~(ULONG_PTR)0xFFF);
}

static UINT64 GetPagePa(PVOID alloc)
{
    PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(GetAlignedVa(alloc));
    return pa.QuadPart;
}

static PVOID AllocAlignedPage(ULONG tag)
{
    PVOID alloc;
    PVOID page;
    alloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, 0x2000, tag);
    if (!alloc) return NULL;
    RtlZeroMemory(alloc, 0x2000);
    page = GetAlignedVa(alloc);
    RtlZeroMemory(page, 0x1000);
    return alloc;
}

static void FreeAlignedAlloc(PVOID alloc, ULONG tag)
{
    if (alloc) ExFreePoolWithTag(alloc, tag);
}

NTSTATUS AppexFinalPrelaunchVmcsEptNoLaunch(PAPPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT Result)
{
    ULONG_PTR prevAff = 0;
    PVOID vmxonAlloc = NULL, vmxonRegion = NULL;
    PVOID vmcsAlloc = NULL, vmcsRegion = NULL;
    UINT64 vmxonRegionPa = 0, vmcsRegionPa = 0;

    PVOID pml4Alloc = NULL, pdptAlloc = NULL, pdAlloc = NULL, ptAlloc = NULL;
    PVOID guestBackingAlloc = NULL;
    UINT64 pml4Pa = 0, pdptPa = 0, pdPa = 0, ptPa = 0, guestBackingPa = 0;

    BOOLEAN vmxonStarted = FALSE;
    BOOLEAN vmcsLoaded = FALSE;
    BOOLEAN cr4Modified = FALSE;
    UINT64 cr4Original = 0, cr4WithVmxe = 0;

    UINT64 eptpValue = 0;
    UINT64 eptVpidCap = 0;
    BOOLEAN eptSupported = FALSE;

    UINT64 vmcsRevisionId = 0;
    UINT64 cr0Fixed0, cr4Fixed0;
    UINT64 hostCr0, hostCr3, hostCr4, hostEfer;
    UINT64 hostRsp;
    USHORT csSel, ssSel, dsSel, esSel, fsSel, gsSel, trSel;
    UINT64 gdtrBase, idtrBase;
    UINT32 gdtrLimit, idtrLimit;
    UINT64 trBase, hostFsBase, hostGsBase;
    UINT64 hostSysenterCs, hostSysenterEsp, hostSysenterEip;

    UINT64 vmwriteCount = 0;
    UINT64 vmreadCount = 0;
    UINT32 i;

    if (!Result) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT);
    Result->Version = 1;

    Result->TargetCpu = KeGetCurrentProcessorNumber();
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << Result->TargetCpu));

    __try {

        // === Read EPT capability ===
        eptVpidCap = ReadMsr(IA32_VMX_EPT_VPID_CAP);
        eptSupported = (eptVpidCap & 0x1ULL) != 0;
        Result->EptSupported = eptSupported ? 1ULL : 0ULL;

        if (!eptSupported) {
            Result->FailureMask |= APPEX_PRELAUNCH_FAIL_EPT_NOT_SUPPORTED;
            goto cleanup;
        }

        // === Save CR4 ===
        cr4Original = __readcr4();
        Result->Cr4Original = cr4Original;

        // === Read MSRs ===
        vmcsRevisionId = ReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;
        Result->VmcsRevisionId = vmcsRevisionId;
        cr0Fixed0 = ReadMsr(IA32_VMX_CR0_FIXED0);
        cr4Fixed0 = ReadMsr(IA32_VMX_CR4_FIXED0);
        hostCr0 = __readcr0() | cr0Fixed0;
        hostCr3 = __readcr3();
        hostCr4 = (__readcr4() | CR4_VMXE | cr4Fixed0);
        hostEfer = ReadMsr(IA32_EFER);

        {
            APPEX_DTR gdtr, idtr;
            csSel = AppexAsmReadCs();
            ssSel = AppexAsmReadSs();
            dsSel = AppexAsmReadDs();
            esSel = AppexAsmReadEs();
            fsSel = AppexAsmReadFs();
            gsSel = AppexAsmReadGs();
            AppexAsmReadTr(&trSel);
            AppexAsmReadGdtr(&gdtr);
            AppexAsmReadIdtr(&idtr);
            gdtrBase = gdtr.Base;
            gdtrLimit = gdtr.Limit;
            idtrBase = idtr.Base;
            idtrLimit = idtr.Limit;
        }
        trBase = ReadTrBase(gdtrBase, gdtrLimit, trSel);
        hostFsBase = ReadMsr(MSR_FS_BASE);
        hostGsBase = ReadMsr(MSR_GS_BASE);
        hostSysenterCs = ReadMsr(IA32_SYSENTER_CS);
        hostSysenterEsp = ReadMsr(IA32_SYSENTER_ESP);
        hostSysenterEip = ReadMsr(IA32_SYSENTER_EIP);
        hostRsp = (UINT64)&hostRsp;

        // === Allocate VMXON region ===
        vmxonAlloc = AllocAlignedPage(POOL_TAG_VMXON);
        if (!vmxonAlloc) {
            Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMXON_ALLOC;
            goto cleanup;
        }
        vmxonRegion = GetAlignedVa(vmxonAlloc);
        RtlZeroMemory(vmxonRegion, 0x1000);
        *(volatile UINT32*)vmxonRegion = (UINT32)vmcsRevisionId;
        vmxonRegionPa = GetPagePa(vmxonAlloc);
        Result->VmxonRegionPa = vmxonRegionPa;

        // === Allocate VMCS region ===
        vmcsAlloc = AllocAlignedPage(POOL_TAG_VMCS);
        if (!vmcsAlloc) {
            Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMCS_ALLOC;
            goto cleanup;
        }
        vmcsRegion = GetAlignedVa(vmcsAlloc);
        RtlZeroMemory(vmcsRegion, 0x1000);
        *(volatile UINT32*)vmcsRegion = (UINT32)vmcsRevisionId;
        vmcsRegionPa = GetPagePa(vmcsAlloc);
        Result->VmcsRegionPa = vmcsRegionPa;

        // === Allocate EPT tables (4 levels: PML4, PDPT, PD, PT) ===
        pml4Alloc = AllocAlignedPage(POOL_TAG_EPT);
        pdptAlloc = AllocAlignedPage(POOL_TAG_EPT);
        pdAlloc = AllocAlignedPage(POOL_TAG_EPT);
        ptAlloc = AllocAlignedPage(POOL_TAG_EPT);
        if (!pml4Alloc || !pdptAlloc || !pdAlloc || !ptAlloc) {
            Result->FailureMask |= APPEX_PRELAUNCH_FAIL_EPT_ALLOC;
            goto cleanup;
        }
        pml4Pa = GetPagePa(pml4Alloc);
        pdptPa = GetPagePa(pdptAlloc);
        pdPa = GetPagePa(pdAlloc);
        ptPa = GetPagePa(ptAlloc);

        // === Allocate guest backing page (separate from EPT tables!) ===
        guestBackingAlloc = AllocAlignedPage(POOL_TAG_GUEST);
        if (!guestBackingAlloc) {
            Result->FailureMask |= APPEX_PRELAUNCH_FAIL_GUEST_BACKING;
            goto cleanup;
        }
        guestBackingPa = GetPagePa(guestBackingAlloc);
        Result->GuestHostBackingPa = guestBackingPa;
        Result->GuestBackingAllocated = 1;

        // === Build EPT page tables ===
        {
            PULONG64 pml4e = (PULONG64)GetAlignedVa(pml4Alloc);
            PULONG64 pdpte = (PULONG64)GetAlignedVa(pdptAlloc);
            PULONG64 pde   = (PULONG64)GetAlignedVa(pdAlloc);
            PULONG64 pte   = (PULONG64)GetAlignedVa(ptAlloc);
            UINT64 j;

            // PML4[0] -> PDPT: covers GPA 0..512GB (R|W|X for non-leaf)
            pml4e[0] = (pdptPa & 0x000FFFFFFFFFF000ULL) | 0x007ULL;
            // PDPT[0] -> PD: covers GPA 0..1GB (R|W|X for non-leaf)
            pdpte[0] = (pdPa & 0x000FFFFFFFFFF000ULL) | 0x007ULL;
            // PD[0] -> PT: covers GPA 0..2MB (R|W|X for non-leaf)
            pde[0] = (ptPa & 0x000FFFFFFFFFF000ULL) | 0x007ULL;
            // PT[0] -> guest backing page at GPA 0x0000 (R|W|X + WB + IPAT)
            pte[0] = (guestBackingPa & 0x000FFFFFFFFFF000ULL) | 0x077ULL;
            // Remaining PT entries: zero (unmapped)
            for (j = 1; j < 512; j++) {
                pte[j] = 0;
            }
        }

        // === Verify guest backing page is NOT any EPT table page ===
        Result->GuestCodeIsNotEptTable = 1;
        if (guestBackingPa == pml4Pa || guestBackingPa == pdptPa ||
            guestBackingPa == pdPa || guestBackingPa == ptPa) {
            Result->GuestCodeIsNotEptTable = 0;
        }

        // === Prepare guest code (CPUID; HLT) ===
        {
            PVOID backingPage = GetAlignedVa(guestBackingAlloc);
            UCHAR guestCode[] = { 0x0F, 0xA2, 0xF4 }; // CPUID; HLT
            RtlCopyMemory(backingPage, guestCode, sizeof(guestCode));
            Result->GuestCodePrepared = 1;
        }

        // === Calculate EPTP ===
        eptpValue = (pml4Pa & 0x000FFFFFFFFFF000ULL) |
                    (3ULL << 3) | (6ULL << 0) | (1ULL << 6);
        Result->EptpValue = eptpValue;

        // === Enable CR4.VMXE ===
        cr4WithVmxe = cr4Original | CR4_VMXE;
        __writecr4(cr4WithVmxe);
        cr4Modified = TRUE;
        Result->Cr4WithVmxe = cr4WithVmxe;

        // === VMXON ===
        Result->VmxonExecuted = 1;
        {
            unsigned char st = __vmx_on(&vmxonRegionPa);
            if (st == 0) {
                Result->VmxonSucceeded = 1;
                vmxonStarted = TRUE;
            } else {
                Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMXON;
                goto cleanup;
            }
        }

        // === VMCLEAR (initial) ===
        Result->VmclearExecuted = 1;
        {
            unsigned char st = __vmx_vmclear(&vmcsRegionPa);
            if (st == 0) {
                Result->VmclearSucceeded = 1;
            } else {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                if (Result->VmInstructionError == 0) Result->VmInstructionError = (UINT32)-1;
                Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMCLEAR;
                goto cleanup;
            }
        }

        // === VMPTRLD ===
        Result->VmptrldExecuted = 1;
        {
            unsigned char st = __vmx_vmptrld(&vmcsRegionPa);
            if (st == 0) {
                Result->VmptrldSucceeded = 1;
                vmcsLoaded = TRUE;
            } else {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                if (Result->VmInstructionError == 0) Result->VmInstructionError = (UINT32)-1;
                Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMPTRLD;
                goto cleanup;
            }
        }

        // === CONTROL FIELDS (with EPT enabled) ===
        {
            VMCS_FIELD_ENTRY ctrls[FULL_CTRL_COUNT];

            ctrls[0].Encoding = VMCS_PIN_BASED_CTLS;
            ctrls[0].Value = 0x00000001ULL | 0x00000008ULL; // EXT_INT + NMI exiting

            ctrls[1].Encoding = VMCS_CPU_BASED_CTLS;
            ctrls[1].Value = (1ULL << 6) | 0x00000080ULL;   // activate secondary + HLT exiting
            Result->ActivateSecondaryControls = 1;

            ctrls[2].Encoding = VMCS_CPU_BASED_CTLS2;
            ctrls[2].Value = (1ULL << 1);                     // enable EPT
            Result->EptEnabledInControls = 1;

            ctrls[3].Encoding = VMCS_EXIT_CTLS;
            ctrls[3].Value = (1ULL << 9);                     // host address space size (long mode)

            ctrls[4].Encoding = VMCS_ENTRY_CTLS;
            ctrls[4].Value = (1ULL << 9);                     // guest address space size (long mode)

            ctrls[5].Encoding = VMCS_EXCEPTION_BITMAP;
            ctrls[5].Value = 0;

            ctrls[6].Encoding = VMCS_GUEST_VMCS_LINK_PTR;
            ctrls[6].Value = 0xFFFFFFFFFFFFFFFFULL;

            for (i = 0; i < FULL_CTRL_COUNT; i++, vmwriteCount++) {
                unsigned char st = __vmx_vmwrite(ctrls[i].Encoding, ctrls[i].Value);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st != 0) {
                    Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMWRITE_CTRL;
                }
            }

            for (i = 0; i < FULL_CTRL_COUNT; i++, vmreadCount++) {
                UINT64 readVal = 0;
                unsigned char st = __vmx_vmread(ctrls[i].Encoding, &readVal);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st != 0) {
                    Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMREAD_CTRL;
                } else if (readVal != ctrls[i].Value) {
                    Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VALUE_MISMATCH;
                }
            }
        }

        // === Write EPTP ===
        Result->EptpWritten = 1;
        {
            unsigned char st = __vmx_vmwrite(VMCS_EPTP, eptpValue);
            vmwriteCount++;
            if (st != 0) {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                Result->FailureMask |= APPEX_PRELAUNCH_FAIL_EPTP_VMWRITE;
            }

            UINT64 readEptp = 0;
            st = __vmx_vmread(VMCS_EPTP, &readEptp);
            vmreadCount++;
            if (st != 0) {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                Result->FailureMask |= APPEX_PRELAUNCH_FAIL_EPTP_VMREAD;
            }
            Result->EptpReadback = readEptp;

            if (readEptp != eptpValue) {
                Result->FailureMask |= APPEX_PRELAUNCH_FAIL_EPTP_MISMATCH;
            }
        }

        // === Verify EPT mapping: GPA 0 -> backing PA ===
        {
            PULONG64 pml4e = (PULONG64)GetAlignedVa(pml4Alloc);
            PULONG64 pdpte = (PULONG64)GetAlignedVa(pdptAlloc);
            PULONG64 pde   = (PULONG64)GetAlignedVa(pdAlloc);
            PULONG64 pte   = (PULONG64)GetAlignedVa(ptAlloc);

            if ((pte[0] & 0x000FFFFFFFFFF000ULL) == (guestBackingPa & 0x000FFFFFFFFFF000ULL) &&
                (pde[0] & 0x000FFFFFFFFFF000ULL) == (ptPa & 0x000FFFFFFFFFF000ULL) &&
                (pdpte[0] & 0x000FFFFFFFFFF000ULL) == (pdPa & 0x000FFFFFFFFFF000ULL) &&
                (pml4e[0] & 0x000FFFFFFFFFF000ULL) == (pdptPa & 0x000FFFFFFFFFF000ULL)) {
                Result->EptMapsGuestCode = 1;
            }
        }

        // === HOST STATE FIELDS ===
        {
            VMCS_FIELD_ENTRY hostFields[FULL_HOST_COUNT];

            hostFields[0].Encoding  = VMCS_HOST_CR0;           hostFields[0].Value = hostCr0;
            hostFields[1].Encoding  = VMCS_HOST_CR3;           hostFields[1].Value = hostCr3;
            hostFields[2].Encoding  = VMCS_HOST_CR4;           hostFields[2].Value = hostCr4;
            hostFields[3].Encoding  = VMCS_HOST_CS_SELECTOR;   hostFields[3].Value = csSel;
            hostFields[4].Encoding  = VMCS_HOST_SS_SELECTOR;   hostFields[4].Value = ssSel;
            hostFields[5].Encoding  = VMCS_HOST_DS_SELECTOR;   hostFields[5].Value = dsSel;
            hostFields[6].Encoding  = VMCS_HOST_ES_SELECTOR;   hostFields[6].Value = esSel;
            hostFields[7].Encoding  = VMCS_HOST_FS_SELECTOR;   hostFields[7].Value = fsSel;
            hostFields[8].Encoding  = VMCS_HOST_GS_SELECTOR;   hostFields[8].Value = gsSel;
            hostFields[9].Encoding  = VMCS_HOST_TR_SELECTOR;   hostFields[9].Value = trSel;
            hostFields[10].Encoding = VMCS_HOST_FS_BASE;       hostFields[10].Value = hostFsBase;
            hostFields[11].Encoding = VMCS_HOST_GS_BASE;       hostFields[11].Value = hostGsBase;
            hostFields[12].Encoding = VMCS_HOST_TR_BASE;       hostFields[12].Value = trBase;
            hostFields[13].Encoding = VMCS_HOST_GDTR_BASE;     hostFields[13].Value = gdtrBase;
            hostFields[14].Encoding = VMCS_HOST_IDTR_BASE;     hostFields[14].Value = idtrBase;
            hostFields[15].Encoding = VMCS_HOST_SYSENTER_CS;   hostFields[15].Value = hostSysenterCs;
            hostFields[16].Encoding = VMCS_HOST_SYSENTER_ESP;  hostFields[16].Value = hostSysenterEsp;
            hostFields[17].Encoding = VMCS_HOST_SYSENTER_EIP;  hostFields[17].Value = hostSysenterEip;
            hostFields[18].Encoding = VMCS_HOST_IA32_EFER;     hostFields[18].Value = hostEfer;
            hostFields[19].Encoding = VMCS_HOST_RSP;           hostFields[19].Value = hostRsp;
            hostFields[20].Encoding = VMCS_HOST_RIP;           hostFields[20].Value = (UINT64)AppexFinalPrelaunchVmcsEptNoLaunch;

            for (i = 0; i < FULL_HOST_COUNT; i++, vmwriteCount++) {
                unsigned char st = __vmx_vmwrite(hostFields[i].Encoding, hostFields[i].Value);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st != 0) {
                    Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMWRITE_HOST;
                }
            }

            for (i = 0; i < FULL_HOST_COUNT; i++, vmreadCount++) {
                UINT64 readVal = 0;
                unsigned char st = __vmx_vmread(hostFields[i].Encoding, &readVal);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st != 0) {
                    Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMREAD_HOST;
                } else if (readVal != hostFields[i].Value) {
                    Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VALUE_MISMATCH;
                }
            }
        }

        // === GUEST STATE FIELDS ===
        {
            VMCS_FIELD_ENTRY guestFields[FULL_GUEST_COUNT];

            guestFields[0].Encoding  = VMCS_GUEST_CR0;              guestFields[0].Value = hostCr0;
            guestFields[1].Encoding  = VMCS_GUEST_CR3;              guestFields[1].Value = hostCr3;
            guestFields[2].Encoding  = VMCS_GUEST_CR4;              guestFields[2].Value = hostCr4 & ~CR4_VMXE;
            guestFields[3].Encoding  = VMCS_GUEST_CS_SELECTOR;      guestFields[3].Value = csSel;
            guestFields[4].Encoding  = VMCS_GUEST_SS_SELECTOR;      guestFields[4].Value = ssSel;
            guestFields[5].Encoding  = VMCS_GUEST_DS_SELECTOR;      guestFields[5].Value = dsSel;
            guestFields[6].Encoding  = VMCS_GUEST_ES_SELECTOR;      guestFields[6].Value = esSel;
            guestFields[7].Encoding  = VMCS_GUEST_FS_SELECTOR;      guestFields[7].Value = fsSel;
            guestFields[8].Encoding  = VMCS_GUEST_GS_SELECTOR;      guestFields[8].Value = gsSel;
            guestFields[9].Encoding  = VMCS_GUEST_TR_SELECTOR;      guestFields[9].Value = trSel;
            guestFields[10].Encoding = VMCS_GUEST_CS_BASE;          guestFields[10].Value = 0;
            guestFields[11].Encoding = VMCS_GUEST_SS_BASE;          guestFields[11].Value = 0;
            guestFields[12].Encoding = VMCS_GUEST_DS_BASE;          guestFields[12].Value = 0;
            guestFields[13].Encoding = VMCS_GUEST_ES_BASE;          guestFields[13].Value = 0;
            guestFields[14].Encoding = VMCS_GUEST_FS_BASE;          guestFields[14].Value = hostFsBase;
            guestFields[15].Encoding = VMCS_GUEST_GS_BASE;          guestFields[15].Value = hostGsBase;
            guestFields[16].Encoding = VMCS_GUEST_TR_BASE;          guestFields[16].Value = trBase;
            guestFields[17].Encoding = VMCS_GUEST_CS_LIMIT;         guestFields[17].Value = 0xFFFFFFFF;
            guestFields[18].Encoding = VMCS_GUEST_SS_LIMIT;         guestFields[18].Value = 0xFFFFFFFF;
            guestFields[19].Encoding = VMCS_GUEST_DS_LIMIT;         guestFields[19].Value = 0xFFFFFFFF;
            guestFields[20].Encoding = VMCS_GUEST_ES_LIMIT;         guestFields[20].Value = 0xFFFFFFFF;
            guestFields[21].Encoding = VMCS_GUEST_FS_LIMIT;         guestFields[21].Value = 0xFFFFFFFF;
            guestFields[22].Encoding = VMCS_GUEST_GS_LIMIT;         guestFields[22].Value = 0xFFFFFFFF;
            guestFields[23].Encoding = VMCS_GUEST_TR_LIMIT;         guestFields[23].Value = 0x0000206B;
            guestFields[24].Encoding = VMCS_GUEST_CS_ACCESS_RIGHTS; guestFields[24].Value = 0xA09B;
            guestFields[25].Encoding = VMCS_GUEST_SS_ACCESS_RIGHTS; guestFields[25].Value = 0xC093;
            guestFields[26].Encoding = VMCS_GUEST_DS_ACCESS_RIGHTS; guestFields[26].Value = 0xC093;
            guestFields[27].Encoding = VMCS_GUEST_ES_ACCESS_RIGHTS; guestFields[27].Value = 0xC093;
            guestFields[28].Encoding = VMCS_GUEST_FS_ACCESS_RIGHTS; guestFields[28].Value = 0xC093;
            guestFields[29].Encoding = VMCS_GUEST_GS_ACCESS_RIGHTS; guestFields[29].Value = 0xC093;
            guestFields[30].Encoding = VMCS_GUEST_TR_ACCESS_RIGHTS; guestFields[30].Value = 0x008B;
            guestFields[31].Encoding = VMCS_GUEST_GDTR_BASE;        guestFields[31].Value = gdtrBase;
            guestFields[32].Encoding = VMCS_GUEST_GDTR_LIMIT;       guestFields[32].Value = gdtrLimit;
            guestFields[33].Encoding = VMCS_GUEST_IDTR_BASE;        guestFields[33].Value = idtrBase;
            guestFields[34].Encoding = VMCS_GUEST_IDTR_LIMIT;       guestFields[34].Value = idtrLimit;
            guestFields[35].Encoding = VMCS_GUEST_RSP;              guestFields[35].Value = 0x00001000;
            guestFields[36].Encoding = VMCS_GUEST_RIP;              guestFields[36].Value = 0;
            guestFields[37].Encoding = VMCS_GUEST_RFLAGS;           guestFields[37].Value = 0x2;
            guestFields[38].Encoding = VMCS_GUEST_DR7;              guestFields[38].Value = GUEST_DR7_SAFE_VALUE;
            guestFields[39].Encoding = VMCS_GUEST_IA32_DEBUGCTL;    guestFields[39].Value = GUEST_DEBUGCTL_SAFE_VALUE;
            guestFields[40].Encoding = VMCS_GUEST_IA32_PAT;         guestFields[40].Value = ReadMsr(IA32_PAT);
            guestFields[41].Encoding = VMCS_GUEST_IA32_EFER;        guestFields[41].Value = hostEfer;
            guestFields[42].Encoding = VMCS_GUEST_INTERRUPTIBILITY; guestFields[42].Value = 0;
            guestFields[43].Encoding = VMCS_GUEST_ACTIVITY;         guestFields[43].Value = 0;
            guestFields[44].Encoding = VMCS_GUEST_PENDING_DBG;      guestFields[44].Value = 0;

            Result->GuestRip = 0;
            Result->GuestPhysicalAddress = 0;

            for (i = 0; i < FULL_GUEST_COUNT; i++, vmwriteCount++) {
                unsigned char st = __vmx_vmwrite(guestFields[i].Encoding, guestFields[i].Value);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st != 0) {
                    Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMWRITE_GUEST;
                }
            }

            for (i = 0; i < FULL_GUEST_COUNT; i++, vmreadCount++) {
                UINT64 readVal = 0;
                unsigned char st = __vmx_vmread(guestFields[i].Encoding, &readVal);
                if (Result->VmInstructionError == 0 && st != 0) {
                    UINT64 err = 0;
                    __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                    Result->VmInstructionError = (UINT32)err;
                }
                if (st != 0) {
                    Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMREAD_GUEST;
                } else if (readVal != guestFields[i].Value) {
                    Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VALUE_MISMATCH;
                }
            }
        }

        // === Mark full VMCS written/validated ===
        {
            UINT64 totalWritten = FULL_CTRL_COUNT + FULL_HOST_COUNT + FULL_GUEST_COUNT + 1; // +1 for EPTP
            if (vmwriteCount >= totalWritten) {
                Result->FullVmcsWritten = 1;
            }
            UINT64 totalRead = FULL_CTRL_COUNT + FULL_HOST_COUNT + FULL_GUEST_COUNT + 1; // +1 for EPTP
            if (vmreadCount >= totalRead) {
                Result->FullVmcsValidated = 1;
            }
            Result->VmwriteCount = vmwriteCount;
            Result->VmreadCount = vmreadCount;
        }

        // === Read VM instruction error ===
        {
            UINT64 err = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
            if (Result->VmInstructionError == 0 && err != 0) {
                Result->VmInstructionError = (UINT32)err;
            }
        }

        // === FINAL VMCLEAR ===
        Result->FinalVmclearExecuted = 1;
        {
            unsigned char st = __vmx_vmclear(&vmcsRegionPa);
            if (st == 0) {
                Result->FinalVmclearSucceeded = 1;
                vmcsLoaded = FALSE;
            } else {
                UINT64 err = 0;
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
                Result->VmInstructionError = (UINT32)err;
                if (Result->VmInstructionError == 0) Result->VmInstructionError = (UINT32)-1;
                Result->FailureMask |= APPEX_PRELAUNCH_FAIL_FINAL_VMCLEAR;
            }
        }

        // === VMXOFF ===
        if (vmxonStarted) {
            __try {
                __vmx_off();
                Result->VmxoffExecuted = 1;
                Result->VmxoffSucceeded = 1;
                vmxonStarted = FALSE;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                Result->VmxoffExecuted = 1;
                Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMXOFF;
            }
        }

        // === Restore CR4 ===
        if (cr4Modified) {
            __writecr4(cr4Original);
            cr4Modified = FALSE;
        }
        Result->Cr4Restored = __readcr4();
        if (Result->Cr4Restored != cr4Original) {
            Result->FailureMask |= APPEX_PRELAUNCH_FAIL_CR4_NOT_RESTORED;
        }

cleanup:
        // === Cleanup ===
        if (vmcsLoaded && !Result->FinalVmclearSucceeded) {
            __try { __vmx_vmclear(&vmcsRegionPa); } __except (EXCEPTION_EXECUTE_HANDLER) {}
            vmcsLoaded = FALSE;
        }
        if (vmxonStarted) {
            __try { __vmx_off(); } __except (EXCEPTION_EXECUTE_HANDLER) {}
            vmxonStarted = FALSE;
        }
        if (cr4Modified) {
            __try { __writecr4(cr4Original); } __except (EXCEPTION_EXECUTE_HANDLER) {}
            cr4Modified = FALSE;
        }

        FreeAlignedAlloc(guestBackingAlloc, POOL_TAG_GUEST);
        FreeAlignedAlloc(ptAlloc, POOL_TAG_EPT);
        FreeAlignedAlloc(pdAlloc, POOL_TAG_EPT);
        FreeAlignedAlloc(pdptAlloc, POOL_TAG_EPT);
        FreeAlignedAlloc(pml4Alloc, POOL_TAG_EPT);
        FreeAlignedAlloc(vmcsAlloc, POOL_TAG_VMCS);
        FreeAlignedAlloc(vmxonAlloc, POOL_TAG_VMXON);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (Result) {
            Result->FailureMask |= APPEX_PRELAUNCH_FAIL_EXCEPTION;
            Result->Cr4Restored = __readcr4();
        }
        if (vmxonStarted) {
            __try { __vmx_off(); } __except (EXCEPTION_EXECUTE_HANDLER) {}
            vmxonStarted = FALSE;
        }
        if (cr4Modified) {
            __try { __writecr4(cr4Original); } __except (EXCEPTION_EXECUTE_HANDLER) {}
            cr4Modified = FALSE;
        }
        FreeAlignedAlloc(guestBackingAlloc, POOL_TAG_GUEST);
        FreeAlignedAlloc(ptAlloc, POOL_TAG_EPT);
        FreeAlignedAlloc(pdAlloc, POOL_TAG_EPT);
        FreeAlignedAlloc(pdptAlloc, POOL_TAG_EPT);
        FreeAlignedAlloc(pml4Alloc, POOL_TAG_EPT);
        FreeAlignedAlloc(vmcsAlloc, POOL_TAG_VMCS);
        FreeAlignedAlloc(vmxonAlloc, POOL_TAG_VMXON);
    }

    KeRevertToUserAffinityThreadEx(prevAff);

    Result->Flags =
        APPEX_PRELAUNCH_FLAG_NO_RUNTIME |
        APPEX_PRELAUNCH_FLAG_NO_LAUNCH |
        APPEX_PRELAUNCH_FLAG_NO_RESUME;

    if (Result->EptEnabledInControls) {
        Result->Flags |= APPEX_PRELAUNCH_FLAG_EPT_ENABLED;
    }

    if (Result->VmxonSucceeded && Result->VmxoffSucceeded &&
        Result->VmclearSucceeded && Result->VmptrldSucceeded &&
        Result->FullVmcsWritten && Result->FullVmcsValidated &&
        Result->EptpWritten && (Result->EptpReadback == Result->EptpValue) &&
        Result->FailureMask == 0) {
        Result->Flags |= APPEX_PRELAUNCH_FLAG_PRELAUNCH_PASS;
    }

    return STATUS_SUCCESS;
}
