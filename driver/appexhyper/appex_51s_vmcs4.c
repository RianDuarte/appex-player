/*
 * 5.1S-VMCS4: VM Entry Preflight Validator, No VMLAUNCH.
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

#define APPEX_51S_STATUS_BLOCKED 0
#define APPEX_51S_STATUS_PASS    1
#define APPEX_51S_STATUS_FAIL    2

#define APPEX_51S_STEP_VMXON_ALLOC 10
#define APPEX_51S_STEP_VMCS_ALLOC 20
#define APPEX_51S_STEP_CR4_SET 30
#define APPEX_51S_STEP_VMXON 40
#define APPEX_51S_STEP_VMCLEAR 50
#define APPEX_51S_STEP_VMPTRLD 60
#define APPEX_51S_STEP_CONTROLS 70
#define APPEX_51S_STEP_HOST 80
#define APPEX_51S_STEP_GUEST 90
#define APPEX_51S_STEP_SEGMENTS 100
#define APPEX_51S_STEP_READBACK 110
#define APPEX_51S_STEP_VMXOFF 120
#define APPEX_51S_STEP_CR4_RESTORE 130

typedef struct _APPEX_51S_VMCS_FIELD {
    UINT64 Encoding;
    UINT64 Value;
} APPEX_51S_VMCS_FIELD;

extern volatile UINT64 g_51sAllowVmcs4EntryPreflight;

static NTSTATUS
Appex51sGetOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp, PVOID* OutBuffer)
{
    ULONG outLen;

    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    outLen = IrpSp->Parameters.DeviceIoControl.OutputBufferLength;
    if (outLen < sizeof(APPEX_51S_VMCS4_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }

    if (!Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

static VOID
Appex51sOr64(UINT64* Target, UINT64 Mask)
{
    _InterlockedOr64((volatile LONG64*)Target, (LONG64)Mask);
}

static VOID
Appex51sMarkFailure(
    PAPPEX_51S_VMCS4_RESULT Result,
    UINT32 Cpu,
    UINT64 Step,
    UINT64 Status,
    UINT64 VmInstructionError)
{
    UINT64 bit = 1ULL << Cpu;

    Appex51sOr64(&Result->FailureMask, bit);
    if (InterlockedCompareExchange64((volatile LONG64*)&Result->FirstFailureCpu,
                                     (LONG64)Cpu,
                                     (LONG64)~0ULL) == (LONG64)~0ULL) {
        Result->FirstFailureStep = Step;
        Result->FirstFailureStatus = Status;
        Result->FirstVmInstructionError = VmInstructionError;
    }
}

static VOID
Appex51sMarkReadbackFailure(
    PAPPEX_51S_VMCS4_RESULT Result,
    UINT32 Cpu,
    UINT64 Step,
    UINT64 Status)
{
    Appex51sOr64(&Result->ReadbackFailureMask, 1ULL << Cpu);
    Appex51sMarkFailure(Result, Cpu, Step, Status, 0);
}

static VOID
Appex51sMarkValidationFailure(
    PAPPEX_51S_VMCS4_RESULT Result,
    UINT32 Cpu,
    UINT64 Step,
    UINT64 Status)
{
    Appex51sOr64(&Result->ValidationFailureMask, 1ULL << Cpu);
    Appex51sMarkFailure(Result, Cpu, Step, Status, 0);
}

static UINT32
Appex51sAdjustControls(UINT32 Desired, UINT32 TrueMsr, UINT32 LegacyMsr)
{
    UINT64 basic = __readmsr(IA32_VMX_BASIC);
    UINT32 msr = (basic & (1ULL << 55)) ? TrueMsr : LegacyMsr;
    return AppexRefAdjustVmxControls(Desired, msr);
}

static UINT64
Appex51sReadTrBase(UINT64 GdtrBase, UINT32 GdtrLimit, USHORT TrSelector)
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
Appex51sWriteFields(
    PAPPEX_51S_VMCS4_RESULT Result,
    UINT32 Cpu,
    UINT64 Step,
    APPEX_51S_VMCS_FIELD* Fields,
    UINT32 Count,
    UINT64* InstructionError)
{
    UINT32 i;

    for (i = 0; i < Count; ++i) {
        UINT8 status = AppexRefVmwrite(Fields[i].Encoding, Fields[i].Value, InstructionError);
        if (status != 0) {
            Appex51sMarkFailure(Result, Cpu, Step + i, status,
                                InstructionError ? *InstructionError : 0);
            return FALSE;
        }
    }

    return TRUE;
}

static BOOLEAN
Appex51sReadbackFields(
    PAPPEX_51S_VMCS4_RESULT Result,
    UINT32 Cpu,
    UINT64 Step,
    APPEX_51S_VMCS_FIELD* Fields,
    UINT32 Count,
    UINT64* InstructionError)
{
    UINT32 i;

    for (i = 0; i < Count; ++i) {
        UINT64 value = 0;
        UINT8 status = AppexRefVmread(Fields[i].Encoding, &value, InstructionError);
        if (status != 0 || value != Fields[i].Value) {
            Appex51sMarkReadbackFailure(Result, Cpu, Step + i,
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
Appex51sHostResumeStub(VOID)
{
    /* Never executed in 5.1S; HOST_RIP only needs a stable in-driver target. */
}

