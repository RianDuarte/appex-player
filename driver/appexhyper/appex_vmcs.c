#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_vmcs.h"

#define IA32_VMX_BASIC                  0x00000480
#define IA32_VMX_PINBASED_CTLS          0x00000481
#define IA32_VMX_PROCBASED_CTLS         0x00000482
#define IA32_VMX_EXIT_CTLS              0x00000483
#define IA32_VMX_ENTRY_CTLS             0x00000484
#define IA32_VMX_PROCBASED_CTLS2        0x0000048B
#define IA32_VMX_TRUE_PINBASED_CTLS     0x0000048D
#define IA32_VMX_TRUE_PROCBASED_CTLS    0x0000048E
#define IA32_VMX_TRUE_EXIT_CTLS         0x0000048F
#define IA32_VMX_TRUE_ENTRY_CTLS        0x00000490
#define IA32_VMX_CR0_FIXED0             0x00000486
#define IA32_VMX_CR0_FIXED1             0x00000487
#define IA32_VMX_CR4_FIXED0             0x00000488
#define IA32_VMX_CR4_FIXED1             0x00000489
#define IA32_EFER                       0xC0000080
#define IA32_PAT                        0x00000277
#define MSR_FS_BASE                     0xC0000100
#define MSR_GS_BASE                     0xC0000101
#define IA32_SYSENTER_CS                0x00000174
#define IA32_SYSENTER_ESP               0x00000175
#define IA32_SYSENTER_EIP               0x00000176

#define VM_ENTRY_LOAD_DEBUG_CTLS        (1ULL << 2)
#define VM_ENTRY_IA32E_MODE_GUEST       (1ULL << 9)
#define VM_ENTRY_LOAD_IA32_PAT          (1ULL << 14)
#define VM_ENTRY_LOAD_IA32_EFER         (1ULL << 15)
#define GUEST_DR7_SAFE_VALUE            0x400ULL
#define GUEST_DEBUGCTL_SAFE_VALUE       0ULL

static UINT64 AppexVmcsAdjustControl(UINT64 Desired, UINT64 MsrValue)
{
    UINT64 mustBe1 = MsrValue & 0xFFFFFFFFULL;
    UINT64 allowed1 = (MsrValue >> 32) & 0xFFFFFFFFULL;
    return (Desired | mustBe1) & allowed1;
}

static BOOLEAN AppexVmcsIsValidPat(UINT64 pat)
{
    ULONG i;
    for (i = 0; i < 8; ++i) {
        UINT64 entry = (pat >> (i * 8)) & 0xFFULL;
        UINT64 type = entry & 0x7ULL;
        if ((entry & ~0x7ULL) != 0) {
            return FALSE;
        }
        if (!(type == 0 || type == 1 || type == 4 || type == 5 || type == 6 || type == 7)) {
            return FALSE;
        }
    }
    return TRUE;
}

