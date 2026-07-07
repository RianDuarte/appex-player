#include <intrin.h>
#include "inc/appex_bootfast_vmx.h"
#include "inc/appex_bootfast_guest_contract.h"
#include "inc/appex_bootfast_3b2_vmcs_plan.h"
#include "inc/appex_bootfast_3b2_vmentry_diag.h"
#include "inc/appex_bootfast_3b2_identity_paging.h"
#include "inc/appex_ref_vmx.h"
#include "inc/appex_ref_controls.h"
#include "inc/appex_ref_vmcs.h"

#define APPEX_BOOTFAST_3B2_POOL_TAG 'B3FB'
#define APPEX_BOOTFAST_3B2_REGION_SIZE 0x1000
#define APPEX_BOOTFAST_3B2_GUEST_SIZE 0x4000
#define APPEX_BOOTFAST_3B2_GDT_GPA_OFFSET 0x100
#define APPEX_BOOTFAST_3B2_TSS_GPA_OFFSET 0x200
#define APPEX_BOOTFAST_3B2_CR4_VMXE 0x2000ULL
#define APPEX_BOOTFAST_3B2_IA32_VMX_BASIC 0x480
#define APPEX_BOOTFAST_3B2_EXIT_REASON_HLT 12

extern UINT64 g_51vExitReason;
extern UINT64 g_51vExitQualification;
extern UINT64 g_51vGuestRipOnExit;
extern UINT64 g_51vGuestRspOnExit;
extern UINT64 g_51vVmreadStatus;
extern UINT64 g_51vVmexitPhase;

extern UCHAR AppexVmlaunchSafeEnterAsm(VOID);
extern VOID Appex51vEntry0VmexitStubAsm(VOID);
extern USHORT AppexAsmReadCs(VOID);
extern USHORT AppexAsmReadSs(VOID);
extern USHORT AppexAsmReadDs(VOID);
extern USHORT AppexAsmReadEs(VOID);
extern USHORT AppexAsmReadFs(VOID);
extern USHORT AppexAsmReadGs(VOID);

typedef struct _APPEX_BOOTFAST_3B2_DTR {
    USHORT Limit;
    UINT64 Base;
} APPEX_BOOTFAST_3B2_DTR;

extern VOID AppexAsmReadGdtr(APPEX_BOOTFAST_3B2_DTR* Dtr);
extern VOID AppexAsmReadIdtr(APPEX_BOOTFAST_3B2_DTR* Dtr);
extern VOID AppexAsmReadTr(PUSHORT Selector);

volatile LONG g_Bootfast3b2AllowVmlaunch1Hlt = 0;
volatile LONG g_Bootfast3b2HardBlockAfterFailure = 1;

static VOID AppexBootfast3b2CloseGate(VOID)
{
    InterlockedExchange(&g_Bootfast3b2AllowVmlaunch1Hlt, 0);
    InterlockedExchange(&g_Bootfast3b2HardBlockAfterFailure, 1);
}

static BOOLEAN AppexBootfast3b2InputAllowsOnce(
    _In_opt_ const APPEX_BOOTFAST_3B2_INPUT* Input,
    _In_ UINT32 InputLength
)
{
    return (Input != NULL &&
            InputLength >= sizeof(APPEX_BOOTFAST_3B2_INPUT) &&
            Input->Version == APPEX_BOOTFAST_3B2_VERSION &&
            Input->Size == sizeof(APPEX_BOOTFAST_3B2_INPUT) &&
            Input->Magic == APPEX_BOOTFAST_3B2_INPUT_MAGIC &&
            Input->AckMagic == APPEX_BOOTFAST_3B2_ACK_MAGIC &&
            Input->EnableOnce == 1 &&
            Input->AcknowledgeRisk == 1 &&
            Input->RequireCpu0Only == 1 &&
            Input->RequireOneVmlaunch == 1 &&
            Input->RequireOneHltExit == 1 &&
            Input->RequireNoVmresume == 1 &&
            Input->RequireNoLoop == 1 &&
            Input->RequireNo4Hlt == 1) ? TRUE : FALSE;
}