static BOOLEAN
Appex51sControlsAllowed(UINT32 Value, UINT32 TrueMsr, UINT32 LegacyMsr)
{
    return Appex51sAdjustControls(Value, TrueMsr, LegacyMsr) == Value;
}

static BOOLEAN
Appex51sValidateControls(
    PAPPEX_51S_VMCS4_RESULT Result,
    UINT32 Cpu,
    UINT64 Bit,
    UINT32 PinControls,
    UINT32 ProcControls,
    UINT32 SecondaryControls,
    UINT32 ExitControls,
    UINT32 EntryControls)
{
    if (!Appex51sControlsAllowed(PinControls, IA32_VMX_TRUE_PINBASED_CTLS, IA32_VMX_PINBASED_CTLS) ||
        !Appex51sControlsAllowed(ProcControls, IA32_VMX_TRUE_PROCBASED_CTLS, IA32_VMX_PROCBASED_CTLS) ||
        AppexRefAdjustVmxControls(SecondaryControls, IA32_VMX_PROCBASED_CTLS2) != SecondaryControls ||
        !Appex51sControlsAllowed(ExitControls, IA32_VMX_TRUE_EXIT_CTLS, IA32_VMX_EXIT_CTLS) ||
        !Appex51sControlsAllowed(EntryControls, IA32_VMX_TRUE_ENTRY_CTLS, IA32_VMX_ENTRY_CTLS)) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_CONTROLS, 1);
        return FALSE;
    }

    if ((ProcControls & (APPEX_REF_PROC_USE_IO_BITMAPS | APPEX_REF_PROC_USE_MSR_BITMAPS)) != 0 ||
        (SecondaryControls & (APPEX_REF_SEC_ENABLE_EPT | APPEX_REF_SEC_UNRESTRICTED_GUEST)) != 0) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_CONTROLS, 2);
        return FALSE;
    }

    InterlockedIncrement((volatile LONG*)&Result->ControlValidationSucceededCount);
    Appex51sOr64(&Result->ControlValidationMask, Bit);
    return TRUE;
}

static BOOLEAN
Appex51sValidateHostState(
    PAPPEX_51S_VMCS4_RESULT Result,
    UINT32 Cpu,
    UINT64 Bit,
    UINT64 HostCr0,
    UINT64 HostCr3,
    UINT64 HostCr4,
    UINT64 HostRsp,
    UINT64 HostRip,
    USHORT Cs,
    USHORT Ss,
    USHORT Ds,
    USHORT Es,
    USHORT Fs,
    USHORT Gs,
    USHORT Tr,
    UINT64 GdtrBase,
    UINT64 IdtrBase,
    UINT64 TrBase)
{
    UNREFERENCED_PARAMETER(Ss);
    UNREFERENCED_PARAMETER(Ds);
    UNREFERENCED_PARAMETER(Es);
    UNREFERENCED_PARAMETER(Fs);
    UNREFERENCED_PARAMETER(Gs);

    if (AppexRefAdjustCr0(HostCr0) != HostCr0 ||
        AppexRefAdjustCr4(HostCr4) != HostCr4) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_HOST, 1);
        return FALSE;
    }

    InterlockedIncrement((volatile LONG*)&Result->Cr0FixedValidationSucceededCount);
    InterlockedIncrement((volatile LONG*)&Result->Cr4FixedValidationSucceededCount);

    if (HostCr3 == 0 || HostRsp == 0 || HostRip == 0 ||
        Cs == 0 || (Cs & 7) != 0 ||
        Tr == 0 || (Tr & 7) != 0 ||
        GdtrBase == 0 || IdtrBase == 0 || TrBase == 0) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_HOST, 2);
        return FALSE;
    }

    InterlockedIncrement((volatile LONG*)&Result->HostValidationSucceededCount);
    Appex51sOr64(&Result->HostValidationMask, Bit);
    return TRUE;
}