NTSTATUS AppexVmcsBuildControlPlan(PAPPEX_VMCS_BUILD_PLAN Plan)
{
    UINT64 vmxBasic;
    BOOLEAN useTrueMsrs;
    UINT32 pinMsr, procMsr, exitMsr, entryMsr;
    UINT64 exitRaw, entryRaw;
    UINT64 exitAllowed1, entryAllowed1;

    if (!Plan) {
        return STATUS_INVALID_PARAMETER;
    }

    vmxBasic = __readmsr(IA32_VMX_BASIC);
    useTrueMsrs = ((vmxBasic >> 55) & 1ULL) ? TRUE : FALSE;

    pinMsr = useTrueMsrs ? IA32_VMX_TRUE_PINBASED_CTLS : IA32_VMX_PINBASED_CTLS;
    procMsr = useTrueMsrs ? IA32_VMX_TRUE_PROCBASED_CTLS : IA32_VMX_PROCBASED_CTLS;
    exitMsr = useTrueMsrs ? IA32_VMX_TRUE_EXIT_CTLS : IA32_VMX_EXIT_CTLS;
    entryMsr = useTrueMsrs ? IA32_VMX_TRUE_ENTRY_CTLS : IA32_VMX_ENTRY_CTLS;

    Plan->PinBasedControls = AppexVmcsAdjustControl(
        0x00000001ULL | 0x00000008ULL,
        __readmsr(pinMsr));

    Plan->PrimaryProcessorControls = AppexVmcsAdjustControl(
        (1ULL << 6) | 0x00000080ULL,
        __readmsr(procMsr));

    Plan->SecondaryProcessorControls = AppexVmcsAdjustControl(
        0,
        __readmsr(IA32_VMX_PROCBASED_CTLS2));

    Plan->VmExitControls = AppexVmcsAdjustControl(
        1ULL << 9,
        __readmsr(exitMsr));

    Plan->VmEntryControls = AppexVmcsAdjustControl(
        1ULL << 9,
        __readmsr(entryMsr));

    exitRaw = __readmsr(exitMsr);
    entryRaw = __readmsr(entryMsr);
    exitAllowed1 = (exitRaw >> 32) & 0xFFFFFFFFULL;
    entryAllowed1 = (entryRaw >> 32) & 0xFFFFFFFFULL;

    if (entryAllowed1 & (1ULL << 15)) {
        Plan->VmEntryControls = AppexVmcsAdjustControl(
            Plan->VmEntryControls | (1ULL << 15), entryRaw);
    }
    if (exitAllowed1 & (1ULL << 21)) {
        Plan->VmExitControls = AppexVmcsAdjustControl(
            Plan->VmExitControls | (1ULL << 21), exitRaw);
    }

    Plan->ExceptionBitmap =
        (1ULL << 0)  | (1ULL << 1)  | (1ULL << 3)  | (1ULL << 4)  |
        (1ULL << 5)  | (1ULL << 6)  | (1ULL << 8)  | (1ULL << 10) |
        (1ULL << 11) | (1ULL << 12) | (1ULL << 13) | (1ULL << 14) |
        (1ULL << 17) | (1ULL << 18);

    return STATUS_SUCCESS;
}

NTSTATUS AppexVmcsBuildHostStatePlan(APPEX_DEVICE_EXTENSION* DevExt,
                                     PAPPEX_VMCS_BUILD_PLAN Plan)
{
    APPEX_DTR gdtr, idtr;
    USHORT trSelector, ldtrSelector;
    UINT64 trBase = 0;
    UINT64 gdtrBase, idtrBase;
    UINT32 gdtrLimit, idtrLimit;
    UINT64 hostRsp = 0;
    ULONG i;

    if (!DevExt || !Plan) {
        return STATUS_INVALID_PARAMETER;
    }

    Plan->HostCr0 = __readcr0();
    Plan->HostCr3 = __readcr3();
    Plan->HostCr4 = __readcr4();

    AppexAsmReadGdtr(&gdtr);
    AppexAsmReadIdtr(&idtr);
    gdtrBase = gdtr.Base;
    gdtrLimit = gdtr.Limit;
    idtrBase = idtr.Base;
    idtrLimit = idtr.Limit;

    AppexAsmReadTr(&trSelector);
    AppexAsmReadLdtr(&ldtrSelector);

    {
        UINT64 descOffset = trSelector & ~0x7ULL;
        if (trSelector != 0 && descOffset + 15 <= gdtrLimit) {
            __try {
                PUCHAR entry = (PUCHAR)(gdtrBase + descOffset);
                trBase = (UINT64)entry[2] | ((UINT64)entry[3] << 8) |
                         ((UINT64)entry[4] << 16) | ((UINT64)entry[7] << 24);
                trBase |= ((UINT64)*(UINT32*)(entry + 8) << 32);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                trBase = 0;
            }
        }
    }

    Plan->HostCsSelector = AppexAsmReadCs();
    Plan->HostSsSelector = AppexAsmReadSs();
    {
        USHORT ds = AppexAsmReadDs();
        USHORT es = AppexAsmReadEs();
        USHORT fs = AppexAsmReadFs();
        USHORT gs = AppexAsmReadGs();
        Plan->HostDsSelector = ((ds & 0x7) == 0) ? ds : 0;
        Plan->HostEsSelector = ((es & 0x7) == 0) ? es : 0;
        Plan->HostFsSelector = ((fs & 0x7) == 0) ? fs : 0;
        Plan->HostGsSelector = ((gs & 0x7) == 0) ? gs : 0;
    }
    Plan->HostTrSelector = trSelector;

    Plan->HostFsBase = __readmsr(MSR_FS_BASE);
    Plan->HostGsBase = __readmsr(MSR_GS_BASE);
    Plan->HostTrBase = trBase;
    Plan->HostGdtrBase = gdtrBase;
    Plan->HostIdtrBase = idtrBase;
    Plan->HostEfer = __readmsr(IA32_EFER);

    for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].HostStackAllocation) {
            PVOID stack = DevExt->VmxState[i].HostStackAllocation;
            hostRsp = ((UINT64)stack + (PAGE_SIZE * 16)) & ~(UINT64)0xF;
            break;
        }
    }
    Plan->HostRsp = hostRsp;
    Plan->HostRip = (UINT64)AppexVmexitStubAsm;

    return STATUS_SUCCESS;
}