static NTSTATUS AppexBootfast3b2WriteVmcsFields(
    _Inout_ APPEX_BOOTFAST_3B2_RUNTIME_RESULT* Result,
    _In_reads_(Count) const UINT64* Fields,
    _In_ UINT32 Count
)
{
    UINT32 i;
    for (i = 0; i < Count; i += 2) {
        UINT64 field = Fields[i];
        UINT64 value = Fields[i + 1];
        UINT64 instructionError;
        UINT8 status;

        instructionError = 0;
        Result->VmwriteAttempted += 1;
        status = AppexRefVmwrite(field, value, &instructionError);
        if (status != 0) {
            UINT64 vmInstructionError;
            vmInstructionError = 0;
            Result->VmwriteFailedCount += 1;
            Result->VmInstructionError = instructionError;
            (VOID)AppexRefVmread(APPEX_REF_VMCS_INSTRUCTION_ERROR, &vmInstructionError, NULL);
            if (vmInstructionError != 0) {
                Result->VmInstructionError = vmInstructionError;
            }
            return STATUS_UNSUCCESSFUL;
        }
        Result->VmwriteSucceeded += 1;
    }
    return STATUS_SUCCESS;
}

static UINT32 AppexBootfast3b2ReadControlMsr(
    _In_ UINT32 Msr,
    _Out_ UINT32* Allowed0,
    _Out_ UINT32* Allowed1
)
{
    UINT64 value;
    value = __readmsr(Msr);
    *Allowed0 = (UINT32)(value >> 32);
    *Allowed1 = (UINT32)(value & 0xFFFFFFFFULL);
    return 0;
}

