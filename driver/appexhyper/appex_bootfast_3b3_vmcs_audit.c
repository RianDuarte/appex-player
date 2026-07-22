#include <intrin.h>
#include "inc/appex_bootfast_vmx.h"
#include "inc/appex_bootfast_guest_contract.h"
#include "inc/appex_bootfast_3b2_vmcs_plan.h"
#include "inc/appex_bootfast_3b2_vmentry_diag.h"
#include "inc/appex_bootfast_3b2_identity_paging.h"
#include "inc/appex_ref_vmx.h"
#include "inc/appex_ref_controls.h"
#include "inc/appex_ref_vmcs.h"
#include "..\..\shared\appexhyper\appexhyper_contract.h"

#define APPEX_BOOTFAST_3B3_POOL_TAG 'B3FA'
#define APPEX_BOOTFAST_3B3_REGION_SIZE 0x1000
#define APPEX_BOOTFAST_3B3_GUEST_SIZE 0x4000
#define APPEX_BOOTFAST_3B3_GDT_GPA_OFFSET 0x100
#define APPEX_BOOTFAST_3B3_TSS_GPA_OFFSET 0x200
#define APPEX_BOOTFAST_3B3_CR4_VMXE 0x2000ULL
#define APPEX_BOOTFAST_3B3_IA32_VMX_BASIC 0x480

extern UCHAR AppexVmlaunchSafeEnterAsm(VOID);
extern VOID Appex51vEntry0VmexitStubAsm(VOID);
extern USHORT AppexAsmReadCs(VOID);
extern USHORT AppexAsmReadSs(VOID);
extern USHORT AppexAsmReadDs(VOID);
extern USHORT AppexAsmReadEs(VOID);
extern USHORT AppexAsmReadFs(VOID);
extern USHORT AppexAsmReadGs(VOID);

#pragma pack(push, 1)
typedef struct _APPEX_BOOTFAST_3B3_DTR {
    USHORT Limit;
    UINT64 Base;
} APPEX_BOOTFAST_3B3_DTR;
#pragma pack(pop)

static_assert(sizeof(APPEX_BOOTFAST_3B3_DTR) == 10, "APPEX_BOOTFAST_3B3_DTR must be exactly 10 bytes to match SGDT/SIDT output");

extern VOID AppexAsmReadGdtr(APPEX_BOOTFAST_3B3_DTR* Dtr);
extern VOID AppexAsmReadIdtr(APPEX_BOOTFAST_3B3_DTR* Dtr);
extern VOID AppexAsmReadTr(PUSHORT Selector);

extern UINT64 g_51vExitReason;
extern UINT64 g_51vExitQualification;
extern UINT64 g_51vGuestRipOnExit;
extern UINT64 g_51vGuestRspOnExit;
extern UINT64 g_51vGuestRflagsOnExit;
extern UINT64 g_51vVmreadStatus;
extern UINT64 g_51vVmexitPhase;

static UINT32 AppexBootfast3b3ReadControlMsr(
    UINT32 Msr,
    UINT32* Allowed0,
    UINT32* Allowed1
)
{
    UINT64 value;
    value = __readmsr(Msr);
    *Allowed0 = (UINT32)(value >> 32);
    *Allowed1 = (UINT32)(value & 0xFFFFFFFFULL);
    return 0;
}

static UINT8 AppexBootfast3b3Vmwrite(UINT64 field, UINT64 value, UINT64* instructionError)
{
    return AppexRefVmwrite(field, value, instructionError);
}

static UINT8 AppexBootfast3b3Vmread(UINT64 field, UINT64* value, UINT64* instructionError)
{
    return AppexRefVmread(field, value, instructionError);
}