NTSTATUS AppexVmcsBuildGuestStatePlan(APPEX_DEVICE_EXTENSION* DevExt,
                                       PAPPEX_VMCS_BUILD_PLAN Plan)
{
    UINT64 guestRip = 0, guestRsp = 0;
    PHYSICAL_ADDRESS codePa;
    ULONG i;

    if (!DevExt || !Plan) {
        return STATUS_INVALID_PARAMETER;
    }

    Plan->GuestCr0 = Plan->HostCr0;
    Plan->GuestCr3 = Plan->HostCr3;
    Plan->GuestCr4 = Plan->HostCr4;
    Plan->GuestEfer = Plan->HostEfer;
    Plan->GuestRflags = 0x2;
    Plan->GuestDr7 = GUEST_DR7_SAFE_VALUE;
    Plan->GuestIa32Debugctl = GUEST_DEBUGCTL_SAFE_VALUE;
    Plan->GuestIa32Pat = __readmsr(IA32_PAT);

    for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].GuestCodeAllocation && guestRip == 0) {
            guestRip = (UINT64)DevExt->VmxState[i].GuestCodeAllocation;
        }
        if (DevExt->VmxState[i].GuestStackAllocation && guestRsp == 0) {
            guestRsp = ((UINT64)DevExt->VmxState[i].GuestStackAllocation +
                        (PAGE_SIZE * 2)) & ~(UINT64)0xF;
        }
    }

    if (guestRip == 0) {
        guestRip = (UINT64)AppexGuestCpuidCodeAsm;
    }

    Plan->GuestRip = guestRip;
    Plan->GuestRsp = guestRsp;

    codePa = MmGetPhysicalAddress((PVOID)guestRip);
    Plan->GuestCodePa = (UINT64)codePa.QuadPart;
    Plan->GuestCodeBytes = 0;
    if (guestRip != 0) {
        __try {
            for (ULONG j = 0; j < 8; j++) {
                Plan->GuestCodeBytes |=
                    ((UINT64)*((volatile UCHAR*)guestRip + j)) << (j * 8);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            Plan->GuestCodeBytes = 0;
        }
    }

    return STATUS_SUCCESS;
}