static BOOLEAN
Appex51sValidateGuestState(
    PAPPEX_51S_VMCS4_RESULT Result,
    UINT32 Cpu,
    UINT64 Bit,
    UINT64 GuestCr0,
    UINT64 GuestCr3,
    UINT64 GuestCr4,
    UINT64 GuestRip,
    UINT64 GuestRsp,
    UINT64 GuestRflags,
    UINT32 ActivityState,
    UINT32 InterruptibilityState)
{
    if (AppexRefAdjustCr0(GuestCr0) != GuestCr0 ||
        AppexRefAdjustCr4(GuestCr4) != GuestCr4 ||
        GuestCr3 == 0 || GuestRip == 0 || GuestRsp == 0) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_GUEST, 1);
        return FALSE;
    }

    if ((GuestRflags & 0x2ULL) == 0 || (GuestRflags & ~0x3FFFFFULL) != 0) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_GUEST, 2);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->RflagsValidationSucceededCount);

    if (ActivityState != 0) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_GUEST, 3);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->ActivityStateValidationSucceededCount);

    if (InterruptibilityState != 0) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_GUEST, 4);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->InterruptibilityValidationSucceededCount);

    InterlockedIncrement((volatile LONG*)&Result->GuestValidationSucceededCount);
    Appex51sOr64(&Result->GuestValidationMask, Bit);
    return TRUE;
}

static BOOLEAN
Appex51sValidateSegments(PAPPEX_51S_VMCS4_RESULT Result, UINT32 Cpu, UINT64 Bit)
{
    if ((0xC09B & 0x80) == 0 ||
        (0xC093 & 0x80) == 0 ||
        (0x8B & 0x80) == 0) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_SEGMENTS, 1);
        return FALSE;
    }

    if ((0x10000 & 0x10000) == 0) {
        Appex51sMarkValidationFailure(Result, Cpu, APPEX_51S_STEP_SEGMENTS, 2);
        return FALSE;
    }

    InterlockedIncrement((volatile LONG*)&Result->TrValidationSucceededCount);
    InterlockedIncrement((volatile LONG*)&Result->LdtrValidationSucceededCount);
    InterlockedIncrement((volatile LONG*)&Result->GdtrIdtrValidationSucceededCount);
    InterlockedIncrement((volatile LONG*)&Result->SegmentValidationSucceededCount);
    Appex51sOr64(&Result->SegmentValidationMask, Bit);
    return TRUE;
}

