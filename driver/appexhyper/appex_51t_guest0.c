/*
 * 5.1T-GUEST0: Minimal real guest stub readiness, no VMLAUNCH.
 */
#include <ntddk.h>
#include "inc/appexhyper.h"
#include "inc/appex_ref_vmx.h"
#include "inc/appex_ref_controls.h"
#include "inc/appex_ref_vmcs.h"

#ifndef CR4_VMXE
#define CR4_VMXE (1ULL << 13)
#endif
#ifndef MSR_FS_BASE
#define MSR_FS_BASE 0xC0000100
#endif
#ifndef MSR_GS_BASE
#define MSR_GS_BASE 0xC0000101
#endif

#define APPEX_51T_STEP_VMXON_ALLOC     10
#define APPEX_51T_STEP_VMCS_ALLOC      20
#define APPEX_51T_STEP_GUEST_CODE      30
#define APPEX_51T_STEP_GUEST_STACK     40
#define APPEX_51T_STEP_GUEST_GDT       50
#define APPEX_51T_STEP_GUEST_IDT       60
#define APPEX_51T_STEP_GUEST_TSS       70
#define APPEX_51T_STEP_HOST_STACK      80
#define APPEX_51T_STEP_CR4_SET         90
#define APPEX_51T_STEP_VMXON           100
#define APPEX_51T_STEP_VMCLEAR         110
#define APPEX_51T_STEP_VMPTRLD         120
#define APPEX_51T_STEP_VMCS_WRITE      130
#define APPEX_51T_STEP_VMCS_READBACK   140
#define APPEX_51T_STEP_VMXOFF          150
#define APPEX_51T_STEP_CR4_RESTORE     160

typedef struct _APPEX_51T_VMCS_FIELD {
    UINT64 Encoding;
    UINT64 Value;
} APPEX_51T_VMCS_FIELD;

extern volatile UINT64 g_51tAllowGuest0Readiness;