NTSTATUS
AppexBootfast3b3VmcsAudit(
    _Out_ PAPPEXHYPER_VMCS_AUDIT_RESULT Result
)
{
    NTSTATUS status;
    UINT64 vmxBasic;
    UINT32 revisionId;
    UINT64 originalCr4;
    BOOLEAN cr4Changed;
    BOOLEAN vmxonActive;
    BOOLEAN vmptrldActive;

    PVOID vmxonRaw;
    PVOID vmcsRaw;
    PVOID vmxonRegion;
    PVOID vmcsRegion;
    PVOID guestMemory;
    PVOID hostStack;

    UINT64 vmxonPa;
    UINT64 vmcsPa;

    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT memContract;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT guestContract;
    APPEX_BOOTFAST_3B2_GDT_PLAN gdtPlan;
    APPEX_BOOTFAST_3B2_TSS_PLAN tssPlan;
    APPEX_BOOTFAST_3B2_CONTROL_PLAN ctrlPlan;

    UINT32 pinA0, pinA1;
    UINT32 procA0, procA1;
    UINT32 exitA0, exitA1;
    UINT32 entryA0, entryA1;
    UINT64 hostCr0, hostCr3, hostCr4;
    UINT64 hostRsp, hostRip;
    UINT64 hostTrBase;
    APPEX_BOOTFAST_3B3_DTR hostGdtr, hostIdtr;
    USHORT hostTrSelector;
    UINT32 pinCtrl, procCtrl, exitCtrl, entryCtrl;
    UCHAR launchStatus;
    UINT64 tssGpa;

    UINT32 i;
    UINT8 vmwriteStatus;
    UINT8 vmreadStatus;
    UINT64 instructionError;
    UINT64 readback;

    if (Result == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    status = STATUS_SUCCESS;
    vmxonRaw = NULL;
    vmcsRaw = NULL;
    vmxonRegion = NULL;
    vmcsRegion = NULL;
    guestMemory = NULL;
    hostStack = NULL;
    vmxonPa = 0;
    vmcsPa = 0;
    originalCr4 = 0;
    cr4Changed = FALSE;
    vmxonActive = FALSE;
    vmptrldActive = FALSE;
    launchStatus = 0;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = APPEXHYPER_VMCS_AUDIT_VERSION;
    Result->Magic = (ULONG)APPEXHYPER_VMCS_AUDIT_MAGIC;

    if (KeGetCurrentIrql() != PASSIVE_LEVEL) {
        return STATUS_INVALID_DEVICE_STATE;
    }

    if (KeGetCurrentProcessorNumber() != 0) {
        return STATUS_INVALID_DEVICE_STATE;
    }

    // ---- Read VMX revision ----
    vmxBasic = __readmsr(APPEX_BOOTFAST_3B3_IA32_VMX_BASIC);
    revisionId = (UINT32)(vmxBasic & 0x7FFFFFFFULL);

    // ---- Allocate memory ----
    vmxonRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, APPEX_BOOTFAST_3B3_POOL_TAG);
    vmcsRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, APPEX_BOOTFAST_3B3_POOL_TAG);
    guestMemory = ExAllocatePool2(POOL_FLAG_NON_PAGED, APPEX_BOOTFAST_3B3_GUEST_SIZE, APPEX_BOOTFAST_3B3_POOL_TAG);
    hostStack = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 8, APPEX_BOOTFAST_3B3_POOL_TAG);

    if (vmxonRaw == NULL || vmcsRaw == NULL || guestMemory == NULL || hostStack == NULL) {
        if (vmxonRaw) ExFreePoolWithTag(vmxonRaw, APPEX_BOOTFAST_3B3_POOL_TAG);
        if (vmcsRaw) ExFreePoolWithTag(vmcsRaw, APPEX_BOOTFAST_3B3_POOL_TAG);
        if (guestMemory) ExFreePoolWithTag(guestMemory, APPEX_BOOTFAST_3B3_POOL_TAG);
        if (hostStack) ExFreePoolWithTag(hostStack, APPEX_BOOTFAST_3B3_POOL_TAG);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    RtlZeroMemory(vmxonRaw, PAGE_SIZE * 2);
    RtlZeroMemory(vmcsRaw, PAGE_SIZE * 2);
    RtlZeroMemory(guestMemory, APPEX_BOOTFAST_3B3_GUEST_SIZE);
    RtlZeroMemory(hostStack, PAGE_SIZE * 8);

    vmxonRegion = (PVOID)(((ULONG_PTR)vmxonRaw + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    vmcsRegion = (PVOID)(((ULONG_PTR)vmcsRaw + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    *((UINT32*)vmxonRegion) = revisionId;
    *((UINT32*)vmcsRegion) = revisionId;
    vmxonPa = (UINT64)MmGetPhysicalAddress(vmxonRegion).QuadPart;
    vmcsPa = (UINT64)MmGetPhysicalAddress(vmcsRegion).QuadPart;
    Result->VmcsAllocated = 1;

    // ---- Build guest memory contract ----
    {
        PHYSICAL_ADDRESS guestPa = MmGetPhysicalAddress(guestMemory);
        NTSTATUS contractStatus;
        UINT64 guestGpa = (UINT64)guestPa.QuadPart;
        UINT64 gdtGpa = guestGpa + APPEX_BOOTFAST_3B3_GDT_GPA_OFFSET;
        tssGpa = guestGpa + APPEX_BOOTFAST_3B3_TSS_GPA_OFFSET;

        contractStatus = AppexBootfastGuestBuild1HltMemoryContractOffline(
            &memContract, guestMemory, guestPa, APPEX_BOOTFAST_3B3_GUEST_SIZE);
        if (!NT_SUCCESS(contractStatus)) {
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }

        contractStatus = AppexBootfastGuestBuildFlatProtectedModeContractOffline(
            &guestContract, &memContract);
        if (!NT_SUCCESS(contractStatus)) {
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }

        contractStatus = AppexBootfast3b2BuildGdtPlanOffline(&gdtPlan, gdtGpa, tssGpa);
        if (!NT_SUCCESS(contractStatus) || gdtPlan.Valid != 1) {
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }

        {
            UINT8* gdtDest = (UINT8*)guestMemory + APPEX_BOOTFAST_3B3_GDT_GPA_OFFSET;
            RtlZeroMemory(gdtDest, APPEX_BOOTFAST_3B2_GDT_SIZE);
            *(UINT64*)(gdtDest + 0)  = 0;
            *(UINT64*)(gdtDest + 8)  = gdtPlan.CodeDescriptor;
            *(UINT64*)(gdtDest + 16) = gdtPlan.DataDescriptor;
            *(UINT64*)(gdtDest + 24) = gdtPlan.TssDescriptorLow;
        }

        contractStatus = AppexBootfast3b2BuildTssPlanOffline(&tssPlan, tssGpa);
        if (!NT_SUCCESS(contractStatus) || tssPlan.Valid != 1) {
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
        RtlZeroMemory((UINT8*)guestMemory + APPEX_BOOTFAST_3B3_TSS_GPA_OFFSET, APPEX_BOOTFAST_3B2_TSS_SIZE);

        // ---- Identity paging ----
        {
            APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT pagingLayout;
            UINT64 pml4Gpa = guestGpa + APPEX_BOOTFAST_3B2_PML4_OFFSET;
            UINT64 pdptGpa = guestGpa + APPEX_BOOTFAST_3B2_PDPT_OFFSET;
            UINT64 pdGpa = guestGpa + APPEX_BOOTFAST_3B2_PD_OFFSET;

            contractStatus = AppexBootfast3b2BuildIdentityPagingLayoutOffline(
                &pagingLayout, pml4Gpa, pdptGpa, pdGpa, guestGpa, APPEX_BOOTFAST_3B2_PAGE_2MB);
            if (NT_SUCCESS(contractStatus) && pagingLayout.Valid) {
                contractStatus = AppexBootfast3b2InstallIdentityPagingTables(
                    &pagingLayout, guestMemory, APPEX_BOOTFAST_3B3_GUEST_SIZE, guestGpa);
            }

            if (pagingLayout.Valid && pagingLayout.Cr3Ready) {
                guestContract.GuestCr3 = pagingLayout.GuestCr3;
            } else {
                status = STATUS_UNSUCCESSFUL;
                goto cleanup;
            }
        }

        guestContract.GdtrBase = gdtGpa;
        guestContract.GdtrLimit = (UINT16)(APPEX_BOOTFAST_3B2_GDT_SIZE - 1);
        guestContract.IdtrBase = 0;
        guestContract.IdtrLimit = 0xFFFF;
        guestContract.TrSelector = gdtPlan.TssSelector;
        guestContract.GuestCr0 = AppexRefAdjustCr0(0x80000021ULL);
        guestContract.GuestCr4 = AppexRefAdjustCr4(0x20);
        guestContract.UsesHostCr3 = 0;
        guestContract.UsesHostGdtr = 0;
        guestContract.UsesHostIdtr = 0;
        guestContract.UsesHostTr = 0;
        guestContract.UsesHostVaForRipRsp = 0;
        guestContract.GuestRip = memContract.GuestRipGpa;
        guestContract.GuestRsp = memContract.GuestRspGpa;

        // ---- Read control MSRs ----
        {
            UINT64 vmxBasicCtrl = __readmsr(APPEX_BOOTFAST_3B3_IA32_VMX_BASIC);
            BOOLEAN useTrue = (vmxBasicCtrl & (1ULL << 55)) ? TRUE : FALSE;
            AppexBootfast3b3ReadControlMsr(
                useTrue ? IA32_VMX_TRUE_PINBASED_CTLS : 0x481, &pinA0, &pinA1);
            AppexBootfast3b3ReadControlMsr(
                useTrue ? IA32_VMX_TRUE_PROCBASED_CTLS : 0x482, &procA0, &procA1);
            AppexBootfast3b3ReadControlMsr(
                useTrue ? IA32_VMX_TRUE_EXIT_CTLS : 0x483, &exitA0, &exitA1);
            AppexBootfast3b3ReadControlMsr(
                useTrue ? IA32_VMX_TRUE_ENTRY_CTLS : 0x484, &entryA0, &entryA1);
        }

        // ---- Build control plan ----
        contractStatus = AppexBootfast3b2BuildControlPlanOffline(
            &ctrlPlan, pinA0, pinA1, procA0, procA1,
            exitA0, exitA1, entryA0, entryA1);
        if (!NT_SUCCESS(contractStatus) || ctrlPlan.Valid != 1) {
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }

        // ---- Guest state diag ----
        {
            APPEX_BOOTFAST_3B2_FIXED_BITS fixedBits;
            UINT64 cr0Fixed0, cr0Fixed1, cr4Fixed0, cr4Fixed1;

            cr0Fixed0 = __readmsr(0x486);
            cr0Fixed1 = __readmsr(0x487);
            cr4Fixed0 = __readmsr(0x488);
            cr4Fixed1 = __readmsr(0x489);

            fixedBits.Cr0Fixed0 = cr0Fixed0;
            fixedBits.Cr0Fixed1 = cr0Fixed1;
            fixedBits.Cr4Fixed0 = cr4Fixed0;
            fixedBits.Cr4Fixed1 = cr4Fixed1;
            fixedBits.Valid = 1;

            // Run the same guest state diag that 3B2 runs
            APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG stateDiag;
            contractStatus = AppexBootfast3b2BuildGuestStateDiagOffline(
                &stateDiag, &fixedBits,
                guestContract.GuestCr0, guestContract.GuestCr4,
                guestContract.GuestCr3, guestContract.GuestRip,
                guestContract.GuestRsp, 0, 0);
            if (!AppexBootfast3b2IsGuestStateValidForVmEntryOffline(&stateDiag)) {
                status = STATUS_UNSUCCESSFUL;
                goto cleanup;
            }
        }
    }

    // ---- CR4.VMXE ----
    originalCr4 = __readcr4();
    if ((originalCr4 & APPEX_BOOTFAST_3B3_CR4_VMXE) == 0) {
        __writecr4(originalCr4 | APPEX_BOOTFAST_3B3_CR4_VMXE);
        cr4Changed = TRUE;
    }

    // ---- VMXON ----
    {
        instructionError = 0;
        if (AppexRefVmxon(vmxonPa, &instructionError) != 0) {
            Result->VmInstructionError = instructionError;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
    }
    vmxonActive = TRUE;

    // ---- VMCLEAR ----
    {
        instructionError = 0;
        if (AppexRefVmclear(vmcsPa, &instructionError) != 0) {
            Result->VmInstructionError = instructionError;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
    }

    // ---- VMPTRLD ----
    {
        instructionError = 0;
        if (AppexRefVmptrld(vmcsPa, &instructionError) != 0) {
            Result->VmInstructionError = instructionError;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
    }
    vmptrldActive = TRUE;
    Result->VmcsLoaded = 1;

    // ---- Capture host state ----
    AppexAsmReadGdtr(&hostGdtr);
    AppexAsmReadIdtr(&hostIdtr);
    AppexAsmReadTr(&hostTrSelector);
    hostTrBase = 0;
    if (hostTrSelector != 0) {
        UINT64 descOffset = hostTrSelector & ~0x7ULL;
        if (descOffset + 15 <= hostGdtr.Limit) {
            __try {
                PUCHAR entry = (PUCHAR)(ULONG_PTR)(hostGdtr.Base + descOffset);
                hostTrBase = (UINT64)entry[2] |
                             ((UINT64)entry[3] << 8) |
                             ((UINT64)entry[4] << 16) |
                             ((UINT64)entry[7] << 24);
                hostTrBase |= ((UINT64)*(UINT32*)(entry + 8) << 32);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                hostTrBase = 0;
            }
        }
    }

    hostCr0 = AppexRefAdjustCr0(__readcr0());
    hostCr3 = __readcr3();
    hostCr4 = AppexRefAdjustCr4(__readcr4());
    hostRsp = (((UINT64)(ULONG_PTR)hostStack + PAGE_SIZE * 8 - 0x20) & ~0xFULL);
    hostRip = (UINT64)(ULONG_PTR)Appex51vEntry0VmexitStubAsm;

    pinCtrl = (0 | pinA1) & pinA0;
    procCtrl = (((UINT32)APPEX_REF_PROC_HLT_EXITING) | procA1) & procA0;
    exitCtrl = (((UINT32)APPEX_REF_EXIT_HOST_ADDR_SPACE_SIZE) | exitA1) & exitA0;
    entryCtrl = (0 | entryA1) & entryA0;

    // ====================================================================
    // VMWRITE phase: replicate 3B2 write sequence exactly, with VMREAD
    // verification after each write
    // ====================================================================

    // ---- Host state writes ----
    {
        const UINT64 hostFields[] = {
            APPEX_REF_VMCS_HOST_CR0, hostCr0,
            APPEX_REF_VMCS_HOST_CR3, hostCr3,
            APPEX_REF_VMCS_HOST_CR4, hostCr4,
            APPEX_REF_VMCS_HOST_RSP, hostRsp,
            APPEX_REF_VMCS_HOST_RIP, hostRip,
            APPEX_REF_VMCS_HOST_CS_SEL, (UINT64)(AppexAsmReadCs() & ~7),
            APPEX_REF_VMCS_HOST_SS_SEL, (UINT64)(AppexAsmReadSs() & ~7),
            APPEX_REF_VMCS_HOST_DS_SEL, (UINT64)(AppexAsmReadDs() & ~7),
            APPEX_REF_VMCS_HOST_ES_SEL, (UINT64)(AppexAsmReadEs() & ~7),
            APPEX_REF_VMCS_HOST_FS_SEL, (UINT64)(AppexAsmReadFs() & ~7),
            APPEX_REF_VMCS_HOST_GS_SEL, (UINT64)(AppexAsmReadGs() & ~7),
            APPEX_REF_VMCS_HOST_TR_SEL, (UINT64)(hostTrSelector & ~7),
            APPEX_REF_VMCS_HOST_GDTR_BASE, hostGdtr.Base,
            APPEX_REF_VMCS_HOST_IDTR_BASE, hostIdtr.Base,
            APPEX_REF_VMCS_HOST_FS_BASE, __readmsr(0xC0000100),
            APPEX_REF_VMCS_HOST_GS_BASE, __readmsr(0xC0000101),
            APPEX_REF_VMCS_HOST_TR_BASE, hostTrBase,
            APPEX_REF_VMCS_HOST_SYSENTER_CS, (UINT32)__readmsr(0x174),
            APPEX_REF_VMCS_HOST_SYSENTER_ESP, __readmsr(0x175),
            APPEX_REF_VMCS_HOST_SYSENTER_EIP, __readmsr(0x176),
        };

        for (i = 0; i < sizeof(hostFields) / sizeof(hostFields[0]); i += 2) {
            UINT64 field = hostFields[i];
            UINT64 value = hostFields[i + 1];
            instructionError = 0;
            Result->VmwriteAttempted += 1;
            vmwriteStatus = AppexBootfast3b3Vmwrite(field, value, &instructionError);
            if (vmwriteStatus != 0) {
                Result->VmwriteFailed += 1;
                if (Result->FirstFailField == 0) {
                    Result->FirstFailField = (ULONG)field;
                    Result->FirstFailWritten = value;
                    Result->FirstFailReadback = 0;
                }
                goto cleanup;
            }
            Result->VmwriteSucceeded += 1;

            // VMREAD verification
            instructionError = 0;
            Result->VmreadAttempted += 1;
            vmreadStatus = AppexBootfast3b3Vmread(field, &readback, &instructionError);
            if (vmreadStatus != 0) {
                Result->VmreadFailed += 1;
                if (Result->FirstFailField == 0) {
                    Result->FirstFailField = (ULONG)(field | 0x80000000);
                    Result->FirstFailWritten = value;
                    Result->FirstFailReadback = 0;
                }
                goto cleanup;
            }
            Result->VmreadSucceeded += 1;

            if (readback != value) {
                if (Result->FirstFailField == 0) {
                    Result->FirstFailField = (ULONG)field;
                    Result->FirstFailWritten = value;
                    Result->FirstFailReadback = readback;
                }
            }
        }
    }

    // ---- Guest state writes ----
    {
        const UINT64 guestFields[] = {
            APPEX_REF_VMCS_GUEST_CR0, guestContract.GuestCr0,
            APPEX_REF_VMCS_GUEST_CR3, guestContract.GuestCr3,
            APPEX_REF_VMCS_GUEST_CR4, guestContract.GuestCr4,
            APPEX_REF_VMCS_GUEST_RIP, guestContract.GuestRip,
            APPEX_REF_VMCS_GUEST_RSP, guestContract.GuestRsp,
            APPEX_REF_VMCS_GUEST_RFLAGS, guestContract.GuestRflags,
            APPEX_REF_VMCS_GUEST_ACTIVITY, 0,
            APPEX_REF_VMCS_GUEST_INTERRUPTIBILITY, 0,
            APPEX_REF_VMCS_GUEST_PENDING_DBG, 0,
            APPEX_REF_VMCS_GUEST_DR7, 0x400ULL,
            APPEX_REF_VMCS_GUEST_DEBUGCTL, 0,
            APPEX_REF_VMCS_GUEST_PAT, 0x0007040600070406ULL,
            APPEX_REF_VMCS_GUEST_EFER, 0,
            APPEX_REF_VMCS_GUEST_SYSENTER_CS, (UINT32)0,
            APPEX_REF_VMCS_GUEST_SYSENTER_ESP, (UINT64)0,
            APPEX_REF_VMCS_GUEST_SYSENTER_EIP, (UINT64)0,
            APPEX_REF_VMCS_GUEST_CS_SEL, (UINT64)guestContract.CsSelector,
            APPEX_REF_VMCS_GUEST_CS_BASE, 0,
            APPEX_REF_VMCS_GUEST_CS_LIMIT, 0xFFFFFFFFULL,
            APPEX_REF_VMCS_GUEST_CS_ACCESS, 0xC09BULL,
            APPEX_REF_VMCS_GUEST_SS_SEL, (UINT64)guestContract.SsSelector,
            APPEX_REF_VMCS_GUEST_SS_BASE, 0,
            APPEX_REF_VMCS_GUEST_SS_LIMIT, 0xFFFFFFFFULL,
            APPEX_REF_VMCS_GUEST_SS_ACCESS, 0xC093ULL,
            APPEX_REF_VMCS_GUEST_DS_SEL, (UINT64)guestContract.DsSelector,
            APPEX_REF_VMCS_GUEST_DS_BASE, 0,
            APPEX_REF_VMCS_GUEST_DS_LIMIT, 0xFFFFFFFFULL,
            APPEX_REF_VMCS_GUEST_DS_ACCESS, 0xC093ULL,
            APPEX_REF_VMCS_GUEST_ES_SEL, (UINT64)guestContract.EsSelector,
            APPEX_REF_VMCS_GUEST_ES_BASE, 0,
            APPEX_REF_VMCS_GUEST_ES_LIMIT, 0xFFFFFFFFULL,
            APPEX_REF_VMCS_GUEST_ES_ACCESS, 0xC093ULL,
            APPEX_REF_VMCS_GUEST_FS_SEL, 0,
            APPEX_REF_VMCS_GUEST_FS_BASE, 0,
            APPEX_REF_VMCS_GUEST_FS_LIMIT, 0,
            APPEX_REF_VMCS_GUEST_FS_ACCESS, 0x10000ULL,
            APPEX_REF_VMCS_GUEST_GS_SEL, 0,
            APPEX_REF_VMCS_GUEST_GS_BASE, 0,
            APPEX_REF_VMCS_GUEST_GS_LIMIT, 0,
            APPEX_REF_VMCS_GUEST_GS_ACCESS, 0x10000ULL,
            APPEX_REF_VMCS_GUEST_TR_SEL, (UINT64)guestContract.TrSelector,
            APPEX_REF_VMCS_GUEST_TR_BASE, tssGpa,
            APPEX_REF_VMCS_GUEST_TR_LIMIT, 0x67ULL,
            APPEX_REF_VMCS_GUEST_TR_ACCESS, 0x8BULL,
            APPEX_REF_VMCS_GUEST_LDTR_SEL, 0,
            APPEX_REF_VMCS_GUEST_LDTR_BASE, 0,
            APPEX_REF_VMCS_GUEST_LDTR_LIMIT, 0,
            APPEX_REF_VMCS_GUEST_LDTR_ACCESS, 0x10000ULL,
            APPEX_REF_VMCS_GUEST_GDTR_BASE, guestContract.GdtrBase,
            APPEX_REF_VMCS_GUEST_GDTR_LIMIT, (UINT64)guestContract.GdtrLimit,
            APPEX_REF_VMCS_GUEST_IDTR_BASE, 0,
            APPEX_REF_VMCS_GUEST_IDTR_LIMIT, 0xFFFFULL,
            APPEX_REF_VMCS_GUEST_VMCS_LINK_PTR, ~0ULL,
        };

        for (i = 0; i < sizeof(guestFields) / sizeof(guestFields[0]); i += 2) {
            UINT64 field = guestFields[i];
            UINT64 value = guestFields[i + 1];
            instructionError = 0;
            Result->VmwriteAttempted += 1;
            vmwriteStatus = AppexBootfast3b3Vmwrite(field, value, &instructionError);
            if (vmwriteStatus != 0) {
                Result->VmwriteFailed += 1;
                if (Result->FirstFailField == 0) {
                    Result->FirstFailField = (ULONG)field;
                    Result->FirstFailWritten = value;
                    Result->FirstFailReadback = 0;
                }
                goto cleanup;
            }
            Result->VmwriteSucceeded += 1;

            instructionError = 0;
            Result->VmreadAttempted += 1;
            vmreadStatus = AppexBootfast3b3Vmread(field, &readback, &instructionError);
            if (vmreadStatus != 0) {
                Result->VmreadFailed += 1;
                if (Result->FirstFailField == 0) {
                    Result->FirstFailField = (ULONG)(field | 0x80000000);
                    Result->FirstFailWritten = value;
                    Result->FirstFailReadback = 0;
                }
                goto cleanup;
            }
            Result->VmreadSucceeded += 1;

            if (readback != value) {
                if (Result->FirstFailField == 0) {
                    Result->FirstFailField = (ULONG)field;
                    Result->FirstFailWritten = value;
                    Result->FirstFailReadback = readback;
                }
            }
        }
    }

    // ---- Control field writes ----
    {
        const UINT64 ctrlFields[] = {
            APPEX_REF_VMCS_PIN_BASED_CTLS, (UINT64)pinCtrl,
            APPEX_REF_VMCS_PROC_BASED_CTLS, (UINT64)procCtrl,
            APPEX_REF_VMCS_SECONDARY_PROC_CTLS, (UINT64)0,
            APPEX_REF_VMCS_EXIT_CTLS, (UINT64)exitCtrl,
            APPEX_REF_VMCS_ENTRY_CTLS, (UINT64)entryCtrl,
            APPEX_REF_VMCS_EXCEPTION_BITMAP, (UINT64)0,
            APPEX_REF_VMCS_CR3_TARGET_COUNT, (UINT64)0,
            APPEX_REF_VMCS_EXIT_MSR_STORE_COUNT, (UINT64)0,
            APPEX_REF_VMCS_EXIT_MSR_LOAD_COUNT, (UINT64)0,
            APPEX_REF_VMCS_ENTRY_MSR_LOAD_COUNT, (UINT64)0,
        };

        for (i = 0; i < sizeof(ctrlFields) / sizeof(ctrlFields[0]); i += 2) {
            UINT64 field = ctrlFields[i];
            UINT64 value = ctrlFields[i + 1];
            instructionError = 0;
            Result->VmwriteAttempted += 1;
            vmwriteStatus = AppexBootfast3b3Vmwrite(field, value, &instructionError);
            if (vmwriteStatus != 0) {
                Result->VmwriteFailed += 1;
                if (Result->FirstFailField == 0) {
                    Result->FirstFailField = (ULONG)field;
                    Result->FirstFailWritten = value;
                    Result->FirstFailReadback = 0;
                }
                goto cleanup;
            }
            Result->VmwriteSucceeded += 1;

            instructionError = 0;
            Result->VmreadAttempted += 1;
            vmreadStatus = AppexBootfast3b3Vmread(field, &readback, &instructionError);
            if (vmreadStatus != 0) {
                Result->VmreadFailed += 1;
                if (Result->FirstFailField == 0) {
                    Result->FirstFailField = (ULONG)(field | 0x80000000);
                    Result->FirstFailWritten = value;
                    Result->FirstFailReadback = 0;
                }
                goto cleanup;
            }
            Result->VmreadSucceeded += 1;

            if (readback != value) {
                if (Result->FirstFailField == 0) {
                    Result->FirstFailField = (ULONG)field;
                    Result->FirstFailWritten = value;
                    Result->FirstFailReadback = readback;
                }
            }
        }
    }

    // ---- Post-write VMCS dump of diagnostic fields ----
    {
        UINT64 val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_CR0, &val, NULL) == 0) Result->GuestCr0 = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_CR3, &val, NULL) == 0) Result->GuestCr3 = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_CR4, &val, NULL) == 0) Result->GuestCr4 = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_RIP, &val, NULL) == 0) Result->GuestRip = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_RSP, &val, NULL) == 0) Result->GuestRsp = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_RFLAGS, &val, NULL) == 0) Result->GuestRflags = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_CS_ACCESS, &val, NULL) == 0) Result->GuestCsAccess = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_SS_ACCESS, &val, NULL) == 0) Result->GuestSsAccess = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_DS_ACCESS, &val, NULL) == 0) Result->GuestDsAccess = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_ES_ACCESS, &val, NULL) == 0) Result->GuestEsAccess = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_TR_ACCESS, &val, NULL) == 0) Result->GuestTrAccess = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_LDTR_ACCESS, &val, NULL) == 0) Result->GuestLdtrAccess = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_EFER, &val, NULL) == 0) Result->GuestEfer = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_ACTIVITY, &val, NULL) == 0) Result->GuestActivity = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_INTERRUPTIBILITY, &val, NULL) == 0) Result->GuestInterruptibility = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_ENTRY_INTERRUPTION_INFO, &val, NULL) == 0) Result->GuestEntryIntrInfo = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_GUEST_VMCS_LINK_PTR, &val, NULL) == 0) Result->GuestVmcsLinkPtr = val;

        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_PIN_BASED_CTLS, &val, NULL) == 0) Result->PinBasedCtrls = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_PROC_BASED_CTLS, &val, NULL) == 0) Result->PrimaryProcCtrls = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_SECONDARY_PROC_CTLS, &val, NULL) == 0) Result->SecondaryProcCtrls = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_EXIT_CTLS, &val, NULL) == 0) Result->ExitCtrls = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_ENTRY_CTLS, &val, NULL) == 0) Result->EntryCtrls = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_EXCEPTION_BITMAP, &val, NULL) == 0) Result->ExceptionBitmap = (ULONG)val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_CR3_TARGET_COUNT, &val, NULL) == 0) Result->Cr3TargetCount = (ULONG)val;

        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_HOST_CR0, &val, NULL) == 0) Result->HostCr0 = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_HOST_CR3, &val, NULL) == 0) Result->HostCr3 = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_HOST_CR4, &val, NULL) == 0) Result->HostCr4 = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_HOST_RIP, &val, NULL) == 0) Result->HostRip = val;
        if (AppexBootfast3b3Vmread(APPEX_REF_VMCS_HOST_RSP, &val, NULL) == 0) Result->HostRsp = val;
    }

    Result->AllReadbacksMatch = (Result->FirstFailField == 0) ? 1 : 0;

    // ---- VMLAUNCH attempt ----
    Result->VmlaunchAttempted = 1;
    launchStatus = AppexVmlaunchSafeEnterAsm();
    if (launchStatus != 0) {
        Result->VmlaunchFailed = 1;
        instructionError = 0;
        (VOID)AppexRefVmread(APPEX_REF_VMCS_INSTRUCTION_ERROR, &instructionError, NULL);
        if (instructionError != 0) {
            Result->VmInstructionError = instructionError;
        } else {
            Result->VmInstructionError = (UINT64)launchStatus;
        }

        // Decode Error 7 check index
        if ((Result->VmInstructionError & 0xFF) == 7) {
            Result->GuestStateCheckIndex = (ULONG)((Result->VmInstructionError >> 8) & 0xFF);
        }
    } else {
        Result->VmlaunchFailed = 0;

        // ---- VMEXIT forensics (globals set by Appex51vEntry0VmexitStubAsm) ----
        if (g_51vVmexitPhase == 2 && g_51vVmreadStatus == 0) {
            Result->ExitReason = g_51vExitReason;
            Result->ExitQualification = g_51vExitQualification;
            Result->GuestRipAfterExit = g_51vGuestRipOnExit;
            Result->GuestRspAfterExit = g_51vGuestRspOnExit;
            Result->GuestRflagsAfterExit = g_51vGuestRflagsOnExit;
            Result->InstructionLength = 0;  // requires ASM capture (not yet instrumented)
        }
    }

    // ---- VMCS abort indicator (bit 31 of revision ID at VMCS region) ----
    if (vmcsRegion != NULL) {
        Result->VmcsAbortIndicator = (*((volatile UINT32*)vmcsRegion) >> 31) & 1;
    }

cleanup:
    if (vmptrldActive) {
        (VOID)AppexRefVmclear(vmcsPa, NULL);
        vmptrldActive = FALSE;
    }

    if (vmxonActive) {
        (VOID)AppexRefVmxoff(NULL);
        vmxonActive = FALSE;
    }

    if (cr4Changed) {
        __writecr4(originalCr4);
    }

    if (hostStack != NULL) {
        ExFreePoolWithTag(hostStack, APPEX_BOOTFAST_3B3_POOL_TAG);
        hostStack = NULL;
    }
    if (guestMemory != NULL) {
        ExFreePoolWithTag(guestMemory, APPEX_BOOTFAST_3B3_POOL_TAG);
        guestMemory = NULL;
    }
    if (vmcsRaw != NULL) {
        ExFreePoolWithTag(vmcsRaw, APPEX_BOOTFAST_3B3_POOL_TAG);
        vmcsRaw = NULL;
    }
    if (vmxonRaw != NULL) {
        ExFreePoolWithTag(vmxonRaw, APPEX_BOOTFAST_3B3_POOL_TAG);
        vmxonRaw = NULL;
    }

    if (!NT_SUCCESS(status) && Result->Status == 0) {
        Result->Status = status;
    }
    return status;
}