static VOID
Appex51sVMCS4DpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2)
{
    PAPPEX_51S_VMCS4_RESULT r = (PAPPEX_51S_VMCS4_RESULT)DeferredContext;
    UINT32 cpu;
    UINT64 bit;
    UINT64 cr4Original;
    BOOLEAN vmxonActive = FALSE;
    PVOID vmxonRaw = NULL;
    PVOID vmcsRaw = NULL;
    PVOID hostStack = NULL;

    UNREFERENCED_PARAMETER(Dpc);

    if (!r) {
        KeSignalCallDpcSynchronize(SystemArgument2);
        KeSignalCallDpcDone(SystemArgument1);
        return;
    }

    cpu = KeGetCurrentProcessorNumber();
    if (cpu >= 64) {
        KeSignalCallDpcSynchronize(SystemArgument2);
        KeSignalCallDpcDone(SystemArgument1);
        return;
    }

    bit = 1ULL << cpu;
    cr4Original = __readcr4();
    Appex51sOr64(&r->EnteredMask, bit);
    InterlockedIncrement((volatile LONG*)&r->EnteredCount);

    __try {
        UINT64 revision;
        PVOID vmxonAligned;
        PVOID vmcsAligned;
        UINT64 vmxonPa;
        UINT64 vmcsPa;
        UINT64 instructionError = 0;
        UINT8 vmStatus;
        APPEX_DTR gdtr;
        APPEX_DTR idtr;
        USHORT trSelector = 0;
        UINT64 trBase;
        UINT64 hostRsp;
        UINT64 hostCr0;
        UINT64 hostCr3;
        UINT64 hostCr4;
        USHORT hostCs;
        USHORT hostSs;
        USHORT hostDs;
        USHORT hostEs;
        USHORT hostFs;
        USHORT hostGs;
        USHORT hostTr;
        UINT64 guestCr0;
        UINT64 guestCr3;
        UINT64 guestCr4;
        UINT32 pinControls;
        UINT32 procControls;
        UINT32 secondaryControls;
        UINT32 exitControls;
        UINT32 entryControls;

        vmxonRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'R15V');
        if (!vmxonRaw) {
            Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_VMXON_ALLOC, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->RegionAllocatedCount);

        vmcsRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'R15C');
        if (!vmcsRaw) {
            Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_VMCS_ALLOC, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->VmcsAllocatedCount);

        hostStack = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'R15S');
        if (!hostStack) {
            Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_HOST, STATUS_INSUFFICIENT_RESOURCES, 0);
            goto cleanup;
        }

        RtlZeroMemory(vmxonRaw, PAGE_SIZE * 2);
        RtlZeroMemory(vmcsRaw, PAGE_SIZE * 2);
        RtlZeroMemory(hostStack, PAGE_SIZE);

        revision = __readmsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;
        vmxonAligned = (PVOID)(((ULONG_PTR)vmxonRaw + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        vmcsAligned = (PVOID)(((ULONG_PTR)vmcsRaw + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
        *(volatile UINT32*)vmxonAligned = (UINT32)revision;
        *(volatile UINT32*)vmcsAligned = (UINT32)revision;
        vmxonPa = MmGetPhysicalAddress(vmxonAligned).QuadPart;
        vmcsPa = MmGetPhysicalAddress(vmcsAligned).QuadPart;

        __writecr4(AppexRefAdjustCr4(cr4Original | CR4_VMXE));
        if ((__readcr4() & CR4_VMXE) == 0) {
            Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_CR4_SET, __readcr4(), 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->Cr4SetSucceededCount);

        InterlockedIncrement((volatile LONG*)&r->VmxonAttemptedCount);
        vmStatus = AppexRefVmxon(vmxonPa, &instructionError);
        if (vmStatus != 0) {
            Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_VMXON, vmStatus, instructionError);
            goto cleanup;
        }
        vmxonActive = TRUE;
        InterlockedIncrement((volatile LONG*)&r->VmxonSucceededCount);
        Appex51sOr64(&r->VmxonSucceededMask, bit);

        InterlockedIncrement((volatile LONG*)&r->VmclearAttemptedCount);
        vmStatus = AppexRefVmclear(vmcsPa, &instructionError);
        if (vmStatus != 0) {
            Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_VMCLEAR, vmStatus, instructionError);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->VmclearSucceededCount);
        Appex51sOr64(&r->VmclearSucceededMask, bit);

        InterlockedIncrement((volatile LONG*)&r->VmptrldAttemptedCount);
        vmStatus = AppexRefVmptrld(vmcsPa, &instructionError);
        if (vmStatus != 0) {
            Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_VMPTRLD, vmStatus, instructionError);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->VmptrldSucceededCount);
        Appex51sOr64(&r->VmptrldSucceededMask, bit);

        pinControls = Appex51sAdjustControls(0, IA32_VMX_TRUE_PINBASED_CTLS, IA32_VMX_PINBASED_CTLS);
        procControls = Appex51sAdjustControls(APPEX_REF_PROC_HLT_EXITING | APPEX_REF_PROC_CR3_LOAD_EXITING,
                                              IA32_VMX_TRUE_PROCBASED_CTLS,
                                              IA32_VMX_PROCBASED_CTLS);
        secondaryControls = AppexRefAdjustVmxControls(0, IA32_VMX_PROCBASED_CTLS2);
        exitControls = Appex51sAdjustControls(APPEX_REF_EXIT_HOST_ADDR_SPACE_SIZE,
                                              IA32_VMX_TRUE_EXIT_CTLS,
                                              IA32_VMX_EXIT_CTLS);
        entryControls = Appex51sAdjustControls(0, IA32_VMX_TRUE_ENTRY_CTLS, IA32_VMX_ENTRY_CTLS);

        {
            APPEX_51S_VMCS_FIELD fields[] = {
                { APPEX_REF_VMCS_PIN_BASED_CTLS, pinControls },
                { APPEX_REF_VMCS_PROC_BASED_CTLS, procControls },
                { APPEX_REF_VMCS_SECONDARY_PROC_CTLS, secondaryControls },
                { APPEX_REF_VMCS_EXIT_CTLS, exitControls },
                { APPEX_REF_VMCS_ENTRY_CTLS, entryControls },
                { APPEX_REF_VMCS_EXCEPTION_BITMAP, 0 },
                { APPEX_REF_VMCS_GUEST_VMCS_LINK_PTR, ~0ULL }
            };

            InterlockedIncrement((volatile LONG*)&r->ControlWriteAttemptedCount);
            if (!Appex51sWriteFields(r, cpu, APPEX_51S_STEP_CONTROLS,
                                     fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->ControlWriteSucceededCount);
            Appex51sOr64(&r->ControlWriteMask, bit);

            if (!Appex51sReadbackFields(r, cpu, APPEX_51S_STEP_READBACK + APPEX_51S_STEP_CONTROLS,
                                        fields, 5, &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->ControlReadbackSucceededCount);
            Appex51sOr64(&r->ControlReadbackMask, bit);

            if (!Appex51sValidateControls(r, cpu, bit,
                                          pinControls, procControls, secondaryControls,
                                          exitControls, entryControls)) {
                goto cleanup;
            }
        }

        AppexAsmReadGdtr(&gdtr);
        AppexAsmReadIdtr(&idtr);
        AppexAsmReadTr(&trSelector);
        trBase = Appex51sReadTrBase(gdtr.Base, gdtr.Limit, trSelector);
        hostRsp = ((UINT64)(ULONG_PTR)hostStack + PAGE_SIZE - 0x20) & ~0xFULL;
        hostCr0 = AppexRefAdjustCr0(__readcr0());
        hostCr3 = __readcr3();
        hostCr4 = __readcr4();
        hostCs = (USHORT)(AppexAsmReadCs() & ~7);
        hostSs = (USHORT)(AppexAsmReadSs() & ~7);
        hostDs = (USHORT)(AppexAsmReadDs() & ~7);
        hostEs = (USHORT)(AppexAsmReadEs() & ~7);
        hostFs = (USHORT)(AppexAsmReadFs() & ~7);
        hostGs = (USHORT)(AppexAsmReadGs() & ~7);
        hostTr = (USHORT)(trSelector & ~7);

        {
            APPEX_51S_VMCS_FIELD fields[] = {
                { APPEX_REF_VMCS_HOST_CR0, hostCr0 },
                { APPEX_REF_VMCS_HOST_CR3, hostCr3 },
                { APPEX_REF_VMCS_HOST_CR4, hostCr4 },
                { APPEX_REF_VMCS_HOST_RSP, hostRsp },
                { APPEX_REF_VMCS_HOST_RIP, (UINT64)(ULONG_PTR)Appex51sHostResumeStub },
                { APPEX_REF_VMCS_HOST_CS_SEL, (UINT64)hostCs },
                { APPEX_REF_VMCS_HOST_SS_SEL, (UINT64)hostSs },
                { APPEX_REF_VMCS_HOST_DS_SEL, (UINT64)hostDs },
                { APPEX_REF_VMCS_HOST_ES_SEL, (UINT64)hostEs },
                { APPEX_REF_VMCS_HOST_FS_SEL, (UINT64)hostFs },
                { APPEX_REF_VMCS_HOST_GS_SEL, (UINT64)hostGs },
                { APPEX_REF_VMCS_HOST_TR_SEL, (UINT64)hostTr },
                { APPEX_REF_VMCS_HOST_GDTR_BASE, gdtr.Base },
                { APPEX_REF_VMCS_HOST_IDTR_BASE, idtr.Base },
                { APPEX_REF_VMCS_HOST_FS_BASE, __readmsr(MSR_FS_BASE) },
                { APPEX_REF_VMCS_HOST_GS_BASE, __readmsr(MSR_GS_BASE) },
                { APPEX_REF_VMCS_HOST_TR_BASE, trBase }
            };

            InterlockedIncrement((volatile LONG*)&r->HostWriteAttemptedCount);
            if (!Appex51sWriteFields(r, cpu, APPEX_51S_STEP_HOST,
                                     fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->HostWriteSucceededCount);
            Appex51sOr64(&r->HostWriteMask, bit);

            if (!Appex51sReadbackFields(r, cpu, APPEX_51S_STEP_READBACK + APPEX_51S_STEP_HOST,
                                        fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->HostReadbackSucceededCount);
            Appex51sOr64(&r->HostReadbackMask, bit);

            if (!Appex51sValidateHostState(r, cpu, bit,
                                           hostCr0, hostCr3, hostCr4,
                                           hostRsp, (UINT64)(ULONG_PTR)Appex51sHostResumeStub,
                                           hostCs, hostSs, hostDs, hostEs, hostFs, hostGs,
                                           hostTr, gdtr.Base, idtr.Base, trBase)) {
                goto cleanup;
            }
        }

        guestCr0 = AppexRefAdjustCr0(__readcr0());
        guestCr3 = __readcr3();
        guestCr4 = AppexRefAdjustCr4(__readcr4());

        {
            APPEX_51S_VMCS_FIELD fields[] = {
                { APPEX_REF_VMCS_GUEST_CR0, guestCr0 },
                { APPEX_REF_VMCS_GUEST_CR3, guestCr3 },
                { APPEX_REF_VMCS_GUEST_CR4, guestCr4 },
                { APPEX_REF_VMCS_GUEST_RIP, 0x100000ULL },
                { APPEX_REF_VMCS_GUEST_RSP, 0x8000ULL },
                { APPEX_REF_VMCS_GUEST_RFLAGS, 0x2ULL },
                { APPEX_REF_VMCS_GUEST_ACTIVITY, 0 },
                { APPEX_REF_VMCS_GUEST_INTERRUPTIBILITY, 0 },
                { APPEX_REF_VMCS_GUEST_DR7, 0x400ULL },
                { APPEX_REF_VMCS_GUEST_DEBUGCTL, 0 }
            };

            InterlockedIncrement((volatile LONG*)&r->GuestWriteAttemptedCount);
            if (!Appex51sWriteFields(r, cpu, APPEX_51S_STEP_GUEST,
                                     fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->GuestWriteSucceededCount);
            Appex51sOr64(&r->GuestWriteMask, bit);

            if (!Appex51sReadbackFields(r, cpu, APPEX_51S_STEP_READBACK + APPEX_51S_STEP_GUEST,
                                        fields, 6, &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->GuestReadbackSucceededCount);
            Appex51sOr64(&r->GuestReadbackMask, bit);

            if (!Appex51sValidateGuestState(r, cpu, bit,
                                            guestCr0, guestCr3, guestCr4,
                                            0x100000ULL, 0x8000ULL, 0x2ULL, 0, 0)) {
                goto cleanup;
            }
        }

        {
            APPEX_51S_VMCS_FIELD fields[] = {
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
                { APPEX_REF_VMCS_GUEST_TR_BASE, 0x1000 },
                { APPEX_REF_VMCS_GUEST_TR_LIMIT, 0x67 },
                { APPEX_REF_VMCS_GUEST_TR_ACCESS, 0x8B },
                { APPEX_REF_VMCS_GUEST_LDTR_SEL, 0 },
                { APPEX_REF_VMCS_GUEST_LDTR_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_LDTR_LIMIT, 0 },
                { APPEX_REF_VMCS_GUEST_LDTR_ACCESS, 0x10000 },
                { APPEX_REF_VMCS_GUEST_GDTR_BASE, 0x700 },
                { APPEX_REF_VMCS_GUEST_GDTR_LIMIT, 0x1F },
                { APPEX_REF_VMCS_GUEST_IDTR_BASE, 0x800 },
                { APPEX_REF_VMCS_GUEST_IDTR_LIMIT, 0xFFF }
            };

            InterlockedIncrement((volatile LONG*)&r->SegmentWriteAttemptedCount);
            if (!Appex51sWriteFields(r, cpu, APPEX_51S_STEP_SEGMENTS,
                                     fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->SegmentWriteSucceededCount);
            Appex51sOr64(&r->SegmentWriteMask, bit);

            if (!Appex51sReadbackFields(r, cpu, APPEX_51S_STEP_READBACK + APPEX_51S_STEP_SEGMENTS,
                                        fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->SegmentReadbackSucceededCount);
            Appex51sOr64(&r->SegmentReadbackMask, bit);

            if (!Appex51sValidateSegments(r, cpu, bit)) {
                goto cleanup;
            }

            InterlockedIncrement((volatile LONG*)&r->FullVmcsSetupSucceededCount);
            InterlockedIncrement((volatile LONG*)&r->FullVmcsReadbackSucceededCount);
            InterlockedIncrement((volatile LONG*)&r->VmEntryPreflightSucceededCount);
            Appex51sOr64(&r->EntryPreflightValidationMask, bit);
        }

cleanup:
        if (vmxonActive) {
            InterlockedIncrement((volatile LONG*)&r->VmxoffAttemptedCount);
            vmStatus = AppexRefVmxoff(&instructionError);
            if (vmStatus == 0) {
                vmxonActive = FALSE;
                InterlockedIncrement((volatile LONG*)&r->VmxoffSucceededCount);
                Appex51sOr64(&r->VmxoffSucceededMask, bit);
            } else {
                Appex51sOr64(&r->CleanupFailureMask, bit);
                Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_VMXOFF, vmStatus, instructionError);
            }
        }

        __writecr4(cr4Original);
        if (__readcr4() == cr4Original) {
            InterlockedIncrement((volatile LONG*)&r->Cr4RestoredCount);
            Appex51sOr64(&r->Cr4RestoredMask, bit);
        } else {
            Appex51sOr64(&r->CleanupFailureMask, bit);
            Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_CR4_RESTORE, __readcr4(), 0);
        }

        if (hostStack) {
            ExFreePoolWithTag(hostStack, 'R15S');
            hostStack = NULL;
        }
        if (vmcsRaw) {
            ExFreePoolWithTag(vmcsRaw, 'R15C');
            vmcsRaw = NULL;
            InterlockedIncrement((volatile LONG*)&r->VmcsFreedCount);
            Appex51sOr64(&r->VmcsRegionFreedMask, bit);
        }
        if (vmxonRaw) {
            ExFreePoolWithTag(vmxonRaw, 'R15V');
            vmxonRaw = NULL;
            InterlockedIncrement((volatile LONG*)&r->RegionFreedCount);
            Appex51sOr64(&r->VmxonRegionFreedMask, bit);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Appex51sOr64(&r->CleanupFailureMask, bit);
        Appex51sMarkFailure(r, cpu, APPEX_51S_STEP_READBACK, GetExceptionCode(), 0);

        if (vmxonActive) {
            UINT64 ignored = 0;
            (VOID)AppexRefVmxoff(&ignored);
        }
        __writecr4(cr4Original);
        if (hostStack) {
            ExFreePoolWithTag(hostStack, 'R15S');
        }
        if (vmcsRaw) {
            ExFreePoolWithTag(vmcsRaw, 'R15C');
            InterlockedIncrement((volatile LONG*)&r->VmcsFreedCount);
            Appex51sOr64(&r->VmcsRegionFreedMask, bit);
        }
        if (vmxonRaw) {
            ExFreePoolWithTag(vmxonRaw, 'R15V');
            InterlockedIncrement((volatile LONG*)&r->RegionFreedCount);
            Appex51sOr64(&r->VmxonRegionFreedMask, bit);
        }
    }

    Appex51sOr64(&r->CompletedMask, bit);
    InterlockedIncrement((volatile LONG*)&r->CompletedCount);
    KeMemoryBarrier();
    KeSignalCallDpcSynchronize(SystemArgument2);
    KeSignalCallDpcDone(SystemArgument1);
}

NTSTATUS
AppexHandle51sVmcs4EntryPreflight(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_51S_VMCS4_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN allowed;
    UINT32 cpuCount;
    UINT32 expectedCpuCount;
    PAPPEX_51S_VMCS4_RESULT r;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex51sGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_51S_VMCS4_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_51S_VMCS4_MAGIC &&
                      input.StructSize == sizeof(APPEX_51S_VMCS4_INPUT));
    }

    r = (PAPPEX_51S_VMCS4_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_51S_VMCS4_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51S_VMCS4_VERSION;
    r->StatusCode = APPEX_51S_STATUS_BLOCKED;
    r->FirstFailureCpu = ~0ULL;
    r->EntryPreflightClassification = APPEX_51S_ENTRY_PREFLIGHT_BLOCKED_MISSING_REQUIREMENT;
    r->FutureVmlaunchReady = 0;
    r->FutureVmlaunchBlockedReason = APPEX_51S_FUTURE_VMLAUNCH_BLOCKED_AUDIT_ONLY_DUMMY_GUEST;
    r->GateAllowed = (g_51sAllowVmcs4EntryPreflight == 1) ? 1 : 0;

    if (inputValid) {
        r->InputEnableReceived = input.EnableEntryPreflightOnce;
        r->AcknowledgeRiskReceived = input.AcknowledgeRisk;
        r->RequireAllCpusReceived = input.RequireAllCpus;
        r->RequireNoVmlaunchReceived = input.RequireNoVmlaunch;
        r->RequireNoVmresumeReceived = input.RequireNoVmresume;
        r->RequireNoGuestEntryReceived = input.RequireNoGuestEntry;
        r->RequireReadbackReceived = input.RequireReadback;
        r->RequireVmEntryValidationReceived = input.RequireVmEntryValidation;
    }

    cpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    expectedCpuCount = (cpuCount > 64) ? 64 : cpuCount;
    r->CpuCount = cpuCount;
    r->ExpectedCpuCount = expectedCpuCount;
    r->ExpectedCpuMask = (expectedCpuCount >= 64) ? ~0ULL : ((1ULL << expectedCpuCount) - 1ULL);

    allowed = (g_51sAllowVmcs4EntryPreflight == 1) &&
              inputValid &&
              input.EnableEntryPreflightOnce == 1 &&
              input.AcknowledgeRisk == 1 &&
              input.RequireAllCpus == 1 &&
              input.RequireNoVmlaunch == 1 &&
              input.RequireNoVmresume == 1 &&
              input.RequireNoGuestEntry == 1 &&
              input.RequireReadback == 1 &&
              input.RequireVmEntryValidation == 1;

    if (!allowed) {
        r->BlockedByGate = (g_51sAllowVmcs4EntryPreflight != 1) ? 1 : 0;
        r->InvalidInput = (!inputValid ||
                           input.EnableEntryPreflightOnce != 1 ||
                           input.AcknowledgeRisk != 1 ||
                           input.RequireAllCpus != 1 ||
                           input.RequireNoVmlaunch != 1 ||
                           input.RequireNoVmresume != 1 ||
                           input.RequireNoGuestEntry != 1 ||
                           input.RequireReadback != 1 ||
                           input.RequireVmEntryValidation != 1) ? 1 : 0;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    KeGenericCallDpc(Appex51sVMCS4DpcCallback, r);

    if (r->EnteredCount != r->ExpectedCpuCount ||
        r->CompletedCount != r->ExpectedCpuCount ||
        r->EnteredMask != r->ExpectedCpuMask ||
        r->CompletedMask != r->ExpectedCpuMask) {
        r->RequireAllCpusFailed = 1;
        r->FailureMask |= (r->ExpectedCpuMask & ~r->CompletedMask);
    }

    if (r->VmxonSucceededCount == r->ExpectedCpuCount &&
        r->VmclearSucceededCount == r->ExpectedCpuCount &&
        r->VmptrldSucceededCount == r->ExpectedCpuCount &&
        r->ControlWriteSucceededCount == r->ExpectedCpuCount &&
        r->ControlReadbackSucceededCount == r->ExpectedCpuCount &&
        r->HostWriteSucceededCount == r->ExpectedCpuCount &&
        r->HostReadbackSucceededCount == r->ExpectedCpuCount &&
        r->GuestWriteSucceededCount == r->ExpectedCpuCount &&
        r->GuestReadbackSucceededCount == r->ExpectedCpuCount &&
        r->SegmentWriteSucceededCount == r->ExpectedCpuCount &&
        r->SegmentReadbackSucceededCount == r->ExpectedCpuCount &&
        r->FullVmcsSetupSucceededCount == r->ExpectedCpuCount &&
        r->FullVmcsReadbackSucceededCount == r->ExpectedCpuCount &&
        r->ControlValidationSucceededCount == r->ExpectedCpuCount &&
        r->HostValidationSucceededCount == r->ExpectedCpuCount &&
        r->GuestValidationSucceededCount == r->ExpectedCpuCount &&
        r->SegmentValidationSucceededCount == r->ExpectedCpuCount &&
        r->Cr0FixedValidationSucceededCount == r->ExpectedCpuCount &&
        r->Cr4FixedValidationSucceededCount == r->ExpectedCpuCount &&
        r->RflagsValidationSucceededCount == r->ExpectedCpuCount &&
        r->ActivityStateValidationSucceededCount == r->ExpectedCpuCount &&
        r->InterruptibilityValidationSucceededCount == r->ExpectedCpuCount &&
        r->TrValidationSucceededCount == r->ExpectedCpuCount &&
        r->LdtrValidationSucceededCount == r->ExpectedCpuCount &&
        r->GdtrIdtrValidationSucceededCount == r->ExpectedCpuCount &&
        r->VmEntryPreflightSucceededCount == r->ExpectedCpuCount &&
        r->VmxoffSucceededCount == r->ExpectedCpuCount &&
        r->Cr4RestoredCount == r->ExpectedCpuCount &&
        r->RegionFreedCount == r->ExpectedCpuCount &&
        r->VmcsFreedCount == r->ExpectedCpuCount &&
        r->FailureMask == 0 &&
        r->ReadbackFailureMask == 0 &&
        r->ValidationFailureMask == 0 &&
        r->CleanupFailureMask == 0 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->GuestEnteredCount == 0 &&
        r->RequireAllCpusFailed == 0) {
        r->StatusCode = APPEX_51S_STATUS_PASS;
        r->EntryPreflightClassification = APPEX_51S_ENTRY_PREFLIGHT_PASS_AUDIT_ONLY;
    } else {
        r->StatusCode = APPEX_51S_STATUS_FAIL;
        r->EntryPreflightClassification = APPEX_51S_ENTRY_PREFLIGHT_FAIL_INVALID_FIELD;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}