static NTSTATUS
Appex51tGetOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp, PVOID* OutBuffer)
{
    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    if (IrpSp->Parameters.DeviceIoControl.OutputBufferLength < sizeof(APPEX_51T_GUEST0_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    if (!Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

static VOID
Appex51tOr64(UINT64* Target, UINT64 Mask)
{
    _InterlockedOr64((volatile LONG64*)Target, (LONG64)Mask);
}

static VOID
Appex51tMarkFailure(
    PAPPEX_51T_GUEST0_RESULT Result,
    UINT32 Cpu,
    UINT64 Step,
    UINT64 Status,
    UINT64 VmInstructionError)
{
    UINT64 bit = 1ULL << Cpu;

    Appex51tOr64(&Result->FailureMask, bit);
    if (InterlockedCompareExchange64((volatile LONG64*)&Result->FirstFailureCpu,
                                     (LONG64)Cpu,
                                     (LONG64)~0ULL) == (LONG64)~0ULL) {
        Result->FirstFailureStep = Step;
        Result->FirstFailureStatus = Status;
        Result->FirstVmInstructionError = VmInstructionError;
    }
}

static VOID
Appex51tMarkValidationFailure(
    PAPPEX_51T_GUEST0_RESULT Result,
    UINT32 Cpu,
    UINT64 Step,
    UINT64 Status)
{
    Appex51tOr64(&Result->ValidationFailureMask, 1ULL << Cpu);
    Appex51tMarkFailure(Result, Cpu, Step, Status, 0);
}

static UINT32
Appex51tAdjustControls(UINT32 Desired, UINT32 TrueMsr, UINT32 LegacyMsr)
{
    UINT64 basic = __readmsr(IA32_VMX_BASIC);
    UINT32 msr = (basic & (1ULL << 55)) ? TrueMsr : LegacyMsr;
    return AppexRefAdjustVmxControls(Desired, msr);
}

static UINT64
Appex51tReadTrBase(UINT64 GdtrBase, UINT32 GdtrLimit, USHORT TrSelector)
{
    UINT64 descOffset;
    UINT64 trBase = 0;

    if (TrSelector == 0) {
        return 0;
    }

    descOffset = TrSelector & ~0x7ULL;
    if (descOffset + 15 > GdtrLimit) {
        return 0;
    }

    __try {
        PUCHAR entry = (PUCHAR)(GdtrBase + descOffset);
        trBase = (UINT64)entry[2] |
                 ((UINT64)entry[3] << 8) |
                 ((UINT64)entry[4] << 16) |
                 ((UINT64)entry[7] << 24);
        trBase |= ((UINT64)*(UINT32*)(entry + 8) << 32);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        trBase = 0;
    }

    return trBase;
}

static BOOLEAN
Appex51tWriteFields(
    PAPPEX_51T_GUEST0_RESULT Result,
    UINT32 Cpu,
    APPEX_51T_VMCS_FIELD* Fields,
    UINT32 Count,
    UINT64* InstructionError)
{
    UINT32 i;

    for (i = 0; i < Count; ++i) {
        UINT8 status = AppexRefVmwrite(Fields[i].Encoding, Fields[i].Value, InstructionError);
        if (status != 0) {
            Appex51tMarkFailure(Result, Cpu, APPEX_51T_STEP_VMCS_WRITE + i,
                                status, InstructionError ? *InstructionError : 0);
            return FALSE;
        }
    }

    return TRUE;
}

static BOOLEAN
Appex51tReadbackFields(
    PAPPEX_51T_GUEST0_RESULT Result,
    UINT32 Cpu,
    APPEX_51T_VMCS_FIELD* Fields,
    UINT32 Count,
    UINT64* InstructionError)
{
    UINT32 i;

    for (i = 0; i < Count; ++i) {
        UINT64 value = 0;
        UINT8 status = AppexRefVmread(Fields[i].Encoding, &value, InstructionError);
        if (status != 0 || value != Fields[i].Value) {
            Appex51tMarkValidationFailure(Result, Cpu, APPEX_51T_STEP_VMCS_READBACK + i,
                                          status ? status : value);
            if (InstructionError && status != 0) {
                Result->FirstVmInstructionError = *InstructionError;
            }
            return FALSE;
        }
    }

    return TRUE;
}

static VOID
Appex51tHostExitStub(VOID)
{
    /* Future VM-exit target only; never reached in 5.1T. */
}

static VOID
Appex51tWriteDescriptor(PUCHAR Descriptor, UINT64 Base, UINT32 Limit, UINT8 Access, UINT8 Flags)
{
    Descriptor[0] = (UINT8)(Limit & 0xFF);
    Descriptor[1] = (UINT8)((Limit >> 8) & 0xFF);
    Descriptor[2] = (UINT8)(Base & 0xFF);
    Descriptor[3] = (UINT8)((Base >> 8) & 0xFF);
    Descriptor[4] = (UINT8)((Base >> 16) & 0xFF);
    Descriptor[5] = Access;
    Descriptor[6] = (UINT8)(((Limit >> 16) & 0x0F) | ((Flags & 0x0F) << 4));
    Descriptor[7] = (UINT8)((Base >> 24) & 0xFF);
}

static VOID
Appex51tWriteTssDescriptor(PUCHAR Descriptor, UINT64 Base, UINT32 Limit)
{
    Appex51tWriteDescriptor(Descriptor, Base, Limit, 0x89, 0x0);
    *(UINT32*)(Descriptor + 8) = (UINT32)(Base >> 32);
    *(UINT32*)(Descriptor + 12) = 0;
}

static BOOLEAN
Appex51tPrepareGuestStub(
    PAPPEX_51T_GUEST0_RESULT Result,
    UINT32 Cpu,
    PVOID GuestCode,
    PVOID GuestStack,
    PVOID GuestGdt,
    PVOID GuestIdt,
    PVOID GuestTss,
    PVOID HostExitStack)
{
    static const UCHAR code[] = { 0xFA, 0xF4, 0xEB, 0xFE };
    PHYSICAL_ADDRESS pa;
    UINT64 guestCodePa;
    UINT64 guestStackPa;
    UINT64 guestGdtPa;
    UINT64 guestIdtPa;
    UINT64 guestTssPa;
    UINT64 hostExitRsp;

    RtlZeroMemory(GuestCode, PAGE_SIZE);
    RtlCopyMemory(GuestCode, code, sizeof(code));
    if (RtlCompareMemory(GuestCode, code, sizeof(code)) != sizeof(code)) {
        Appex51tMarkValidationFailure(Result, Cpu, APPEX_51T_STEP_GUEST_CODE, 1);
        return FALSE;
    }
    pa = MmGetPhysicalAddress(GuestCode);
    guestCodePa = pa.QuadPart;
    if (guestCodePa == 0) {
        Appex51tMarkValidationFailure(Result, Cpu, APPEX_51T_STEP_GUEST_CODE, 2);
        return FALSE;
    }
    Result->GuestCodeVa = (UINT64)(ULONG_PTR)GuestCode;
    Result->GuestCodePa = guestCodePa;
    Result->GuestRip = guestCodePa;
    InterlockedIncrement((volatile LONG*)&Result->GuestCodePreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestRipValidCount);

    RtlZeroMemory(GuestStack, PAGE_SIZE);
    pa = MmGetPhysicalAddress(GuestStack);
    guestStackPa = pa.QuadPart;
    if (guestStackPa == 0) {
        Appex51tMarkValidationFailure(Result, Cpu, APPEX_51T_STEP_GUEST_STACK, 1);
        return FALSE;
    }
    Result->GuestStackVa = (UINT64)(ULONG_PTR)GuestStack;
    Result->GuestStackPa = guestStackPa;
    Result->GuestRsp = (guestStackPa + PAGE_SIZE - 0x20) & ~0xFULL;
    InterlockedIncrement((volatile LONG*)&Result->GuestStackPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestRspValidCount);

    RtlZeroMemory(GuestTss, PAGE_SIZE);
    pa = MmGetPhysicalAddress(GuestTss);
    guestTssPa = pa.QuadPart;
    if (guestTssPa == 0) {
        Appex51tMarkValidationFailure(Result, Cpu, APPEX_51T_STEP_GUEST_TSS, 1);
        return FALSE;
    }
    Result->GuestTssPa = guestTssPa;
    InterlockedIncrement((volatile LONG*)&Result->GuestTssPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestTrValidCount);

    RtlZeroMemory(GuestGdt, PAGE_SIZE);
    pa = MmGetPhysicalAddress(GuestGdt);
    guestGdtPa = pa.QuadPart;
    if (guestGdtPa == 0) {
        Appex51tMarkValidationFailure(Result, Cpu, APPEX_51T_STEP_GUEST_GDT, 1);
        return FALSE;
    }
    Appex51tWriteDescriptor((PUCHAR)GuestGdt + 0x08, 0, 0xFFFFF, 0x9A, 0xC);
    Appex51tWriteDescriptor((PUCHAR)GuestGdt + 0x10, 0, 0xFFFFF, 0x92, 0xC);
    Appex51tWriteTssDescriptor((PUCHAR)GuestGdt + 0x18, guestTssPa, 0x67);
    Result->GuestGdtPa = guestGdtPa;
    InterlockedIncrement((volatile LONG*)&Result->GuestGdtPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestGdtrValidCount);

    RtlZeroMemory(GuestIdt, PAGE_SIZE);
    pa = MmGetPhysicalAddress(GuestIdt);
    guestIdtPa = pa.QuadPart;
    if (guestIdtPa == 0) {
        Appex51tMarkValidationFailure(Result, Cpu, APPEX_51T_STEP_GUEST_IDT, 1);
        return FALSE;
    }
    Result->GuestIdtPa = guestIdtPa;
    InterlockedIncrement((volatile LONG*)&Result->GuestIdtPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestIdtrValidCount);

    RtlZeroMemory(HostExitStack, PAGE_SIZE);
    hostExitRsp = ((UINT64)(ULONG_PTR)HostExitStack + PAGE_SIZE - 0x20) & ~0xFULL;
    if (hostExitRsp == 0 || (UINT64)(ULONG_PTR)Appex51tHostExitStub == 0) {
        Appex51tMarkValidationFailure(Result, Cpu, APPEX_51T_STEP_HOST_STACK, 1);
        return FALSE;
    }
    Result->HostExitRip = (UINT64)(ULONG_PTR)Appex51tHostExitStub;
    Result->HostExitRsp = hostExitRsp;
    InterlockedIncrement((volatile LONG*)&Result->HostExitStackPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->HostExitRipValidCount);
    InterlockedIncrement((volatile LONG*)&Result->HostExitRspValidCount);

    Result->MissingRequirementMask |= APPEX_51T_MISSING_PAGING_MODE_PLAN;
    Result->ReadinessClassification = APPEX_51T_CLASS_NOT_READY_PAGING_MODE;
    return TRUE;
}

static VOID
Appex51tGuest0DpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2)
{
    PAPPEX_51T_GUEST0_RESULT r = (PAPPEX_51T_GUEST0_RESULT)DeferredContext;
    UINT32 cpu;
    UINT64 bit;
    UINT64 cr4Original;
    BOOLEAN vmxonActive = FALSE;
    PVOID vmxonRaw = NULL;
    PVOID vmcsRaw = NULL;
    PVOID guestCode = NULL;
    PVOID guestStack = NULL;
    PVOID guestGdt = NULL;
    PVOID guestIdt = NULL;
    PVOID guestTss = NULL;
    PVOID hostExitStack = NULL;

    UNREFERENCED_PARAMETER(Dpc);

    if (!r) {
        KeSignalCallDpcSynchronize(SystemArgument2);
        KeSignalCallDpcDone(SystemArgument1);
        return;
    }

    cpu = KeGetCurrentProcessorNumber();
    if (cpu != 0) {
        KeSignalCallDpcSynchronize(SystemArgument2);
        KeSignalCallDpcDone(SystemArgument1);
        return;
    }

    bit = 1ULL;
    cr4Original = __readcr4();
    Appex51tOr64(&r->EnteredMask, bit);
    InterlockedIncrement((volatile LONG*)&r->EnteredCount);

    __try {
        UINT64 revision;
        PVOID vmxonAligned;
        PVOID vmcsAligned;
        UINT64 vmxonPa;
        UINT64 vmcsPa;
        UINT64 instructionError = 0;
        UINT8 vmStatus;
        APPEX_DTR hostGdtr;
        APPEX_DTR hostIdtr;
        USHORT hostTrSelector = 0;
        UINT64 hostTrBase;
        UINT64 hostCr0;
        UINT64 hostCr3;
        UINT64 hostCr4;
        UINT64 guestCr0;
        UINT64 guestCr3;
        UINT64 guestCr4;
        UINT32 pinControls;
        UINT32 procControls;
        UINT32 secondaryControls;
        UINT32 exitControls;
        UINT32 entryControls;

        vmxonRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'T15V');
        if (!vmxonRaw) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_VMXON_ALLOC, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }

        vmcsRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'T15C');
        if (!vmcsRaw) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_VMCS_ALLOC, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }

        guestCode = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'T15G');
        if (!guestCode) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_GUEST_CODE, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->GuestCodeAllocatedCount);

        guestStack = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'T15S');
        if (!guestStack) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_GUEST_STACK, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->GuestStackAllocatedCount);

        guestGdt = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'T15D');
        if (!guestGdt) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_GUEST_GDT, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->GuestGdtAllocatedCount);

        guestIdt = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'T15I');
        if (!guestIdt) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_GUEST_IDT, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->GuestIdtAllocatedCount);

        guestTss = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'T15T');
        if (!guestTss) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_GUEST_TSS, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->GuestTssAllocatedCount);

        hostExitStack = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'T15H');
        if (!hostExitStack) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_HOST_STACK, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->HostExitStackAllocatedCount);

        if (!Appex51tPrepareGuestStub(r, cpu, guestCode, guestStack, guestGdt,
                                      guestIdt, guestTss, hostExitStack)) {
            goto cleanup;
        }

        RtlZeroMemory(vmxonRaw, PAGE_SIZE * 2);
        RtlZeroMemory(vmcsRaw, PAGE_SIZE * 2);
        revision = __readmsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;
        vmxonAligned = (PVOID)(((ULONG_PTR)vmxonRaw + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        vmcsAligned = (PVOID)(((ULONG_PTR)vmcsRaw + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        *(volatile UINT32*)vmxonAligned = (UINT32)revision;
        *(volatile UINT32*)vmcsAligned = (UINT32)revision;
        vmxonPa = MmGetPhysicalAddress(vmxonAligned).QuadPart;
        vmcsPa = MmGetPhysicalAddress(vmcsAligned).QuadPart;

        __writecr4(AppexRefAdjustCr4(cr4Original | CR4_VMXE));
        if ((__readcr4() & CR4_VMXE) == 0) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_CR4_SET, __readcr4(), 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->Cr4SetSucceededCount);

        InterlockedIncrement((volatile LONG*)&r->VmxonAttemptedCount);
        vmStatus = AppexRefVmxon(vmxonPa, &instructionError);
        if (vmStatus != 0) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_VMXON, vmStatus, instructionError);
            goto cleanup;
        }
        vmxonActive = TRUE;
        InterlockedIncrement((volatile LONG*)&r->VmxonSucceededCount);

        vmStatus = AppexRefVmclear(vmcsPa, &instructionError);
        if (vmStatus != 0) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_VMCLEAR, vmStatus, instructionError);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->VmclearSucceededCount);

        vmStatus = AppexRefVmptrld(vmcsPa, &instructionError);
        if (vmStatus != 0) {
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_VMPTRLD, vmStatus, instructionError);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->VmptrldSucceededCount);

        AppexAsmReadGdtr(&hostGdtr);
        AppexAsmReadIdtr(&hostIdtr);
        AppexAsmReadTr(&hostTrSelector);
        hostTrBase = Appex51tReadTrBase(hostGdtr.Base, hostGdtr.Limit, hostTrSelector);
        hostCr0 = AppexRefAdjustCr0(__readcr0());
        hostCr3 = __readcr3();
        hostCr4 = __readcr4();
        guestCr0 = AppexRefAdjustCr0(__readcr0());
        guestCr3 = __readcr3();
        guestCr4 = AppexRefAdjustCr4(__readcr4());

        pinControls = Appex51tAdjustControls(0, IA32_VMX_TRUE_PINBASED_CTLS, IA32_VMX_PINBASED_CTLS);
        procControls = Appex51tAdjustControls(APPEX_REF_PROC_HLT_EXITING | APPEX_REF_PROC_CR3_LOAD_EXITING,
                                              IA32_VMX_TRUE_PROCBASED_CTLS,
                                              IA32_VMX_PROCBASED_CTLS);
        secondaryControls = AppexRefAdjustVmxControls(0, IA32_VMX_PROCBASED_CTLS2);
        exitControls = Appex51tAdjustControls(APPEX_REF_EXIT_HOST_ADDR_SPACE_SIZE,
                                              IA32_VMX_TRUE_EXIT_CTLS,
                                              IA32_VMX_EXIT_CTLS);
        entryControls = Appex51tAdjustControls(0, IA32_VMX_TRUE_ENTRY_CTLS, IA32_VMX_ENTRY_CTLS);

        {
            APPEX_51T_VMCS_FIELD fields[] = {
                { APPEX_REF_VMCS_PIN_BASED_CTLS, pinControls },
                { APPEX_REF_VMCS_PROC_BASED_CTLS, procControls },
                { APPEX_REF_VMCS_SECONDARY_PROC_CTLS, secondaryControls },
                { APPEX_REF_VMCS_EXIT_CTLS, exitControls },
                { APPEX_REF_VMCS_ENTRY_CTLS, entryControls },
                { APPEX_REF_VMCS_EXCEPTION_BITMAP, 0 },
                { APPEX_REF_VMCS_GUEST_VMCS_LINK_PTR, ~0ULL },
                { APPEX_REF_VMCS_HOST_CR0, hostCr0 },
                { APPEX_REF_VMCS_HOST_CR3, hostCr3 },
                { APPEX_REF_VMCS_HOST_CR4, hostCr4 },
                { APPEX_REF_VMCS_HOST_RSP, r->HostExitRsp },
                { APPEX_REF_VMCS_HOST_RIP, r->HostExitRip },
                { APPEX_REF_VMCS_HOST_CS_SEL, (UINT64)(AppexAsmReadCs() & ~7) },
                { APPEX_REF_VMCS_HOST_SS_SEL, (UINT64)(AppexAsmReadSs() & ~7) },
                { APPEX_REF_VMCS_HOST_DS_SEL, (UINT64)(AppexAsmReadDs() & ~7) },
                { APPEX_REF_VMCS_HOST_ES_SEL, (UINT64)(AppexAsmReadEs() & ~7) },
                { APPEX_REF_VMCS_HOST_FS_SEL, (UINT64)(AppexAsmReadFs() & ~7) },
                { APPEX_REF_VMCS_HOST_GS_SEL, (UINT64)(AppexAsmReadGs() & ~7) },
                { APPEX_REF_VMCS_HOST_TR_SEL, (UINT64)(hostTrSelector & ~7) },
                { APPEX_REF_VMCS_HOST_GDTR_BASE, hostGdtr.Base },
                { APPEX_REF_VMCS_HOST_IDTR_BASE, hostIdtr.Base },
                { APPEX_REF_VMCS_HOST_FS_BASE, __readmsr(MSR_FS_BASE) },
                { APPEX_REF_VMCS_HOST_GS_BASE, __readmsr(MSR_GS_BASE) },
                { APPEX_REF_VMCS_HOST_TR_BASE, hostTrBase },
                { APPEX_REF_VMCS_GUEST_CR0, guestCr0 },
                { APPEX_REF_VMCS_GUEST_CR3, guestCr3 },
                { APPEX_REF_VMCS_GUEST_CR4, guestCr4 },
                { APPEX_REF_VMCS_GUEST_RIP, r->GuestRip },
                { APPEX_REF_VMCS_GUEST_RSP, r->GuestRsp },
                { APPEX_REF_VMCS_GUEST_RFLAGS, 0x2ULL },
                { APPEX_REF_VMCS_GUEST_ACTIVITY, 0 },
                { APPEX_REF_VMCS_GUEST_INTERRUPTIBILITY, 0 },
                { APPEX_REF_VMCS_GUEST_DR7, 0x400ULL },
                { APPEX_REF_VMCS_GUEST_DEBUGCTL, 0 },
                { APPEX_REF_VMCS_GUEST_CS_SEL, 0x8 },
                { APPEX_REF_VMCS_GUEST_CS_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_CS_LIMIT, 0xFFFFFFFFULL },
                { APPEX_REF_VMCS_GUEST_CS_ACCESS, 0xC09B },
                { APPEX_REF_VMCS_GUEST_SS_SEL, 0x10 },
                { APPEX_REF_VMCS_GUEST_SS_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_SS_LIMIT, 0xFFFFFFFFULL },
                { APPEX_REF_VMCS_GUEST_SS_ACCESS, 0xC093 },
                { APPEX_REF_VMCS_GUEST_DS_SEL, 0x10 },
                { APPEX_REF_VMCS_GUEST_DS_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_DS_LIMIT, 0xFFFFFFFFULL },
                { APPEX_REF_VMCS_GUEST_DS_ACCESS, 0xC093 },
                { APPEX_REF_VMCS_GUEST_ES_SEL, 0x10 },
                { APPEX_REF_VMCS_GUEST_ES_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_ES_LIMIT, 0xFFFFFFFFULL },
                { APPEX_REF_VMCS_GUEST_ES_ACCESS, 0xC093 },
                { APPEX_REF_VMCS_GUEST_FS_SEL, 0 },
                { APPEX_REF_VMCS_GUEST_FS_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_FS_LIMIT, 0 },
                { APPEX_REF_VMCS_GUEST_FS_ACCESS, 0x10000 },
                { APPEX_REF_VMCS_GUEST_GS_SEL, 0 },
                { APPEX_REF_VMCS_GUEST_GS_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_GS_LIMIT, 0 },
                { APPEX_REF_VMCS_GUEST_GS_ACCESS, 0x10000 },
                { APPEX_REF_VMCS_GUEST_TR_SEL, 0x18 },
                { APPEX_REF_VMCS_GUEST_TR_BASE, r->GuestTssPa },
                { APPEX_REF_VMCS_GUEST_TR_LIMIT, 0x67 },
                { APPEX_REF_VMCS_GUEST_TR_ACCESS, 0x8B },
                { APPEX_REF_VMCS_GUEST_LDTR_SEL, 0 },
                { APPEX_REF_VMCS_GUEST_LDTR_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_LDTR_LIMIT, 0 },
                { APPEX_REF_VMCS_GUEST_LDTR_ACCESS, 0x10000 },
                { APPEX_REF_VMCS_GUEST_GDTR_BASE, r->GuestGdtPa },
                { APPEX_REF_VMCS_GUEST_GDTR_LIMIT, 0x27 },
                { APPEX_REF_VMCS_GUEST_IDTR_BASE, r->GuestIdtPa },
                { APPEX_REF_VMCS_GUEST_IDTR_LIMIT, 0xFFF }
            };

            if (!Appex51tWriteFields(r, cpu, fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->FullVmcsSetupSucceededCount);

            if (!Appex51tReadbackFields(r, cpu, fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->VmcsReadbackSucceededCount);
        }

        if (guestCr0 != 0 && guestCr3 != 0 && guestCr4 != 0) {
            InterlockedIncrement((volatile LONG*)&r->GuestCr0ValidCount);
            InterlockedIncrement((volatile LONG*)&r->GuestCr3ValidCount);
            InterlockedIncrement((volatile LONG*)&r->GuestCr4ValidCount);
        } else {
            Appex51tMarkValidationFailure(r, cpu, APPEX_51T_STEP_VMCS_WRITE, 1);
            goto cleanup;
        }

        InterlockedIncrement((volatile LONG*)&r->EntryPreflightSucceededCount);

cleanup:
        if (vmxonActive) {
            vmStatus = AppexRefVmxoff(&instructionError);
            if (vmStatus == 0) {
                vmxonActive = FALSE;
                InterlockedIncrement((volatile LONG*)&r->VmxoffSucceededCount);
            } else {
                Appex51tOr64(&r->CleanupFailureMask, bit);
                Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_VMXOFF, vmStatus, instructionError);
            }
        }

        __writecr4(cr4Original);
        if (__readcr4() == cr4Original) {
            InterlockedIncrement((volatile LONG*)&r->Cr4RestoredCount);
        } else {
            Appex51tOr64(&r->CleanupFailureMask, bit);
            Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_CR4_RESTORE, __readcr4(), 0);
        }

        if (hostExitStack) {
            ExFreePoolWithTag(hostExitStack, 'T15H');
            InterlockedIncrement((volatile LONG*)&r->HostExitStackFreedCount);
        }
        if (guestTss) {
            ExFreePoolWithTag(guestTss, 'T15T');
            InterlockedIncrement((volatile LONG*)&r->GuestTssFreedCount);
        }
        if (guestIdt) {
            ExFreePoolWithTag(guestIdt, 'T15I');
            InterlockedIncrement((volatile LONG*)&r->GuestIdtFreedCount);
        }
        if (guestGdt) {
            ExFreePoolWithTag(guestGdt, 'T15D');
            InterlockedIncrement((volatile LONG*)&r->GuestGdtFreedCount);
        }
        if (guestStack) {
            ExFreePoolWithTag(guestStack, 'T15S');
            InterlockedIncrement((volatile LONG*)&r->GuestStackFreedCount);
        }
        if (guestCode) {
            ExFreePoolWithTag(guestCode, 'T15G');
            InterlockedIncrement((volatile LONG*)&r->GuestCodeFreedCount);
        }
        if (vmcsRaw) {
            ExFreePoolWithTag(vmcsRaw, 'T15C');
        }
        if (vmxonRaw) {
            ExFreePoolWithTag(vmxonRaw, 'T15V');
        }

        if (r->GuestCodeFreedCount == 1 &&
            r->GuestStackFreedCount == 1 &&
            r->GuestGdtFreedCount == 1 &&
            r->GuestIdtFreedCount == 1 &&
            r->GuestTssFreedCount == 1 &&
            r->HostExitStackFreedCount == 1 &&
            r->Cr4RestoredCount == 1 &&
            r->CleanupFailureMask == 0) {
            InterlockedIncrement((volatile LONG*)&r->CleanupSucceededCount);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Appex51tOr64(&r->CleanupFailureMask, bit);
        Appex51tMarkFailure(r, cpu, APPEX_51T_STEP_VMCS_READBACK, GetExceptionCode(), 0);
        if (vmxonActive) {
            UINT64 ignored = 0;
            (VOID)AppexRefVmxoff(&ignored);
        }
        __writecr4(cr4Original);
        if (hostExitStack) ExFreePoolWithTag(hostExitStack, 'T15H');
        if (guestTss) ExFreePoolWithTag(guestTss, 'T15T');
        if (guestIdt) ExFreePoolWithTag(guestIdt, 'T15I');
        if (guestGdt) ExFreePoolWithTag(guestGdt, 'T15D');
        if (guestStack) ExFreePoolWithTag(guestStack, 'T15S');
        if (guestCode) ExFreePoolWithTag(guestCode, 'T15G');
        if (vmcsRaw) ExFreePoolWithTag(vmcsRaw, 'T15C');
        if (vmxonRaw) ExFreePoolWithTag(vmxonRaw, 'T15V');
    }

    Appex51tOr64(&r->CompletedMask, bit);
    InterlockedIncrement((volatile LONG*)&r->CompletedCount);
    KeMemoryBarrier();
    KeSignalCallDpcSynchronize(SystemArgument2);
    KeSignalCallDpcDone(SystemArgument1);
}