NTSTATUS AppexVmcsValidatePlan(PAPPEX_VMCS_BUILD_PLAN Plan)
{
    if (!Plan) {
        return STATUS_INVALID_PARAMETER;
    }

    Plan->ValidationMask = 0;
    Plan->FailureMask = 0;

    Plan->FixedCr0Must1 = __readmsr(IA32_VMX_CR0_FIXED0);
    Plan->FixedCr0Allowed1 = __readmsr(IA32_VMX_CR0_FIXED1);
    Plan->FixedCr4Must1 = __readmsr(IA32_VMX_CR4_FIXED0);
    Plan->FixedCr4Allowed1 = __readmsr(IA32_VMX_CR4_FIXED1);

    {
        BOOLEAN hostCrOk =
            (Plan->HostCr0 != 0) &&
            ((Plan->HostCr0 & Plan->FixedCr0Must1) == Plan->FixedCr0Must1) &&
            ((Plan->HostCr0 & ~Plan->FixedCr0Allowed1) == 0) &&
            (Plan->HostCr3 != 0) &&
            (Plan->HostCr4 != 0) &&
            ((Plan->HostCr4 & Plan->FixedCr4Must1) == Plan->FixedCr4Must1) &&
            ((Plan->HostCr4 & ~Plan->FixedCr4Allowed1) == 0);
        if (hostCrOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_CR;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_CR;
        }
    }

    {
        BOOLEAN hostSelectorsOk =
            (Plan->HostCsSelector != 0) &&
            (Plan->HostSsSelector != 0) &&
            (Plan->HostTrSelector != 0) &&
            ((Plan->HostCsSelector & 0x7) == 0) &&
            ((Plan->HostSsSelector & 0x7) == 0) &&
            ((Plan->HostTrSelector & 0x7) == 0) &&
            ((Plan->HostDsSelector & 0x7) == 0) &&
            ((Plan->HostEsSelector & 0x7) == 0) &&
            ((Plan->HostFsSelector & 0x7) == 0) &&
            ((Plan->HostGsSelector & 0x7) == 0);
        if (hostSelectorsOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_SELECTORS;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_SELECTORS;
        }
    }

    {
        BOOLEAN hostBasesOk =
            (Plan->HostGdtrBase != 0) &&
            (Plan->HostIdtrBase != 0) &&
            (Plan->HostTrBase != 0) &&
            ((Plan->HostGdtrBase >> 48) == 0 || (Plan->HostGdtrBase >> 48) == 0xFFFF) &&
            ((Plan->HostIdtrBase >> 48) == 0 || (Plan->HostIdtrBase >> 48) == 0xFFFF);
        if (hostBasesOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_BASES;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_BASES;
        }
    }

    {
        UINT64 hostEfer = Plan->HostEfer;
        BOOLEAN hostEferOk = (hostEfer != 0) &&
            ((hostEfer & ((1ULL << 0) | (1ULL << 8) | (1ULL << 10))) != 0) &&
            ((hostEfer & (1ULL << 11)) == 0);
        if (hostEferOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_EFER;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_EFER;
        }
    }

    {
        BOOLEAN hostRspRipOk =
            (Plan->HostRsp != 0) &&
            (Plan->HostRip != 0) &&
            ((Plan->HostRsp & 0xFULL) == 0) &&
            ((Plan->HostRsp >> 48) == 0 || (Plan->HostRsp >> 48) == 0xFFFF) &&
            ((Plan->HostRip >> 48) == 0 || (Plan->HostRip >> 48) == 0xFFFF);
        if (hostRspRipOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_RSP_RIP;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_HOST_RSP_RIP;
        }
    }

    {
        BOOLEAN guestCrOk =
            (Plan->GuestCr0 != 0) &&
            ((Plan->GuestCr0 & Plan->FixedCr0Must1) == Plan->FixedCr0Must1) &&
            ((Plan->GuestCr0 & ~Plan->FixedCr0Allowed1) == 0) &&
            (Plan->GuestCr3 != 0) &&
            (Plan->GuestCr4 != 0) &&
            ((Plan->GuestCr4 & Plan->FixedCr4Must1) == Plan->FixedCr4Must1) &&
            ((Plan->GuestCr4 & ~Plan->FixedCr4Allowed1) == 0);
        if (guestCrOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_GUEST_CR;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_GUEST_CR;
        }
    }

    {
        BOOLEAN guestRipRspOk =
            (Plan->GuestRip != 0) &&
            (Plan->GuestRsp != 0) &&
            ((Plan->GuestRsp & 0xFULL) == 0) &&
            ((Plan->GuestRflags & 0x2ULL) != 0);
        if (guestRipRspOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_GUEST_RIP_RSP;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_GUEST_RIP_RSP;
        }
    }

    {
        UINT64 guestEfer = Plan->GuestEfer;
        BOOLEAN guestEferOk = (guestEfer != 0) &&
            ((guestEfer & ((1ULL << 0) | (1ULL << 8) | (1ULL << 10))) != 0) &&
            ((guestEfer & (1ULL << 11)) == 0);
        if (guestEferOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_GUEST_EFER;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_GUEST_EFER;
        }
    }

    {
        BOOLEAN guestCodeOk =
            (Plan->GuestRip != 0) &&
            (Plan->GuestCodePa != 0) &&
            (Plan->GuestCodeBytes != 0);
        if (guestCodeOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_GUEST_CODE;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_GUEST_CODE;
        }
    }

    {
        UINT64 entryIa32e = (Plan->VmEntryControls & (1ULL << 9)) != 0;
        UINT64 exitHostAddr = (Plan->VmExitControls & (1ULL << 9)) != 0;
        BOOLEAN controlsOk = entryIa32e && exitHostAddr;
        if ((Plan->VmEntryControls & VM_ENTRY_LOAD_DEBUG_CTLS) != 0) {
            controlsOk = controlsOk &&
                (Plan->GuestDr7 == GUEST_DR7_SAFE_VALUE) &&
                (Plan->GuestIa32Debugctl == GUEST_DEBUGCTL_SAFE_VALUE);
        }
        if ((Plan->VmEntryControls & VM_ENTRY_LOAD_IA32_PAT) != 0) {
            controlsOk = controlsOk && AppexVmcsIsValidPat(Plan->GuestIa32Pat);
        }
        if ((Plan->VmEntryControls & VM_ENTRY_LOAD_IA32_EFER) != 0) {
            controlsOk = controlsOk &&
                ((Plan->GuestEfer & ((1ULL << 8) | (1ULL << 10))) == ((1ULL << 8) | (1ULL << 10)));
        }
        if ((Plan->VmEntryControls & VM_ENTRY_IA32E_MODE_GUEST) != 0) {
            controlsOk = controlsOk &&
                ((Plan->GuestCr0 & ((1ULL << 0) | (1ULL << 31))) == ((1ULL << 0) | (1ULL << 31))) &&
                ((Plan->GuestCr4 & (1ULL << 5)) != 0);
        }
        if (controlsOk) {
            Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_CONTROLS;
        } else {
            Plan->FailureMask |= APPEX_VMCS_PLAN_VALIDATION_CONTROLS;
        }
    }

    Plan->HostStatePass =
        ((Plan->FailureMask & (APPEX_VMCS_PLAN_VALIDATION_HOST_CR |
                               APPEX_VMCS_PLAN_VALIDATION_HOST_SELECTORS |
                               APPEX_VMCS_PLAN_VALIDATION_HOST_BASES |
                               APPEX_VMCS_PLAN_VALIDATION_HOST_EFER |
                               APPEX_VMCS_PLAN_VALIDATION_HOST_RSP_RIP)) == 0) ? 1U : 0U;

    Plan->GuestStatePass =
        ((Plan->FailureMask & (APPEX_VMCS_PLAN_VALIDATION_GUEST_CR |
                               APPEX_VMCS_PLAN_VALIDATION_GUEST_RIP_RSP |
                               APPEX_VMCS_PLAN_VALIDATION_GUEST_EFER |
                               APPEX_VMCS_PLAN_VALIDATION_GUEST_CODE)) == 0) ? 1U : 0U;

    Plan->ControlsPass =
        ((Plan->FailureMask & APPEX_VMCS_PLAN_VALIDATION_CONTROLS) == 0) ? 1U : 0U;

    Plan->GuestCodeExecutablePass = Plan->GuestCodePa != 0 ? 1U : 0U;

    Plan->NoLaunchExecuted = 1;

    Plan->ValidationMask |= APPEX_VMCS_PLAN_VALIDATION_NO_LAUNCH;
    Plan->AvailableProcessorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);

    return STATUS_SUCCESS;
}

NTSTATUS AppexVmcsQueryPlanNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_VMCS_PLAN_QUERY Query)
{
    NTSTATUS status;

    if (!DevExt || !Query) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Query, sizeof(*Query));
    Query->DriverStatus = STATUS_SUCCESS;

    __try {
        status = AppexVmcsBuildControlPlan(&Query->Plan);
        if (!NT_SUCCESS(status)) {
            Query->DriverStatus = status;
            return STATUS_SUCCESS;
        }

        status = AppexVmcsBuildHostStatePlan(DevExt, &Query->Plan);
        if (!NT_SUCCESS(status)) {
            Query->DriverStatus = status;
            return STATUS_SUCCESS;
        }

        status = AppexVmcsBuildGuestStatePlan(DevExt, &Query->Plan);
        if (!NT_SUCCESS(status)) {
            Query->DriverStatus = status;
            return STATUS_SUCCESS;
        }

        status = AppexVmcsValidatePlan(&Query->Plan);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Query->DriverStatus = STATUS_UNSUCCESSFUL;
        Query->VmInstructionError = (UINT32)GetExceptionCode();
    }

    return STATUS_SUCCESS;
}