NTSTATUS
AppexBootfast3b2RunVmlaunch1HltOnce(
    _Out_ APPEX_BOOTFAST_3B2_RUNTIME_RESULT* Result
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
    APPEX_BOOTFAST_3B2_DTR hostGdtr, hostIdtr;
    USHORT hostTrSelector;
    UINT32 pinCtrl, procCtrl, exitCtrl, entryCtrl;
    UCHAR launchStatus;
    UINT64 tssGpa;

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
    Result->Version = APPEX_BOOTFAST_3B2_VERSION;
    Result->Size = sizeof(*Result);
    Result->GateInitial = (UINT32)g_Bootfast3b2AllowVmlaunch1Hlt;
    Result->HardBlockInitial = (UINT32)g_Bootfast3b2HardBlockAfterFailure;

    Result->CpuIndex = KeGetCurrentProcessorNumber();
    Result->PassiveLevelObserved = (KeGetCurrentIrql() == PASSIVE_LEVEL) ? 1 : 0;
    Result->AffinityPinned = (Result->CpuIndex == 0) ? 1 : 0;

    if (Result->PassiveLevelObserved != 1) {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_NOT_PASSIVE;
        status = STATUS_INVALID_DEVICE_STATE;
        goto cleanup;
    }

    if (Result->CpuIndex != 0) {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_NOT_CPU0;
        status = STATUS_INVALID_DEVICE_STATE;
        goto cleanup;
    }

    vmxBasic = __readmsr(APPEX_BOOTFAST_3B2_IA32_VMX_BASIC);
    revisionId = (UINT32)(vmxBasic & 0x7FFFFFFFULL);

    vmxonRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, APPEX_BOOTFAST_3B2_POOL_TAG);
    vmcsRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, APPEX_BOOTFAST_3B2_POOL_TAG);
    guestMemory = ExAllocatePool2(POOL_FLAG_NON_PAGED, APPEX_BOOTFAST_3B2_GUEST_SIZE, APPEX_BOOTFAST_3B2_POOL_TAG);
    hostStack = ExAllocatePool2(POOL_FLAG_NON_PAGED, APPEX_BOOTFAST_HOST_STACK_SIZE, APPEX_BOOTFAST_3B2_POOL_TAG);

    if (vmxonRaw == NULL || vmcsRaw == NULL || guestMemory == NULL || hostStack == NULL) {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_ALLOCATION_FAILED;
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto cleanup;
    }
    Result->GuestMemoryAllocated = 1;

    RtlZeroMemory(vmxonRaw, PAGE_SIZE * 2);
    RtlZeroMemory(vmcsRaw, PAGE_SIZE * 2);
    RtlZeroMemory(guestMemory, APPEX_BOOTFAST_3B2_GUEST_SIZE);
    RtlZeroMemory(hostStack, APPEX_BOOTFAST_HOST_STACK_SIZE);

    vmxonRegion = (PVOID)(((ULONG_PTR)vmxonRaw + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    vmcsRegion = (PVOID)(((ULONG_PTR)vmcsRaw + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    *((UINT32*)vmxonRegion) = revisionId;
    *((UINT32*)vmcsRegion) = revisionId;
    vmxonPa = (UINT64)MmGetPhysicalAddress(vmxonRegion).QuadPart;
    vmcsPa = (UINT64)MmGetPhysicalAddress(vmcsRegion).QuadPart;
    Result->VmcsAllocated = 1;

    {
        PHYSICAL_ADDRESS guestPa = MmGetPhysicalAddress(guestMemory);
        NTSTATUS contractStatus;
        UINT64 guestGpa = (UINT64)guestPa.QuadPart;
        UINT64 gdtGpa = guestGpa + APPEX_BOOTFAST_3B2_GDT_GPA_OFFSET;
        tssGpa = guestGpa + APPEX_BOOTFAST_3B2_TSS_GPA_OFFSET;

        contractStatus = AppexBootfastGuestBuild1HltMemoryContractOffline(
            &memContract, guestMemory, guestPa, APPEX_BOOTFAST_3B2_GUEST_SIZE);
        if (!NT_SUCCESS(contractStatus)) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_INVALID_INPUT;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
        Result->Guest1HltInstalled = 1;

        contractStatus = AppexBootfastGuestBuildFlatProtectedModeContractOffline(
            &guestContract, &memContract);
        if (!NT_SUCCESS(contractStatus)) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_INVALID_INPUT;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }

        contractStatus = AppexBootfast3b2BuildGdtPlanOffline(&gdtPlan, gdtGpa, tssGpa);
        if (!NT_SUCCESS(contractStatus) || gdtPlan.Valid != 1) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_INVALID_INPUT;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }

        {
            UINT8* gdtDest = (UINT8*)guestMemory + APPEX_BOOTFAST_3B2_GDT_GPA_OFFSET;
            RtlZeroMemory(gdtDest, APPEX_BOOTFAST_3B2_GDT_SIZE);
            *(UINT64*)(gdtDest + 0)  = 0;
            *(UINT64*)(gdtDest + 8)  = gdtPlan.CodeDescriptor;
            *(UINT64*)(gdtDest + 16) = gdtPlan.DataDescriptor;
            *(UINT64*)(gdtDest + 24) = gdtPlan.TssDescriptorLow;
        }
        Result->GuestGdtInstalled = 1;

        contractStatus = AppexBootfast3b2BuildTssPlanOffline(&tssPlan, tssGpa);
        if (!NT_SUCCESS(contractStatus) || tssPlan.Valid != 1) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_INVALID_INPUT;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
        RtlZeroMemory((UINT8*)guestMemory + APPEX_BOOTFAST_3B2_TSS_GPA_OFFSET, APPEX_BOOTFAST_3B2_TSS_SIZE);
        Result->GuestTssInstalled = 1;

        {
            APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT pagingLayout;
            UINT64 pml4Gpa = guestGpa + APPEX_BOOTFAST_3B2_PML4_OFFSET;
            UINT64 pdptGpa = guestGpa + APPEX_BOOTFAST_3B2_PDPT_OFFSET;
            UINT64 pdGpa = guestGpa + APPEX_BOOTFAST_3B2_PD_OFFSET;

            contractStatus = AppexBootfast3b2BuildIdentityPagingLayoutOffline(
                &pagingLayout, pml4Gpa, pdptGpa, pdGpa, guestGpa, APPEX_BOOTFAST_3B2_PAGE_2MB);
            if (NT_SUCCESS(contractStatus) && pagingLayout.Valid) {
                contractStatus = AppexBootfast3b2InstallIdentityPagingTables(
                    &pagingLayout, guestMemory, APPEX_BOOTFAST_3B2_GUEST_SIZE, guestGpa);
            }
            Result->Pml4Gpa = pml4Gpa;
            Result->PdptGpa = pdptGpa;
            Result->PdGpa = pdGpa;
            Result->IdentitySize = APPEX_BOOTFAST_3B2_PAGE_2MB;
            Result->IdentityPagingInstalled = (pagingLayout.Valid && pagingLayout.Cr3Ready) ? 1 : 0;
            Result->IdentityPagingValid = AppexBootfast3b2ValidateIdentityPagingLayout(&pagingLayout) ? 1 : 0;

            if (Result->IdentityPagingValid) {
                guestContract.GuestCr3 = pagingLayout.GuestCr3;
            } else {
                Result->AbortReason = APPEX_BOOTFAST_ABORT_BAD_STATE;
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
        guestContract.GuestCr3 = 0;
        guestContract.GuestCr4 = AppexRefAdjustCr4(0x20);
        guestContract.UsesHostCr3 = 0;
        guestContract.UsesHostGdtr = 0;
        guestContract.UsesHostIdtr = 0;
        guestContract.UsesHostTr = 0;
        guestContract.UsesHostVaForRipRsp = 0;

        guestContract.GuestRip = memContract.GuestRipGpa;
        guestContract.GuestRsp = memContract.GuestRspGpa;

        Result->GuestContractValid = 1;

        {
            UINT64 vmxBasicCtrl = __readmsr(APPEX_BOOTFAST_3B2_IA32_VMX_BASIC);
            BOOLEAN useTrue = (vmxBasicCtrl & (1ULL << 55)) ? TRUE : FALSE;
            AppexBootfast3b2ReadControlMsr(
                useTrue ? IA32_VMX_TRUE_PINBASED_CTLS : 0x481, &pinA0, &pinA1);
            AppexBootfast3b2ReadControlMsr(
                useTrue ? IA32_VMX_TRUE_PROCBASED_CTLS : 0x482, &procA0, &procA1);
            AppexBootfast3b2ReadControlMsr(
                useTrue ? IA32_VMX_TRUE_EXIT_CTLS : 0x483, &exitA0, &exitA1);
            AppexBootfast3b2ReadControlMsr(
                useTrue ? IA32_VMX_TRUE_ENTRY_CTLS : 0x484, &entryA0, &entryA1);
        }

        contractStatus = AppexBootfast3b2BuildControlPlanOffline(
            &ctrlPlan, pinA0, pinA1, procA0, procA1,
            exitA0, exitA1, entryA0, entryA1);
        if (!NT_SUCCESS(contractStatus) || ctrlPlan.Valid != 1) {
            DbgPrint("APPEX: 3B2 control plan BLOCKED reason=%u pinA0=0x%08X pinA1=0x%08X procA0=0x%08X procA1=0x%08X exitA0=0x%08X exitA1=0x%08X entryA0=0x%08X entryA1=0x%08X\n",
                     ctrlPlan.BlockedReason, pinA0, pinA1, procA0, procA1,
                     exitA0, exitA1, entryA0, entryA1);
            Result->AbortReason = APPEX_BOOTFAST_3B2_BLOCK_CONTROL_INVALID + 20;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }

        {
            APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN vmcsPlan;
            contractStatus = AppexBootfast3b2BuildVmcsFieldPlanOffline(
                &vmcsPlan, &memContract, &guestContract, &gdtPlan, &tssPlan, &ctrlPlan);
            if (!NT_SUCCESS(contractStatus)) {
                Result->AbortReason = APPEX_BOOTFAST_ABORT_BAD_STATE;
                status = STATUS_UNSUCCESSFUL;
                goto cleanup;
            }
            Result->HostVaRipRspBlocked = vmcsPlan.HostVaRipRspBlocked;
            Result->HostStateReuseBlocked = vmcsPlan.HostStateReuseBlocked;
            Result->VmcsPreflightValid = vmcsPlan.SafeFor3B2Vmlaunch;

            if (!AppexBootfast3b2IsSafeForVmlaunchOffline(&vmcsPlan)) {
                Result->AbortReason = APPEX_BOOTFAST_ABORT_BAD_STATE;
                status = STATUS_UNSUCCESSFUL;
                goto cleanup;
            }

            Result->GuestCr0Raw = guestContract.GuestCr0;
            Result->GuestCr0Fixed = AppexBootfast3b2ApplyFixedBits64(
                guestContract.GuestCr0, 0, ~0ULL);
            Result->GuestCr4Raw = guestContract.GuestCr4;
            Result->GuestCr4Fixed = AppexBootfast3b2ApplyFixedBits64(
                guestContract.GuestCr4, 0, ~0ULL);
            Result->GuestEfer = 0;
            Result->GuestCsAccessRights = 0xC09B;
            Result->GuestDsAccessRights = 0xC093;
            Result->GuestEsAccessRights = 0xC093;
            Result->GuestSsAccessRights = 0xC093;
            Result->GuestTrAccessRights = 0x8B;
            Result->GuestLdtrAccessRights = 0x10000;
            Result->GuestGdtrBase = guestContract.GdtrBase;
            Result->GuestGdtrLimit = guestContract.GdtrLimit;
            Result->GuestIdtrBase = guestContract.IdtrBase;
            Result->GuestIdtrLimit = guestContract.IdtrLimit;

            {
                APPEX_BOOTFAST_3B2_FIXED_BITS fixedBits;
                APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG stateDiag;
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

                Result->Cr0Fixed0 = cr0Fixed0;
                Result->Cr0Fixed1 = cr0Fixed1;
                Result->Cr4Fixed0 = cr4Fixed0;
                Result->Cr4Fixed1 = cr4Fixed1;

                contractStatus = AppexBootfast3b2BuildGuestStateDiagOffline(
                    &stateDiag, &fixedBits,
                    guestContract.GuestCr0, guestContract.GuestCr4,
                    guestContract.GuestCr3, guestContract.GuestRip,
                    guestContract.GuestRsp, 0, 0);

                Result->GuestStateDiagValid = stateDiag.OverallValid;
                Result->GuestStateDiagBlockedReason = stateDiag.BlockedReason;

                if (!AppexBootfast3b2IsGuestStateValidForVmEntryOffline(&stateDiag)) {
                    Result->AbortReason = APPEX_BOOTFAST_ABORT_BAD_STATE;
                    status = STATUS_UNSUCCESSFUL;
                    goto cleanup;
                }
            }
        }
    }

    originalCr4 = __readcr4();
    if ((originalCr4 & APPEX_BOOTFAST_3B2_CR4_VMXE) == 0) {
        __writecr4(originalCr4 | APPEX_BOOTFAST_3B2_CR4_VMXE);
        cr4Changed = TRUE;
    }

    Result->VmxonAttempted = 1;
    {
        UINT64 instructionError = 0;
        if (AppexRefVmxon(vmxonPa, &instructionError) != 0) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_VMXON_FAILED;
            Result->VmInstructionError = instructionError;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
    }
    vmxonActive = TRUE;
    Result->VmxonSucceeded = 1;

    Result->VmclearAttempted = 1;
    {
        UINT64 instructionError = 0;
        if (AppexRefVmclear(vmcsPa, &instructionError) != 0) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_VMCS_FAILED;
            Result->VmInstructionError = instructionError;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
    }
    Result->VmclearSucceeded = 1;

    Result->VmptrldAttempted = 1;
    {
        UINT64 instructionError = 0;
        if (AppexRefVmptrld(vmcsPa, &instructionError) != 0) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_VMCS_FAILED;
            Result->VmInstructionError = instructionError;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
    }
    vmptrldActive = TRUE;
    Result->VmptrldSucceeded = 1;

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
    hostRsp = (((UINT64)(ULONG_PTR)hostStack + APPEX_BOOTFAST_HOST_STACK_SIZE - 0x20) & ~0xFULL);
    hostRip = (UINT64)(ULONG_PTR)Appex51vEntry0VmexitStubAsm;

    pinCtrl = (pinA0) | (0 & pinA1);
    procCtrl = ((UINT32)APPEX_REF_PROC_HLT_EXITING & procA1) | procA0;
    exitCtrl = exitA0;
    entryCtrl = entryA0;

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
        status = AppexBootfast3b2WriteVmcsFields(Result, hostFields,
            sizeof(hostFields) / sizeof(hostFields[0]));
        if (!NT_SUCCESS(status)) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_VMCS_FAILED;
            goto cleanup;
        }
    }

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
        status = AppexBootfast3b2WriteVmcsFields(Result, guestFields,
            sizeof(guestFields) / sizeof(guestFields[0]));
        if (!NT_SUCCESS(status)) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_VMCS_FAILED;
            goto cleanup;
        }
    }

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
        status = AppexBootfast3b2WriteVmcsFields(Result, ctrlFields,
            sizeof(ctrlFields) / sizeof(ctrlFields[0]));
        if (!NT_SUCCESS(status)) {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_VMCS_FAILED;
            goto cleanup;
        }
    }

    g_51vExitReason = 0;
    g_51vExitQualification = 0;
    g_51vGuestRipOnExit = 0;
    g_51vGuestRspOnExit = 0;
    g_51vVmreadStatus = 0;
    g_51vVmexitPhase = 0;

    Result->VmlaunchAttempted = 1;
    launchStatus = AppexVmlaunchSafeEnterAsm();
    if (launchStatus != 0) {
        UINT64 vmInstructionError;
        vmInstructionError = 0;
        Result->AbortReason = APPEX_BOOTFAST_ABORT_VMLAUNCH_FAILED;
        Result->VmInstructionError = launchStatus;
        (VOID)AppexRefVmread(APPEX_REF_VMCS_INSTRUCTION_ERROR, &vmInstructionError, NULL);
        if (vmInstructionError != 0) {
            Result->VmInstructionError = vmInstructionError;
        }
        status = STATUS_UNSUCCESSFUL;
        goto cleanup;
    }

    Result->VmlaunchSucceeded = 1;
    Result->ExitQualification = g_51vExitQualification;
    Result->GuestRip = g_51vGuestRipOnExit;
    Result->GuestRsp = g_51vGuestRspOnExit;
    Result->GuestCr0 = guestContract.GuestCr0;
    Result->GuestCr3 = guestContract.GuestCr3;
    Result->GuestCr4 = guestContract.GuestCr4;

    if (g_51vVmexitPhase == 2 && g_51vVmreadStatus == 0) {
        Result->VmexitObserved = 1;
        Result->VmexitReason = (UINT32)(g_51vExitReason & 0xFFFFULL);
        if (Result->VmexitReason == APPEX_BOOTFAST_3B2_EXIT_REASON_HLT) {
            Result->HltExitObserved = 1;
        } else {
            Result->AbortReason = APPEX_BOOTFAST_ABORT_UNEXPECTED_EXIT;
            status = STATUS_UNSUCCESSFUL;
            goto cleanup;
        }
    } else {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_UNEXPECTED_EXIT;
        status = STATUS_UNSUCCESSFUL;
        goto cleanup;
    }