NTSTATUS
AppexHandle51tGuest0Readiness(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_51T_GUEST0_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN allowed;
    PAPPEX_51T_GUEST0_RESULT r;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex51tGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_51T_GUEST0_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_51T_GUEST0_MAGIC &&
                      input.StructSize == sizeof(APPEX_51T_GUEST0_INPUT));
    }

    r = (PAPPEX_51T_GUEST0_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_51T_GUEST0_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51T_GUEST0_VERSION;
    r->StatusCode = APPEX_51T_STATUS_BLOCKED;
    r->FirstFailureCpu = ~0ULL;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->TargetCpuCount = 1;
    r->TargetCpuMask = 1;
    r->GateAllowed = (g_51tAllowGuest0Readiness == 1) ? 1 : 0;
    r->ReadinessClassification = APPEX_51T_CLASS_NOT_READY_PAGING_MODE;
    r->MissingRequirementMask = APPEX_51T_MISSING_PAGING_MODE_PLAN;

    if (inputValid) {
        r->TargetCpuModeReceived = input.TargetCpuMode;
    }

    allowed = (g_51tAllowGuest0Readiness == 1) &&
              inputValid &&
              input.EnableGuest0ReadinessOnce == 1 &&
              input.AcknowledgeRisk == 1 &&
              input.RequireNoVmlaunch == 1 &&
              input.RequireNoVmresume == 1 &&
              input.RequireNoGuestEntry == 1 &&
              input.RequireCleanup == 1 &&
              input.TargetCpuMode == 0 &&
              input.RequireReadback == 1 &&
              input.RequireEntryPreflight == 1;

    if (!allowed) {
        r->BlockedByGate = (g_51tAllowGuest0Readiness != 1) ? 1 : 0;
        r->InvalidInput = (!inputValid ||
                           input.EnableGuest0ReadinessOnce != 1 ||
                           input.AcknowledgeRisk != 1 ||
                           input.RequireNoVmlaunch != 1 ||
                           input.RequireNoVmresume != 1 ||
                           input.RequireNoGuestEntry != 1 ||
                           input.RequireCleanup != 1 ||
                           input.TargetCpuMode != 0 ||
                           input.RequireReadback != 1 ||
                           input.RequireEntryPreflight != 1) ? 1 : 0;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    KeGenericCallDpc(Appex51tGuest0DpcCallback, r);

    if (r->EnteredCount == 1 &&
        r->CompletedCount == 1 &&
        r->EnteredMask == r->TargetCpuMask &&
        r->CompletedMask == r->TargetCpuMask &&
        r->VmxonSucceededCount == 1 &&
        r->VmclearSucceededCount == 1 &&
        r->VmptrldSucceededCount == 1 &&
        r->VmxoffSucceededCount == 1 &&
        r->GuestCodePreparedCount == 1 &&
        r->GuestStackPreparedCount == 1 &&
        r->GuestGdtPreparedCount == 1 &&
        r->GuestIdtPreparedCount == 1 &&
        r->GuestTssPreparedCount == 1 &&
        r->HostExitStackPreparedCount == 1 &&
        r->HostExitRipValidCount == 1 &&
        r->HostExitRspValidCount == 1 &&
        r->GuestRipValidCount == 1 &&
        r->GuestRspValidCount == 1 &&
        r->GuestCr0ValidCount == 1 &&
        r->GuestCr3ValidCount == 1 &&
        r->GuestCr4ValidCount == 1 &&
        r->GuestGdtrValidCount == 1 &&
        r->GuestIdtrValidCount == 1 &&
        r->GuestTrValidCount == 1 &&
        r->FullVmcsSetupSucceededCount == 1 &&
        r->VmcsReadbackSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForFirstVmlaunchSmokeCount == 0 &&
        r->Cr4SetSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->GuestEnteredCount == 0 &&
        r->FailureMask == 0 &&
        r->ValidationFailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_51T_STATUS_PASS;
    } else {
        r->StatusCode = APPEX_51T_STATUS_FAIL;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}