cleanup:
    Result->CleanupStarted = 1;

    if (vmptrldActive) {
        (VOID)AppexRefVmclear(vmcsPa, NULL);
        vmptrldActive = FALSE;
    }

    if (vmxonActive) {
        Result->VmxoffAttempted = 1;
        if (AppexRefVmxoff(NULL) == 0) {
            Result->VmxoffSucceeded = 1;
        }
        vmxonActive = FALSE;
    }

    if (cr4Changed) {
        __writecr4(originalCr4);
    }

    if (hostStack != NULL) {
        ExFreePoolWithTag(hostStack, APPEX_BOOTFAST_3B2_POOL_TAG);
        hostStack = NULL;
    }
    if (guestMemory != NULL) {
        ExFreePoolWithTag(guestMemory, APPEX_BOOTFAST_3B2_POOL_TAG);
        guestMemory = NULL;
    }
    if (vmcsRaw != NULL) {
        ExFreePoolWithTag(vmcsRaw, APPEX_BOOTFAST_3B2_POOL_TAG);
        vmcsRaw = NULL;
    }
    if (vmxonRaw != NULL) {
        ExFreePoolWithTag(vmxonRaw, APPEX_BOOTFAST_3B2_POOL_TAG);
        vmxonRaw = NULL;
    }

    Result->VmresumeAttempted = 0;
    Result->LoopEntered = 0;
    Result->FourHltUsed = 0;
    Result->CleanupCompleted = 1;
    Result->ResourcesFreed = 1;
    Result->Status = status;
    return status;
}

NTSTATUS
AppexBootfast3b2HandleIoctl(
    _In_opt_ const APPEX_BOOTFAST_3B2_INPUT* Input,
    _In_ UINT32 InputLength,
    _Out_ APPEX_BOOTFAST_3B2_RUNTIME_RESULT* Result
)
{
    NTSTATUS status;
    BOOLEAN enableOnce;

    if (Result == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Version = APPEX_BOOTFAST_3B2_VERSION;
    Result->Size = sizeof(*Result);
    Result->GateInitial = (UINT32)g_Bootfast3b2AllowVmlaunch1Hlt;
    Result->HardBlockInitial = (UINT32)g_Bootfast3b2HardBlockAfterFailure;

    enableOnce = AppexBootfast3b2InputAllowsOnce(Input, InputLength);
    if (enableOnce) {
        InterlockedExchange(&g_Bootfast3b2AllowVmlaunch1Hlt, 1);
        InterlockedExchange(&g_Bootfast3b2HardBlockAfterFailure, 0);
    }

    if (g_Bootfast3b2AllowVmlaunch1Hlt != 1) {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_GATE_CLOSED;
        status = STATUS_ACCESS_DENIED;
        goto done;
    }

    if (g_Bootfast3b2HardBlockAfterFailure == 1) {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_HARDBLOCK_ACTIVE;
        status = STATUS_ACCESS_DENIED;
        goto done;
    }

    status = AppexBootfast3b2RunVmlaunch1HltOnce(Result);

done:
    AppexBootfast3b2CloseGate();
    Result->GateFinal = (UINT32)g_Bootfast3b2AllowVmlaunch1Hlt;
    Result->HardBlockFinal = (UINT32)g_Bootfast3b2HardBlockAfterFailure;
    if (Result->Status == 0 && !NT_SUCCESS(status)) {
        Result->Status = status;
    }
    return STATUS_SUCCESS;
}
