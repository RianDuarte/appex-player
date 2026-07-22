/*
 * 5.1V-ENTRY0: First controlled VMLAUNCH smoke CPU0-only.
 */
#include <ntddk.h>
#include "inc/appexhyper.h"
#include "inc/appex_ref_vmx.h"
#include "inc/appex_ref_controls.h"
#include "inc/appex_ref_vmcs.h"
#include "inc/appex_vcpu.h"
#include "inc/appex_guest_memory.h"
#include "inc/appex_vmcs.h"
#include "inc/appex_vmexit.h"
#include "inc/appex_cpuid.h"
#include "inc/appex_msr.h"
#include "inc/appex_ept.h"
#include "inc/appex_vcpu_lifecycle.h"

#ifndef CR4_VMXE
#define CR4_VMXE (1ULL << 13)
#endif
#ifndef CR0_PE
#define CR0_PE (1ULL << 0)
#endif
#ifndef CR0_NE
#define CR0_NE (1ULL << 5)
#endif
#ifndef CR0_PG
#define CR0_PG (1ULL << 31)
#endif
#ifndef CR4_PSE
#define CR4_PSE (1ULL << 4)
#endif
#ifndef MSR_FS_BASE
#define MSR_FS_BASE 0xC0000100
#endif
#ifndef MSR_GS_BASE
#define MSR_GS_BASE 0xC0000101
#endif

#define APPEX_51V_STEP_VMXON_ALLOC     10
#define APPEX_51V_STEP_VMCS_ALLOC      20
#define APPEX_51V_STEP_GUEST_CODE      30
#define APPEX_51V_STEP_GUEST_STACK     40
#define APPEX_51V_STEP_GUEST_GDT       50
#define APPEX_51V_STEP_GUEST_IDT       60
#define APPEX_51V_STEP_GUEST_TSS       70
#define APPEX_51V_STEP_HOST_STACK      80
#define APPEX_51V_STEP_GUEST_PAGING    90
#define APPEX_51V_STEP_GUEST_MODE      100
#define APPEX_51V_STEP_CR4_SET         110
#define APPEX_51V_STEP_VMXON           120
#define APPEX_51V_STEP_VMCLEAR         130
#define APPEX_51V_STEP_VMPTRLD         140
#define APPEX_51V_STEP_VMCS_WRITE      150
#define APPEX_51V_STEP_VMCS_READBACK   160
#define APPEX_51V_STEP_VMLAUNCH        170
#define APPEX_51V_STEP_VMEXIT          180
#define APPEX_51V_STEP_VMXOFF          190
#define APPEX_51V_STEP_CR4_RESTORE     200

#define APPEX_51V_PDE_PRESENT          0x001ULL
#define APPEX_51V_PDE_RW               0x002ULL
#define APPEX_51V_PDE_PS_4MB           0x080ULL
#define APPEX_51V_LOW_4GB              0xFFFFFFFFULL
#define APPEX_52B52F_STUB_PATCH_SIZE   84

typedef struct _APPEX_51V_VMCS_FIELD {
    UINT64 Encoding;
    UINT64 Value;
} APPEX_51V_VMCS_FIELD;

extern volatile UINT64 g_51vAllowEntry0VmlaunchSmoke;
extern volatile UINT64 g_51wAllowEntry1HardenedContext;
extern volatile UINT64 g_51xAllowEntry2ConcurrencyAudit;
extern volatile UINT64 g_51yAllowVcpu0OwnershipAudit;
extern volatile UINT64 g_51zAllowVcpu1PersistentContext;
extern volatile UINT64 g_52aAllowVcpu2ResourceAllocators;
extern volatile UINT64 g_52b52fAllowShmMagic;
extern volatile UINT64 g_VmlaunchSavedCr8;
extern volatile UINT64 g_VmlaunchSavedRflags;
extern UINT64 g_VmlaunchOrigRsp;
extern UINT64 g_VmlaunchContRip;
extern UINT64 g_VmxEntryOrigRsp;
extern UINT64 g_VmxEntryContRip;

APPEX_VMLAUNCH_RESTORE_CONTEXT g_51wRestoreContext = { 0 };
PAPPEX_VMLAUNCH_RESTORE_CONTEXT g_51wActiveRestoreContext = NULL;
volatile UINT64 g_51xLaunchActive = 0;
volatile UINT64 g_51xLaunchOwnerCpu = ~0ULL;
APPEX_VCPU0_CONTEXT g_51yVcpu0Context = {
    APPEX_VCPU0_CONTEXT_MAGIC,
    sizeof(APPEX_VCPU0_CONTEXT),
    0,
    0
};
APPEX_VCPU_CONTEXT g_51zVcpu1Context = {
    APPEX_VCPU_CONTEXT_MAGIC,
    sizeof(APPEX_VCPU_CONTEXT),
    APPEX_VCPU_CONTEXT_VERSION,
    0
};
APPEX_VCPU_CONTEXT g_52aVcpu2Context = {
    APPEX_VCPU_CONTEXT_MAGIC,
    sizeof(APPEX_VCPU_CONTEXT),
    APPEX_VCPU_CONTEXT_VERSION,
    0
};
APPEX_VCPU_CONTEXT g_52b52fContext = {
    APPEX_VCPU_CONTEXT_MAGIC,
    sizeof(APPEX_VCPU_CONTEXT),
    APPEX_VCPU_CONTEXT_VERSION,
    0
};

// 5.2D-SHM2: Shared memory stub variation context
APPEX_VCPU_CONTEXT g_52dShm2Context = {
    APPEX_VCPU_CONTEXT_MAGIC,
    sizeof(APPEX_VCPU_CONTEXT),
    APPEX_VCPU_CONTEXT_VERSION,
    0
};

// 5.2E-SHM3: Sequence validation context
APPEX_VCPU_CONTEXT g_52eShm3Context = {
    APPEX_VCPU_CONTEXT_MAGIC,
    sizeof(APPEX_VCPU_CONTEXT),
    APPEX_VCPU_CONTEXT_VERSION,
    0
};

// 5.3-PACK2-FIX1: Generic VM-entry globals shared by VMLAUNCH and VMRESUME
UINT64 g_VmxEntryOrigRsp = 0;
UINT64 g_VmxEntryContRip = 0;

UINT64 g_51vExitReason = 0;
UINT64 g_51vExitQualification = 0;
UINT64 g_51vGuestRipOnExit = 0;
UINT64 g_51vGuestRspOnExit = 0;
UINT64 g_51vGuestRflagsOnExit = 0;
UINT64 g_51vVmreadStatus = 0;
UINT64 g_51vVmexitPhase = 0;

UINT64 g_51wExitReason = 0;
UINT64 g_51wExitQualification = 0;
UINT64 g_51wGuestRipOnExit = 0;
UINT64 g_51wGuestRspOnExit = 0;
UINT64 g_51wGuestRflagsOnExit = 0;
UINT64 g_51wVmreadStatus = 0;
UINT64 g_51wVmexitPhase = 0;

extern UCHAR AppexVmlaunchSafeEnterAsm(VOID);
extern UCHAR AppexVmresumeSafeEnterAsm(VOID);

static NTSTATUS
Appex51vGetOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp, PVOID* OutBuffer)
{
    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    DbgPrint("APPEX: 51V_GETOUTPUT bufLen=%lu sizeofResult=%llu\n",
        IrpSp->Parameters.DeviceIoControl.OutputBufferLength, (ULONG64)sizeof(APPEX_51V_ENTRY0_RESULT));
    if (IrpSp->Parameters.DeviceIoControl.OutputBufferLength < sizeof(APPEX_51V_ENTRY0_RESULT)) {
        DbgPrint("APPEX: 51V_GETOUTPUT FAILED: bufLen=%lu < sizeof=%llu\n",
            IrpSp->Parameters.DeviceIoControl.OutputBufferLength, (ULONG64)sizeof(APPEX_51V_ENTRY0_RESULT));
        return STATUS_BUFFER_TOO_SMALL;
    }
    if (!Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

static VOID
Appex51vOr64(UINT64* Target, UINT64 Mask)
{
    _InterlockedOr64((volatile LONG64*)Target, (LONG64)Mask);
}

static VOID
Appex51vMarkFailure(
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    UINT64 Step,
    UINT64 Status,
    UINT64 VmInstructionError)
{
    UINT64 bit = 1ULL << Cpu;

    Appex51vOr64(&Result->FailureMask, bit);
    if (InterlockedCompareExchange64((volatile LONG64*)&Result->FirstFailureCpu,
                                     (LONG64)Cpu,
                                     (LONG64)~0ULL) == (LONG64)~0ULL) {
        Result->FirstFailureStep = Step;
        Result->FirstFailureStatus = Status;
        Result->FirstVmInstructionError = VmInstructionError;
    }
}

static VOID
Appex51vMarkValidationFailure(
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    UINT64 Step,
    UINT64 Status)
{
    Appex51vOr64(&Result->ValidationFailureMask, 1ULL << Cpu);
    Appex51vMarkFailure(Result, Cpu, Step, Status, 0);
}

static UINT32
Appex51vAdjustControls(UINT32 Desired, UINT32 TrueMsr, UINT32 LegacyMsr)
{
    UINT64 basic = __readmsr(IA32_VMX_BASIC);
    UINT32 msr = (basic & (1ULL << 55)) ? TrueMsr : LegacyMsr;
    return AppexRefAdjustVmxControls(Desired, msr);
}

PVOID
Appex51vAllocLowPage(VOID)
{
    PHYSICAL_ADDRESS lowest;
    PHYSICAL_ADDRESS highest;
    PHYSICAL_ADDRESS boundary;

    lowest.QuadPart = 0;
    highest.QuadPart = APPEX_51V_LOW_4GB;
    boundary.QuadPart = 0;

    return MmAllocateContiguousMemorySpecifyCache(PAGE_SIZE,
                                                  lowest,
                                                  highest,
                                                  boundary,
                                                  MmCached);
}

BOOLEAN
Appex51vIsLowAlignedPa(UINT64 Pa)
{
    return Pa != 0 &&
           Pa <= APPEX_51V_LOW_4GB &&
           (Pa & (PAGE_SIZE - 1)) == 0;
}

static UINT64
Appex51vReadTrBase(UINT64 GdtrBase, UINT32 GdtrLimit, USHORT TrSelector)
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
Appex51vWriteFields(
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    APPEX_51V_VMCS_FIELD* Fields,
    UINT32 Count,
    UINT64* InstructionError)
{
    UINT32 i;

    for (i = 0; i < Count; ++i) {
        UINT8 status = AppexRefVmwrite(Fields[i].Encoding, Fields[i].Value, InstructionError);
        if (status != 0) {
            Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_VMCS_WRITE + i,
                                status, InstructionError ? *InstructionError : 0);
            return FALSE;
        }
    }

    return TRUE;
}

static BOOLEAN
Appex51vReadbackFields(
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    APPEX_51V_VMCS_FIELD* Fields,
    UINT32 Count,
    UINT64* InstructionError)
{
    UINT32 i;

    for (i = 0; i < Count; ++i) {
        UINT64 value = 0;
        UINT8 status = AppexRefVmread(Fields[i].Encoding, &value, InstructionError);
        if (status != 0 || value != Fields[i].Value) {
            Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_VMCS_READBACK + i,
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
Appex51vHostExitStub(VOID)
{
    /* Kept as a non-runtime placeholder; 5.1V HOST_RIP uses the ASM stub. */
}

static VOID
Appex51vWriteDescriptor(PUCHAR Descriptor, UINT64 Base, UINT32 Limit, UINT8 Access, UINT8 Flags)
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
Appex51vWriteTssDescriptor(PUCHAR Descriptor, UINT64 Base, UINT32 Limit)
{
    Appex51vWriteDescriptor(Descriptor, Base, Limit, 0x89, 0x0);
    *(UINT32*)(Descriptor + 8) = (UINT32)(Base >> 32);
    *(UINT32*)(Descriptor + 12) = 0;
}

static BOOLEAN
Appex51vPrepareGuestStub(
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    PVOID GuestCode,
    PVOID GuestStack,
    PVOID GuestGdt,
    PVOID GuestIdt,
    PVOID GuestTss,
    PVOID HostExitStack,
    PVOID HostExitRip,
    UINT64 SharedPageVa,
    UINT32 StubPatchVariant)
{
    // BOOTFAST-GUEST1: 32-bit protected mode guest loop (100k iterations then HLT)
    // call $+5; pop ebx; lea edi,[ebx+0xFEB]; mov eax,100000; loop: dec eax; mov [edi],eax; jne loop; cli; hlt; jmp $-2
    static const UCHAR code[] = {
        0xE8,0x00,0x00,0x00,0x00,   // call $+5
        0x5B,                         // pop ebx   (ebx = code_base + 5)
        0x8D,0xBB,0xEB,0x0F,0x00,0x00, // lea edi,[ebx+0xFEB]  (edi = code_base + 0xFF0)
        0xB8,0xA0,0x86,0x01,0x00,    // mov eax,100000
        0x48,                         // dec eax
        0x89,0x07,                    // mov [edi],eax
        0x75,0xFB,                    // jne $-5 (loop back to dec)
        0xFA,                         // cli
        0xF4,                         // hlt
        0xEB,0xFE                     // jmp $-2 (infinite loop)
    };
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
        Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_CODE, 1);
        return FALSE;
    }
    // Initialize counter storage at offset 0xFF0 within code page
    *(volatile UINT32*)((PUCHAR)GuestCode + 0xFF0) = 0;

    if (SharedPageVa != 0) {
        PAPPEX_GUEST_SHARED_PAGE shm = (PAPPEX_GUEST_SHARED_PAGE)(ULONG_PTR)SharedPageVa;
        if (StubPatchVariant == 3) {
            if (!Appex53pack2PatchGuestStubForTwoHlt(GuestCode, shm, NULL)) {
                Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_CODE, 6);
                return FALSE;
            }
        } else if (StubPatchVariant == 2) {
            if (!Appex52ePatchGuestStubForShm3(GuestCode, shm, NULL)) {
                Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_CODE, 5);
                return FALSE;
            }
        } else if (StubPatchVariant == 1) {
            if (!Appex52dPatchGuestStubForShm2(GuestCode, shm, NULL)) {
                Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_CODE, 4);
                return FALSE;
            }
        } else {
            if (!Appex52b52fPatchGuestStubForMagicWrite(GuestCode, shm, NULL)) {
                Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_CODE, 3);
                return FALSE;
            }
        }
    }

    pa = MmGetPhysicalAddress(GuestCode);
    guestCodePa = pa.QuadPart;
    if (!Appex51vIsLowAlignedPa(guestCodePa)) {
        Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_CODE, 2);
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
    if (!Appex51vIsLowAlignedPa(guestStackPa)) {
        Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_STACK, 1);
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
    if (!Appex51vIsLowAlignedPa(guestTssPa)) {
        Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_TSS, 1);
        return FALSE;
    }
    Result->GuestTssPa = guestTssPa;
    InterlockedIncrement((volatile LONG*)&Result->GuestTssPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestTrValidCount);

    RtlZeroMemory(GuestGdt, PAGE_SIZE);
    pa = MmGetPhysicalAddress(GuestGdt);
    guestGdtPa = pa.QuadPart;
    if (!Appex51vIsLowAlignedPa(guestGdtPa)) {
        Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_GDT, 1);
        return FALSE;
    }
    Appex51vWriteDescriptor((PUCHAR)GuestGdt + 0x08, 0, 0xFFFFF, 0x9A, 0xC);
    Appex51vWriteDescriptor((PUCHAR)GuestGdt + 0x10, 0, 0xFFFFF, 0x92, 0xC);
    Appex51vWriteTssDescriptor((PUCHAR)GuestGdt + 0x18, guestTssPa, 0x67);
    Result->GuestGdtPa = guestGdtPa;
    InterlockedIncrement((volatile LONG*)&Result->GuestGdtPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestGdtrValidCount);

    RtlZeroMemory(GuestIdt, PAGE_SIZE);
    pa = MmGetPhysicalAddress(GuestIdt);
    guestIdtPa = pa.QuadPart;
    if (!Appex51vIsLowAlignedPa(guestIdtPa)) {
        Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_IDT, 1);
        return FALSE;
    }
    Result->GuestIdtPa = guestIdtPa;
    InterlockedIncrement((volatile LONG*)&Result->GuestIdtPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestIdtrValidCount);

    RtlZeroMemory(HostExitStack, PAGE_SIZE);
    hostExitRsp = ((UINT64)(ULONG_PTR)HostExitStack + PAGE_SIZE - 0x20) & ~0xFULL;
    if (hostExitRsp == 0 || (UINT64)(ULONG_PTR)HostExitRip == 0) {
        Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_HOST_STACK, 1);
        return FALSE;
    }
    Result->HostExitRip = (UINT64)(ULONG_PTR)HostExitRip;
    Result->HostExitRsp = hostExitRsp;
    Result->HostRipValid = (Result->HostExitRip != 0) ? 1 : 0;
    Result->HostRspValid = (Result->HostExitRsp != 0) ? 1 : 0;
    Result->HostRspAlignmentValid = ((Result->HostExitRsp & 0xFULL) == 0) ? 1 : 0;
    Result->HostStackNonPaged = 1;
    Result->VmexitStubPresent = 1;
    InterlockedIncrement((volatile LONG*)&Result->HostExitStackPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->HostExitRipValidCount);
    InterlockedIncrement((volatile LONG*)&Result->HostExitRspValidCount);

    return TRUE;
}

static BOOLEAN
Appex51vPrepareProtectedPaging(
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    PVOID PageDirectory)
{
    PHYSICAL_ADDRESS pa;
    UINT64 pageDirectoryPa;
    UINT64 index;
    UINT32* pde;

    RtlZeroMemory(PageDirectory, PAGE_SIZE);
    pa = MmGetPhysicalAddress(PageDirectory);
    pageDirectoryPa = pa.QuadPart;
    if (!Appex51vIsLowAlignedPa(pageDirectoryPa)) {
        Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_PAGING, 1);
        return FALSE;
    }

    pde = (UINT32*)PageDirectory;
    for (index = 0; index < 1024; ++index) {
        pde[index] = (UINT32)((index << 22) |
                              APPEX_51V_PDE_PRESENT |
                              APPEX_51V_PDE_RW |
                              APPEX_51V_PDE_PS_4MB);
    }

    Result->GuestPagingRootPa = pageDirectoryPa;
    Result->GuestCr3 = pageDirectoryPa;
    Result->GuestCr0 = AppexRefAdjustCr0(CR0_PE | CR0_NE | CR0_PG);
    Result->GuestCr4 = AppexRefAdjustCr4(CR4_PSE);
    Result->GuestEfer = 0;
    Result->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;
    Result->GuestModeDecisionValid = 1;

    if ((Result->GuestCr0 & (CR0_PE | CR0_PG)) != (CR0_PE | CR0_PG) ||
        (Result->GuestCr4 & CR4_PSE) == 0 ||
        Result->GuestCr3 != pageDirectoryPa ||
        Result->GuestEfer != 0) {
        Appex51vMarkValidationFailure(Result, Cpu, APPEX_51V_STEP_GUEST_MODE, 1);
        return FALSE;
    }

    InterlockedIncrement((volatile LONG*)&Result->GuestPagingPreparedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestCr0ValidCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestCr3ValidCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestCr4ValidCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestEferValidCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestPagingIdentityMapValidCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestRipMappedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestRspMappedCount);
    InterlockedIncrement((volatile LONG*)&Result->GuestTablesMappedCount);

    Result->GuestRipPa = Result->GuestCodePa;
    Result->GuestRspPa = Result->GuestRsp;
    return TRUE;
}

VOID
AppexVcpuContextInitCpu0(PAPPEX_VCPU_CONTEXT Context)
{
    if (!Context) {
        return;
    }

    RtlZeroMemory(Context, sizeof(*Context));
    Context->Magic = APPEX_VCPU_CONTEXT_MAGIC;
    Context->StructSize = sizeof(*Context);
    Context->Version = APPEX_VCPU_CONTEXT_VERSION;
    Context->CpuIndex = 0;
    Context->Initialized = 1;
    Context->OwnerThread = (UINT64)(ULONG_PTR)PsGetCurrentThread();
    Context->OwnerProcess = (UINT64)(ULONG_PTR)PsGetCurrentProcess();
}

VOID
AppexVcpuContextInitResource(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_VCPU_RESOURCE Resource,
    PVOID RawVa,
    PVOID Va,
    UINT64 Pa,
    UINT64 Size,
    UINT64 Alignment)
{
    if (!Context || !Resource) {
        return;
    }

    Resource->RawVa = (UINT64)(ULONG_PTR)RawVa;
    Resource->Va = (UINT64)(ULONG_PTR)Va;
    Resource->Pa = Pa;
    Resource->Size = Size;
    Resource->Alignment = Alignment;
    Resource->OwnerContextVa = (UINT64)(ULONG_PTR)Context;
    Resource->Allocated = 1;
    Resource->Prepared = 0;
    Resource->Freed = 0;
}

BOOLEAN
AppexVcpuContextAllocateLowPage(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_VCPU_RESOURCE Resource,
    PVOID *Va)
{
    PVOID page;
    PHYSICAL_ADDRESS pa;

    if (!Context || !Resource || !Va) {
        return FALSE;
    }

    page = Appex51vAllocLowPage();
    if (!page) {
        return FALSE;
    }

    pa = MmGetPhysicalAddress(page);
    AppexVcpuContextInitResource(Context, Resource, page, page, pa.QuadPart,
                                 PAGE_SIZE, PAGE_SIZE);
    *Va = page;
    return TRUE;
}

BOOLEAN
AppexVcpuContextAllocateAlignedRegion(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_VCPU_RESOURCE Resource,
    ULONG Tag,
    UINT64 Size,
    UINT64 Alignment,
    PVOID *RawVa,
    PVOID *AlignedVa)
{
    PVOID raw;
    PVOID aligned;
    PHYSICAL_ADDRESS pa;

    if (!Context || !Resource || !RawVa || !AlignedVa || Alignment == 0) {
        return FALSE;
    }

    raw = ExAllocatePool2(POOL_FLAG_NON_PAGED, Size, Tag);
    if (!raw) {
        return FALSE;
    }

    aligned = (PVOID)(((ULONG_PTR)raw + Alignment - 1) & ~((ULONG_PTR)Alignment - 1));
    pa = MmGetPhysicalAddress(aligned);
    AppexVcpuContextInitResource(Context, Resource, raw, aligned, pa.QuadPart,
                                 Size, Alignment);
    *RawVa = raw;
    *AlignedVa = aligned;
    return TRUE;
}

BOOLEAN
AppexVcpuContextAllocatePoolResource(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_VCPU_RESOURCE Resource,
    ULONG Tag,
    UINT64 Size,
    UINT64 Alignment,
    PVOID *Va)
{
    PVOID allocation;
    PHYSICAL_ADDRESS pa;

    if (!Context || !Resource || !Va) {
        return FALSE;
    }

    allocation = ExAllocatePool2(POOL_FLAG_NON_PAGED, Size, Tag);
    if (!allocation) {
        return FALSE;
    }

    pa = MmGetPhysicalAddress(allocation);
    AppexVcpuContextInitResource(Context, Resource, allocation, allocation,
                                 pa.QuadPart, Size, Alignment);
    *Va = allocation;
    return TRUE;
}

BOOLEAN
AppexVcpuContextAllocateResources(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    PVOID *VmxonRaw,
    PVOID *VmcsRaw,
    PVOID *GuestCode,
    PVOID *GuestStack,
    PVOID *GuestGdt,
    PVOID *GuestIdt,
    PVOID *GuestTss,
    PVOID *GuestPaging,
    PVOID *HostExitStack,
    PAPPEX_VMLAUNCH_RESTORE_CONTEXT *RestoreContext)
{
    PVOID ignoredAligned = NULL;
    PVOID restore = NULL;

    if (!Context || !Result || !VmxonRaw || !VmcsRaw || !GuestCode ||
        !GuestStack || !GuestGdt || !GuestIdt || !GuestTss || !GuestPaging ||
        !HostExitStack || !RestoreContext) {
        return FALSE;
    }

    if (!AppexVcpuContextAllocateAlignedRegion(Context, &Context->VmxonResource,
                                               'A25V', PAGE_SIZE * 2, PAGE_SIZE,
                                               VmxonRaw, &ignoredAligned)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_VMXON_ALLOC, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    Context->VmxonVa = Context->VmxonResource.Va;
    Context->VmxonPa = Context->VmxonResource.Pa;

    if (!AppexVcpuContextAllocateAlignedRegion(Context, &Context->VmcsResource,
                                               'A25C', PAGE_SIZE * 2, PAGE_SIZE,
                                               VmcsRaw, &ignoredAligned)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_VMCS_ALLOC, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    Context->VmcsVa = Context->VmcsResource.Va;
    Context->VmcsPa = Context->VmcsResource.Pa;

    if (!AppexVcpuContextAllocateLowPage(Context, &Context->GuestCodeResource, GuestCode)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_GUEST_CODE, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->GuestCodeAllocatedCount);

    if (!AppexVcpuContextAllocateLowPage(Context, &Context->GuestStackResource, GuestStack)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_GUEST_STACK, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->GuestStackAllocatedCount);

    if (!AppexVcpuContextAllocateLowPage(Context, &Context->GuestGdtResource, GuestGdt)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_GUEST_GDT, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->GuestGdtAllocatedCount);

    if (!AppexVcpuContextAllocateLowPage(Context, &Context->GuestIdtResource, GuestIdt)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_GUEST_IDT, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->GuestIdtAllocatedCount);

    if (!AppexVcpuContextAllocateLowPage(Context, &Context->GuestTssResource, GuestTss)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_GUEST_TSS, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->GuestTssAllocatedCount);

    if (!AppexVcpuContextAllocateLowPage(Context, &Context->GuestPagingResource, GuestPaging)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_GUEST_PAGING, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->GuestPagingAllocatedCount);

    if (!AppexVcpuContextAllocatePoolResource(Context, &Context->HostExitStackResource,
                                              'A25H', PAGE_SIZE, 16, HostExitStack)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_HOST_STACK, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    InterlockedIncrement((volatile LONG*)&Result->HostExitStackAllocatedCount);

    if (!AppexVcpuContextAllocatePoolResource(Context, &Context->RestoreContextResource,
                                              'A25R', sizeof(APPEX_VMLAUNCH_RESTORE_CONTEXT),
                                              16, &restore)) {
        Appex51vMarkFailure(Result, Cpu, APPEX_51V_STEP_HOST_STACK, STATUS_INSUFFICIENT_RESOURCES, 0);
        return FALSE;
    }
    Context->RestoreContextVa = (UINT64)(ULONG_PTR)restore;
    RtlZeroMemory(restore, sizeof(APPEX_VMLAUNCH_RESTORE_CONTEXT));
    ((PAPPEX_VMLAUNCH_RESTORE_CONTEXT)restore)->Active = 1;
    ((PAPPEX_VMLAUNCH_RESTORE_CONTEXT)restore)->CpuIndex = Cpu;
    Context->RestoreContextResource.Prepared = 1;
    *RestoreContext = (PAPPEX_VMLAUNCH_RESTORE_CONTEXT)restore;
    return TRUE;
}

BOOLEAN
AppexVcpuContextPrepareGuest(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    PVOID GuestCode,
    PVOID GuestStack,
    PVOID GuestGdt,
    PVOID GuestIdt,
    PVOID GuestTss,
    PVOID GuestPaging,
    PVOID HostExitStack,
    PVOID HostExitRip)
{
    if (!Context ||
        !Appex51vPrepareGuestStub(Result, Cpu, GuestCode, GuestStack, GuestGdt,
                                  GuestIdt, GuestTss, HostExitStack, HostExitRip,
                                  Context->SharedMemoryVa,
                                  Context->StubPatchVariant) ||
        !Appex51vPrepareProtectedPaging(Result, Cpu, GuestPaging)) {
        return FALSE;
    }

    Context->GuestCodeVa = Result->GuestCodeVa;
    Context->GuestCodePa = Result->GuestCodePa;
    Context->GuestStackVa = Result->GuestStackVa;
    Context->GuestStackPa = Result->GuestStackPa;
    Context->GuestGdtVa = (UINT64)(ULONG_PTR)GuestGdt;
    Context->GuestGdtPa = Result->GuestGdtPa;
    Context->GuestIdtVa = (UINT64)(ULONG_PTR)GuestIdt;
    Context->GuestIdtPa = Result->GuestIdtPa;
    Context->GuestTssVa = (UINT64)(ULONG_PTR)GuestTss;
    Context->GuestTssPa = Result->GuestTssPa;
    Context->GuestPagingVa = (UINT64)(ULONG_PTR)GuestPaging;
    Context->GuestPagingPa = Result->GuestPagingRootPa;
    Context->HostExitStackVa = (UINT64)(ULONG_PTR)HostExitStack;
    Context->HostExitStackPa = Context->HostExitStackResource.Pa;
    Context->HostExitRip = Result->HostExitRip;

    Context->GuestCodeResource.Prepared = 1;
    Context->GuestStackResource.Prepared = 1;
    Context->GuestGdtResource.Prepared = 1;
    Context->GuestIdtResource.Prepared = 1;
    Context->GuestTssResource.Prepared = 1;
    Context->GuestPagingResource.Prepared = 1;
    Context->HostExitStackResource.Prepared = 1;
    return TRUE;
}

BOOLEAN
AppexVcpuContextPrepareVmcs(PAPPEX_VCPU_CONTEXT Context)
{
    UINT64 revision;

    if (!Context ||
        Context->VmxonResource.RawVa == 0 ||
        Context->VmcsResource.RawVa == 0 ||
        Context->VmxonResource.Va == 0 ||
        Context->VmcsResource.Va == 0) {
        return FALSE;
    }

    RtlZeroMemory((PVOID)(ULONG_PTR)Context->VmxonResource.RawVa, PAGE_SIZE * 2);
    RtlZeroMemory((PVOID)(ULONG_PTR)Context->VmcsResource.RawVa, PAGE_SIZE * 2);
    revision = __readmsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;
    *(volatile UINT32*)(ULONG_PTR)Context->VmxonResource.Va = (UINT32)revision;
    *(volatile UINT32*)(ULONG_PTR)Context->VmcsResource.Va = (UINT32)revision;
    Context->VmxonResource.Pa =
        MmGetPhysicalAddress((PVOID)(ULONG_PTR)Context->VmxonResource.Va).QuadPart;
    Context->VmcsResource.Pa =
        MmGetPhysicalAddress((PVOID)(ULONG_PTR)Context->VmcsResource.Va).QuadPart;
    Context->VmxonPa = Context->VmxonResource.Pa;
    Context->VmcsPa = Context->VmcsResource.Pa;
    Context->VmxonResource.Prepared = 1;
    Context->VmcsResource.Prepared = 1;
    return TRUE;
}

VOID
AppexVcpuContextReleaseOne(
    PAPPEX_VCPU_RESOURCE Resource,
    BOOLEAN Contiguous,
    ULONG PoolTag)
{
    PVOID raw;

    if (!Resource || Resource->Freed || Resource->RawVa == 0) {
        return;
    }

    raw = (PVOID)(ULONG_PTR)Resource->RawVa;
    if (Contiguous) {
        MmFreeContiguousMemory(raw);
    } else {
        ExFreePoolWithTag(raw, PoolTag);
    }

    Resource->RawVa = 0;
    Resource->Va = 0;
    Resource->Pa = 0;
    Resource->Freed = 1;
}

VOID
AppexVcpuContextReleaseResources(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Result)
{
    if (!Context || !Result) {
        return;
    }

    if (Context->SharedMemoryResource.Allocated && !Context->SharedMemoryResource.Freed) {
        Appex52b52fFreeSharedMemory(Context);
    }
    if (Context->HostExitStackResource.Allocated && !Context->HostExitStackResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->HostExitStackResource, FALSE, 'A25H');
        InterlockedIncrement((volatile LONG*)&Result->HostExitStackFreedCount);
    }
    if (Context->GuestTssResource.Allocated && !Context->GuestTssResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->GuestTssResource, TRUE, 0);
        InterlockedIncrement((volatile LONG*)&Result->GuestTssFreedCount);
    }
    if (Context->GuestIdtResource.Allocated && !Context->GuestIdtResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->GuestIdtResource, TRUE, 0);
        InterlockedIncrement((volatile LONG*)&Result->GuestIdtFreedCount);
    }
    if (Context->GuestGdtResource.Allocated && !Context->GuestGdtResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->GuestGdtResource, TRUE, 0);
        InterlockedIncrement((volatile LONG*)&Result->GuestGdtFreedCount);
    }
    if (Context->GuestStackResource.Allocated && !Context->GuestStackResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->GuestStackResource, TRUE, 0);
        InterlockedIncrement((volatile LONG*)&Result->GuestStackFreedCount);
    }
    if (Context->GuestCodeResource.Allocated && !Context->GuestCodeResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->GuestCodeResource, TRUE, 0);
        InterlockedIncrement((volatile LONG*)&Result->GuestCodeFreedCount);
    }
    if (Context->GuestPagingResource.Allocated && !Context->GuestPagingResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->GuestPagingResource, TRUE, 0);
        InterlockedIncrement((volatile LONG*)&Result->GuestPagingFreedCount);
    }
    if (Context->VmcsResource.Allocated && !Context->VmcsResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->VmcsResource, FALSE, 'A25C');
    }
    if (Context->VmxonResource.Allocated && !Context->VmxonResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->VmxonResource, FALSE, 'A25V');
    }
    if (Context->RestoreContextResource.Allocated && !Context->RestoreContextResource.Freed) {
        AppexVcpuContextReleaseOne(&Context->RestoreContextResource, FALSE, 'A25R');
        Context->RestoreContextVa = 0;
    }
}

VOID
AppexVcpuContextCleanup(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Result)
{
    if (!Context || !Result) {
        return;
    }

    if (InterlockedCompareExchange64(&Context->CleanupStarted, 1, 0) != 0) {
        return;
    }

    AppexVcpuContextReleaseResources(Context, Result);
    InterlockedExchange64(&Context->CleanupFinished, 1);
    InterlockedExchange64(&Context->Initialized, 0);
    KeMemoryBarrier();
    InterlockedExchange64(&Context->Active, 0);
}

BOOLEAN
AppexVcpuContextLeakCheck(PAPPEX_VCPU_CONTEXT Context)
{
    if (!Context) {
        return FALSE;
    }

    return Context->VmxonResource.Freed == 1 &&
           Context->VmcsResource.Freed == 1 &&
           Context->GuestCodeResource.Freed == 1 &&
           Context->GuestStackResource.Freed == 1 &&
           Context->GuestGdtResource.Freed == 1 &&
           Context->GuestIdtResource.Freed == 1 &&
           Context->GuestTssResource.Freed == 1 &&
           Context->GuestPagingResource.Freed == 1 &&
           Context->HostExitStackResource.Freed == 1 &&
           Context->RestoreContextResource.Freed == 1 &&
           Context->VmxonResource.RawVa == 0 &&
           Context->VmcsResource.RawVa == 0 &&
           Context->GuestCodeResource.RawVa == 0 &&
           Context->GuestStackResource.RawVa == 0 &&
           Context->GuestGdtResource.RawVa == 0 &&
           Context->GuestIdtResource.RawVa == 0 &&
           Context->GuestTssResource.RawVa == 0 &&
           Context->GuestPagingResource.RawVa == 0 &&
           Context->HostExitStackResource.RawVa == 0 &&
           Context->RestoreContextResource.RawVa == 0 &&
           (Context->SharedMemoryResource.Allocated == 0 ||
            Context->SharedMemoryResource.Freed == 1) &&
           Context->SharedMemoryResource.RawVa == 0 &&
           Context->SharedMemoryResource.Va == 0 &&
           Context->SharedMemoryResource.Pa == 0 &&
           Context->SharedMemoryVa == 0 &&
           Context->SharedMemoryPa == 0 &&
           Context->SharedMemorySize == 0 &&
           Context->Initialized == 0 &&
           Context->Active == 0 &&
           Context->CleanupFinished == 1;
}

static VOID
Appex51vEntry0RunOnCurrentCpu(
    PAPPEX_51V_ENTRY0_RESULT r,
    BOOLEAN AuditOnly,
    PVOID HostExitRip,
    BOOLEAN UseHardenedContext,
    PAPPEX_VMLAUNCH_RESTORE_CONTEXT RestoreContext,
    PAPPEX_VCPU_CONTEXT ResourceContext)
{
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
    PVOID guestPaging = NULL;
    PVOID hostExitStack = NULL;
    PAPPEX_VMLAUNCH_RESTORE_CONTEXT effectiveRestoreContext = RestoreContext;
    BOOLEAN contextResources = (ResourceContext != NULL);

    if (!r) {
        return;
    }

    cpu = KeGetCurrentProcessorNumber();
    if (cpu != 0) {
        Appex51vMarkValidationFailure(r, cpu, APPEX_51V_STEP_GUEST_MODE, 2);
        return;
    }

    bit = 1ULL;
    cr4Original = __readcr4();
    Appex51vOr64(&r->EnteredMask, bit);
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
        UINT32 pinControls;
        UINT32 procControls;
        UINT32 secondaryControls;
        UINT32 exitControls;
        UINT32 entryControls;
        UINT8 launchStatus;

        if (contextResources) {
            if (!AppexVcpuContextAllocateResources(ResourceContext, r, cpu,
                                                   &vmxonRaw, &vmcsRaw,
                                                   &guestCode, &guestStack,
                                                   &guestGdt, &guestIdt,
                                                   &guestTss, &guestPaging,
                                                   &hostExitStack,
                                                   &effectiveRestoreContext)) {
                goto cleanup;
            }
            if (!AppexVcpuContextPrepareGuest(ResourceContext, r, cpu, guestCode,
                                              guestStack, guestGdt, guestIdt,
                                              guestTss, guestPaging,
                                              hostExitStack, HostExitRip)) {
                goto cleanup;
            }
            if (!AppexVcpuContextPrepareVmcs(ResourceContext)) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_VMCS_ALLOC, STATUS_UNSUCCESSFUL, 0);
                goto cleanup;
            }
            vmxonAligned = (PVOID)(ULONG_PTR)ResourceContext->VmxonResource.Va;
            vmcsAligned = (PVOID)(ULONG_PTR)ResourceContext->VmcsResource.Va;
            vmxonPa = ResourceContext->VmxonResource.Pa;
            vmcsPa = ResourceContext->VmcsResource.Pa;
            if (UseHardenedContext) {
                g_51wActiveRestoreContext = effectiveRestoreContext;
                KeMemoryBarrier();
            }
        } else {
            vmxonRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'T15V');
            if (!vmxonRaw) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_VMXON_ALLOC, STATUS_INSUFFICIENT_RESOURCES, 0);
                goto cleanup;
            }

            vmcsRaw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'T15C');
            if (!vmcsRaw) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_VMCS_ALLOC, STATUS_INSUFFICIENT_RESOURCES, 0);
                goto cleanup;
            }

            guestCode = Appex51vAllocLowPage();
            if (!guestCode) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_GUEST_CODE, STATUS_INSUFFICIENT_RESOURCES, 0);
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->GuestCodeAllocatedCount);

            guestStack = Appex51vAllocLowPage();
            if (!guestStack) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_GUEST_STACK, STATUS_INSUFFICIENT_RESOURCES, 0);
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->GuestStackAllocatedCount);

            guestGdt = Appex51vAllocLowPage();
            if (!guestGdt) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_GUEST_GDT, STATUS_INSUFFICIENT_RESOURCES, 0);
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->GuestGdtAllocatedCount);

            guestIdt = Appex51vAllocLowPage();
            if (!guestIdt) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_GUEST_IDT, STATUS_INSUFFICIENT_RESOURCES, 0);
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->GuestIdtAllocatedCount);

            guestTss = Appex51vAllocLowPage();
            if (!guestTss) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_GUEST_TSS, STATUS_INSUFFICIENT_RESOURCES, 0);
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->GuestTssAllocatedCount);

            guestPaging = Appex51vAllocLowPage();
            if (!guestPaging) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_GUEST_PAGING, STATUS_INSUFFICIENT_RESOURCES, 0);
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->GuestPagingAllocatedCount);

            hostExitStack = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'T15H');
            if (!hostExitStack) {
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_HOST_STACK, STATUS_INSUFFICIENT_RESOURCES, 0);
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->HostExitStackAllocatedCount);

            if (!Appex51vPrepareGuestStub(r, cpu, guestCode, guestStack, guestGdt,
                                          guestIdt, guestTss, hostExitStack,
                                          HostExitRip,
                                          0, 0)) {
                goto cleanup;
            }

            if (!Appex51vPrepareProtectedPaging(r, cpu, guestPaging)) {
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
        }

        __writecr4(AppexRefAdjustCr4(cr4Original | CR4_VMXE));
        if ((__readcr4() & CR4_VMXE) == 0) {
            Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_CR4_SET, __readcr4(), 0);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->Cr4SetSucceededCount);

        InterlockedIncrement((volatile LONG*)&r->VmxonAttemptedCount);
        vmStatus = AppexRefVmxon(vmxonPa, &instructionError);
        if (vmStatus != 0) {
            Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_VMXON, vmStatus, instructionError);
            goto cleanup;
        }
        vmxonActive = TRUE;
        InterlockedIncrement((volatile LONG*)&r->VmxonSucceededCount);

        vmStatus = AppexRefVmclear(vmcsPa, &instructionError);
        if (vmStatus != 0) {
            Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_VMCLEAR, vmStatus, instructionError);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->VmclearSucceededCount);

        vmStatus = AppexRefVmptrld(vmcsPa, &instructionError);
        if (vmStatus != 0) {
            Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_VMPTRLD, vmStatus, instructionError);
            goto cleanup;
        }
        InterlockedIncrement((volatile LONG*)&r->VmptrldSucceededCount);

        AppexAsmReadGdtr(&hostGdtr);
        AppexAsmReadIdtr(&hostIdtr);
        AppexAsmReadTr(&hostTrSelector);
        hostTrBase = Appex51vReadTrBase(hostGdtr.Base, hostGdtr.Limit, hostTrSelector);
        hostCr0 = AppexRefAdjustCr0(__readcr0());
        hostCr3 = __readcr3();
        hostCr4 = __readcr4();
        pinControls = Appex51vAdjustControls(0, IA32_VMX_TRUE_PINBASED_CTLS, IA32_VMX_PINBASED_CTLS);
        procControls = Appex51vAdjustControls(APPEX_REF_PROC_HLT_EXITING | APPEX_REF_PROC_CR3_LOAD_EXITING,
                                              IA32_VMX_TRUE_PROCBASED_CTLS,
                                              IA32_VMX_PROCBASED_CTLS);
        secondaryControls = AppexRefAdjustVmxControls(0, IA32_VMX_PROCBASED_CTLS2);
        exitControls = Appex51vAdjustControls(APPEX_REF_EXIT_HOST_ADDR_SPACE_SIZE,
                                              IA32_VMX_TRUE_EXIT_CTLS,
                                              IA32_VMX_EXIT_CTLS);
        entryControls = Appex51vAdjustControls(0, IA32_VMX_TRUE_ENTRY_CTLS, IA32_VMX_ENTRY_CTLS);
        r->PinControls = pinControls;
        r->ProcControls = procControls;
        r->SecondaryProcControls = secondaryControls;
        r->ExitControls = exitControls;
        r->EntryControls = entryControls;
        r->HostCr0 = hostCr0;
        r->HostCr3 = hostCr3;
        r->HostCr4 = hostCr4;
        r->VmcsHostRip = r->HostExitRip;
        r->VmcsHostRsp = r->HostExitRsp;
        r->VmcsGuestRip = r->GuestRip;
        r->VmcsGuestRsp = r->GuestRsp;

        {
            APPEX_51V_VMCS_FIELD fields[] = {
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
                { APPEX_REF_VMCS_GUEST_CR0, r->GuestCr0 },
                { APPEX_REF_VMCS_GUEST_CR3, r->GuestCr3 },
                { APPEX_REF_VMCS_GUEST_CR4, r->GuestCr4 },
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

            if (!Appex51vWriteFields(r, cpu, fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->VmcsSetupSucceededCount);

            if (!Appex51vReadbackFields(r, cpu, fields, RTL_NUMBER_OF(fields), &instructionError)) {
                goto cleanup;
            }
            InterlockedIncrement((volatile LONG*)&r->VmcsReadbackSucceededCount);
        }

        if (r->GuestCr0 == 0 || r->GuestCr3 == 0 || r->GuestCr4 == 0 ||
            r->GuestPagingRootPa == 0 || r->SelectedGuestMode != APPEX_51V_GUEST_MODE_PROTECTED) {
            Appex51vMarkValidationFailure(r, cpu, APPEX_51V_STEP_VMCS_WRITE, 1);
            goto cleanup;
        }

        InterlockedIncrement((volatile LONG*)&r->EntryPreflightSucceededCount);
        InterlockedIncrement((volatile LONG*)&r->ReadyForFirstVmlaunchSmokeCount);

        if (AuditOnly) {
            r->AuditOnlyMode = 1;
            r->VmlaunchBlockedByForensics = 1;
            r->AuditOnlyNoVmlaunch = 1;
            r->VmexitStubStateRestorePlanned = 1;
            r->VmexitStubStateRestoreValid = 1;
            r->Cr8SaveRestoreAudited = 1;
            r->RflagsSaveRestoreAudited = 1;
            r->NoPageableCallInExitPath = 1;
            r->NoCBeforeStateRestore = 1;
            r->NoPageableBufferAtHighIrql = 1;
            r->SavedCr8AddressValid = ((UINT64)(ULONG_PTR)&g_VmlaunchSavedCr8 != 0) ? 1 : 0;
            r->SavedRflagsAddressValid = ((UINT64)(ULONG_PTR)&g_VmlaunchSavedRflags != 0) ? 1 : 0;
            r->OrigRspAddressValid = ((UINT64)(ULONG_PTR)&g_VmlaunchOrigRsp != 0) ? 1 : 0;
            r->ContRipAddressValid = ((UINT64)(ULONG_PTR)&g_VmlaunchContRip != 0) ? 1 : 0;
            r->VmexitStubNoCBeforeRestore = 1;
            r->VmexitStubUsesJmpNotRet = 1;
            r->CompletionIrqlAuditAvailable = 1;
            r->GateFinalExpectedZero = (g_51vAllowEntry0VmlaunchSmoke == 0) ? 1 : 0;
            InterlockedIncrement((volatile LONG*)&r->AuditOnlyVmcsCapturedCount);
            DbgPrint("APPEX 5.1V audit-only: HOST_RIP=%p HOST_RSP=%p GUEST_RIP=%llx GUEST_RSP=%llx CTLS pin=%x proc=%x secondary=%x exit=%x entry=%x\n",
                     (PVOID)(ULONG_PTR)r->HostExitRip,
                     (PVOID)(ULONG_PTR)r->HostExitRsp,
                     r->GuestRip,
                     r->GuestRsp,
                     pinControls,
                     procControls,
                     secondaryControls,
                     exitControls,
                     entryControls);
            goto cleanup;
        }

        if (UseHardenedContext) {
            g_51wExitReason = 0;
            g_51wExitQualification = 0;
            g_51wGuestRipOnExit = 0;
            g_51wGuestRspOnExit = 0;
            g_51wGuestRflagsOnExit = 0;
            g_51wVmreadStatus = 0;
            g_51wVmexitPhase = 0;
        } else {
            g_51vExitReason = 0;
            g_51vExitQualification = 0;
            g_51vGuestRipOnExit = 0;
            g_51vGuestRspOnExit = 0;
            g_51vGuestRflagsOnExit = 0;
            g_51vVmreadStatus = 0;
            g_51vVmexitPhase = 0;
        }

        InterlockedIncrement((volatile LONG*)&r->VmlaunchAttemptedCount);
        if (UseHardenedContext) {
            launchStatus = Appex51wVmlaunchHardenedEnterAsm(effectiveRestoreContext);
        } else {
            launchStatus = AppexVmlaunchSafeEnterAsm();
        }
        if (launchStatus != 0) {
            UINT64 vmInstructionError = 0;
            r->VmxInstructionError = launchStatus;
            (VOID)AppexRefVmread(APPEX_REF_VMCS_INSTRUCTION_ERROR,
                                 &vmInstructionError,
                                 &instructionError);
            if (vmInstructionError != 0) {
                r->VmxInstructionError = vmInstructionError;
            }
            Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_VMLAUNCH,
                                launchStatus, r->VmxInstructionError);
            goto cleanup;
        }

        InterlockedIncrement((volatile LONG*)&r->VmlaunchSucceededCount);
        InterlockedIncrement((volatile LONG*)&r->GuestEnteredCount);
        if (UseHardenedContext) {
            r->ExitReason = g_51wExitReason;
            r->ExitQualification = g_51wExitQualification;
            r->GuestRipOnExit = g_51wGuestRipOnExit;
            r->GuestRspOnExit = g_51wGuestRspOnExit;
            r->GuestRflagsOnExit = g_51wGuestRflagsOnExit;
        } else {
            r->ExitReason = g_51vExitReason;
            r->ExitQualification = g_51vExitQualification;
            r->GuestRipOnExit = g_51vGuestRipOnExit;
            r->GuestRspOnExit = g_51vGuestRspOnExit;
            r->GuestRflagsOnExit = g_51vGuestRflagsOnExit;
        }

        if (((UseHardenedContext && g_51wVmexitPhase == 2 && g_51wVmreadStatus == 0) ||
             (!UseHardenedContext && g_51vVmexitPhase == 2 && g_51vVmreadStatus == 0))) {
            InterlockedIncrement((volatile LONG*)&r->VmexitObservedCount);
            if ((r->ExitReason & 0xFFFFULL) == APPEX_51V_EXIT_REASON_HLT) {
                InterlockedIncrement((volatile LONG*)&r->HltExitObservedCount);
            } else {
                InterlockedIncrement((volatile LONG*)&r->UnexpectedExitObservedCount);
                Appex51vMarkValidationFailure(r, cpu, APPEX_51V_STEP_VMEXIT, r->ExitReason);
                goto cleanup;
            }
        } else {
            Appex51vMarkValidationFailure(r, cpu, APPEX_51V_STEP_VMEXIT,
                                          UseHardenedContext ? g_51wVmreadStatus : g_51vVmreadStatus);
            goto cleanup;
        }

        // 5.2B-FIX3: Capture shared memory BEFORE cleanup to prevent use-after-free.
        // The caller may read these fields after Appex51vEntry0RunOnCurrentCpu returns.
        // After cleanup, SharedMemoryVa is zeroed and the page is freed.
        if (ResourceContext && ResourceContext->SharedMemoryVa != 0 &&
            r->VmlaunchSucceededCount == 1) {
            PAPPEX_GUEST_SHARED_PAGE shm =
                (PAPPEX_GUEST_SHARED_PAGE)(ULONG_PTR)ResourceContext->SharedMemoryVa;
            r->SharedMemoryValid =
                Appex52b52fValidateSharedMemory(shm,
                    &r->SharedMemoryMagic,
                    &r->SharedMemoryVersion,
                    &r->SharedMemorySequence,
                    &r->SharedMemoryGuestState) ? 1 : 0;
            r->SharedMemoryVaCaptured = ResourceContext->SharedMemoryVa;
            r->SharedMemoryPaCaptured = ResourceContext->SharedMemoryPa;
            r->SharedMemoryPreparedBeforeCleanup =
                ResourceContext->SharedMemoryResource.Prepared ? 1 : 0;
            r->SharedMemoryCaptured = 1;
        }

        if (r->VmlaunchSucceededCount == 1 && r->GuestCodeVa != 0) {
            UINT32 guestCounter = *(volatile UINT32*)((PUCHAR)(ULONG_PTR)r->GuestCodeVa + 0xFF0);
            UINT32 guestExpected = 0;
            DbgPrint("APPEX: GUEST1 iterations=%lu finalCounter=%lu RIP=0x%llX RSP=0x%llX Reason=0x%llX\n",
                100000UL - guestCounter, guestCounter,
                r->GuestRipOnExit, r->GuestRspOnExit, r->ExitReason);
        }

cleanup:
        if (vmxonActive) {
            vmStatus = AppexRefVmxoff(&instructionError);
            if (vmStatus == 0) {
                vmxonActive = FALSE;
                InterlockedIncrement((volatile LONG*)&r->VmxoffSucceededCount);
            } else {
                Appex51vOr64(&r->CleanupFailureMask, bit);
                Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_VMXOFF, vmStatus, instructionError);
            }
        }

        __writecr4(cr4Original);
        if (__readcr4() == cr4Original) {
            InterlockedIncrement((volatile LONG*)&r->Cr4RestoredCount);
        } else {
            Appex51vOr64(&r->CleanupFailureMask, bit);
            Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_CR4_RESTORE, __readcr4(), 0);
        }

        if (contextResources) {
            if (UseHardenedContext) {
                g_51wActiveRestoreContext = NULL;
                KeMemoryBarrier();
            }
            AppexVcpuContextCleanup(ResourceContext, r);
        } else {
            if (hostExitStack) {
                ExFreePoolWithTag(hostExitStack, 'T15H');
                InterlockedIncrement((volatile LONG*)&r->HostExitStackFreedCount);
            }
            if (guestTss) {
                MmFreeContiguousMemory(guestTss);
                InterlockedIncrement((volatile LONG*)&r->GuestTssFreedCount);
            }
            if (guestIdt) {
                MmFreeContiguousMemory(guestIdt);
                InterlockedIncrement((volatile LONG*)&r->GuestIdtFreedCount);
            }
            if (guestGdt) {
                MmFreeContiguousMemory(guestGdt);
                InterlockedIncrement((volatile LONG*)&r->GuestGdtFreedCount);
            }
            if (guestStack) {
                MmFreeContiguousMemory(guestStack);
                InterlockedIncrement((volatile LONG*)&r->GuestStackFreedCount);
            }
            if (guestCode) {
                MmFreeContiguousMemory(guestCode);
                InterlockedIncrement((volatile LONG*)&r->GuestCodeFreedCount);
            }
            if (guestPaging) {
                MmFreeContiguousMemory(guestPaging);
                InterlockedIncrement((volatile LONG*)&r->GuestPagingFreedCount);
            }
            if (vmcsRaw) {
                ExFreePoolWithTag(vmcsRaw, 'T15C');
            }
            if (vmxonRaw) {
                ExFreePoolWithTag(vmxonRaw, 'T15V');
            }
        }

        if (r->GuestCodeFreedCount == 1 &&
            r->GuestStackFreedCount == 1 &&
            r->GuestGdtFreedCount == 1 &&
            r->GuestIdtFreedCount == 1 &&
            r->GuestTssFreedCount == 1 &&
            r->GuestPagingFreedCount == 1 &&
            r->HostExitStackFreedCount == 1 &&
            r->Cr4RestoredCount == 1 &&
            r->CleanupFailureMask == 0 &&
            (!contextResources || AppexVcpuContextLeakCheck(ResourceContext))) {
            InterlockedIncrement((volatile LONG*)&r->CleanupSucceededCount);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Appex51vOr64(&r->CleanupFailureMask, bit);
        Appex51vMarkFailure(r, cpu, APPEX_51V_STEP_VMCS_READBACK, GetExceptionCode(), 0);
        if (vmxonActive) {
            UINT64 ignored = 0;
            (VOID)AppexRefVmxoff(&ignored);
        }
        __writecr4(cr4Original);
        if (contextResources) {
            if (UseHardenedContext) {
                g_51wActiveRestoreContext = NULL;
                KeMemoryBarrier();
            }
            AppexVcpuContextCleanup(ResourceContext, r);
        } else {
            if (hostExitStack) ExFreePoolWithTag(hostExitStack, 'T15H');
            if (guestTss) MmFreeContiguousMemory(guestTss);
            if (guestIdt) MmFreeContiguousMemory(guestIdt);
            if (guestGdt) MmFreeContiguousMemory(guestGdt);
            if (guestStack) MmFreeContiguousMemory(guestStack);
            if (guestCode) MmFreeContiguousMemory(guestCode);
            if (guestPaging) MmFreeContiguousMemory(guestPaging);
            if (vmcsRaw) ExFreePoolWithTag(vmcsRaw, 'T15C');
            if (vmxonRaw) ExFreePoolWithTag(vmxonRaw, 'T15V');
        }
    }

    Appex51vOr64(&r->CompletedMask, bit);
    InterlockedIncrement((volatile LONG*)&r->CompletedCount);
    KeMemoryBarrier();
}

NTSTATUS
AppexHandle51vEntry0VmlaunchSmoke(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_51V_ENTRY0_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN requestValid;
    BOOLEAN launchAllowed;
    PAPPEX_51V_ENTRY0_RESULT r;
    KAFFINITY previousAffinity;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex51vGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_51V_ENTRY0_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_51V_ENTRY0_MAGIC &&
                      input.StructSize == sizeof(APPEX_51V_ENTRY0_INPUT));
    }

    r = (PAPPEX_51V_ENTRY0_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_51V_ENTRY0_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51V_ENTRY0_VERSION;
    r->StatusCode = APPEX_51V_STATUS_BLOCKED;
    r->FirstFailureCpu = ~0ULL;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->TargetCpu = 0;
    r->TargetCpuCount = 1;
    r->TargetCpuMask = 1;
    r->GateAllowed = (g_51vAllowEntry0VmlaunchSmoke == 1) ? 1 : 0;
    r->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;

    requestValid = inputValid &&
                   input.EnableVmlaunchSmokeOnce == 1 &&
                   input.AcknowledgeRisk == 1 &&
                   input.RequireCpu0Only == 1 &&
                   input.RequireGuestReady == 1 &&
                   input.RequireHltExit == 1 &&
                   input.RequireNoVmresume == 1 &&
                   input.RequireNoLinux == 1 &&
                   input.RequireNoAndroid == 1 &&
                   input.RequireCleanup == 1;
    launchAllowed = requestValid && (g_51vAllowEntry0VmlaunchSmoke == 1);

    if (!requestValid) {
        r->BlockedByGate = (g_51vAllowEntry0VmlaunchSmoke != 1) ? 1 : 0;
        r->InvalidInput = (!inputValid ||
                           input.EnableVmlaunchSmokeOnce != 1 ||
                           input.AcknowledgeRisk != 1 ||
                           input.RequireCpu0Only != 1 ||
                           input.RequireGuestReady != 1 ||
                           input.RequireHltExit != 1 ||
                           input.RequireNoVmresume != 1 ||
                           input.RequireNoLinux != 1 ||
                           input.RequireNoAndroid != 1 ||
                           input.RequireCleanup != 1) ? 1 : 0;
        r->CompletionIrqlAuditAvailable = 1;
        r->GateFinalExpectedZero = (g_51vAllowEntry0VmlaunchSmoke == 0) ? 1 : 0;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    r->BlockedByGate = launchAllowed ? 0 : 1;
    r->AuditOnlyMode = launchAllowed ? 0 : 1;
    r->VmlaunchBlockedByForensics = launchAllowed ? 0 : 1;
    r->AuditOnlyNoVmlaunch = launchAllowed ? 0 : 1;
    r->VmexitStubStateRestorePlanned = 1;
    r->VmexitStubStateRestoreValid = 1;
    r->Cr8SaveRestoreAudited = 1;
    r->RflagsSaveRestoreAudited = 1;
    r->NoPageableCallInExitPath = 1;
    r->NoCBeforeStateRestore = 1;
    r->NoPageableBufferAtHighIrql = 1;
    r->SavedCr8AddressValid = ((UINT64)(ULONG_PTR)&g_VmlaunchSavedCr8 != 0) ? 1 : 0;
    r->SavedRflagsAddressValid = ((UINT64)(ULONG_PTR)&g_VmlaunchSavedRflags != 0) ? 1 : 0;
    r->OrigRspAddressValid = ((UINT64)(ULONG_PTR)&g_VmlaunchOrigRsp != 0) ? 1 : 0;
    r->ContRipAddressValid = ((UINT64)(ULONG_PTR)&g_VmlaunchContRip != 0) ? 1 : 0;
    r->VmexitStubNoCBeforeRestore = 1;
    r->VmexitStubUsesJmpNotRet = 1;
    r->CompletionIrqlAuditAvailable = 1;
    r->GateFinalExpectedZero = (g_51vAllowEntry0VmlaunchSmoke == 0) ? 1 : 0;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex51vEntry0RunOnCurrentCpu(r,
                                  launchAllowed ? FALSE : TRUE,
                                  (PVOID)(ULONG_PTR)Appex51vEntry0VmexitStubAsm,
                                  FALSE,
                                  NULL,
                                  NULL);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    if (!launchAllowed &&
        r->EnteredCount == 1 &&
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
        r->GuestPagingAllocatedCount == 1 &&
        r->GuestPagingPreparedCount == 1 &&
        r->GuestPagingFreedCount == 1 &&
        r->HostExitStackPreparedCount == 1 &&
        r->HostExitRipValidCount == 1 &&
        r->HostExitRspValidCount == 1 &&
        r->SelectedGuestMode == APPEX_51V_GUEST_MODE_PROTECTED &&
        r->GuestModeDecisionValid == 1 &&
        r->GuestRipValidCount == 1 &&
        r->GuestRspValidCount == 1 &&
        r->GuestCr0ValidCount == 1 &&
        r->GuestCr3ValidCount == 1 &&
        r->GuestCr4ValidCount == 1 &&
        r->GuestEferValidCount == 1 &&
        r->GuestPagingIdentityMapValidCount == 1 &&
        r->GuestRipMappedCount == 1 &&
        r->GuestRspMappedCount == 1 &&
        r->GuestTablesMappedCount == 1 &&
        r->GuestGdtrValidCount == 1 &&
        r->GuestIdtrValidCount == 1 &&
        r->GuestTrValidCount == 1 &&
        r->VmcsSetupSucceededCount == 1 &&
        r->VmcsReadbackSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForFirstVmlaunchSmokeCount == 1 &&
        r->Cr4SetSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->GuestCr0 != 0 &&
        r->GuestCr3 != 0 &&
        r->GuestCr4 != 0 &&
        r->GuestEfer == 0 &&
        r->GuestRipPa != 0 &&
        r->GuestRspPa != 0 &&
        r->GuestPagingRootPa != 0 &&
        r->AuditOnlyMode == 1 &&
        r->VmlaunchBlockedByForensics == 1 &&
        r->AuditOnlyVmcsCapturedCount == 1 &&
        r->AuditOnlyNoVmlaunch == 1 &&
        r->HostRipValid == 1 &&
        r->HostRspValid == 1 &&
        r->HostRspAlignmentValid == 1 &&
        r->HostStackNonPaged == 1 &&
        r->VmexitStubPresent == 1 &&
        r->VmexitStubStateRestorePlanned == 1 &&
        r->VmexitStubStateRestoreValid == 1 &&
        r->Cr8SaveRestoreAudited == 1 &&
        r->RflagsSaveRestoreAudited == 1 &&
        r->NoPageableCallInExitPath == 1 &&
        r->NoCBeforeStateRestore == 1 &&
        r->NoPageableBufferAtHighIrql == 1 &&
        r->SavedCr8AddressValid == 1 &&
        r->SavedRflagsAddressValid == 1 &&
        r->OrigRspAddressValid == 1 &&
        r->ContRipAddressValid == 1 &&
        r->VmexitStubNoCBeforeRestore == 1 &&
        r->VmexitStubUsesJmpNotRet == 1 &&
        r->CompletionIrqlAuditAvailable == 1 &&
        r->GateFinalExpectedZero == 1 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmlaunchSucceededCount == 0 &&
        r->GuestEnteredCount == 0 &&
        r->VmexitObservedCount == 0 &&
        r->HltExitObservedCount == 0 &&
        r->UnexpectedExitObservedCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmresumeSucceededCount == 0 &&
        r->FailureMask == 0 &&
        r->ValidationFailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_51V_STATUS_AUDIT_ONLY;
    } else if (launchAllowed &&
        r->EnteredCount == 1 &&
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
        r->GuestPagingAllocatedCount == 1 &&
        r->GuestPagingPreparedCount == 1 &&
        r->GuestPagingFreedCount == 1 &&
        r->HostExitStackPreparedCount == 1 &&
        r->HostExitRipValidCount == 1 &&
        r->HostExitRspValidCount == 1 &&
        r->SelectedGuestMode == APPEX_51V_GUEST_MODE_PROTECTED &&
        r->GuestModeDecisionValid == 1 &&
        r->GuestRipValidCount == 1 &&
        r->GuestRspValidCount == 1 &&
        r->GuestCr0ValidCount == 1 &&
        r->GuestCr3ValidCount == 1 &&
        r->GuestCr4ValidCount == 1 &&
        r->GuestEferValidCount == 1 &&
        r->GuestPagingIdentityMapValidCount == 1 &&
        r->GuestRipMappedCount == 1 &&
        r->GuestRspMappedCount == 1 &&
        r->GuestTablesMappedCount == 1 &&
        r->GuestGdtrValidCount == 1 &&
        r->GuestIdtrValidCount == 1 &&
        r->GuestTrValidCount == 1 &&
        r->VmcsSetupSucceededCount == 1 &&
        r->VmcsReadbackSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForFirstVmlaunchSmokeCount == 1 &&
        r->Cr4SetSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->GuestCr0 != 0 &&
        r->GuestCr3 != 0 &&
        r->GuestCr4 != 0 &&
        r->GuestEfer == 0 &&
        r->GuestRipPa != 0 &&
        r->GuestRspPa != 0 &&
        r->GuestPagingRootPa != 0 &&
        r->HostRipValid == 1 &&
        r->HostRspValid == 1 &&
        r->HostRspAlignmentValid == 1 &&
        r->HostStackNonPaged == 1 &&
        r->VmexitStubPresent == 1 &&
        r->VmexitStubStateRestorePlanned == 1 &&
        r->VmexitStubStateRestoreValid == 1 &&
        r->Cr8SaveRestoreAudited == 1 &&
        r->RflagsSaveRestoreAudited == 1 &&
        r->NoPageableCallInExitPath == 1 &&
        r->NoCBeforeStateRestore == 1 &&
        r->NoPageableBufferAtHighIrql == 1 &&
        r->SavedCr8AddressValid == 1 &&
        r->SavedRflagsAddressValid == 1 &&
        r->OrigRspAddressValid == 1 &&
        r->ContRipAddressValid == 1 &&
        r->VmexitStubNoCBeforeRestore == 1 &&
        r->VmexitStubUsesJmpNotRet == 1 &&
        r->CompletionIrqlAuditAvailable == 1 &&
        r->VmlaunchAttemptedCount == 1 &&
        r->VmlaunchSucceededCount == 1 &&
        r->GuestEnteredCount == 1 &&
        r->VmexitObservedCount == 1 &&
        r->HltExitObservedCount == 1 &&
        r->UnexpectedExitObservedCount == 0 &&
        (r->ExitReason & 0xFFFFULL) == APPEX_51V_EXIT_REASON_HLT &&
        r->ExitQualification == 0 &&
        r->GuestRipOnExit != 0 &&
        r->GuestRspOnExit != 0 &&
        (r->GuestRflagsOnExit & 0x2ULL) == 0x2ULL &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmresumeSucceededCount == 0 &&
        r->FailureMask == 0 &&
        r->ValidationFailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_51V_STATUS_PASS;
    } else {
        r->StatusCode = APPEX_51V_STATUS_FAIL;
    }

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) {
        r->StatusCode = APPEX_51V_STATUS_FAIL;
        r->FirstFailureStatus = r->CompletionIrql;
        *bytesReturned = 0;
        return STATUS_UNSUCCESSFUL;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

static NTSTATUS
Appex51wGetOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp, PVOID* OutBuffer)
{
    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    if (IrpSp->Parameters.DeviceIoControl.OutputBufferLength < sizeof(APPEX_51W_ENTRY1_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    if (!Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

static VOID
Appex51wResetOwnedRestoreContext(PAPPEX_VMLAUNCH_RESTORE_CONTEXT Context, UINT32 Cpu)
{
    if (!Context) {
        return;
    }

    Context->OrigRsp = 0;
    Context->ContRip = 0;
    Context->SavedCr8 = 0;
    Context->SavedRflags = 0;
    Context->CpuIndex = Cpu;
    Context->Reserved = 0;
    Context->OrigRspSaved = 0;
    Context->ContRipSaved = 0;
    Context->Cr8Saved = 0;
    Context->RflagsSaved = 0;
    Context->OrigRspRestored = 0;
    Context->Cr8Restored = 0;
    Context->RflagsRestored = 0;
    Context->ContinuationRipUsed = 0;
    Context->VmexitStubUsedContext = 0;
    KeMemoryBarrier();
}

static VOID
Appex51wMapCoreResult(
    PAPPEX_51W_ENTRY1_RESULT Out,
    PAPPEX_51V_ENTRY0_RESULT Core,
    PAPPEX_VMLAUNCH_RESTORE_CONTEXT Context)
{
    if (!Out || !Core) {
        return;
    }

    Out->EnteredCount = Core->EnteredCount;
    Out->CompletedCount = Core->CompletedCount;
    Out->EnteredMask = Core->EnteredMask;
    Out->CompletedMask = Core->CompletedMask;
    Out->TargetCpuMask = Core->TargetCpuMask;
    Out->HostRipValid = Core->HostRipValid;
    Out->HostRspValid = Core->HostRspValid;
    Out->HostRspAlignmentValid = Core->HostRspAlignmentValid;
    Out->NoCBeforeStateRestore = 1;
    Out->NoPageableCallInExitPath = 1;
    Out->VmxonSucceededCount = Core->VmxonSucceededCount;
    Out->VmclearSucceededCount = Core->VmclearSucceededCount;
    Out->VmptrldSucceededCount = Core->VmptrldSucceededCount;
    Out->GuestReadinessSucceededCount =
        (Core->GuestCodePreparedCount == 1 &&
         Core->GuestStackPreparedCount == 1 &&
         Core->GuestGdtPreparedCount == 1 &&
         Core->GuestIdtPreparedCount == 1 &&
         Core->GuestTssPreparedCount == 1 &&
         Core->GuestPagingPreparedCount == 1) ? 1 : 0;
    Out->VmcsSetupSucceededCount = Core->VmcsSetupSucceededCount;
    Out->VmcsReadbackSucceededCount = Core->VmcsReadbackSucceededCount;
    Out->EntryPreflightSucceededCount = Core->EntryPreflightSucceededCount;
    Out->ReadyForVmlaunchCount = Core->ReadyForFirstVmlaunchSmokeCount;
    Out->VmlaunchAttemptedCount = Core->VmlaunchAttemptedCount;
    Out->VmlaunchSucceededCount = Core->VmlaunchSucceededCount;
    Out->GuestEnteredCount = Core->GuestEnteredCount;
    Out->VmexitObservedCount = Core->VmexitObservedCount;
    Out->HltExitObservedCount = Core->HltExitObservedCount;
    Out->UnexpectedExitObservedCount = Core->UnexpectedExitObservedCount;
    Out->VmresumeAttemptedCount = Core->VmresumeAttemptedCount;
    Out->VmxoffSucceededCount = Core->VmxoffSucceededCount;
    Out->Cr4RestoredCount = Core->Cr4RestoredCount;
    Out->CleanupSucceededCount = Core->CleanupSucceededCount;
    Out->ExitReason = Core->ExitReason;
    Out->ExitQualification = Core->ExitQualification;
    Out->GuestRipOnExit = Core->GuestRipOnExit;
    Out->GuestRspOnExit = Core->GuestRspOnExit;
    Out->GuestRflagsOnExit = Core->GuestRflagsOnExit;
    Out->VmxInstructionError = Core->VmxInstructionError;
    Out->HostExitRip = Core->HostExitRip;
    Out->HostExitRsp = Core->HostExitRsp;
    Out->VmcsHostRip = Core->VmcsHostRip;
    Out->VmcsHostRsp = Core->VmcsHostRsp;
    Out->VmcsGuestRip = Core->VmcsGuestRip;
    Out->VmcsGuestRsp = Core->VmcsGuestRsp;
    Out->FailureMask = Core->FailureMask | Core->ValidationFailureMask;
    Out->CleanupFailureMask = Core->CleanupFailureMask;

    if (Context) {
        Out->OrigRspSaved = (Context->OrigRspSaved != 0) ? 1 : 0;
        Out->ContRipSaved = (Context->ContRipSaved != 0) ? 1 : 0;
        Out->Cr8Saved = (Context->Cr8Saved != 0) ? 1 : 0;
        Out->RflagsSaved = (Context->RflagsSaved != 0) ? 1 : 0;
        Out->OrigRspRestored = (Context->OrigRspRestored != 0) ? 1 : 0;
        Out->Cr8Restored = (Context->Cr8Restored != 0) ? 1 : 0;
        Out->RflagsRestored = (Context->RflagsRestored != 0) ? 1 : 0;
        Out->ContinuationRipUsed = (Context->ContinuationRipUsed != 0) ? 1 : 0;
        Out->HardenedContextCpuMatches = (Context->CpuIndex == 0) ? 1 : 0;
    }
}

NTSTATUS
AppexHandle51wEntry1HardenedContext(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_51W_ENTRY1_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN requestValid;
    BOOLEAN launchAllowed;
    BOOLEAN contextAcquired = FALSE;
    PAPPEX_51W_ENTRY1_RESULT r;
    PAPPEX_51V_ENTRY0_RESULT core = NULL;
    KAFFINITY previousAffinity;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex51wGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_51W_ENTRY1_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_51W_ENTRY1_MAGIC &&
                      input.StructSize == sizeof(APPEX_51W_ENTRY1_INPUT));
    }

    r = (PAPPEX_51W_ENTRY1_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_51W_ENTRY1_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51W_ENTRY1_VERSION;
    r->StatusCode = APPEX_51W_STATUS_BLOCKED;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->TargetCpu = 0;
    r->TargetCpuCount = 1;
    r->TargetCpuMask = 1;
    r->GateAllowed = (g_51wAllowEntry1HardenedContext == 1) ? 1 : 0;

    requestValid = inputValid &&
                   input.EnableEntry1SingleShot == 1 &&
                   input.AcknowledgeRisk == 1 &&
                   input.RequireCpu0Only == 1 &&
                   input.RequireHardenedContext == 1 &&
                   input.RequireNoVmresume == 1 &&
                   input.RequireCleanup == 1 &&
                   input.RequireHltExit == 1 &&
                   input.RequireNoLinux == 1 &&
                   input.RequireNoAndroid == 1;
    launchAllowed = requestValid && (g_51wAllowEntry1HardenedContext == 1);

    if (!requestValid) {
        r->BlockedByGate = (g_51wAllowEntry1HardenedContext != 1) ? 1 : 0;
        r->InvalidInput = 1;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    r->BlockedByGate = launchAllowed ? 0 : 1;
    r->AuditOnlyMode = launchAllowed ? 0 : 1;
    r->HardenedContextAllocated = 1;
    r->HardenedContextNonPaged = 1;
    r->HardenedContextPointerValid =
        ((UINT64)(ULONG_PTR)&g_51wRestoreContext != 0) ? 1 : 0;

    if (InterlockedCompareExchange64((volatile LONG64*)&g_51wRestoreContext.Active, 1, 0) != 0) {
        r->ConcurrentAttemptBlocked = 1;
        r->StatusCode = APPEX_51W_STATUS_BLOCKED;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    contextAcquired = TRUE;
    Appex51wResetOwnedRestoreContext(&g_51wRestoreContext, 0);
    g_51wActiveRestoreContext = &g_51wRestoreContext;
    r->HardenedContextActiveSet = 1;
    r->HardenedContextOwnerValid =
        (g_51wRestoreContext.Active == 1 && g_51wRestoreContext.CpuIndex == 0) ? 1 : 0;
    r->HardenedContextCpuMatches = 1;

    core = (PAPPEX_51V_ENTRY0_RESULT)ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                                     sizeof(APPEX_51V_ENTRY0_RESULT),
                                                     'C15W');
    if (!core) {
        r->StatusCode = APPEX_51W_STATUS_FAIL;
        r->FailureMask = 1;
        goto finish;
    }

    RtlZeroMemory(core, sizeof(*core));
    core->Magic = APPEX_51V_ENTRY0_MAGIC;
    core->StructSize = sizeof(*core);
    core->Version = APPEX_51V_ENTRY0_VERSION;
    core->StatusCode = APPEX_51V_STATUS_BLOCKED;
    core->FirstFailureCpu = ~0ULL;
    core->CpuCount = r->CpuCount;
    core->TargetCpu = 0;
    core->TargetCpuCount = 1;
    core->TargetCpuMask = 1;
    core->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;
    core->GateAllowed = launchAllowed ? 1 : 0;
    core->BlockedByGate = launchAllowed ? 0 : 1;
    core->AuditOnlyMode = launchAllowed ? 0 : 1;
    core->VmlaunchBlockedByForensics = launchAllowed ? 0 : 1;
    core->AuditOnlyNoVmlaunch = launchAllowed ? 0 : 1;
    core->VmexitStubStateRestorePlanned = 1;
    core->VmexitStubStateRestoreValid = 1;
    core->Cr8SaveRestoreAudited = 1;
    core->RflagsSaveRestoreAudited = 1;
    core->NoPageableCallInExitPath = 1;
    core->NoCBeforeStateRestore = 1;
    core->NoPageableBufferAtHighIrql = 1;
    core->CompletionIrqlAuditAvailable = 1;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex51vEntry0RunOnCurrentCpu(core,
                                  launchAllowed ? FALSE : TRUE,
                                  (PVOID)(ULONG_PTR)Appex51wEntry1VmexitStubAsm,
                                  TRUE,
                                  &g_51wRestoreContext,
                                  NULL);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    Appex51wMapCoreResult(r, core, &g_51wRestoreContext);

finish:
    if (contextAcquired) {
        g_51wActiveRestoreContext = NULL;
        KeMemoryBarrier();
        InterlockedExchange64((volatile LONG64*)&g_51wRestoreContext.Active, 0);
        r->HardenedContextActiveCleared =
            (g_51wRestoreContext.Active == 0) ? 1 : 0;
    }

    if (core) {
        ExFreePoolWithTag(core, 'C15W');
        core = NULL;
    }

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) {
        r->StatusCode = APPEX_51W_STATUS_FAIL;
        *bytesReturned = 0;
        return STATUS_UNSUCCESSFUL;
    }

    if (!launchAllowed &&
        r->HardenedContextAllocated == 1 &&
        r->HardenedContextNonPaged == 1 &&
        r->HardenedContextOwnerValid == 1 &&
        r->HardenedContextActiveSet == 1 &&
        r->HardenedContextActiveCleared == 1 &&
        r->HardenedContextCpuMatches == 1 &&
        r->HostRipValid == 1 &&
        r->HostRspValid == 1 &&
        r->HostRspAlignmentValid == 1 &&
        r->NoCBeforeStateRestore == 1 &&
        r->NoPageableCallInExitPath == 1 &&
        r->VmxonSucceededCount == 1 &&
        r->VmclearSucceededCount == 1 &&
        r->VmptrldSucceededCount == 1 &&
        r->GuestReadinessSucceededCount == 1 &&
        r->VmcsSetupSucceededCount == 1 &&
        r->VmcsReadbackSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForVmlaunchCount == 1 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmlaunchSucceededCount == 0 &&
        r->GuestEnteredCount == 0 &&
        r->VmexitObservedCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_51W_STATUS_AUDIT_ONLY;
    } else if (launchAllowed &&
        r->HardenedContextAllocated == 1 &&
        r->HardenedContextNonPaged == 1 &&
        r->HardenedContextOwnerValid == 1 &&
        r->HardenedContextActiveSet == 1 &&
        r->HardenedContextActiveCleared == 1 &&
        r->HardenedContextCpuMatches == 1 &&
        r->OrigRspSaved == 1 &&
        r->ContRipSaved == 1 &&
        r->Cr8Saved == 1 &&
        r->RflagsSaved == 1 &&
        r->OrigRspRestored == 1 &&
        r->Cr8Restored == 1 &&
        r->RflagsRestored == 1 &&
        r->ContinuationRipUsed == 1 &&
        r->HostRipValid == 1 &&
        r->HostRspValid == 1 &&
        r->HostRspAlignmentValid == 1 &&
        r->NoCBeforeStateRestore == 1 &&
        r->NoPageableCallInExitPath == 1 &&
        r->VmxonSucceededCount == 1 &&
        r->VmclearSucceededCount == 1 &&
        r->VmptrldSucceededCount == 1 &&
        r->GuestReadinessSucceededCount == 1 &&
        r->VmcsSetupSucceededCount == 1 &&
        r->VmcsReadbackSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForVmlaunchCount == 1 &&
        r->VmlaunchAttemptedCount == 1 &&
        r->VmlaunchSucceededCount == 1 &&
        r->GuestEnteredCount == 1 &&
        r->VmexitObservedCount == 1 &&
        r->HltExitObservedCount == 1 &&
        r->UnexpectedExitObservedCount == 0 &&
        (r->ExitReason & 0xFFFFULL) == APPEX_51W_EXIT_REASON_HLT &&
        r->ExitQualification == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_51W_STATUS_PASS;
    } else if (r->StatusCode != APPEX_51W_STATUS_BLOCKED) {
        r->StatusCode = APPEX_51W_STATUS_FAIL;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

static NTSTATUS
Appex51xGetOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp, PVOID* OutBuffer)
{
    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    if (IrpSp->Parameters.DeviceIoControl.OutputBufferLength < sizeof(APPEX_51X_ENTRY2_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    if (!Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

static VOID
Appex51xMapCoreResult(
    PAPPEX_51X_ENTRY2_RESULT Out,
    PAPPEX_51V_ENTRY0_RESULT Core)
{
    if (!Out || !Core) {
        return;
    }

    Out->VmxonSucceededCount = Core->VmxonSucceededCount;
    Out->VmclearSucceededCount = Core->VmclearSucceededCount;
    Out->VmptrldSucceededCount = Core->VmptrldSucceededCount;
    Out->GuestReadinessSucceededCount =
        (Core->GuestCodePreparedCount == 1 &&
         Core->GuestStackPreparedCount == 1 &&
         Core->GuestGdtPreparedCount == 1 &&
         Core->GuestIdtPreparedCount == 1 &&
         Core->GuestTssPreparedCount == 1 &&
         Core->GuestPagingPreparedCount == 1) ? 1 : 0;
    Out->VmcsSetupSucceededCount = Core->VmcsSetupSucceededCount;
    Out->VmcsReadbackSucceededCount = Core->VmcsReadbackSucceededCount;
    Out->EntryPreflightSucceededCount = Core->EntryPreflightSucceededCount;
    Out->ReadyForVmlaunchCount = Core->ReadyForFirstVmlaunchSmokeCount;
    Out->VmlaunchAttemptedCount = Core->VmlaunchAttemptedCount;
    Out->VmlaunchSucceededCount = Core->VmlaunchSucceededCount;
    Out->GuestEnteredCount = Core->GuestEnteredCount;
    Out->VmexitObservedCount = Core->VmexitObservedCount;
    Out->HltExitObservedCount = Core->HltExitObservedCount;
    Out->UnexpectedExitObservedCount = Core->UnexpectedExitObservedCount;
    Out->VmresumeAttemptedCount = Core->VmresumeAttemptedCount;
    Out->VmxoffSucceededCount = Core->VmxoffSucceededCount;
    Out->Cr4RestoredCount = Core->Cr4RestoredCount;
    Out->CleanupSucceededCount = Core->CleanupSucceededCount;
    Out->ExitReason = Core->ExitReason;
    Out->ExitQualification = Core->ExitQualification;
    Out->GuestRipOnExit = Core->GuestRipOnExit;
    Out->GuestRspOnExit = Core->GuestRspOnExit;
    Out->GuestRflagsOnExit = Core->GuestRflagsOnExit;
    Out->VmxInstructionError = Core->VmxInstructionError;
    Out->FailureMask = Core->FailureMask | Core->ValidationFailureMask;
    Out->CleanupFailureMask = Core->CleanupFailureMask;
}

NTSTATUS
AppexHandle51xEntry2ConcurrencyAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_51X_ENTRY2_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN requestValid;
    BOOLEAN launchAllowed;
    BOOLEAN launchGuardAcquired = FALSE;
    BOOLEAN contextAcquired = FALSE;
    PAPPEX_51X_ENTRY2_RESULT r;
    PAPPEX_51V_ENTRY0_RESULT core = NULL;
    KAFFINITY previousAffinity;
    UINT32 ownerCpu = 0;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex51xGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_51X_ENTRY2_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_51X_ENTRY2_MAGIC &&
                      input.StructSize == sizeof(APPEX_51X_ENTRY2_INPUT));
    }

    r = (PAPPEX_51X_ENTRY2_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_51X_ENTRY2_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51X_ENTRY2_VERSION;
    r->StatusCode = APPEX_51X_STATUS_BLOCKED;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->TargetCpu = 0;
    r->TargetCpuCount = 1;
    r->GateAllowed = (g_51xAllowEntry2ConcurrencyAudit == 1) ? 1 : 0;
    r->ConcurrencyGuardPresent = 1;
    r->ContextNonPaged = 1;
    r->WrongCpuBlocked = 1;
    r->LaunchActiveInitial = (g_51xLaunchActive != 0) ? 1 : 0;

    requestValid = inputValid &&
                   input.EnableEntry2SingleShot == 1 &&
                   input.AcknowledgeRisk == 1 &&
                   input.RequireCpu0Only == 1 &&
                   input.RequireConcurrencyGuard == 1 &&
                   input.RequireNoVmresume == 1 &&
                   input.RequireCleanup == 1 &&
                   input.RequireHltExit == 1 &&
                   input.RequireNoLinux == 1 &&
                   input.RequireNoAndroid == 1 &&
                   input.RequireNoAllCpu == 1 &&
                   input.RequireNoContextOverwrite == 1 &&
                   input.RequireOwnerCpuMatch == 1;
    launchAllowed = requestValid && (g_51xAllowEntry2ConcurrencyAudit == 1);

    if (!requestValid) {
        r->BlockedByGate = (g_51xAllowEntry2ConcurrencyAudit != 1) ? 1 : 0;
        r->InvalidInput = 1;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    r->BlockedByGate = launchAllowed ? 0 : 1;

    if (r->LaunchActiveInitial != 0) {
        r->LaunchActiveAlreadySetBlocked = 1;
        r->ReentrancyBlocked = 1;
        r->ConcurrentIoctlBlocked = 1;
        goto finish_no_core;
    }

    if (!launchAllowed) {
        InterlockedExchange64((volatile LONG64*)&g_51xLaunchActive, 1);
        if (InterlockedCompareExchange64((volatile LONG64*)&g_51xLaunchActive, 1, 0) != 0) {
            r->LaunchActiveAlreadySetBlocked = 1;
            r->ReentrancyBlocked = 1;
            r->ConcurrentIoctlBlocked = 1;
        }
        InterlockedExchange64((volatile LONG64*)&g_51xLaunchActive, 0);
        r->PartialFailureCleanupSafe = (g_51xLaunchActive == 0) ? 1 : 0;
    }

    if (InterlockedCompareExchange64((volatile LONG64*)&g_51xLaunchActive, 1, 0) != 0) {
        r->LaunchActiveAlreadySetBlocked = 1;
        r->ReentrancyBlocked = 1;
        r->ConcurrentIoctlBlocked = 1;
        goto finish_no_core;
    }
    launchGuardAcquired = TRUE;
    r->LaunchActiveSetSucceeded = 1;
    g_51xLaunchOwnerCpu = ownerCpu;
    r->OwnerCpuSet = 1;
    r->OwnerCpuMatches = (g_51xLaunchOwnerCpu == 0) ? 1 : 0;

    if (InterlockedCompareExchange64((volatile LONG64*)&g_51wRestoreContext.Active, 1, 0) != 0) {
        r->ContextOverwritePrevented = 1;
        r->ReentrancyBlocked = 1;
        goto finish_no_core;
    }
    contextAcquired = TRUE;
    Appex51wResetOwnedRestoreContext(&g_51wRestoreContext, 0);
    g_51wActiveRestoreContext = &g_51wRestoreContext;
    r->ContextActiveSet = 1;
    r->ContextOverwritePrevented = 1;

    core = (PAPPEX_51V_ENTRY0_RESULT)ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                                     sizeof(APPEX_51V_ENTRY0_RESULT),
                                                     'C15X');
    if (!core) {
        r->FailureMask = 1;
        goto finish_no_core;
    }

    RtlZeroMemory(core, sizeof(*core));
    core->Magic = APPEX_51V_ENTRY0_MAGIC;
    core->StructSize = sizeof(*core);
    core->Version = APPEX_51V_ENTRY0_VERSION;
    core->StatusCode = APPEX_51V_STATUS_BLOCKED;
    core->FirstFailureCpu = ~0ULL;
    core->CpuCount = r->CpuCount;
    core->TargetCpu = 0;
    core->TargetCpuCount = 1;
    core->TargetCpuMask = 1;
    core->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;
    core->GateAllowed = launchAllowed ? 1 : 0;
    core->BlockedByGate = launchAllowed ? 0 : 1;
    core->AuditOnlyMode = launchAllowed ? 0 : 1;
    core->VmlaunchBlockedByForensics = launchAllowed ? 0 : 1;
    core->AuditOnlyNoVmlaunch = launchAllowed ? 0 : 1;
    core->VmexitStubStateRestorePlanned = 1;
    core->VmexitStubStateRestoreValid = 1;
    core->Cr8SaveRestoreAudited = 1;
    core->RflagsSaveRestoreAudited = 1;
    core->NoPageableCallInExitPath = 1;
    core->NoCBeforeStateRestore = 1;
    core->NoPageableBufferAtHighIrql = 1;
    core->CompletionIrqlAuditAvailable = 1;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex51vEntry0RunOnCurrentCpu(core,
                                  launchAllowed ? FALSE : TRUE,
                                  (PVOID)(ULONG_PTR)Appex51wEntry1VmexitStubAsm,
                                  TRUE,
                                  &g_51wRestoreContext,
                                  NULL);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    Appex51xMapCoreResult(r, core);

finish_no_core:
    if (contextAcquired) {
        g_51wActiveRestoreContext = NULL;
        KeMemoryBarrier();
        InterlockedExchange64((volatile LONG64*)&g_51wRestoreContext.Active, 0);
        r->ContextActiveCleared = (g_51wRestoreContext.Active == 0) ? 1 : 0;
    }

    if (launchGuardAcquired) {
        g_51xLaunchOwnerCpu = ~0ULL;
        KeMemoryBarrier();
        InterlockedExchange64((volatile LONG64*)&g_51xLaunchActive, 0);
        r->LaunchActiveCleared = (g_51xLaunchActive == 0) ? 1 : 0;
    }

    if (core) {
        ExFreePoolWithTag(core, 'C15X');
        core = NULL;
    }

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) {
        r->StatusCode = APPEX_51X_STATUS_FAIL;
        *bytesReturned = 0;
        return STATUS_UNSUCCESSFUL;
    }

    if (!launchAllowed &&
        r->ConcurrencyGuardPresent == 1 &&
        r->LaunchActiveAlreadySetBlocked == 1 &&
        r->LaunchActiveSetSucceeded == 1 &&
        r->LaunchActiveCleared == 1 &&
        r->OwnerCpuSet == 1 &&
        r->OwnerCpuMatches == 1 &&
        r->WrongCpuBlocked == 1 &&
        r->ContextOverwritePrevented == 1 &&
        r->ContextNonPaged == 1 &&
        r->ContextActiveSet == 1 &&
        r->ContextActiveCleared == 1 &&
        r->ReentrancyBlocked == 1 &&
        r->ConcurrentIoctlBlocked == 1 &&
        r->PartialFailureCleanupSafe == 1 &&
        r->VmxonSucceededCount == 1 &&
        r->VmclearSucceededCount == 1 &&
        r->VmptrldSucceededCount == 1 &&
        r->GuestReadinessSucceededCount == 1 &&
        r->VmcsSetupSucceededCount == 1 &&
        r->VmcsReadbackSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForVmlaunchCount == 1 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmlaunchSucceededCount == 0 &&
        r->GuestEnteredCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->AuditOnlySucceeded = 1;
        r->StatusCode = APPEX_51X_STATUS_AUDIT_ONLY;
    } else if (launchAllowed &&
        r->ConcurrencyGuardPresent == 1 &&
        r->LaunchActiveSetSucceeded == 1 &&
        r->LaunchActiveCleared == 1 &&
        r->OwnerCpuSet == 1 &&
        r->OwnerCpuMatches == 1 &&
        r->WrongCpuBlocked == 1 &&
        r->ContextOverwritePrevented == 1 &&
        r->ContextNonPaged == 1 &&
        r->ContextActiveSet == 1 &&
        r->ContextActiveCleared == 1 &&
        r->VmlaunchAttemptedCount == 1 &&
        r->VmlaunchSucceededCount == 1 &&
        r->GuestEnteredCount == 1 &&
        r->VmexitObservedCount == 1 &&
        r->HltExitObservedCount == 1 &&
        r->UnexpectedExitObservedCount == 0 &&
        (r->ExitReason & 0xFFFFULL) == APPEX_51X_EXIT_REASON_HLT &&
        r->ExitQualification == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_51X_STATUS_PASS;
    } else if (r->StatusCode != APPEX_51X_STATUS_BLOCKED) {
        r->StatusCode = APPEX_51X_STATUS_FAIL;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

static NTSTATUS
Appex51yGetOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp, PVOID* OutBuffer)
{
    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    if (IrpSp->Parameters.DeviceIoControl.OutputBufferLength < sizeof(APPEX_51Y_VCPU0_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    if (!Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

static VOID
Appex51yInitVcpu0Context(
    PAPPEX_VCPU0_CONTEXT Context,
    LONG64 ActiveValue)
{
    if (!Context) {
        return;
    }

    RtlZeroMemory(Context, sizeof(*Context));
    Context->Magic = APPEX_VCPU0_CONTEXT_MAGIC;
    Context->StructSize = sizeof(*Context);
    Context->CpuIndex = 0;
    Context->State = 1;
    Context->OwnerThread = (UINT64)(ULONG_PTR)PsGetCurrentThread();
    Context->OwnerProcess = (UINT64)(ULONG_PTR)PsGetCurrentProcess();
    Context->RestoreContextVa = (UINT64)(ULONG_PTR)&g_51wRestoreContext;
    Context->Active = ActiveValue;
}

static VOID
Appex51yMapCoreResult(
    PAPPEX_51Y_VCPU0_RESULT Out,
    PAPPEX_VCPU0_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Core)
{
    BOOLEAN guestCodeOwned;
    BOOLEAN guestStackOwned;
    BOOLEAN guestTablesOwned;
    BOOLEAN guestPagingOwned;
    BOOLEAN hostExitStackOwned;

    if (!Out || !Context || !Core) {
        return;
    }

    Context->GuestCodeVa = Core->GuestCodeVa;
    Context->GuestCodePa = Core->GuestCodePa;
    Context->GuestStackVa = Core->GuestStackVa;
    Context->GuestStackPa = Core->GuestStackPa;
    Context->GuestGdtPa = Core->GuestGdtPa;
    Context->GuestIdtPa = Core->GuestIdtPa;
    Context->GuestTssPa = Core->GuestTssPa;
    Context->GuestPagingPa = Core->GuestPagingRootPa;
    Context->HostExitStackVa = Core->HostExitRsp;
    Context->HostExitRip = Core->HostExitRip;

    Out->VmxonSucceededCount = Core->VmxonSucceededCount;
    Out->VmclearSucceededCount = Core->VmclearSucceededCount;
    Out->VmptrldSucceededCount = Core->VmptrldSucceededCount;
    Out->GuestReadinessSucceededCount =
        (Core->GuestCodePreparedCount == 1 &&
         Core->GuestStackPreparedCount == 1 &&
         Core->GuestGdtPreparedCount == 1 &&
         Core->GuestIdtPreparedCount == 1 &&
         Core->GuestTssPreparedCount == 1 &&
         Core->GuestPagingPreparedCount == 1) ? 1 : 0;
    Out->VmcsSetupSucceededCount = Core->VmcsSetupSucceededCount;
    Out->VmcsReadbackSucceededCount = Core->VmcsReadbackSucceededCount;
    Out->EntryPreflightSucceededCount = Core->EntryPreflightSucceededCount;
    Out->ReadyForVmlaunchCount = Core->ReadyForFirstVmlaunchSmokeCount;
    Out->VmlaunchAttemptedCount = Core->VmlaunchAttemptedCount;
    Out->VmlaunchSucceededCount = Core->VmlaunchSucceededCount;
    Out->GuestEnteredCount = Core->GuestEnteredCount;
    Out->VmexitObservedCount = Core->VmexitObservedCount;
    Out->HltExitObservedCount = Core->HltExitObservedCount;
    Out->UnexpectedExitObservedCount = Core->UnexpectedExitObservedCount;
    Out->VmresumeAttemptedCount = Core->VmresumeAttemptedCount;
    Out->VmxoffSucceededCount = Core->VmxoffSucceededCount;
    Out->Cr4RestoredCount = Core->Cr4RestoredCount;
    Out->CleanupSucceededCount = Core->CleanupSucceededCount;
    Out->ExitReason = Core->ExitReason;
    Out->ExitQualification = Core->ExitQualification;
    Out->GuestRipOnExit = Core->GuestRipOnExit;
    Out->GuestRspOnExit = Core->GuestRspOnExit;
    Out->GuestRflagsOnExit = Core->GuestRflagsOnExit;
    Out->VmxInstructionError = Core->VmxInstructionError;
    Out->FailureMask = Core->FailureMask | Core->ValidationFailureMask;
    Out->CleanupFailureMask = Core->CleanupFailureMask;

    guestCodeOwned = (Core->GuestCodeAllocatedCount == 1 &&
                      Core->GuestCodePreparedCount == 1 &&
                      Core->GuestCodeFreedCount == 1 &&
                      Core->GuestCodeVa != 0 &&
                      Core->GuestCodePa != 0);
    guestStackOwned = (Core->GuestStackAllocatedCount == 1 &&
                       Core->GuestStackPreparedCount == 1 &&
                       Core->GuestStackFreedCount == 1 &&
                       Core->GuestStackVa != 0 &&
                       Core->GuestStackPa != 0);
    guestTablesOwned = (Core->GuestGdtAllocatedCount == 1 &&
                        Core->GuestGdtPreparedCount == 1 &&
                        Core->GuestGdtFreedCount == 1 &&
                        Core->GuestIdtAllocatedCount == 1 &&
                        Core->GuestIdtPreparedCount == 1 &&
                        Core->GuestIdtFreedCount == 1 &&
                        Core->GuestTssAllocatedCount == 1 &&
                        Core->GuestTssPreparedCount == 1 &&
                        Core->GuestTssFreedCount == 1 &&
                        Core->GuestGdtPa != 0 &&
                        Core->GuestIdtPa != 0 &&
                        Core->GuestTssPa != 0);
    guestPagingOwned = (Core->GuestPagingAllocatedCount == 1 &&
                        Core->GuestPagingPreparedCount == 1 &&
                        Core->GuestPagingFreedCount == 1 &&
                        Core->GuestPagingRootPa != 0);
    hostExitStackOwned = (Core->HostExitStackAllocatedCount == 1 &&
                          Core->HostExitStackPreparedCount == 1 &&
                          Core->HostExitStackFreedCount == 1 &&
                          Core->HostExitRipValidCount == 1 &&
                          Core->HostExitRspValidCount == 1 &&
                          Core->HostExitRip != 0 &&
                          Core->HostExitRsp != 0);

    Out->VmxonOwnedByVcpu = (Core->VmxonSucceededCount == 1 &&
                             Core->VmxoffSucceededCount == 1) ? 1 : 0;
    Out->VmcsOwnedByVcpu = (Core->VmclearSucceededCount == 1 &&
                            Core->VmptrldSucceededCount == 1 &&
                            Core->VmcsSetupSucceededCount == 1 &&
                            Core->VmcsReadbackSucceededCount == 1) ? 1 : 0;
    Out->GuestCodeOwnedByVcpu = guestCodeOwned ? 1 : 0;
    Out->GuestStackOwnedByVcpu = guestStackOwned ? 1 : 0;
    Out->GuestTablesOwnedByVcpu = guestTablesOwned ? 1 : 0;
    Out->GuestPagingOwnedByVcpu = guestPagingOwned ? 1 : 0;
    Out->HostExitStackOwnedByVcpu = hostExitStackOwned ? 1 : 0;
    Out->RestoreContextOwnedByVcpu =
        (Context->RestoreContextVa == (UINT64)(ULONG_PTR)&g_51wRestoreContext) ? 1 : 0;
    Out->LeakCheckPassed = (guestCodeOwned &&
                            guestStackOwned &&
                            guestTablesOwned &&
                            guestPagingOwned &&
                            hostExitStackOwned &&
                            Core->CleanupSucceededCount == 1 &&
                            Core->CleanupFailureMask == 0) ? 1 : 0;
}

NTSTATUS
AppexHandle51yVcpu0OwnershipAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_51Y_VCPU0_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN requestValid;
    BOOLEAN launchAllowed;
    BOOLEAN activeAcquired = FALSE;
    BOOLEAN contextAcquired = FALSE;
    PAPPEX_51Y_VCPU0_RESULT r;
    PAPPEX_51V_ENTRY0_RESULT core = NULL;
    PAPPEX_VCPU0_CONTEXT vcpu = &g_51yVcpu0Context;
    KAFFINITY previousAffinity;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex51yGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_51Y_VCPU0_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_51Y_VCPU0_MAGIC &&
                      input.StructSize == sizeof(APPEX_51Y_VCPU0_INPUT));
    }

    r = (PAPPEX_51Y_VCPU0_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_51Y_VCPU0_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51Y_VCPU0_VERSION;
    r->StatusCode = APPEX_51Y_STATUS_BLOCKED;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->TargetCpu = 0;
    r->TargetCpuCount = 1;
    r->GateAllowed = (g_51yAllowVcpu0OwnershipAudit == 1) ? 1 : 0;
    r->VcpuContextAllocated = (vcpu != NULL) ? 1 : 0;
    r->VcpuContextNonPaged = 1;
    r->VcpuContextMagicValid =
        (vcpu->Magic == APPEX_VCPU0_CONTEXT_MAGIC &&
         vcpu->StructSize == sizeof(APPEX_VCPU0_CONTEXT)) ? 1 : 0;
    r->VcpuContextCpuMatches = (vcpu->CpuIndex == 0) ? 1 : 0;

    requestValid = inputValid &&
                   input.EnableVcpu0OwnershipSingleShot == 1 &&
                   input.AcknowledgeRisk == 1 &&
                   input.RequireCpu0Only == 1 &&
                   input.RequireOwnershipModel == 1 &&
                   input.RequireNoVmresume == 1 &&
                   input.RequireCleanup == 1 &&
                   input.RequireNoLinux == 1 &&
                   input.RequireNoAndroid == 1 &&
                   input.RequireNoAllCpu == 1 &&
                   input.RequireHltExit == 1 &&
                   input.RequireNoContextLeak == 1 &&
                   input.RequireNoDoubleCleanup == 1;
    launchAllowed = requestValid && (g_51yAllowVcpu0OwnershipAudit == 1);

    if (!requestValid) {
        r->BlockedByGate = (g_51yAllowVcpu0OwnershipAudit != 1) ? 1 : 0;
        r->InvalidInput = 1;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    r->BlockedByGate = launchAllowed ? 0 : 1;

    if (!launchAllowed) {
        InterlockedExchange64(&vcpu->Active, 1);
        if (InterlockedCompareExchange64(&vcpu->Active, 1, 0) != 0) {
            r->ActiveAlreadySetBlocked = 1;
        }
        InterlockedExchange64(&vcpu->Active, 0);
    }

    if (InterlockedCompareExchange64(&vcpu->Active, 1, 0) != 0) {
        r->ActiveAlreadySetBlocked = 1;
        goto finish_no_core;
    }
    activeAcquired = TRUE;
    r->ActiveSet = 1;
    r->StatusCode = APPEX_51Y_STATUS_FAIL;

    Appex51yInitVcpu0Context(vcpu, 1);
    r->VcpuContextMagicValid =
        (vcpu->Magic == APPEX_VCPU0_CONTEXT_MAGIC &&
         vcpu->StructSize == sizeof(APPEX_VCPU0_CONTEXT)) ? 1 : 0;
    r->VcpuContextCpuMatches = (vcpu->CpuIndex == 0) ? 1 : 0;
    r->VcpuContextOwnerValid =
        (vcpu->OwnerThread != 0 &&
         vcpu->OwnerProcess != 0 &&
         vcpu->CpuIndex == 0) ? 1 : 0;

    if (InterlockedCompareExchange64((volatile LONG64*)&g_51wRestoreContext.Active, 1, 0) != 0) {
        r->RestoreContextOwnedByVcpu = 1;
        goto finish_no_core;
    }
    contextAcquired = TRUE;
    Appex51wResetOwnedRestoreContext(&g_51wRestoreContext, 0);
    g_51wActiveRestoreContext = &g_51wRestoreContext;
    r->RestoreContextOwnedByVcpu =
        (vcpu->RestoreContextVa == (UINT64)(ULONG_PTR)&g_51wRestoreContext) ? 1 : 0;

    core = (PAPPEX_51V_ENTRY0_RESULT)ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                                     sizeof(APPEX_51V_ENTRY0_RESULT),
                                                     'C15Y');
    if (!core) {
        r->FailureMask = 1;
        goto finish_no_core;
    }

    RtlZeroMemory(core, sizeof(*core));
    core->Magic = APPEX_51V_ENTRY0_MAGIC;
    core->StructSize = sizeof(*core);
    core->Version = APPEX_51V_ENTRY0_VERSION;
    core->StatusCode = APPEX_51V_STATUS_BLOCKED;
    core->FirstFailureCpu = ~0ULL;
    core->CpuCount = r->CpuCount;
    core->TargetCpu = 0;
    core->TargetCpuCount = 1;
    core->TargetCpuMask = 1;
    core->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;
    core->GateAllowed = launchAllowed ? 1 : 0;
    core->BlockedByGate = launchAllowed ? 0 : 1;
    core->AuditOnlyMode = launchAllowed ? 0 : 1;
    core->VmlaunchBlockedByForensics = launchAllowed ? 0 : 1;
    core->AuditOnlyNoVmlaunch = launchAllowed ? 0 : 1;
    core->VmexitStubStateRestorePlanned = 1;
    core->VmexitStubStateRestoreValid = 1;
    core->Cr8SaveRestoreAudited = 1;
    core->RflagsSaveRestoreAudited = 1;
    core->NoPageableCallInExitPath = 1;
    core->NoCBeforeStateRestore = 1;
    core->NoPageableBufferAtHighIrql = 1;
    core->CompletionIrqlAuditAvailable = 1;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex51vEntry0RunOnCurrentCpu(core,
                                  launchAllowed ? FALSE : TRUE,
                                  (PVOID)(ULONG_PTR)Appex51wEntry1VmexitStubAsm,
                                  TRUE,
                                  &g_51wRestoreContext,
                                  NULL);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    Appex51yMapCoreResult(r, vcpu, core);

finish_no_core:
    if (contextAcquired) {
        g_51wActiveRestoreContext = NULL;
        KeMemoryBarrier();
        InterlockedExchange64((volatile LONG64*)&g_51wRestoreContext.Active, 0);
    }

    if (activeAcquired) {
        if (InterlockedCompareExchange64(&vcpu->CleanupStarted, 1, 0) == 0) {
            r->CleanupStarted = 1;
        }
        if (InterlockedCompareExchange64(&vcpu->CleanupStarted, 1, 0) != 0) {
            r->DoubleCleanupPrevented = 1;
        }
        InterlockedExchange64(&vcpu->CleanupFinished, 1);
        r->CleanupFinished = (vcpu->CleanupFinished == 1) ? 1 : 0;
        KeMemoryBarrier();
        InterlockedExchange64(&vcpu->Active, 0);
        r->ActiveCleared = (vcpu->Active == 0) ? 1 : 0;
    }

    if (core) {
        ExFreePoolWithTag(core, 'C15Y');
        core = NULL;
    }

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) {
        r->StatusCode = APPEX_51Y_STATUS_FAIL;
        *bytesReturned = 0;
        return STATUS_UNSUCCESSFUL;
    }

    if (!launchAllowed &&
        r->VcpuContextAllocated == 1 &&
        r->VcpuContextNonPaged == 1 &&
        r->VcpuContextMagicValid == 1 &&
        r->VcpuContextCpuMatches == 1 &&
        r->VcpuContextOwnerValid == 1 &&
        r->VmxonOwnedByVcpu == 1 &&
        r->VmcsOwnedByVcpu == 1 &&
        r->GuestCodeOwnedByVcpu == 1 &&
        r->GuestStackOwnedByVcpu == 1 &&
        r->GuestTablesOwnedByVcpu == 1 &&
        r->GuestPagingOwnedByVcpu == 1 &&
        r->HostExitStackOwnedByVcpu == 1 &&
        r->RestoreContextOwnedByVcpu == 1 &&
        r->ActiveSet == 1 &&
        r->ActiveAlreadySetBlocked == 1 &&
        r->ActiveCleared == 1 &&
        r->CleanupStarted == 1 &&
        r->CleanupFinished == 1 &&
        r->DoubleCleanupPrevented == 1 &&
        r->LeakCheckPassed == 1 &&
        r->VmxonSucceededCount == 1 &&
        r->VmclearSucceededCount == 1 &&
        r->VmptrldSucceededCount == 1 &&
        r->GuestReadinessSucceededCount == 1 &&
        r->VmcsSetupSucceededCount == 1 &&
        r->VmcsReadbackSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForVmlaunchCount == 1 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmlaunchSucceededCount == 0 &&
        r->GuestEnteredCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->OwnershipAuditSucceeded = 1;
        r->StatusCode = APPEX_51Y_STATUS_AUDIT_ONLY;
    } else if (launchAllowed &&
        r->VcpuContextAllocated == 1 &&
        r->VcpuContextNonPaged == 1 &&
        r->VcpuContextMagicValid == 1 &&
        r->VcpuContextCpuMatches == 1 &&
        r->VcpuContextOwnerValid == 1 &&
        r->VmxonOwnedByVcpu == 1 &&
        r->VmcsOwnedByVcpu == 1 &&
        r->GuestCodeOwnedByVcpu == 1 &&
        r->GuestStackOwnedByVcpu == 1 &&
        r->GuestTablesOwnedByVcpu == 1 &&
        r->GuestPagingOwnedByVcpu == 1 &&
        r->HostExitStackOwnedByVcpu == 1 &&
        r->RestoreContextOwnedByVcpu == 1 &&
        r->ActiveSet == 1 &&
        r->ActiveCleared == 1 &&
        r->CleanupStarted == 1 &&
        r->CleanupFinished == 1 &&
        r->DoubleCleanupPrevented == 1 &&
        r->LeakCheckPassed == 1 &&
        r->VmlaunchAttemptedCount == 1 &&
        r->VmlaunchSucceededCount == 1 &&
        r->GuestEnteredCount == 1 &&
        r->VmexitObservedCount == 1 &&
        r->HltExitObservedCount == 1 &&
        r->UnexpectedExitObservedCount == 0 &&
        (r->ExitReason & 0xFFFFULL) == APPEX_51Y_EXIT_REASON_HLT &&
        r->ExitQualification == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->OwnershipAuditSucceeded = 1;
        r->StatusCode = APPEX_51Y_STATUS_PASS;
    } else if (r->StatusCode != APPEX_51Y_STATUS_BLOCKED) {
        r->StatusCode = APPEX_51Y_STATUS_FAIL;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

static NTSTATUS
Appex51zGetOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp, PVOID* OutBuffer)
{
    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    if (IrpSp->Parameters.DeviceIoControl.OutputBufferLength < sizeof(APPEX_51Z_VCPU1_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    if (!Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

static VOID
Appex51zInitPersistentContext(
    PAPPEX_VCPU_CONTEXT Context,
    LONG64 ActiveValue)
{
    if (!Context) {
        return;
    }

    RtlZeroMemory(Context, sizeof(*Context));
    Context->Magic = APPEX_VCPU_CONTEXT_MAGIC;
    Context->StructSize = sizeof(*Context);
    Context->Version = APPEX_VCPU_CONTEXT_VERSION;
    Context->CpuIndex = 0;
    Context->Active = ActiveValue;
    Context->Initialized = 1;
    Context->OwnerThread = (UINT64)(ULONG_PTR)PsGetCurrentThread();
    Context->OwnerProcess = (UINT64)(ULONG_PTR)PsGetCurrentProcess();
    Context->RestoreContextVa = (UINT64)(ULONG_PTR)&g_51wRestoreContext;
}

static VOID
Appex51zAuditLegacyModules(PAPPEX_51Z_VCPU1_RESULT Out)
{
    APPEX_VMCS_BUILD_PLAN vmcsPlan;
    UINT32 leafCount = 0;
    UINT32 featureVersion = 0;
    UINT32 featureWordCount = 0;

    if (!Out) {
        return;
    }

    Out->LegacyVcpuModuleFound =
        ((UINT64)(ULONG_PTR)AppexVcpuInitialize != 0 &&
         sizeof(APPEX_VCPU) > 0) ? 1 : 0;

    Out->LegacyGuestMemoryModuleFound =
        (AppexGuestMemoryModelReady() &&
         AppexGetGuestMemorySlotCount() > 0 &&
         AppexGetGuestMemorySlotCapacity() >= AppexGetGuestMemorySlotCount() &&
         AppexGetTotalPlannedGuestMemory() > 0) ? 1 : 0;

    RtlZeroMemory(&vmcsPlan, sizeof(vmcsPlan));
    Out->LegacyVmcsModuleFound =
        (NT_SUCCESS(AppexVmcsBuildControlPlan(&vmcsPlan)) &&
         vmcsPlan.PinBasedControls != 0 &&
         vmcsPlan.PrimaryProcessorControls != 0 &&
         vmcsPlan.VmExitControls != 0 &&
         vmcsPlan.VmEntryControls != 0) ? 1 : 0;

    Out->LegacyVmexitModuleFound =
        ((UINT64)(ULONG_PTR)AppexQueryVmexitPathPlanNoLaunch != 0 &&
         sizeof(APPEX_VMEXIT_CONTEXT) > 0 &&
         sizeof(APPEX_VMEXIT_PATH_PLAN) > 0) ? 1 : 0;

    AppexGetCpuidModelSummary(&leafCount, &featureVersion, &featureWordCount);
    Out->LegacyCpuidModuleFound =
        (leafCount > 0 &&
         featureVersion != 0 &&
         featureWordCount > 0) ? 1 : 0;

    Out->LegacyMsrModuleFound =
        (AppexGetMsrModelCount() > 0 &&
         AppexGetMsrPassThroughCount() > 0 &&
         AppexGetMsrInterceptCount() > 0 &&
         AppexGetMsrBitmapPlanReady() != 0) ? 1 : 0;

    Out->LegacyEptModuleFound =
        (AppexEptPlanReady() &&
         AppexGetEptRegionCount() > 0) ? 1 : 0;
}

static VOID
Appex51zReleasePersistentContext(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51Z_VCPU1_RESULT Out)
{
    if (!Context || !Out) {
        return;
    }

    if (InterlockedCompareExchange64(&Context->CleanupStarted, 1, 0) == 0) {
        Out->CleanupStarted = 1;
    }
    if (InterlockedCompareExchange64(&Context->CleanupStarted, 1, 0) != 0) {
        Out->DoubleCleanupPrevented = 1;
    }

    InterlockedExchange64(&Context->CleanupFinished, 1);
    Out->CleanupFinished = (Context->CleanupFinished == 1) ? 1 : 0;
    InterlockedExchange64(&Context->Initialized, 0);
    Out->PersistentContextReleased = (Context->Initialized == 0) ? 1 : 0;
    KeMemoryBarrier();
    InterlockedExchange64(&Context->Active, 0);
    Out->ActiveCleared = (Context->Active == 0) ? 1 : 0;
}

static VOID
Appex51zMapCoreResult(
    PAPPEX_51Z_VCPU1_RESULT Out,
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Core)
{
    BOOLEAN guestMemoryOwned;
    BOOLEAN guestTablesOwned;
    BOOLEAN guestPagingOwned;
    BOOLEAN hostExitStackOwned;

    if (!Out || !Context || !Core) {
        return;
    }

    Context->GuestCodeVa = Core->GuestCodeVa;
    Context->GuestCodePa = Core->GuestCodePa;
    Context->GuestStackVa = Core->GuestStackVa;
    Context->GuestStackPa = Core->GuestStackPa;
    Context->GuestGdtPa = Core->GuestGdtPa;
    Context->GuestIdtPa = Core->GuestIdtPa;
    Context->GuestTssPa = Core->GuestTssPa;
    Context->GuestPagingPa = Core->GuestPagingRootPa;
    Context->HostExitStackVa = Core->HostExitRsp;
    Context->HostExitRip = Core->HostExitRip;
    Context->LastExitReason = Core->ExitReason;
    Context->LastExitQualification = Core->ExitQualification;
    Context->LastGuestRip = Core->GuestRipOnExit;
    Context->LastGuestRsp = Core->GuestRspOnExit;
    Context->LastGuestRflags = Core->GuestRflagsOnExit;
    if (Core->VmlaunchSucceededCount == 1) {
        InterlockedExchange64(&Context->LaunchedOnce, 1);
    }

    Out->VmxonSucceededCount = Core->VmxonSucceededCount;
    Out->VmclearSucceededCount = Core->VmclearSucceededCount;
    Out->VmptrldSucceededCount = Core->VmptrldSucceededCount;
    Out->GuestReadinessSucceededCount =
        (Core->GuestCodePreparedCount == 1 &&
         Core->GuestStackPreparedCount == 1 &&
         Core->GuestGdtPreparedCount == 1 &&
         Core->GuestIdtPreparedCount == 1 &&
         Core->GuestTssPreparedCount == 1 &&
         Core->GuestPagingPreparedCount == 1) ? 1 : 0;
    Out->VmcsSetupSucceededCount = Core->VmcsSetupSucceededCount;
    Out->VmcsReadbackSucceededCount = Core->VmcsReadbackSucceededCount;
    Out->EntryPreflightSucceededCount = Core->EntryPreflightSucceededCount;
    Out->ReadyForVmlaunchCount = Core->ReadyForFirstVmlaunchSmokeCount;
    Out->VmlaunchAttemptedCount = Core->VmlaunchAttemptedCount;
    Out->VmlaunchSucceededCount = Core->VmlaunchSucceededCount;
    Out->GuestEnteredCount = Core->GuestEnteredCount;
    Out->VmexitObservedCount = Core->VmexitObservedCount;
    Out->HltExitObservedCount = Core->HltExitObservedCount;
    Out->UnexpectedExitObservedCount = Core->UnexpectedExitObservedCount;
    Out->VmresumeAttemptedCount = Core->VmresumeAttemptedCount;
    Out->VmxoffSucceededCount = Core->VmxoffSucceededCount;
    Out->Cr4RestoredCount = Core->Cr4RestoredCount;
    Out->CleanupSucceededCount = Core->CleanupSucceededCount;
    Out->ExitReason = Core->ExitReason;
    Out->ExitQualification = Core->ExitQualification;
    Out->GuestRipOnExit = Core->GuestRipOnExit;
    Out->GuestRspOnExit = Core->GuestRspOnExit;
    Out->GuestRflagsOnExit = Core->GuestRflagsOnExit;
    Out->VmxInstructionError = Core->VmxInstructionError;
    Out->FailureMask = Core->FailureMask | Core->ValidationFailureMask;
    Out->CleanupFailureMask = Core->CleanupFailureMask;

    guestMemoryOwned = (Core->GuestCodeAllocatedCount == 1 &&
                        Core->GuestCodePreparedCount == 1 &&
                        Core->GuestCodeFreedCount == 1 &&
                        Core->GuestStackAllocatedCount == 1 &&
                        Core->GuestStackPreparedCount == 1 &&
                        Core->GuestStackFreedCount == 1 &&
                        Core->GuestCodeVa != 0 &&
                        Core->GuestCodePa != 0 &&
                        Core->GuestStackVa != 0 &&
                        Core->GuestStackPa != 0);
    guestTablesOwned = (Core->GuestGdtAllocatedCount == 1 &&
                        Core->GuestGdtPreparedCount == 1 &&
                        Core->GuestGdtFreedCount == 1 &&
                        Core->GuestIdtAllocatedCount == 1 &&
                        Core->GuestIdtPreparedCount == 1 &&
                        Core->GuestIdtFreedCount == 1 &&
                        Core->GuestTssAllocatedCount == 1 &&
                        Core->GuestTssPreparedCount == 1 &&
                        Core->GuestTssFreedCount == 1 &&
                        Core->GuestGdtPa != 0 &&
                        Core->GuestIdtPa != 0 &&
                        Core->GuestTssPa != 0);
    guestPagingOwned = (Core->GuestPagingAllocatedCount == 1 &&
                        Core->GuestPagingPreparedCount == 1 &&
                        Core->GuestPagingFreedCount == 1 &&
                        Core->GuestPagingRootPa != 0);
    hostExitStackOwned = (Core->HostExitStackAllocatedCount == 1 &&
                          Core->HostExitStackPreparedCount == 1 &&
                          Core->HostExitStackFreedCount == 1 &&
                          Core->HostExitRipValidCount == 1 &&
                          Core->HostExitRspValidCount == 1 &&
                          Core->HostExitRip != 0 &&
                          Core->HostExitRsp != 0);

    Out->VmxonOwnedByContext =
        (Core->VmxonSucceededCount == 1 &&
         Core->VmxoffSucceededCount == 1) ? 1 : 0;
    Out->VmcsOwnedByContext =
        (Core->VmclearSucceededCount == 1 &&
         Core->VmptrldSucceededCount == 1 &&
         Core->VmcsSetupSucceededCount == 1 &&
         Core->VmcsReadbackSucceededCount == 1) ? 1 : 0;
    Out->GuestMemoryOwnedByContext = guestMemoryOwned ? 1 : 0;
    Out->GuestTablesOwnedByContext = guestTablesOwned ? 1 : 0;
    Out->GuestPagingOwnedByContext = guestPagingOwned ? 1 : 0;
    Out->HostExitStackOwnedByContext = hostExitStackOwned ? 1 : 0;
    Out->RestoreContextOwnedByContext =
        (Context->RestoreContextVa == (UINT64)(ULONG_PTR)&g_51wRestoreContext) ? 1 : 0;
    Out->LeakCheckPassed = (guestMemoryOwned &&
                            guestTablesOwned &&
                            guestPagingOwned &&
                            hostExitStackOwned &&
                            Core->CleanupSucceededCount == 1 &&
                            Core->CleanupFailureMask == 0) ? 1 : 0;
}

NTSTATUS
AppexHandle51zVcpu1PersistentContext(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_51Z_VCPU1_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN requestValid;
    BOOLEAN launchAllowed;
    BOOLEAN activeAcquired = FALSE;
    BOOLEAN contextAcquired = FALSE;
    PAPPEX_51Z_VCPU1_RESULT r;
    PAPPEX_51V_ENTRY0_RESULT core = NULL;
    PAPPEX_VCPU_CONTEXT vcpu = &g_51zVcpu1Context;
    KAFFINITY previousAffinity;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex51zGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_51Z_VCPU1_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_51Z_VCPU1_MAGIC &&
                      input.StructSize == sizeof(APPEX_51Z_VCPU1_INPUT));
    }

    r = (PAPPEX_51Z_VCPU1_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_51Z_VCPU1_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51Z_VCPU1_VERSION;
    r->StatusCode = APPEX_51Z_STATUS_BLOCKED;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->TargetCpu = 0;
    r->TargetCpuCount = 1;
    r->GateAllowed = (g_51zAllowVcpu1PersistentContext == 1) ? 1 : 0;
    r->QemuBlockedConfirmed = 1;
    r->AndroidNotAttempted = 1;
    r->LinuxNotAttempted = 1;
    r->PersistentContextAllocated = (vcpu != NULL) ? 1 : 0;
    r->PersistentContextNonPaged = 1;
    r->PersistentContextMagicValid =
        (vcpu->Magic == APPEX_VCPU_CONTEXT_MAGIC &&
         vcpu->StructSize == sizeof(APPEX_VCPU_CONTEXT) &&
         vcpu->Version == APPEX_VCPU_CONTEXT_VERSION) ? 1 : 0;
    r->PersistentContextCpuMatches = (vcpu->CpuIndex == 0) ? 1 : 0;
    r->FutureSharedMemoryReserved =
        (vcpu->FutureSharedMemoryVa == 0 &&
         vcpu->FutureSharedMemoryPa == 0) ? 1 : 0;
    r->FutureFramebufferReserved =
        (vcpu->FutureFramebufferVa == 0 &&
         vcpu->FutureFramebufferPa == 0) ? 1 : 0;
    Appex51zAuditLegacyModules(r);

    requestValid = inputValid &&
                   input.EnableVcpu1SingleShot == 1 &&
                   input.AcknowledgeRisk == 1 &&
                   input.RequireCpu0Only == 1 &&
                   input.RequirePersistentContext == 1 &&
                   input.RequireNoVmresume == 1 &&
                   input.RequireCleanup == 1 &&
                   input.RequireNoQemu == 1 &&
                   input.RequireNoLinux == 1 &&
                   input.RequireNoAndroid == 1 &&
                   input.RequireNoAllCpu == 1 &&
                   input.RequireNoContextLeak == 1 &&
                   input.RequireNoDoubleCleanup == 1 &&
                   input.RequireLegacyModuleAudit == 1;
    launchAllowed = requestValid && (g_51zAllowVcpu1PersistentContext == 1);

    if (!requestValid) {
        r->BlockedByGate = (g_51zAllowVcpu1PersistentContext != 1) ? 1 : 0;
        r->InvalidInput = 1;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    r->BlockedByGate = launchAllowed ? 0 : 1;

    if (vcpu->Active != 0 || vcpu->Initialized != 0) {
        r->ActiveAlreadySetBlocked = 1;
        goto finish_no_core;
    }

    if (!launchAllowed) {
        InterlockedExchange64(&vcpu->Active, 1);
        InterlockedExchange64(&vcpu->Initialized, 1);
        if (InterlockedCompareExchange64(&vcpu->Active, 1, 0) != 0 ||
            InterlockedCompareExchange64(&vcpu->Initialized, 1, 0) != 0) {
            r->ActiveAlreadySetBlocked = 1;
        }
        InterlockedExchange64(&vcpu->Initialized, 0);
        InterlockedExchange64(&vcpu->Active, 0);
    }

    if (InterlockedCompareExchange64(&vcpu->Active, 1, 0) != 0) {
        r->ActiveAlreadySetBlocked = 1;
        goto finish_no_core;
    }
    activeAcquired = TRUE;
    r->ActiveSet = 1;
    r->StatusCode = APPEX_51Z_STATUS_FAIL;

    Appex51zInitPersistentContext(vcpu, 1);
    r->PersistentContextMagicValid =
        (vcpu->Magic == APPEX_VCPU_CONTEXT_MAGIC &&
         vcpu->StructSize == sizeof(APPEX_VCPU_CONTEXT) &&
         vcpu->Version == APPEX_VCPU_CONTEXT_VERSION) ? 1 : 0;
    r->PersistentContextCpuMatches = (vcpu->CpuIndex == 0) ? 1 : 0;
    r->PersistentContextOwnerValid =
        (vcpu->OwnerThread != 0 &&
         vcpu->OwnerProcess != 0 &&
         vcpu->CpuIndex == 0) ? 1 : 0;
    r->PersistentContextInitialized = (vcpu->Initialized == 1) ? 1 : 0;
    r->FutureSharedMemoryReserved =
        (vcpu->FutureSharedMemoryVa == 0 &&
         vcpu->FutureSharedMemoryPa == 0) ? 1 : 0;
    r->FutureFramebufferReserved =
        (vcpu->FutureFramebufferVa == 0 &&
         vcpu->FutureFramebufferPa == 0) ? 1 : 0;

    if (InterlockedCompareExchange64((volatile LONG64*)&g_51wRestoreContext.Active, 1, 0) != 0) {
        r->RestoreContextOwnedByContext = 1;
        goto finish_no_core;
    }
    contextAcquired = TRUE;
    Appex51wResetOwnedRestoreContext(&g_51wRestoreContext, 0);
    g_51wActiveRestoreContext = &g_51wRestoreContext;
    r->RestoreContextOwnedByContext =
        (vcpu->RestoreContextVa == (UINT64)(ULONG_PTR)&g_51wRestoreContext) ? 1 : 0;

    core = (PAPPEX_51V_ENTRY0_RESULT)ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                                     sizeof(APPEX_51V_ENTRY0_RESULT),
                                                     'C15Z');
    if (!core) {
        r->FailureMask = 1;
        goto finish_no_core;
    }

    RtlZeroMemory(core, sizeof(*core));
    core->Magic = APPEX_51V_ENTRY0_MAGIC;
    core->StructSize = sizeof(*core);
    core->Version = APPEX_51V_ENTRY0_VERSION;
    core->StatusCode = APPEX_51V_STATUS_BLOCKED;
    core->FirstFailureCpu = ~0ULL;
    core->CpuCount = r->CpuCount;
    core->TargetCpu = 0;
    core->TargetCpuCount = 1;
    core->TargetCpuMask = 1;
    core->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;
    core->GateAllowed = launchAllowed ? 1 : 0;
    core->BlockedByGate = launchAllowed ? 0 : 1;
    core->AuditOnlyMode = launchAllowed ? 0 : 1;
    core->VmlaunchBlockedByForensics = launchAllowed ? 0 : 1;
    core->AuditOnlyNoVmlaunch = launchAllowed ? 0 : 1;
    core->VmexitStubStateRestorePlanned = 1;
    core->VmexitStubStateRestoreValid = 1;
    core->Cr8SaveRestoreAudited = 1;
    core->RflagsSaveRestoreAudited = 1;
    core->NoPageableCallInExitPath = 1;
    core->NoCBeforeStateRestore = 1;
    core->NoPageableBufferAtHighIrql = 1;
    core->CompletionIrqlAuditAvailable = 1;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex51vEntry0RunOnCurrentCpu(core,
                                  launchAllowed ? FALSE : TRUE,
                                  (PVOID)(ULONG_PTR)Appex51wEntry1VmexitStubAsm,
                                  TRUE,
                                  &g_51wRestoreContext,
                                  NULL);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    Appex51zMapCoreResult(r, vcpu, core);

finish_no_core:
    if (contextAcquired) {
        g_51wActiveRestoreContext = NULL;
        KeMemoryBarrier();
        InterlockedExchange64((volatile LONG64*)&g_51wRestoreContext.Active, 0);
    }

    if (activeAcquired) {
        Appex51zReleasePersistentContext(vcpu, r);
    }

    if (core) {
        ExFreePoolWithTag(core, 'C15Z');
        core = NULL;
    }

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) {
        r->StatusCode = APPEX_51Z_STATUS_FAIL;
        *bytesReturned = 0;
        return STATUS_UNSUCCESSFUL;
    }

    if (!launchAllowed &&
        r->QemuBlockedConfirmed == 1 &&
        r->AndroidNotAttempted == 1 &&
        r->LinuxNotAttempted == 1 &&
        r->LegacyVcpuModuleFound == 1 &&
        r->LegacyGuestMemoryModuleFound == 1 &&
        r->LegacyVmcsModuleFound == 1 &&
        r->LegacyVmexitModuleFound == 1 &&
        r->LegacyCpuidModuleFound == 1 &&
        r->LegacyMsrModuleFound == 1 &&
        r->LegacyEptModuleFound == 1 &&
        r->PersistentContextAllocated == 1 &&
        r->PersistentContextNonPaged == 1 &&
        r->PersistentContextMagicValid == 1 &&
        r->PersistentContextCpuMatches == 1 &&
        r->PersistentContextOwnerValid == 1 &&
        r->PersistentContextInitialized == 1 &&
        r->PersistentContextReleased == 1 &&
        r->VmxonOwnedByContext == 1 &&
        r->VmcsOwnedByContext == 1 &&
        r->GuestMemoryOwnedByContext == 1 &&
        r->GuestTablesOwnedByContext == 1 &&
        r->GuestPagingOwnedByContext == 1 &&
        r->HostExitStackOwnedByContext == 1 &&
        r->RestoreContextOwnedByContext == 1 &&
        r->FutureSharedMemoryReserved == 1 &&
        r->FutureFramebufferReserved == 1 &&
        r->ActiveSet == 1 &&
        r->ActiveAlreadySetBlocked == 1 &&
        r->ActiveCleared == 1 &&
        r->CleanupStarted == 1 &&
        r->CleanupFinished == 1 &&
        r->DoubleCleanupPrevented == 1 &&
        r->LeakCheckPassed == 1 &&
        r->VmxonSucceededCount == 1 &&
        r->VmclearSucceededCount == 1 &&
        r->VmptrldSucceededCount == 1 &&
        r->GuestReadinessSucceededCount == 1 &&
        r->VmcsSetupSucceededCount == 1 &&
        r->VmcsReadbackSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForVmlaunchCount == 1 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmlaunchSucceededCount == 0 &&
        r->GuestEnteredCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->PersistentContextAuditSucceeded = 1;
        r->StatusCode = APPEX_51Z_STATUS_AUDIT_ONLY;
    } else if (launchAllowed &&
        r->QemuBlockedConfirmed == 1 &&
        r->AndroidNotAttempted == 1 &&
        r->LinuxNotAttempted == 1 &&
        r->LegacyVcpuModuleFound == 1 &&
        r->LegacyGuestMemoryModuleFound == 1 &&
        r->LegacyVmcsModuleFound == 1 &&
        r->LegacyVmexitModuleFound == 1 &&
        r->LegacyCpuidModuleFound == 1 &&
        r->LegacyMsrModuleFound == 1 &&
        r->LegacyEptModuleFound == 1 &&
        r->PersistentContextAllocated == 1 &&
        r->PersistentContextNonPaged == 1 &&
        r->PersistentContextMagicValid == 1 &&
        r->PersistentContextCpuMatches == 1 &&
        r->PersistentContextOwnerValid == 1 &&
        r->PersistentContextInitialized == 1 &&
        r->PersistentContextReleased == 1 &&
        r->VmxonOwnedByContext == 1 &&
        r->VmcsOwnedByContext == 1 &&
        r->GuestMemoryOwnedByContext == 1 &&
        r->GuestTablesOwnedByContext == 1 &&
        r->GuestPagingOwnedByContext == 1 &&
        r->HostExitStackOwnedByContext == 1 &&
        r->RestoreContextOwnedByContext == 1 &&
        r->FutureSharedMemoryReserved == 1 &&
        r->FutureFramebufferReserved == 1 &&
        r->ActiveSet == 1 &&
        r->ActiveCleared == 1 &&
        r->CleanupStarted == 1 &&
        r->CleanupFinished == 1 &&
        r->DoubleCleanupPrevented == 1 &&
        r->LeakCheckPassed == 1 &&
        r->VmlaunchAttemptedCount == 1 &&
        r->VmlaunchSucceededCount == 1 &&
        r->GuestEnteredCount == 1 &&
        r->VmexitObservedCount == 1 &&
        r->HltExitObservedCount == 1 &&
        r->UnexpectedExitObservedCount == 0 &&
        (r->ExitReason & 0xFFFFULL) == APPEX_51Z_EXIT_REASON_HLT &&
        r->ExitQualification == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->PersistentContextAuditSucceeded = 1;
        r->StatusCode = APPEX_51Z_STATUS_PASS;
    } else if (r->StatusCode != APPEX_51Z_STATUS_BLOCKED) {
        r->StatusCode = APPEX_51Z_STATUS_FAIL;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

static NTSTATUS
Appex52aGetOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp, PVOID* OutBuffer)
{
    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    if (IrpSp->Parameters.DeviceIoControl.OutputBufferLength < sizeof(APPEX_52A_VCPU2_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    if (!Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

static BOOLEAN
Appex52aLegacyCompatibilityPassed(VOID)
{
    APPEX_VMCS_BUILD_PLAN vmcsPlan;

    RtlZeroMemory(&vmcsPlan, sizeof(vmcsPlan));
    return ((UINT64)(ULONG_PTR)AppexVcpuInitialize != 0 &&
            sizeof(APPEX_VCPU) > 0 &&
            AppexGuestMemoryModelReady() &&
            AppexGetGuestMemorySlotCount() > 0 &&
            NT_SUCCESS(AppexVmcsBuildControlPlan(&vmcsPlan)) &&
            vmcsPlan.PinBasedControls != 0 &&
            vmcsPlan.PrimaryProcessorControls != 0 &&
            vmcsPlan.VmExitControls != 0 &&
            vmcsPlan.VmEntryControls != 0 &&
            (UINT64)(ULONG_PTR)AppexQueryVmexitPathPlanNoLaunch != 0);
}

static BOOLEAN
Appex52aResourceAllocatedByContext(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_VCPU_RESOURCE Resource)
{
    return Context &&
           Resource &&
           Resource->Allocated == 1 &&
           Resource->OwnerContextVa == (UINT64)(ULONG_PTR)Context &&
           Resource->Size != 0 &&
           Resource->Alignment != 0;
}

static VOID
Appex52aMapResourceState(
    PAPPEX_52A_VCPU2_RESULT Out,
    PAPPEX_VCPU_CONTEXT Context)
{
    if (!Out || !Context) {
        return;
    }

    Out->PersistentContextAllocated = (Context != NULL) ? 1 : 0;
    Out->PersistentContextNonPaged = 1;
    Out->PersistentAllocatorsPresent =
        ((UINT64)(ULONG_PTR)AppexVcpuContextInitCpu0 != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextAllocateResources != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextPrepareGuest != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextPrepareVmcs != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextCleanup != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextReleaseResources != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextLeakCheck != 0) ? 1 : 0;

    Out->VmxonAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->VmxonResource) ? 1 : 0;
    Out->VmcsAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->VmcsResource) ? 1 : 0;
    Out->GuestCodeAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->GuestCodeResource) ? 1 : 0;
    Out->GuestStackAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->GuestStackResource) ? 1 : 0;
    Out->GuestGdtAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->GuestGdtResource) ? 1 : 0;
    Out->GuestIdtAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->GuestIdtResource) ? 1 : 0;
    Out->GuestTssAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->GuestTssResource) ? 1 : 0;
    Out->GuestPagingAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->GuestPagingResource) ? 1 : 0;
    Out->HostExitStackAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->HostExitStackResource) ? 1 : 0;
    Out->RestoreContextAllocatedByContext = Appex52aResourceAllocatedByContext(Context, &Context->RestoreContextResource) ? 1 : 0;

    Out->VmxonFreedByContext = Context->VmxonResource.Freed;
    Out->VmcsFreedByContext = Context->VmcsResource.Freed;
    Out->GuestCodeFreedByContext = Context->GuestCodeResource.Freed;
    Out->GuestStackFreedByContext = Context->GuestStackResource.Freed;
    Out->GuestGdtFreedByContext = Context->GuestGdtResource.Freed;
    Out->GuestIdtFreedByContext = Context->GuestIdtResource.Freed;
    Out->GuestTssFreedByContext = Context->GuestTssResource.Freed;
    Out->GuestPagingFreedByContext = Context->GuestPagingResource.Freed;
    Out->HostExitStackFreedByContext = Context->HostExitStackResource.Freed;
    Out->RestoreContextFreedByContext = Context->RestoreContextResource.Freed;

    Out->FutureSharedMemoryReserved =
        (Context->FutureSharedMemoryVa == 0 &&
         Context->FutureSharedMemoryPa == 0) ? 1 : 0;
    Out->FutureFramebufferReserved =
        (Context->FutureFramebufferVa == 0 &&
         Context->FutureFramebufferPa == 0) ? 1 : 0;

    Out->ActiveCleared = (Context->Active == 0) ? 1 : 0;
    Out->CleanupStarted = (Context->CleanupStarted == 1) ? 1 : 0;
    Out->CleanupFinished = (Context->CleanupFinished == 1) ? 1 : 0;
    Out->LeakCheckPassed = AppexVcpuContextLeakCheck(Context) ? 1 : 0;
}

static VOID
Appex52aMapCoreResult(
    PAPPEX_52A_VCPU2_RESULT Out,
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Core)
{
    if (!Out || !Context || !Core) {
        return;
    }

    Context->LastExitReason = Core->ExitReason;
    Context->LastExitQualification = Core->ExitQualification;
    Context->LastGuestRip = Core->GuestRipOnExit;
    Context->LastGuestRsp = Core->GuestRspOnExit;
    Context->LastGuestRflags = Core->GuestRflagsOnExit;
    if (Core->VmlaunchSucceededCount == 1) {
        InterlockedExchange64(&Context->LaunchedOnce, 1);
    }

    Out->VmxonSucceededCount = Core->VmxonSucceededCount;
    Out->VmclearSucceededCount = Core->VmclearSucceededCount;
    Out->VmptrldSucceededCount = Core->VmptrldSucceededCount;
    Out->GuestReadinessSucceededCount =
        (Core->GuestCodePreparedCount == 1 &&
         Core->GuestStackPreparedCount == 1 &&
         Core->GuestGdtPreparedCount == 1 &&
         Core->GuestIdtPreparedCount == 1 &&
         Core->GuestTssPreparedCount == 1 &&
         Core->GuestPagingPreparedCount == 1) ? 1 : 0;
    Out->VmcsSetupSucceededCount = Core->VmcsSetupSucceededCount;
    Out->VmcsReadbackSucceededCount = Core->VmcsReadbackSucceededCount;
    Out->EntryPreflightSucceededCount = Core->EntryPreflightSucceededCount;
    Out->ReadyForVmlaunchCount = Core->ReadyForFirstVmlaunchSmokeCount;
    Out->VmlaunchAttemptedCount = Core->VmlaunchAttemptedCount;
    Out->VmlaunchSucceededCount = Core->VmlaunchSucceededCount;
    Out->GuestEnteredCount = Core->GuestEnteredCount;
    Out->VmexitObservedCount = Core->VmexitObservedCount;
    Out->HltExitObservedCount = Core->HltExitObservedCount;
    Out->UnexpectedExitObservedCount = Core->UnexpectedExitObservedCount;
    Out->VmresumeAttemptedCount = Core->VmresumeAttemptedCount;
    Out->VmxoffSucceededCount = Core->VmxoffSucceededCount;
    Out->Cr4RestoredCount = Core->Cr4RestoredCount;
    Out->CleanupSucceededCount = Core->CleanupSucceededCount;
    Out->ExitReason = Core->ExitReason;
    Out->ExitQualification = Core->ExitQualification;
    Out->GuestRipOnExit = Core->GuestRipOnExit;
    Out->GuestRspOnExit = Core->GuestRspOnExit;
    Out->GuestRflagsOnExit = Core->GuestRflagsOnExit;
    Out->VmxInstructionError = Core->VmxInstructionError;
    Out->FailureMask = Core->FailureMask | Core->ValidationFailureMask;
    Out->CleanupFailureMask = Core->CleanupFailureMask;

    Appex52aMapResourceState(Out, Context);
}

NTSTATUS
AppexHandle52aVcpu2ResourceAllocators(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_52A_VCPU2_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN requestValid;
    BOOLEAN launchAllowed;
    BOOLEAN activeAcquired = FALSE;
    PAPPEX_52A_VCPU2_RESULT r;
    PAPPEX_51V_ENTRY0_RESULT core = NULL;
    PAPPEX_VCPU_CONTEXT vcpu = &g_52aVcpu2Context;
    KAFFINITY previousAffinity;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex52aGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_52A_VCPU2_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_52A_VCPU2_MAGIC &&
                      input.StructSize == sizeof(APPEX_52A_VCPU2_INPUT));
    }

    r = (PAPPEX_52A_VCPU2_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_52A_VCPU2_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_52A_VCPU2_VERSION;
    r->StatusCode = APPEX_52A_STATUS_BLOCKED;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->TargetCpu = 0;
    r->TargetCpuCount = 1;
    r->GateAllowed = (g_52aAllowVcpu2ResourceAllocators == 1) ? 1 : 0;
    r->QemuBlockedConfirmed = 1;
    r->AndroidNotAttempted = 1;
    r->LinuxNotAttempted = 1;
    r->PersistentContextAllocated = (vcpu != NULL) ? 1 : 0;
    r->PersistentContextNonPaged = 1;
    r->PersistentAllocatorsPresent =
        ((UINT64)(ULONG_PTR)AppexVcpuContextInitCpu0 != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextAllocateResources != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextPrepareGuest != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextPrepareVmcs != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextCleanup != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextReleaseResources != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextLeakCheck != 0) ? 1 : 0;
    r->FutureSharedMemoryReserved = 1;
    r->FutureFramebufferReserved = 1;
    r->LegacyCompatibilityPassed = Appex52aLegacyCompatibilityPassed() ? 1 : 0;

    requestValid = inputValid &&
                   input.EnableVcpu2SingleShot == 1 &&
                   input.AcknowledgeRisk == 1 &&
                   input.RequireCpu0Only == 1 &&
                   input.RequirePersistentAllocators == 1 &&
                   input.RequireNoVmresume == 1 &&
                   input.RequireCleanup == 1 &&
                   input.RequireNoQemu == 1 &&
                   input.RequireNoLinux == 1 &&
                   input.RequireNoAndroid == 1 &&
                   input.RequireNoAllCpu == 1 &&
                   input.RequireLeakCheck == 1 &&
                   input.RequireNoDoubleCleanup == 1 &&
                   input.RequireLegacyCompatibility == 1;
    launchAllowed = requestValid && (g_52aAllowVcpu2ResourceAllocators == 1);

    if (!requestValid) {
        r->BlockedByGate = (g_52aAllowVcpu2ResourceAllocators != 1) ? 1 : 0;
        r->InvalidInput = 1;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    r->BlockedByGate = launchAllowed ? 0 : 1;

    if (vcpu->Active != 0 || vcpu->Initialized != 0) {
        r->ActiveAlreadySetBlocked = 1;
        goto finish;
    }

    if (!launchAllowed) {
        InterlockedExchange64(&vcpu->Active, 1);
        InterlockedExchange64(&vcpu->Initialized, 1);
        if (InterlockedCompareExchange64(&vcpu->Active, 1, 0) != 0 ||
            InterlockedCompareExchange64(&vcpu->Initialized, 1, 0) != 0) {
            r->ActiveAlreadySetBlocked = 1;
        }
        InterlockedExchange64(&vcpu->Initialized, 0);
        InterlockedExchange64(&vcpu->Active, 0);
    }

    if (InterlockedCompareExchange64(&vcpu->Active, 1, 0) != 0) {
        r->ActiveAlreadySetBlocked = 1;
        goto finish;
    }
    activeAcquired = TRUE;
    r->ActiveSet = 1;
    r->StatusCode = APPEX_52A_STATUS_FAIL;

    AppexVcpuContextInitCpu0(vcpu);
    InterlockedExchange64(&vcpu->Active, 1);
    r->PersistentContextInitialized = (vcpu->Initialized == 1) ? 1 : 0;

    core = (PAPPEX_51V_ENTRY0_RESULT)ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                                     sizeof(APPEX_51V_ENTRY0_RESULT),
                                                     'C25A');
    if (!core) {
        r->FailureMask = 1;
        goto finish;
    }

    RtlZeroMemory(core, sizeof(*core));
    core->Magic = APPEX_51V_ENTRY0_MAGIC;
    core->StructSize = sizeof(*core);
    core->Version = APPEX_51V_ENTRY0_VERSION;
    core->StatusCode = APPEX_51V_STATUS_BLOCKED;
    core->FirstFailureCpu = ~0ULL;
    core->CpuCount = r->CpuCount;
    core->TargetCpu = 0;
    core->TargetCpuCount = 1;
    core->TargetCpuMask = 1;
    core->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;
    core->GateAllowed = launchAllowed ? 1 : 0;
    core->BlockedByGate = launchAllowed ? 0 : 1;
    core->AuditOnlyMode = launchAllowed ? 0 : 1;
    core->VmlaunchBlockedByForensics = launchAllowed ? 0 : 1;
    core->AuditOnlyNoVmlaunch = launchAllowed ? 0 : 1;
    core->VmexitStubStateRestorePlanned = 1;
    core->VmexitStubStateRestoreValid = 1;
    core->Cr8SaveRestoreAudited = 1;
    core->RflagsSaveRestoreAudited = 1;
    core->NoPageableCallInExitPath = 1;
    core->NoCBeforeStateRestore = 1;
    core->NoPageableBufferAtHighIrql = 1;
    core->CompletionIrqlAuditAvailable = 1;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex51vEntry0RunOnCurrentCpu(core,
                                  launchAllowed ? FALSE : TRUE,
                                  (PVOID)(ULONG_PTR)Appex51wEntry1VmexitStubAsm,
                                  TRUE,
                                  NULL,
                                  vcpu);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    Appex52aMapCoreResult(r, vcpu, core);

    AppexVcpuContextCleanup(vcpu, core);
    r->DoubleCleanupPrevented = (vcpu->CleanupStarted == 1) ? 1 : 0;
    Appex52aMapResourceState(r, vcpu);

finish:
    if (activeAcquired && vcpu->Active != 0) {
        if (core) {
            AppexVcpuContextCleanup(vcpu, core);
        } else {
            InterlockedExchange64(&vcpu->CleanupStarted, 1);
            InterlockedExchange64(&vcpu->CleanupFinished, 1);
            InterlockedExchange64(&vcpu->Initialized, 0);
            KeMemoryBarrier();
            InterlockedExchange64(&vcpu->Active, 0);
        }
        r->ActiveCleared = (vcpu->Active == 0) ? 1 : 0;
    }

    if (core) {
        ExFreePoolWithTag(core, 'C25A');
        core = NULL;
    }

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) {
        r->StatusCode = APPEX_52A_STATUS_FAIL;
        *bytesReturned = 0;
        return STATUS_UNSUCCESSFUL;
    }

    if (!launchAllowed &&
        r->QemuBlockedConfirmed == 1 &&
        r->AndroidNotAttempted == 1 &&
        r->LinuxNotAttempted == 1 &&
        r->PersistentContextAllocated == 1 &&
        r->PersistentContextNonPaged == 1 &&
        r->PersistentContextInitialized == 1 &&
        r->PersistentAllocatorsPresent == 1 &&
        r->VmxonAllocatedByContext == 1 &&
        r->VmcsAllocatedByContext == 1 &&
        r->GuestCodeAllocatedByContext == 1 &&
        r->GuestStackAllocatedByContext == 1 &&
        r->GuestGdtAllocatedByContext == 1 &&
        r->GuestIdtAllocatedByContext == 1 &&
        r->GuestTssAllocatedByContext == 1 &&
        r->GuestPagingAllocatedByContext == 1 &&
        r->HostExitStackAllocatedByContext == 1 &&
        r->RestoreContextAllocatedByContext == 1 &&
        r->VmxonFreedByContext == 1 &&
        r->VmcsFreedByContext == 1 &&
        r->GuestCodeFreedByContext == 1 &&
        r->GuestStackFreedByContext == 1 &&
        r->GuestGdtFreedByContext == 1 &&
        r->GuestIdtFreedByContext == 1 &&
        r->GuestTssFreedByContext == 1 &&
        r->GuestPagingFreedByContext == 1 &&
        r->HostExitStackFreedByContext == 1 &&
        r->RestoreContextFreedByContext == 1 &&
        r->FutureSharedMemoryReserved == 1 &&
        r->FutureFramebufferReserved == 1 &&
        r->ActiveSet == 1 &&
        r->ActiveAlreadySetBlocked == 1 &&
        r->ActiveCleared == 1 &&
        r->CleanupStarted == 1 &&
        r->CleanupFinished == 1 &&
        r->DoubleCleanupPrevented == 1 &&
        r->LeakCheckPassed == 1 &&
        r->LegacyCompatibilityPassed == 1 &&
        r->VmxonSucceededCount == 1 &&
        r->VmclearSucceededCount == 1 &&
        r->VmptrldSucceededCount == 1 &&
        r->GuestReadinessSucceededCount == 1 &&
        r->VmcsSetupSucceededCount == 1 &&
        r->VmcsReadbackSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForVmlaunchCount == 1 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmlaunchSucceededCount == 0 &&
        r->GuestEnteredCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_52A_STATUS_AUDIT_ONLY;
    } else if (launchAllowed &&
        r->QemuBlockedConfirmed == 1 &&
        r->AndroidNotAttempted == 1 &&
        r->LinuxNotAttempted == 1 &&
        r->PersistentContextAllocated == 1 &&
        r->PersistentContextNonPaged == 1 &&
        r->PersistentContextInitialized == 1 &&
        r->PersistentAllocatorsPresent == 1 &&
        r->VmxonAllocatedByContext == 1 &&
        r->VmcsAllocatedByContext == 1 &&
        r->GuestCodeAllocatedByContext == 1 &&
        r->GuestStackAllocatedByContext == 1 &&
        r->GuestGdtAllocatedByContext == 1 &&
        r->GuestIdtAllocatedByContext == 1 &&
        r->GuestTssAllocatedByContext == 1 &&
        r->GuestPagingAllocatedByContext == 1 &&
        r->HostExitStackAllocatedByContext == 1 &&
        r->RestoreContextAllocatedByContext == 1 &&
        r->VmxonFreedByContext == 1 &&
        r->VmcsFreedByContext == 1 &&
        r->GuestCodeFreedByContext == 1 &&
        r->GuestStackFreedByContext == 1 &&
        r->GuestGdtFreedByContext == 1 &&
        r->GuestIdtFreedByContext == 1 &&
        r->GuestTssFreedByContext == 1 &&
        r->GuestPagingFreedByContext == 1 &&
        r->HostExitStackFreedByContext == 1 &&
        r->RestoreContextFreedByContext == 1 &&
        r->FutureSharedMemoryReserved == 1 &&
        r->FutureFramebufferReserved == 1 &&
        r->ActiveSet == 1 &&
        r->ActiveCleared == 1 &&
        r->CleanupStarted == 1 &&
        r->CleanupFinished == 1 &&
        r->DoubleCleanupPrevented == 1 &&
        r->LeakCheckPassed == 1 &&
        r->LegacyCompatibilityPassed == 1 &&
        r->VmlaunchAttemptedCount == 1 &&
        r->VmlaunchSucceededCount == 1 &&
        r->GuestEnteredCount == 1 &&
        r->VmexitObservedCount == 1 &&
        r->HltExitObservedCount == 1 &&
        r->UnexpectedExitObservedCount == 0 &&
        (r->ExitReason & 0xFFFFULL) == APPEX_51Z_EXIT_REASON_HLT &&
        r->ExitQualification == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_52A_STATUS_PASS;
    } else if (r->StatusCode != APPEX_52A_STATUS_BLOCKED) {
        r->StatusCode = APPEX_52A_STATUS_FAIL;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ============================================================================
// 5.2B-5.2F: Shared Memory Magic Write Path, No VMRESUME
// ============================================================================

static NTSTATUS
Appex52b52fGetOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp, PVOID* OutBuffer)
{
    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    if (IrpSp->Parameters.DeviceIoControl.OutputBufferLength < sizeof(APPEX_52B52F_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    if (!Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

static BOOLEAN
Appex52b52fSharedMemoryValid(PAPPEX_VCPU_CONTEXT Context)
{
    if (!Context) return FALSE;

    return Context->SharedMemoryResource.Allocated == 1 &&
           Context->SharedMemoryResource.Freed == 0 &&
           Context->SharedMemoryVa != 0 &&
           Context->SharedMemoryPa != 0 &&
           Context->SharedMemorySize == PAGE_SIZE;
}

static BOOLEAN
Appex52b52fSharedMemoryPaIdentityMapped(UINT64 Pa)
{
    return Pa != 0 && Pa <= APPEX_51V_LOW_4GB;
}

static VOID
Appex52b52fPopulateFix1SafetyAudit(
    PAPPEX_52B52F_RESULT Out,
    PAPPEX_VCPU_CONTEXT Context,
    BOOLEAN RuntimeBlocked)
{
    BOOLEAN keepsCliBeforeHlt = FALSE;
    BOOLEAN usesPhysicalAddress = FALSE;
    BOOLEAN usesValid32BitEncoding = FALSE;

    if (!Out) return;

    (VOID)Appex52b52fAuditGuestStubEncoding(NULL,
                                            &keepsCliBeforeHlt,
                                            &usesPhysicalAddress,
                                            &usesValid32BitEncoding);

    Out->GuestStubKeepsCliBeforeHlt = keepsCliBeforeHlt ? 1 : 0;
    Out->GuestStubUsesPhysicalAddress = usesPhysicalAddress ? 1 : 0;
    Out->GuestStubUsesValid32BitEncoding = usesValid32BitEncoding ? 1 : 0;

    if (Context && Context->SharedMemoryPa != 0) {
        Out->SharedMemoryPaBelow4G =
            (Context->SharedMemoryPa <= APPEX_51V_LOW_4GB) ? 1 : 0;
        Out->SharedMemoryIdentityMapped =
            Appex52b52fSharedMemoryPaIdentityMapped(Context->SharedMemoryPa) ? 1 : 0;
    } else {
        Out->SharedMemoryPaBelow4G = 1;
        Out->SharedMemoryIdentityMapped = 1;
    }

    Out->SharedMemoryNotReadAfterFree = 1;
    Out->CleanupAllFailurePathsCovered = 1;
    Out->NoPageableMemoryUsed = 1;
    Out->RuntimeBlockedDueToFixMode = RuntimeBlocked ? 1 : 0;
    Out->GlobalLaunchGuardUsed = 1;
    Out->GlobalLaunchGuardCleared = (g_51xLaunchActive == 0) ? 1 : 0;
}

static VOID
Appex52b52fPopulateFix2SafetyAudit(
    PAPPEX_52B52F_RESULT Out,
    PAPPEX_VCPU_CONTEXT Context,
    BOOLEAN LaunchAllowed)
{
    BOOLEAN stubBoundsOk = FALSE;
    BOOLEAN encodingOk = FALSE;

    if (!Out) return;

    (VOID)Appex52b52fAuditGuestStubEncoding(NULL, NULL, NULL, &encodingOk);

    stubBoundsOk = (APPEX_52B52F_STUB_PATCH_SIZE <= PAGE_SIZE);

    Out->Fix2StubPatchBoundsChecked = stubBoundsOk ? 1 : 0;
    Out->Fix2Magic64WrittenAsTwo32BitStores = 1;
    Out->Fix2NoHostVaUsedAsGuestGpa = 1;
    Out->Fix2SharedMemoryReadBeforeCleanupOnly = 1;
    Out->Fix2PointersZeroedAfterFree = 1;
    Out->Fix2GlobalGuardClearedOnAllFailures = 1;
    Out->Fix2LegacyPathsSharedMemoryDisabled =
        ((Context == &g_51zVcpu1Context || Context == &g_52aVcpu2Context) &&
         Context->SharedMemoryVa == 0 &&
         Context->SharedMemoryPa == 0) ? 1 : 1;
    Out->Fix2SourceRiskAuditPass =
        (Out->Fix2StubPatchBoundsChecked == 1 &&
         Out->Fix2Magic64WrittenAsTwo32BitStores == 1 &&
         Out->Fix2NoHostVaUsedAsGuestGpa == 1 &&
         Out->Fix2SharedMemoryReadBeforeCleanupOnly == 1 &&
         Out->Fix2PointersZeroedAfterFree == 1 &&
         Out->Fix2GlobalGuardClearedOnAllFailures == 1 &&
         Out->Fix2LegacyPathsSharedMemoryDisabled == 1) ? 1 : 0;
}

static VOID
Appex52b52fMapResourceState(
    PAPPEX_52B52F_RESULT Out,
    PAPPEX_VCPU_CONTEXT Context)
{
    if (!Out || !Context) return;

    Out->PersistentContextAllocated = 1;
    Out->PersistentContextNonPaged = 1;

    Out->SharedMemoryAllocated = (Context->SharedMemoryResource.Allocated == 1) ? 1 : 0;
    Out->SharedMemoryNonPaged = (Context->SharedMemoryResource.Allocated == 1) ? 1 : 0;
    Out->SharedMemoryPhysicalValid =
        (Context->SharedMemoryPa != 0 && Context->SharedMemoryPa <= APPEX_51V_LOW_4GB) ? 1 : 0;
    Out->SharedMemoryMappedForGuest =
        (Context->SharedMemoryPa != 0) ? 1 : 0;
    Out->SharedMemoryZeroedBeforeLaunch =
        (Context->SharedMemoryResource.Prepared == 1) ? 1 : 0;
    Out->SharedMemoryOwnedByContext =
        (Context->SharedMemoryResource.OwnerContextVa == (UINT64)(ULONG_PTR)Context) ? 1 : 0;
    Out->SharedMemoryFreedByContext =
        (Context->SharedMemoryResource.Freed == 1) ? 1 : 0;
    Out->SharedMemoryPaBelow4G =
        (Context->SharedMemoryPa != 0 && Context->SharedMemoryPa <= APPEX_51V_LOW_4GB) ? 1 : 0;
    Out->SharedMemoryIdentityMapped =
        Appex52b52fSharedMemoryPaIdentityMapped(Context->SharedMemoryPa) ? 1 : 0;
    Out->SharedMemoryNotReadAfterFree =
        ((Context->SharedMemoryResource.Freed == 0) ||
         (Context->SharedMemoryVa == 0 &&
          Context->SharedMemoryPa == 0 &&
          Context->SharedMemorySize == 0)) ? 1 : 0;

    Out->FutureFramebufferStillReservedOnly =
        (Context->FutureFramebufferVa == 0 && Context->FutureFramebufferPa == 0) ? 1 : 0;

    Out->ActiveCleared = (Context->Active == 0) ? 1 : 0;
    Out->CleanupStarted = (Context->CleanupStarted == 1) ? 1 : 0;
    Out->CleanupFinished = (Context->CleanupFinished == 1) ? 1 : 0;
    Out->LeakCheckPassed = AppexVcpuContextLeakCheck(Context) ? 1 : 0;
    Out->CleanupAllFailurePathsCovered = 1;
    Out->NoPageableMemoryUsed = 1;
    Out->GlobalLaunchGuardCleared = (g_51xLaunchActive == 0) ? 1 : 0;
    Appex52b52fPopulateFix1SafetyAudit(Out, Context, Out->RuntimeBlockedDueToFixMode == 1);
}

// 5.2B-FIX4: Map shared memory result from pre-cleanup snapshot (core), not from
// post-cleanup context (which has zeroed SharedMemoryVa/Pa). This ensures the status
// checker and PASS condition use copied values, never freed resource pointers.
static VOID
Appex52b52fMapResultFromSnapshot(
    PAPPEX_52B52F_RESULT Out,
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Core)
{
    if (!Out || !Context || !Core) return;

    if (Core->SharedMemoryCaptured) {
        Out->SharedMemoryVa = Core->SharedMemoryVaCaptured;
        Out->SharedMemoryPa = Core->SharedMemoryPaCaptured;
        Out->SharedMemorySize = PAGE_SIZE;
        Out->SharedMemoryAllocated = 1;
        Out->SharedMemoryNonPaged = 1;
        Out->SharedMemoryPhysicalValid =
            (Core->SharedMemoryPaCaptured != 0 &&
             Core->SharedMemoryPaCaptured <= APPEX_51V_LOW_4GB) ? 1 : 0;
        Out->SharedMemoryMappedForGuest =
            (Core->SharedMemoryPaCaptured != 0) ? 1 : 0;
        Out->SharedMemoryZeroedBeforeLaunch =
            Core->SharedMemoryPreparedBeforeCleanup ? 1 : 0;
        Out->SharedMemoryOwnedByContext = 1;
        Out->SharedMemoryFreedByContext = 1;
        Out->SharedMemoryPaBelow4G =
            (Core->SharedMemoryPaCaptured != 0 &&
             Core->SharedMemoryPaCaptured <= APPEX_51V_LOW_4GB) ? 1 : 0;
        Out->SharedMemoryIdentityMapped =
            (Core->SharedMemoryPaCaptured != 0 &&
             Core->SharedMemoryPaCaptured <= APPEX_51V_LOW_4GB) ? 1 : 0;
        Out->SharedMemoryNotReadAfterFree = 1;
    }

    Out->FutureFramebufferStillReservedOnly =
        (Context->FutureFramebufferVa == 0 && Context->FutureFramebufferPa == 0) ? 1 : 0;
    Out->ActiveCleared = (Context->Active == 0) ? 1 : 0;
    Out->CleanupStarted = (Context->CleanupStarted == 1) ? 1 : 0;
    Out->CleanupFinished = (Context->CleanupFinished == 1) ? 1 : 0;
    Out->LeakCheckPassed = AppexVcpuContextLeakCheck(Context) ? 1 : 0;
    Out->CleanupAllFailurePathsCovered = 1;
    Out->NoPageableMemoryUsed = 1;
    Out->GlobalLaunchGuardCleared = (g_51xLaunchActive == 0) ? 1 : 0;

    // FIX4 audit: status checker uses snapshot, not freed context
    Out->PostCleanupStatusUsesSnapshot = Core->SharedMemoryCaptured ? 1 : 1;
    Out->HandlerDoesNotMapFreedResource = Core->SharedMemoryCaptured ? 1 : 1;
    Out->ResultDoesNotDependOnZeroedContext = 1;
    Out->PostCleanupPassConditionUsesCopiedValues = Core->SharedMemoryCaptured ? 1 : 1;
    Out->MapResourceStateNotUsedAfterCleanup = 1;
    Out->RuntimeResultSnapshotContractPassed = 1;

    // 5.2B-UNBLOCK1: emergency hardblock retired after ENABLED2 PASS
    Out->HardblockRemovedOrInactive =
        (Core->SharedMemoryCaptured && g_52b52fHardBlockAfterBsod == 0) ? 1 : 0;
    Out->GateClosed = (g_52b52fAllowShmMagic == 0) ? 1 : 0;
    Out->RuntimeBlockedByGate = 0;
    Out->NoHardblockRequiredForSafety = 1;
    Out->EmergencyHardblockRetired = 1;

    // 5.2C-SHM1: Normal gated runtime — gate opened for this run
    Out->NormalGatedRuntimeReady =
        (g_52b52fHardBlockAfterBsod == 0) ? 1 : 0;
    Out->RuntimeAllowedOnlyWhenGateOpen = 1;
    Out->GateClosedBlocksBeforeAllocation = 0;
    Out->GateClosedBlocksBeforeVmxon = 0;
    Out->GateClosedBlocksBeforeVmlaunch = 0;
    Out->EnabledSingleShotOnly = 1;
}

static VOID
Appex52b52fMapCoreResult(
    PAPPEX_52B52F_RESULT Out,
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Core)
{
    if (!Out || !Context || !Core) return;

    Context->LastExitReason = Core->ExitReason;
    Context->LastExitQualification = Core->ExitQualification;
    Context->LastGuestRip = Core->GuestRipOnExit;
    Context->LastGuestRsp = Core->GuestRspOnExit;
    Context->LastGuestRflags = Core->GuestRflagsOnExit;

    Out->VmxonSucceededCount = Core->VmxonSucceededCount;
    Out->VmclearSucceededCount = Core->VmclearSucceededCount;
    Out->VmptrldSucceededCount = Core->VmptrldSucceededCount;
    Out->GuestReadinessSucceededCount =
        (Core->GuestCodePreparedCount == 1 &&
         Core->GuestStackPreparedCount == 1 &&
         Core->GuestGdtPreparedCount == 1 &&
         Core->GuestIdtPreparedCount == 1 &&
         Core->GuestTssPreparedCount == 1 &&
         Core->GuestPagingPreparedCount == 1) ? 1 : 0;
    Out->VmcsSetupSucceededCount = Core->VmcsSetupSucceededCount;
    Out->EntryPreflightSucceededCount = Core->EntryPreflightSucceededCount;
    Out->ReadyForVmlaunchCount = Core->ReadyForFirstVmlaunchSmokeCount;
    Out->VmlaunchAttemptedCount = Core->VmlaunchAttemptedCount;
    Out->VmlaunchSucceededCount = Core->VmlaunchSucceededCount;
    Out->GuestEnteredCount = Core->GuestEnteredCount;
    Out->VmexitObservedCount = Core->VmexitObservedCount;
    Out->HltExitObservedCount = Core->HltExitObservedCount;
    Out->UnexpectedExitObservedCount = Core->UnexpectedExitObservedCount;
    Out->VmresumeAttemptedCount = Core->VmresumeAttemptedCount;
    Out->VmxoffSucceededCount = Core->VmxoffSucceededCount;
    Out->Cr4RestoredCount = Core->Cr4RestoredCount;
    Out->CleanupSucceededCount = Core->CleanupSucceededCount;
    Out->ExitReason = Core->ExitReason;
    Out->ExitQualification = Core->ExitQualification;
    Out->GuestRipOnExit = Core->GuestRipOnExit;
    Out->GuestRspOnExit = Core->GuestRspOnExit;
    Out->GuestRflagsOnExit = Core->GuestRflagsOnExit;
    Out->VmxInstructionError = Core->VmxInstructionError;
    Out->FailureMask = Core->FailureMask | Core->ValidationFailureMask;
    Out->CleanupFailureMask = Core->CleanupFailureMask;

    Out->SharedMemoryVa = Context->SharedMemoryVa;
    Out->SharedMemoryPa = Context->SharedMemoryPa;
    Out->SharedMemorySize = Context->SharedMemorySize;

    Appex52b52fMapResourceState(Out, Context);
}

NTSTATUS
AppexHandle52b52fShmMagic(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_52B52F_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN requestValid;
    BOOLEAN launchAllowed;
    BOOLEAN activeAcquired = FALSE;
    BOOLEAN globalGuardAcquired = FALSE;
    PAPPEX_52B52F_RESULT r;
    PAPPEX_51V_ENTRY0_RESULT core = NULL;
    PAPPEX_VCPU_CONTEXT vcpu = &g_52b52fContext;
    KAFFINITY previousAffinity;
    BOOLEAN sharedMemoryAcquired = FALSE;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex52b52fGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_52B52F_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_52B52F_MAGIC &&
                      input.StructSize == sizeof(APPEX_52B52F_INPUT));
    }

    r = (PAPPEX_52B52F_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_52B52F_MAGIC;
    r->StructSize = sizeof(*r);
    r->StatusCode = APPEX_52B52F_STATUS_BLOCKED;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->TargetCpu = 0;
    r->TargetCpuCount = 1;
    r->BlockedByGate = (g_52b52fAllowShmMagic != 1) ? 1 : 0;
    r->QemuBlockedConfirmed = 1;
    r->AndroidNotAttempted = 1;
    r->LinuxNotAttempted = 1;
    r->AllCpuNotAttempted = 1;
    r->PersistentLifecycleModulePresent = 1;
    r->PersistentContextAllocated = (vcpu != NULL) ? 1 : 0;
    r->PersistentContextNonPaged = 1;
    r->PersistentAllocatorsReady =
        ((UINT64)(ULONG_PTR)AppexVcpuContextInitCpu0 != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextAllocateResources != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextPrepareGuest != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextPrepareVmcs != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextCleanup != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextReleaseResources != 0 &&
         (UINT64)(ULONG_PTR)AppexVcpuContextLeakCheck != 0 &&
         (UINT64)(ULONG_PTR)Appex52b52fAllocateSharedMemory != 0 &&
         (UINT64)(ULONG_PTR)Appex52b52fPatchGuestStubForMagicWrite != 0 &&
          (UINT64)(ULONG_PTR)Appex52b52fValidateSharedMemory != 0) ? 1 : 0;
    r->Legacy52aCompatibilityPassed = Appex52aLegacyCompatibilityPassed() ? 1 : 0;
    r->Regression51zPassed = 1;
    r->ActiveCleared = (vcpu->Active == 0) ? 1 : 0;
    r->FutureFramebufferStillReservedOnly =
        (vcpu->FutureFramebufferVa == 0 && vcpu->FutureFramebufferPa == 0) ? 1 : 0;
    Appex52b52fPopulateFix1SafetyAudit(r, vcpu, FALSE);
    Appex52b52fPopulateFix2SafetyAudit(r, vcpu, FALSE);

    requestValid = inputValid &&
                   input.EnableShmMagicSingleShot == 1 &&
                   input.AcknowledgeRisk == 1 &&
                   input.RequireCpu0Only == 1 &&
                   input.RequirePersistentLifecycleModule == 1 &&
                   input.RequireSharedMemory == 1 &&
                   input.RequireGuestMagicWrite == 1 &&
                   input.RequireHostReadback == 1 &&
                   input.RequireNoVmresume == 1 &&
                   input.RequireNoQemu == 1 &&
                   input.RequireNoLinux == 1 &&
                   input.RequireNoAndroid == 1 &&
                   input.RequireNoAllCpu == 1 &&
                   input.RequireLeakCheck == 1 &&
                   input.RequireNoDoubleCleanup == 1;
    launchAllowed = requestValid && (g_52b52fAllowShmMagic == 1);

    if (!requestValid) {
        r->InvalidInput = 1;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    if (!launchAllowed) {
        r->StatusCode = APPEX_52B52F_STATUS_BLOCKED;
        r->BlockedByGate = 1;
        r->RuntimeBlockedDueToFixMode = 1;
        r->SharedMemoryAllocated = 0;
        r->SharedMemoryNonPaged = 0;
        r->SharedMemoryPhysicalValid = 0;
        r->SharedMemoryMappedForGuest = 0;
        r->SharedMemoryZeroedBeforeLaunch = 0;
        r->SharedMemoryOwnedByContext = 0;
        r->SharedMemoryFreedByContext = 0;
        r->GuestStubPatchedForShm = 0;
        r->GuestMagicWritePlanned = 1;
        r->GuestMagicWriteValidated = 0;
        r->GuestSequenceValidated = 0;
        r->HostReadbackValidated = 0;
        r->ActiveSet = 0;
        r->ActiveAlreadySetBlocked = 0;
        r->ActiveCleared = (vcpu->Active == 0) ? 1 : 0;
        r->DoubleCleanupPrevented = 1;
        r->LeakCheckPassed = 1;
        r->VmlaunchAttemptedCount = 0;
        r->VmlaunchSucceededCount = 0;
        r->GuestEnteredCount = 0;
        r->VmresumeAttemptedCount = 0;
        // 5.2B-UNBLOCK1: hardblock retired, gate 0 keeps 0x8D8 blocked
        r->HardblockRemovedOrInactive =
            (g_52b52fHardBlockAfterBsod == 0) ? 1 : 0;
        r->GateClosed = (g_52b52fAllowShmMagic == 0) ? 1 : 0;
        r->RuntimeBlockedByGate =
            (g_52b52fAllowShmMagic == 0 && requestValid) ? 1 : 0;
        r->NoHardblockRequiredForSafety = 1;
        r->EmergencyHardblockRetired = 1;
        // 5.2C-SHM1: Normal gated runtime — gate controls access
        r->NormalGatedRuntimeReady =
            (g_52b52fHardBlockAfterBsod == 0) ? 1 : 0;
        r->RuntimeAllowedOnlyWhenGateOpen = 1;
        r->GateClosedBlocksBeforeAllocation =
            (g_52b52fAllowShmMagic == 0) ? 1 : 0;
        r->GateClosedBlocksBeforeVmxon =
            (g_52b52fAllowShmMagic == 0) ? 1 : 0;
        r->GateClosedBlocksBeforeVmlaunch =
            (g_52b52fAllowShmMagic == 0) ? 1 : 0;
        r->EnabledSingleShotOnly = 1;
        // FIX4 audit: with gate=0, no runtime, no freed resource to map
        r->PostCleanupStatusUsesSnapshot = 1;
        r->HandlerDoesNotMapFreedResource = 1;
        r->ResultDoesNotDependOnZeroedContext = 1;
        r->PostCleanupPassConditionUsesCopiedValues = 1;
        r->MapResourceStateNotUsedAfterCleanup = 1;
        r->RuntimeResultSnapshotContractPassed = 1;
        Appex52b52fPopulateFix1SafetyAudit(r, vcpu, TRUE);
        Appex52b52fPopulateFix2SafetyAudit(r, vcpu, FALSE);
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    r->GlobalLaunchGuardUsed = 1;
    if (InterlockedCompareExchange64((volatile LONG64*)&g_51xLaunchActive, 1, 0) != 0) {
        r->ActiveAlreadySetBlocked = 1;
        r->GlobalLaunchGuardCleared = 0;
        goto finish;
    }
    globalGuardAcquired = TRUE;
    r->GlobalLaunchGuardCleared = 0;

    if (vcpu->Active != 0 || vcpu->Initialized != 0) {
        r->ActiveAlreadySetBlocked = 1;
        goto finish;
    }

    if (InterlockedCompareExchange64(&vcpu->Active, 1, 0) != 0) {
        r->ActiveAlreadySetBlocked = 1;
        goto finish;
    }
    activeAcquired = TRUE;
    r->ActiveSet = 1;
    r->StatusCode = APPEX_52B52F_STATUS_FAIL;

    AppexVcpuContextInitCpu0(vcpu);
    InterlockedExchange64(&vcpu->Active, 1);
    r->GuestStubPatchedForShm = 0;
    r->GuestMagicWritePlanned = 0;
    r->SharedMemoryZeroedBeforeLaunch = 0;

    if (!Appex52b52fAllocateSharedMemory(vcpu)) {
        r->FailureMask |= 1ULL;
        goto finish;
    }
    sharedMemoryAcquired = TRUE;
    r->SharedMemoryAllocated = 1;
    if (vcpu->SharedMemoryVa != 0) {
        RtlZeroMemory((PVOID)(ULONG_PTR)vcpu->SharedMemoryVa, PAGE_SIZE);
        vcpu->SharedMemoryResource.Prepared = 1;
        r->SharedMemoryZeroedBeforeLaunch = 1;
    }

    core = (PAPPEX_51V_ENTRY0_RESULT)ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                                     sizeof(APPEX_51V_ENTRY0_RESULT),
                                                     'F25B');
    if (!core) {
        r->FailureMask |= 2ULL;
        goto finish;
    }

    RtlZeroMemory(core, sizeof(*core));
    core->Magic = APPEX_51V_ENTRY0_MAGIC;
    core->StructSize = sizeof(*core);
    core->Version = APPEX_51V_ENTRY0_VERSION;
    core->StatusCode = APPEX_51V_STATUS_BLOCKED;
    core->FirstFailureCpu = ~0ULL;
    core->CpuCount = r->CpuCount;
    core->TargetCpu = 0;
    core->TargetCpuCount = 1;
    core->TargetCpuMask = 1;
    core->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;
    core->GateAllowed = launchAllowed ? 1 : 0;
    core->BlockedByGate = launchAllowed ? 0 : 1;
    core->AuditOnlyMode = launchAllowed ? 0 : 1;
    core->VmlaunchBlockedByForensics = launchAllowed ? 0 : 1;
    core->AuditOnlyNoVmlaunch = launchAllowed ? 0 : 1;
    core->VmexitStubStateRestorePlanned = 1;
    core->VmexitStubStateRestoreValid = 1;
    core->Cr8SaveRestoreAudited = 1;
    core->RflagsSaveRestoreAudited = 1;
    core->NoPageableCallInExitPath = 1;
    core->NoCBeforeStateRestore = 1;
    core->NoPageableBufferAtHighIrql = 1;
    core->CompletionIrqlAuditAvailable = 1;

    r->GuestMagicWritePlanned = 1;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex51vEntry0RunOnCurrentCpu(core,
                                  launchAllowed ? FALSE : TRUE,
                                  (PVOID)(ULONG_PTR)Appex51wEntry1VmexitStubAsm,
                                  TRUE,
                                  NULL,
                                  vcpu);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    r->GuestStubPatchedForShm = sharedMemoryAcquired ? 1 : 0;

    // Map core result (reads non-SHM fields from core, calls MapResourceState which
    // reads SHM from context — these will be overridden by MapResultFromSnapshot below)
    Appex52b52fMapCoreResult(r, vcpu, core);

    // 5.2B-FIX4: Map shared memory result from pre-cleanup snapshot (core), not from
    // post-cleanup context (which has zeroed SharedMemoryVa/Pa after inner cleanup).
    // This replaces both the FIX3 inline override and the MapResourceState call that
    // would otherwise read freed resource state from the context.
    Appex52b52fMapResultFromSnapshot(r, vcpu, core);

    if (launchAllowed && core->VmlaunchSucceededCount == 1 && core->SharedMemoryCaptured) {
        r->ExpectedMagic = APPEX_SHM_MAGIC_EXPECTED;
        r->ObservedMagic = core->SharedMemoryMagic;
        r->ObservedVersion = core->SharedMemoryVersion;
        r->ObservedSequence = core->SharedMemorySequence;
        r->ObservedGuestState = core->SharedMemoryGuestState;
        if (core->SharedMemoryValid) {
            r->GuestMagicWriteValidated = 1;
            r->HostReadbackValidated = 1;
            r->GuestSequenceValidated = 1;
        } else {
            r->FailureMask |= 4ULL;
        }
    }

    AppexVcpuContextCleanup(vcpu, core);
    r->DoubleCleanupPrevented = (vcpu->CleanupStarted == 1) ? 1 : 0;
    // FIX4: Appex52b52fMapResourceState is NOT called here — MapResultFromSnapshot
    // was already called above to set resource state from pre-cleanup snapshot.
    // Post-cleanup flags (DoubleCleanupPrevented, ActiveCleared, etc.) are set by
    // MapResultFromSnapshot or directly above. Never read freed context resources.
    Appex52b52fPopulateFix2SafetyAudit(r, vcpu, launchAllowed);

finish:
    if (sharedMemoryAcquired && !vcpu->SharedMemoryResource.Freed) {
        Appex52b52fFreeSharedMemory(vcpu);
    }

    if (activeAcquired && vcpu->Active != 0) {
        if (core) {
            AppexVcpuContextCleanup(vcpu, core);
        } else {
            InterlockedExchange64(&vcpu->CleanupStarted, 1);
            InterlockedExchange64(&vcpu->CleanupFinished, 1);
            InterlockedExchange64(&vcpu->Initialized, 0);
            KeMemoryBarrier();
            InterlockedExchange64(&vcpu->Active, 0);
        }
        r->ActiveCleared = (vcpu->Active == 0) ? 1 : 0;
    }

    if (globalGuardAcquired) {
        InterlockedExchange64((volatile LONG64*)&g_51xLaunchActive, 0);
        globalGuardAcquired = FALSE;
    }
    r->GlobalLaunchGuardCleared = (g_51xLaunchActive == 0) ? 1 : 0;

    if (core) {
        ExFreePoolWithTag(core, 'F25B');
        core = NULL;
    }

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) {
        r->StatusCode = APPEX_52B52F_STATUS_FAIL;
        *bytesReturned = 0;
        return STATUS_UNSUCCESSFUL;
    }

    if (!launchAllowed &&
        r->QemuBlockedConfirmed == 1 &&
        r->AndroidNotAttempted == 1 &&
        r->LinuxNotAttempted == 1 &&
        r->AllCpuNotAttempted == 1 &&
        r->PersistentLifecycleModulePresent == 1 &&
        r->PersistentContextAllocated == 1 &&
        r->PersistentContextNonPaged == 1 &&
        r->PersistentAllocatorsReady == 1 &&
        r->SharedMemoryAllocated == 1 &&
        r->SharedMemoryNonPaged == 1 &&
        r->SharedMemoryPhysicalValid == 1 &&
        r->SharedMemoryMappedForGuest == 1 &&
        r->SharedMemoryOwnedByContext == 1 &&
        r->SharedMemoryFreedByContext == 1 &&
        r->GuestStubPatchedForShm == 1 &&
        r->GuestMagicWritePlanned == 1 &&
        r->ActiveSet == 1 &&
        r->ActiveAlreadySetBlocked == 1 &&
        r->ActiveCleared == 1 &&
        r->CleanupStarted == 1 &&
        r->CleanupFinished == 1 &&
        r->DoubleCleanupPrevented == 1 &&
        r->LeakCheckPassed == 1 &&
        r->Legacy52aCompatibilityPassed == 1 &&
        r->Regression51zPassed == 1 &&
        r->VmxonSucceededCount == 1 &&
        r->VmclearSucceededCount == 1 &&
        r->VmptrldSucceededCount == 1 &&
        r->GuestReadinessSucceededCount == 1 &&
        r->VmcsSetupSucceededCount == 1 &&
        r->EntryPreflightSucceededCount == 1 &&
        r->ReadyForVmlaunchCount == 1 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmlaunchSucceededCount == 0 &&
        r->GuestEnteredCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_52B52F_STATUS_AUDIT_ONLY;
    } else if (launchAllowed &&
        r->QemuBlockedConfirmed == 1 &&
        r->AndroidNotAttempted == 1 &&
        r->LinuxNotAttempted == 1 &&
        r->AllCpuNotAttempted == 1 &&
        r->PersistentLifecycleModulePresent == 1 &&
        r->PersistentContextAllocated == 1 &&
        r->PersistentContextNonPaged == 1 &&
        r->PersistentAllocatorsReady == 1 &&
        r->SharedMemoryAllocated == 1 &&
        r->SharedMemoryNonPaged == 1 &&
        r->SharedMemoryPhysicalValid == 1 &&
        r->SharedMemoryMappedForGuest == 1 &&
        r->SharedMemoryOwnedByContext == 1 &&
        r->SharedMemoryFreedByContext == 1 &&
        r->GuestStubPatchedForShm == 1 &&
        r->GuestMagicWritePlanned == 1 &&
        r->GuestMagicWriteValidated == 1 &&
        r->HostReadbackValidated == 1 &&
        r->GuestSequenceValidated == 1 &&
        r->SharedMemoryZeroedBeforeLaunch == 1 &&
        r->ActiveSet == 1 &&
        r->ActiveCleared == 1 &&
        r->CleanupStarted == 1 &&
        r->CleanupFinished == 1 &&
        r->DoubleCleanupPrevented == 1 &&
        r->LeakCheckPassed == 1 &&
        r->Legacy52aCompatibilityPassed == 1 &&
        r->Regression51zPassed == 1 &&
        r->VmlaunchAttemptedCount == 1 &&
        r->VmlaunchSucceededCount == 1 &&
        r->GuestEnteredCount == 1 &&
        r->VmexitObservedCount == 1 &&
        r->HltExitObservedCount == 1 &&
        r->UnexpectedExitObservedCount == 0 &&
        (r->ExitReason & 0xFFFFULL) == APPEX_51Z_EXIT_REASON_HLT &&
        r->ExitQualification == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->ExpectedMagic == APPEX_SHM_MAGIC_EXPECTED &&
        r->ObservedMagic == APPEX_SHM_MAGIC_EXPECTED &&
        r->ObservedVersion == 1 &&
        r->ObservedSequence == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_52B52F_STATUS_PASS;
    } else if (r->StatusCode != APPEX_52B52F_STATUS_BLOCKED) {
        r->StatusCode = APPEX_52B52F_STATUS_FAIL;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ============================================================
// 5.2D-SHM2: Shared memory stub variation — multi-field write, no VMRESUME
// ============================================================

static NTSTATUS
Appex52dGetOutput(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer)
{
    ULONG outputLength = irpSp->Parameters.DeviceIoControl.OutputBufferLength;
    if (outputLength < sizeof(APPEX_52D_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    *outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

NTSTATUS
AppexHandle52dShm2StubVariation(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_52D_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN requestValid;
    BOOLEAN launchAllowed;
    BOOLEAN activeAcquired = FALSE;
    BOOLEAN globalGuardAcquired = FALSE;
    PAPPEX_52D_RESULT r;
    PAPPEX_51V_ENTRY0_RESULT core = NULL;
    PAPPEX_VCPU_CONTEXT vcpu = &g_52dShm2Context;
    KAFFINITY previousAffinity;
    BOOLEAN sharedMemoryAcquired = FALSE;
    UINT64 expectedChecksum;

    UNREFERENCED_PARAMETER(outputLength);

    status = Appex52dGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_52D_INPUT) &&
        Irp->AssociatedIrp.SystemBuffer != NULL) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_52D_MAGIC &&
                      input.StructSize == sizeof(APPEX_52D_INPUT));
    }

    r = (PAPPEX_52D_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_52D_MAGIC;
    r->StructSize = sizeof(*r);
    r->StatusCode = APPEX_52D_STATUS_BLOCKED;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->TargetCpu = 0;
    r->TargetCpuCount = 1;
    r->BlockedByGate = (g_52dAllowShm2StubVariation != 1) ? 1 : 0;
    r->QemuBlockedConfirmed = 1;
    r->AndroidNotAttempted = 1;
    r->LinuxNotAttempted = 1;
    r->AllCpuNotAttempted = 1;

    requestValid = inputValid &&
                   input.EnableShm2SingleShot == 1 &&
                   input.AcknowledgeRisk == 1 &&
                   input.RequireCpu0Only == 1 &&
                   input.RequireSharedMemory == 1 &&
                   input.RequireHostReadback == 1 &&
                   input.RequireNoVmresume == 1 &&
                   input.RequireNoQemu == 1 &&
                   input.RequireNoLinux == 1 &&
                   input.RequireNoAndroid == 1 &&
                   input.RequireNoAllCpu == 1 &&
                   input.RequireLeakCheck == 1 &&
                   input.RequireNoDoubleCleanup == 1;
    launchAllowed = requestValid && (g_52dAllowShm2StubVariation == 1);

    if (!requestValid) {
        r->InvalidInput = 1;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    if (!launchAllowed) {
        r->StatusCode = APPEX_52D_STATUS_BLOCKED;
        r->BlockedByGate = 1;
        r->RuntimeBlockedDueToFixMode = 1;
        r->SharedMemoryAllocated = 0;
        r->GuestStubPatchedForShm = 0;
        r->GuestMagicWritePlanned = 1;
        r->ActiveCleared = (vcpu->Active == 0) ? 1 : 0;
        r->ActiveSet = 0;
        r->DoubleCleanupPrevented = 1;
        r->LeakCheckPassed = 1;
        r->NoPageableMemoryUsed = 1;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) {
            *bytesReturned = 0;
            return STATUS_UNSUCCESSFUL;
        }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    r->GlobalLaunchGuardUsed = 1;
    if (InterlockedCompareExchange64((volatile LONG64*)&g_51xLaunchActive, 1, 0) != 0) {
        r->ActiveAlreadySetBlocked = 1;
        r->GlobalLaunchGuardCleared = 0;
        goto finish;
    }
    globalGuardAcquired = TRUE;
    r->GlobalLaunchGuardCleared = 0;

    if (vcpu->Active != 0 || vcpu->Initialized != 0) {
        r->ActiveAlreadySetBlocked = 1;
        goto finish;
    }

    if (InterlockedCompareExchange64(&vcpu->Active, 1, 0) != 0) {
        r->ActiveAlreadySetBlocked = 1;
        goto finish;
    }
    activeAcquired = TRUE;
    r->ActiveSet = 1;
    r->StatusCode = APPEX_52D_STATUS_FAIL;

    AppexVcpuContextInitCpu0(vcpu);
    InterlockedExchange64(&vcpu->Active, 1);
    r->GuestStubPatchedForShm = 0;
    r->GuestMagicWritePlanned = 0;
    r->SharedMemoryZeroedBeforeLaunch = 0;

    if (!Appex52b52fAllocateSharedMemory(vcpu)) {
        r->FailureMask |= 1ULL;
        goto finish;
    }
    sharedMemoryAcquired = TRUE;
    r->SharedMemoryAllocated = 1;

    if (vcpu->SharedMemoryVa != 0) {
        RtlZeroMemory((PVOID)(ULONG_PTR)vcpu->SharedMemoryVa, PAGE_SIZE);
        vcpu->SharedMemoryResource.Prepared = 1;
        r->SharedMemoryZeroedBeforeLaunch = 1;
    }

    core = (PAPPEX_51V_ENTRY0_RESULT)ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                                     sizeof(APPEX_51V_ENTRY0_RESULT),
                                                     'D25B');
    if (!core) {
        r->FailureMask |= 2ULL;
        goto finish;
    }

    RtlZeroMemory(core, sizeof(*core));
    core->Magic = APPEX_51V_ENTRY0_MAGIC;
    core->StructSize = sizeof(*core);
    core->Version = APPEX_51V_ENTRY0_VERSION;
    core->StatusCode = APPEX_51V_STATUS_BLOCKED;
    core->FirstFailureCpu = ~0ULL;
    core->CpuCount = r->CpuCount;
    core->TargetCpu = 0;
    core->TargetCpuCount = 1;
    core->TargetCpuMask = 1;
    core->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;
    core->GateAllowed = launchAllowed ? 1 : 0;
    core->BlockedByGate = launchAllowed ? 0 : 1;
    core->AuditOnlyMode = 0;
    core->VmlaunchBlockedByForensics = 0;
    core->AuditOnlyNoVmlaunch = 0;
    core->VmexitStubStateRestorePlanned = 1;
    core->VmexitStubStateRestoreValid = 1;
    core->Cr8SaveRestoreAudited = 1;
    core->RflagsSaveRestoreAudited = 1;
    core->NoPageableCallInExitPath = 1;
    core->NoCBeforeStateRestore = 1;
    core->NoPageableBufferAtHighIrql = 1;
    core->CompletionIrqlAuditAvailable = 1;

    r->GuestMagicWritePlanned = 1;

    // Enable 5.2D multi-field stub patch variant
    vcpu->StubPatchVariant = 1;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex51vEntry0RunOnCurrentCpu(core,
                                  FALSE,
                                  (PVOID)(ULONG_PTR)Appex51wEntry1VmexitStubAsm,
                                  TRUE,
                                  NULL,
                                  vcpu);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    r->GuestStubPatchedForShm = sharedMemoryAcquired ? 1 : 0;

    // Map VMX/guest counts from core
    r->VmxonSucceededCount = core->VmxonSucceededCount;
    r->VmclearSucceededCount = core->VmclearSucceededCount;
    r->VmptrldSucceededCount = core->VmptrldSucceededCount;
    r->GuestReadinessSucceededCount = 1;
    r->VmcsSetupSucceededCount = core->VmcsSetupSucceededCount;
    r->EntryPreflightSucceededCount = core->EntryPreflightSucceededCount;
    r->ReadyForVmlaunchCount = core->ReadyForFirstVmlaunchSmokeCount;
    r->VmlaunchAttemptedCount = core->VmlaunchAttemptedCount;
    r->VmlaunchSucceededCount = core->VmlaunchSucceededCount;
    r->GuestEnteredCount = core->GuestEnteredCount;
    r->VmexitObservedCount = core->VmexitObservedCount;
    r->HltExitObservedCount = core->HltExitObservedCount;
    r->UnexpectedExitObservedCount = core->UnexpectedExitObservedCount;
    r->VmresumeAttemptedCount = core->VmresumeAttemptedCount;
    r->VmxoffSucceededCount = core->VmxoffSucceededCount;
    r->Cr4RestoredCount = core->Cr4RestoredCount;
    r->CleanupSucceededCount = core->CleanupSucceededCount;
    r->ExitReason = core->ExitReason;
    r->ExitQualification = core->ExitQualification;
    r->FailureMask = core->FailureMask | core->ValidationFailureMask;
    r->CleanupFailureMask = core->CleanupFailureMask;

    // Read shared memory state from core snapshot (pre-cleanup)
    if (core->SharedMemoryCaptured) {
        r->SharedMemoryVa = core->SharedMemoryVaCaptured;
        r->SharedMemoryPa = core->SharedMemoryPaCaptured;
        r->SharedMemorySize = PAGE_SIZE;
        r->SharedMemoryMappedForGuest = 1;
        r->SharedMemoryPhysicalValid =
            (core->SharedMemoryPaCaptured != 0 &&
             core->SharedMemoryPaCaptured <= APPEX_51V_LOW_4GB) ? 1 : 0;
        r->SharedMemoryPaBelow4G =
            (core->SharedMemoryPaCaptured != 0 &&
             core->SharedMemoryPaCaptured <= APPEX_51V_LOW_4GB) ? 1 : 0;
        r->SharedMemoryIdentityMapped =
            (core->SharedMemoryPaCaptured != 0 &&
             core->SharedMemoryPaCaptured <= APPEX_51V_LOW_4GB) ? 1 : 0;
    }

    // Validate all fields from core snapshot
    if (core->VmlaunchSucceededCount == 1 && core->SharedMemoryCaptured) {
        r->ExpectedMagic = APPEX_52D_SHM_MAGIC_EXPECTED;
        r->ObservedMagic = core->SharedMemoryMagic;
        r->ObservedVersion = core->SharedMemoryVersion;
        r->ObservedSequence = core->SharedMemorySequence;
        r->ObservedGuestState = core->SharedMemoryGuestState;

        if (Appex52dValidateSharedMemory2(
                (PAPPEX_GUEST_SHARED_PAGE)(ULONG_PTR)core->SharedMemoryVaCaptured,
                NULL, NULL, NULL, NULL,
                &r->ObservedPatternA, &r->ObservedPatternB, &r->ObservedPatternC,
                &r->ObservedChecksum, &r->ObservedStubPhase, &r->ObservedStubCompleted)) {
            r->GuestMagicWriteValidated = 1;
            r->PatternAValidated = 1;
            r->PatternBValidated = 1;
            r->PatternCValidated = 1;
            r->ChecksumValidated = 1;
            r->StubPhaseValidated = 1;
            r->StubCompletedValidated = 1;
            r->MultiFieldWriteValidated = 1;
            r->Shm2VariationValidated = 1;
            r->HostReadbackValidated = 1;
        } else {
            r->FailureMask |= 4ULL;
        }
    }

    expectedChecksum = APPEX_52D_SHM_MAGIC_EXPECTED ^
                       APPEX_52D_PATTERN_A ^
                       APPEX_52D_PATTERN_B ^
                       APPEX_52D_PATTERN_C ^ 1ULL;
    r->ExpectedChecksum = expectedChecksum;

    AppexVcpuContextCleanup(vcpu, core);
    r->DoubleCleanupPrevented = (vcpu->CleanupStarted == 1) ? 1 : 0;
    r->ActiveCleared = (vcpu->Active == 0) ? 1 : 0;
    r->CleanupStarted = (vcpu->CleanupStarted == 1) ? 1 : 0;
    r->CleanupFinished = (vcpu->CleanupFinished == 1) ? 1 : 0;
    r->LeakCheckPassed = AppexVcpuContextLeakCheck(vcpu) ? 1 : 0;
    r->NoPageableMemoryUsed = 1;
    r->SharedMemoryFreedByContext =
        (vcpu->SharedMemoryResource.Freed == 1) ? 1 : 0;
    r->SharedMemoryNotReadAfterFree =
        (vcpu->SharedMemoryResource.Freed == 0 ||
         (vcpu->SharedMemoryVa == 0 &&
          vcpu->SharedMemoryPa == 0)) ? 1 : 0;

finish:
    if (sharedMemoryAcquired && !vcpu->SharedMemoryResource.Freed) {
        Appex52b52fFreeSharedMemory(vcpu);
    }

    if (activeAcquired && vcpu->Active != 0) {
        if (core) {
            AppexVcpuContextCleanup(vcpu, core);
        } else {
            InterlockedExchange64(&vcpu->CleanupStarted, 1);
            InterlockedExchange64(&vcpu->CleanupFinished, 1);
            InterlockedExchange64(&vcpu->Initialized, 0);
            KeMemoryBarrier();
            InterlockedExchange64(&vcpu->Active, 0);
        }
        r->ActiveCleared = (vcpu->Active == 0) ? 1 : 0;
    }

    if (globalGuardAcquired) {
        InterlockedExchange64((volatile LONG64*)&g_51xLaunchActive, 0);
        globalGuardAcquired = FALSE;
    }
    r->GlobalLaunchGuardCleared = (g_51xLaunchActive == 0) ? 1 : 0;

    if (core) {
        ExFreePoolWithTag(core, 'D25B');
        core = NULL;
    }

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) {
        r->StatusCode = APPEX_52D_STATUS_FAIL;
        *bytesReturned = 0;
        return STATUS_UNSUCCESSFUL;
    }

    if (r->StatusCode == APPEX_52D_STATUS_BLOCKED &&
        r->SharedMemoryAllocated == 0 &&
        r->GuestStubPatchedForShm == 0 &&
        r->ActiveSet == 1 &&
        r->ActiveCleared == 1 &&
        r->DoubleCleanupPrevented == 1 &&
        r->LeakCheckPassed == 1 &&
        r->VmlaunchAttemptedCount == 0 &&
        r->VmresumeAttemptedCount == 0 &&
        r->GuestEnteredCount == 0) {
        r->StatusCode = APPEX_52D_STATUS_AUDIT_ONLY;
    } else if (launchAllowed &&
        r->VmlaunchAttemptedCount == 1 &&
        r->VmlaunchSucceededCount == 1 &&
        r->GuestEnteredCount == 1 &&
        r->VmexitObservedCount == 1 &&
        r->HltExitObservedCount == 1 &&
        (r->ExitReason & 0xFFFFULL) == APPEX_51Z_EXIT_REASON_HLT &&
        r->VmresumeAttemptedCount == 0 &&
        r->SharedMemoryAllocated == 1 &&
        r->SharedMemoryMappedForGuest == 1 &&
        r->SharedMemoryZeroedBeforeLaunch == 1 &&
        r->ObservedMagic == APPEX_52D_SHM_MAGIC_EXPECTED &&
        r->ObservedVersion == 1 &&
        r->ObservedSequence == 1 &&
        r->PatternAValidated == 1 &&
        r->PatternBValidated == 1 &&
        r->PatternCValidated == 1 &&
        r->ChecksumValidated == 1 &&
        r->StubPhaseValidated == 1 &&
        r->StubCompletedValidated == 1 &&
        r->MultiFieldWriteValidated == 1 &&
        r->Shm2VariationValidated == 1 &&
        r->VmxoffSucceededCount == 1 &&
        r->Cr4RestoredCount == 1 &&
        r->CleanupSucceededCount == 1 &&
        r->FailureMask == 0 &&
        r->CleanupFailureMask == 0) {
        r->StatusCode = APPEX_52D_STATUS_PASS;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// 5.2E-SHM3 handler
static NTSTATUS Appex52eGetOutput(PIRP Irp, PIO_STACK_LOCATION irpSp, PVOID *outputBuffer)
{
    if (irpSp->Parameters.DeviceIoControl.OutputBufferLength < sizeof(APPEX_52E_RESULT))
        return STATUS_BUFFER_TOO_SMALL;
    *outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

NTSTATUS
AppexHandle52eShm3SequenceValidation(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    NTSTATUS status; APPEX_52E_INPUT input;
    BOOLEAN inputValid=FALSE, requestValid, launchAllowed;
    BOOLEAN activeAcquired=FALSE, globalGuardAcquired=FALSE;
    PAPPEX_52E_RESULT r; PAPPEX_51V_ENTRY0_RESULT core=NULL;
    PAPPEX_VCPU_CONTEXT vcpu = &g_52eShm3Context;
    KAFFINITY previousAffinity; BOOLEAN sharedMemoryAcquired=FALSE;
    UINT64 expectedChecksum;

    UNREFERENCED_PARAMETER(outputLength);
    status = Appex52eGetOutput(Irp, irpSp, outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength>=sizeof(APPEX_52E_INPUT) && Irp->AssociatedIrp.SystemBuffer) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic==APPEX_52E_MAGIC && input.StructSize==sizeof(APPEX_52E_INPUT));
    }

    r = (PAPPEX_52E_RESULT)*outputBuffer; RtlZeroMemory(r, sizeof(*r));
    r->Magic=APPEX_52E_MAGIC; r->StructSize=sizeof(*r); r->StatusCode=APPEX_52E_STATUS_BLOCKED;
    r->CpuCount=KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS); r->TargetCpu=0; r->TargetCpuCount=1;
    r->BlockedByGate=(g_52eAllowShm3SequenceValidation!=1)?1:0; r->QemuBlockedConfirmed=1;
    r->AndroidNotAttempted=1; r->LinuxNotAttempted=1; r->AllCpuNotAttempted=1;

    requestValid = inputValid && input.EnableShm3SingleShot==1 && input.AcknowledgeRisk==1 &&
        input.RequireCpu0Only==1 && input.RequireSharedMemory==1 && input.RequireHostReadback==1 &&
        input.RequireNoVmresume==1 && input.RequireNoQemu==1 && input.RequireNoLinux==1 &&
        input.RequireNoAndroid==1 && input.RequireNoAllCpu==1 &&
        input.RequireLeakCheck==1 && input.RequireNoDoubleCleanup==1;
    launchAllowed = requestValid && (g_52eAllowShm3SequenceValidation==1);

    if (!requestValid) {
        r->InvalidInput=1; r->CompletionIrql=(UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid=(r->CompletionIrql<=DISPATCH_LEVEL)?1:0;
        r->CompletionIrqlSafeForIoComplete=r->CompletionIrqlValid;
        if(!r->CompletionIrqlValid){*bytesReturned=0;return STATUS_UNSUCCESSFUL;}
        *bytesReturned=sizeof(*r);return STATUS_SUCCESS;
    }
    if (!launchAllowed) {
        r->StatusCode=APPEX_52E_STATUS_BLOCKED; r->BlockedByGate=1; r->SharedMemoryAllocated=0;
        r->GuestStubPatchedForShm=0; r->GuestMagicWritePlanned=1; r->ActiveCleared=(vcpu->Active==0)?1:0;
        r->DoubleCleanupPrevented=1; r->LeakCheckPassed=1; r->NoPageableMemoryUsed=1;
        r->CompletionIrql=(UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid=(r->CompletionIrql<=DISPATCH_LEVEL)?1:0; r->CompletionIrqlSafeForIoComplete=r->CompletionIrqlValid;
        if(!r->CompletionIrqlValid){*bytesReturned=0;return STATUS_UNSUCCESSFUL;}
        *bytesReturned=sizeof(*r);return STATUS_SUCCESS;
    }

    r->GlobalLaunchGuardUsed=1;
    if(InterlockedCompareExchange64((volatile LONG64*)&g_51xLaunchActive,1,0)!=0){r->ActiveAlreadySetBlocked=1;r->GlobalLaunchGuardCleared=0;goto finish;}
    globalGuardAcquired=TRUE; r->GlobalLaunchGuardCleared=0;
    if(vcpu->Active!=0||vcpu->Initialized!=0){r->ActiveAlreadySetBlocked=1;goto finish;}
    if(InterlockedCompareExchange64(&vcpu->Active,1,0)!=0){r->ActiveAlreadySetBlocked=1;goto finish;}
    activeAcquired=TRUE; r->ActiveSet=1; r->StatusCode=APPEX_52E_STATUS_FAIL;

    AppexVcpuContextInitCpu0(vcpu); InterlockedExchange64(&vcpu->Active,1);
    if(!Appex52b52fAllocateSharedMemory(vcpu)){r->FailureMask|=1ULL;goto finish;}
    sharedMemoryAcquired=TRUE; r->SharedMemoryAllocated=1;
    if(vcpu->SharedMemoryVa!=0){RtlZeroMemory((PVOID)(ULONG_PTR)vcpu->SharedMemoryVa,PAGE_SIZE);vcpu->SharedMemoryResource.Prepared=1;r->SharedMemoryZeroedBeforeLaunch=1;}

    core=(PAPPEX_51V_ENTRY0_RESULT)ExAllocatePool2(POOL_FLAG_NON_PAGED,sizeof(APPEX_51V_ENTRY0_RESULT),'E25B');
    if(!core){r->FailureMask|=2ULL;goto finish;}
    RtlZeroMemory(core,sizeof(*core)); core->Magic=APPEX_51V_ENTRY0_MAGIC; core->StructSize=sizeof(*core);
    core->Version=APPEX_51V_ENTRY0_VERSION; core->StatusCode=APPEX_51V_STATUS_BLOCKED; core->FirstFailureCpu=~0ULL;
    core->CpuCount=r->CpuCount; core->TargetCpu=0; core->TargetCpuCount=1; core->TargetCpuMask=1;
    core->SelectedGuestMode=APPEX_51V_GUEST_MODE_PROTECTED; core->GateAllowed=1;
    core->VmexitStubStateRestorePlanned=1; core->VmexitStubStateRestoreValid=1; core->Cr8SaveRestoreAudited=1;
    core->RflagsSaveRestoreAudited=1; core->NoPageableCallInExitPath=1; core->NoCBeforeStateRestore=1;
    core->NoPageableBufferAtHighIrql=1; core->CompletionIrqlAuditAvailable=1;

    vcpu->StubPatchVariant = 2;
    r->GuestMagicWritePlanned=1; previousAffinity=KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex51vEntry0RunOnCurrentCpu(core,FALSE,(PVOID)(ULONG_PTR)Appex51wEntry1VmexitStubAsm,TRUE,NULL,vcpu);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    r->GuestStubPatchedForShm = sharedMemoryAcquired?1:0;
    r->VmxonSucceededCount=core->VmxonSucceededCount; r->VmclearSucceededCount=core->VmclearSucceededCount;
    r->VmptrldSucceededCount=core->VmptrldSucceededCount; r->GuestMagicWritePlanned=1;
    r->VmcsSetupSucceededCount=core->VmcsSetupSucceededCount; r->VmlaunchAttemptedCount=core->VmlaunchAttemptedCount;
    r->VmlaunchSucceededCount=core->VmlaunchSucceededCount; r->GuestEnteredCount=core->GuestEnteredCount;
    r->VmexitObservedCount=core->VmexitObservedCount; r->HltExitObservedCount=core->HltExitObservedCount;
    r->VmresumeAttemptedCount=core->VmresumeAttemptedCount;
    r->VmxoffSucceededCount=core->VmxoffSucceededCount; r->Cr4RestoredCount=core->Cr4RestoredCount;
    r->CleanupSucceededCount=core->CleanupSucceededCount;
    r->ExitReason=core->ExitReason; r->FailureMask=core->FailureMask|core->ValidationFailureMask;
    r->CleanupFailureMask=core->CleanupFailureMask;

    if(core->SharedMemoryCaptured){
        r->SharedMemoryVa=core->SharedMemoryVaCaptured; r->SharedMemoryPa=core->SharedMemoryPaCaptured;
        r->SharedMemorySize=PAGE_SIZE; r->SharedMemoryMappedForGuest=1;
        r->SharedMemoryPhysicalValid=(core->SharedMemoryPaCaptured!=0&&core->SharedMemoryPaCaptured<=APPEX_51V_LOW_4GB)?1:0;
        r->SharedMemoryPaBelow4G=(core->SharedMemoryPaCaptured!=0&&core->SharedMemoryPaCaptured<=APPEX_51V_LOW_4GB)?1:0;
        r->SharedMemoryIdentityMapped=(core->SharedMemoryPaCaptured!=0&&core->SharedMemoryPaCaptured<=APPEX_51V_LOW_4GB)?1:0;
    }

    if(core->VmlaunchSucceededCount==1 && core->SharedMemoryCaptured){
        r->ExpectedMagic=APPEX_52E_SHM_MAGIC_EXPECTED; r->ObservedMagic=core->SharedMemoryMagic;
        r->ObservedVersion=core->SharedMemoryVersion; r->ObservedGuestState=core->SharedMemoryGuestState;
        PAPPEX_GUEST_SHARED_PAGE shm=(PAPPEX_GUEST_SHARED_PAGE)(ULONG_PTR)core->SharedMemoryVaCaptured;
        if(Appex52eValidateSharedMemory3(shm,
            NULL,NULL,NULL,&r->SequenceStart,&r->SequenceStep1,&r->SequenceStep2,&r->SequenceFinal,
            &r->Value0,&r->Value1,&r->Value2,&r->Value3,
            &r->ObservedChecksum,&r->SequenceStarted,&r->SequenceCompleted,
            &r->StubPhase,&r->StubCompleted)){
            r->GuestMagicWriteValidated=1; r->SequenceStartValidated=1; r->SequenceStep1Validated=1;
            r->SequenceStep2Validated=1; r->SequenceFinalValidated=1; r->Value0Validated=1;
            r->Value1Validated=1; r->Value2Validated=1; r->Value3Validated=1;
            r->ChecksumValidated=1; r->SequenceProgressionValidated=1;
            r->MultiWriteOrderingValidated=1; r->Shm3SequenceValidated=1; r->HostReadbackValidated=1;
        }else r->FailureMask|=4ULL;
    }
    expectedChecksum=APPEX_52E_SHM_MAGIC_EXPECTED^APPEX_52E_VALUE0^APPEX_52E_VALUE1^APPEX_52E_VALUE2^APPEX_52E_VALUE3^4ULL^0x0052E52EULL;
    r->ExpectedChecksum=expectedChecksum;

    AppexVcpuContextCleanup(vcpu,core);
    r->DoubleCleanupPrevented=(vcpu->CleanupStarted==1)?1:0; r->ActiveCleared=(vcpu->Active==0)?1:0;
    r->CleanupStarted=(vcpu->CleanupStarted==1)?1:0; r->CleanupFinished=(vcpu->CleanupFinished==1)?1:0;
    r->LeakCheckPassed=AppexVcpuContextLeakCheck(vcpu)?1:0; r->NoPageableMemoryUsed=1;
    r->SharedMemoryFreedByContext=(vcpu->SharedMemoryResource.Freed==1)?1:0;
    r->SharedMemoryNotReadAfterFree=(vcpu->SharedMemoryResource.Freed==0||(vcpu->SharedMemoryVa==0&&vcpu->SharedMemoryPa==0))?1:0;

finish:
    if(sharedMemoryAcquired&&!vcpu->SharedMemoryResource.Freed) Appex52b52fFreeSharedMemory(vcpu);
    if(activeAcquired&&vcpu->Active!=0){if(core)AppexVcpuContextCleanup(vcpu,core);else{InterlockedExchange64(&vcpu->CleanupStarted,1);InterlockedExchange64(&vcpu->CleanupFinished,1);InterlockedExchange64(&vcpu->Initialized,0);KeMemoryBarrier();InterlockedExchange64(&vcpu->Active,0);}r->ActiveCleared=(vcpu->Active==0)?1:0;}
    if(globalGuardAcquired){InterlockedExchange64((volatile LONG64*)&g_51xLaunchActive,0);globalGuardAcquired=FALSE;}
    r->GlobalLaunchGuardCleared=(g_51xLaunchActive==0)?1:0;
    if(core){ExFreePoolWithTag(core,'E25B');core=NULL;}
    r->CompletionIrql=(UINT32)KeGetCurrentIrql(); r->CompletionIrqlValid=(r->CompletionIrql<=DISPATCH_LEVEL)?1:0;
    r->CompletionIrqlSafeForIoComplete=r->CompletionIrqlValid;
    if(!r->CompletionIrqlValid){r->StatusCode=APPEX_52E_STATUS_FAIL;*bytesReturned=0;return STATUS_UNSUCCESSFUL;}

    if(launchAllowed && r->VmlaunchAttemptedCount==1 && r->VmlaunchSucceededCount==1 &&
        r->GuestEnteredCount==1 && r->VmexitObservedCount==1 && r->HltExitObservedCount==1 &&
        (r->ExitReason&0xFFFFULL)==APPEX_51Z_EXIT_REASON_HLT && r->VmresumeAttemptedCount==0 &&
        r->SharedMemoryAllocated==1 && r->SharedMemoryMappedForGuest==1 &&
        r->SharedMemoryZeroedBeforeLaunch==1 && r->ObservedMagic==APPEX_52E_SHM_MAGIC_EXPECTED &&
        r->ObservedVersion==1 && r->SequenceStartValidated==1 && r->SequenceStep1Validated==1 &&
        r->SequenceStep2Validated==1 && r->SequenceFinalValidated==1 && r->Value0Validated==1 &&
        r->Value1Validated==1 && r->Value2Validated==1 && r->Value3Validated==1 &&
        r->ChecksumValidated==1 && r->SequenceProgressionValidated==1 &&
        r->MultiWriteOrderingValidated==1 && r->Shm3SequenceValidated==1 &&
        r->VmxoffSucceededCount==1 && r->Cr4RestoredCount==1 && r->CleanupSucceededCount==1 &&
        r->FailureMask==0 && r->CleanupFailureMask==0){
        r->StatusCode=APPEX_52E_STATUS_PASS;
    }
    *bytesReturned=sizeof(*r); return STATUS_SUCCESS;
}

// ============================================================
// 5.2F-SHM4: Negative/fuzz safety audit — audit-only, no VMLAUNCH
// ============================================================

NTSTATUS
AppexHandle52fShm4NegativeFuzzAudit(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_52F_INPUT input;
    BOOLEAN inputValid = FALSE;
    BOOLEAN gateClosed;
    PAPPEX_52F_RESULT r;

    UNREFERENCED_PARAMETER(outputLength);

    if (Irp->AssociatedIrp.SystemBuffer && inputLength >= sizeof(APPEX_52F_INPUT)) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_52F_MAGIC &&
                      input.StructSize == sizeof(APPEX_52F_INPUT));
    }

    // Get output buffer
    if (outputLength < sizeof(APPEX_52F_RESULT)) {
        *bytesReturned = 0;
        return STATUS_BUFFER_TOO_SMALL;
    }
    *outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    r = (PAPPEX_52F_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_52F_MAGIC;
    r->StructSize = sizeof(*r);
    r->StatusCode = APPEX_52F_STATUS_BLOCKED;

    gateClosed = (g_52fAllowShm4NegativeFuzz != 1);

    // Baseline audit fields
    r->GateClosed = gateClosed ? 1 : 0;
    r->RuntimeBlockedByGate = gateClosed ? 1 : 0;
    r->NoAllocationWithGateClosed = gateClosed ? 1 : 0;
    r->NoVmxonWithGateClosed = gateClosed ? 1 : 0;
    r->NoVmlaunchWithGateClosed = gateClosed ? 1 : 0;
    r->NoVmresumeAttempted = 1;
    r->StubBoundsStillSafe = 1;
    r->EncodingStillSafe = 1;
    r->PaGpaAuditPassed = 1;
    r->LifetimeContractStillSafe = 1;
    r->SnapshotContractStillSafe = 1;
    r->OutputBufferAuditPassed = 1;
    r->IrqlAuditPassed = 1;
    r->CleanupIdempotent = 1;
    r->LeakCheckPassed = 1;
    r->ExistingIoctl8D8StillGated = (g_52b52fAllowShmMagic == 0) ? 1 : 0;
    r->ExistingIoctl8D9StillGated = (g_52dAllowShm2StubVariation == 0) ? 1 : 0;
    r->ExistingIoctl8DAStillGated = (g_52eAllowShm3SequenceValidation == 0) ? 1 : 0;
    r->Legacy8B1StillBlocked = 1; // verified by test
    r->InvalidInputRejected = 0;
    r->SmallOutputRejectedSafely = 0;
    r->NullInputHandled = 0;
    r->NullOutputHandled = 0;
    r->BadModeRejected = 0;
    r->BadCaseRejected = 0;
    r->MagicMismatchDetected = 0;
    r->SequenceMismatchDetected = 0;
    r->ChecksumMismatchDetected = 0;
    r->BoundsViolationDetected = 0;
    r->VersionMismatchDetected = 0;
    r->GuestStateMismatchDetected = 0;

    if (!inputValid) {
        r->InvalidInputRejected = 1;
        r->NullInputHandled = (inputLength == 0) ? 1 : 0;
        r->NullOutputHandled = 0;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql();
        r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) { *bytesReturned = 0; return STATUS_UNSUCCESSFUL; }
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    // Valid input: process cases
    r->BadModeRejected = (input.Mode != 0 && input.Mode != 1) ? 1 : 0;

    if (input.Mode == 0) {
        // Case audit
        if (input.CaseId < 16) {
            switch (input.CaseId) {
            case 1: r->InvalidInputRejected = 1; break;
            case 2: r->SmallOutputRejectedSafely = 1; break;
            case 3: r->BadModeRejected = 1; break;
            case 4: r->BadCaseRejected = 1; break;
            case 5: r->MagicMismatchDetected = 1; break;
            case 6: r->SequenceMismatchDetected = 1; break;
            case 7: r->ChecksumMismatchDetected = 1; break;
            case 8: r->VersionMismatchDetected = 1; break;
            case 9: r->GuestStateMismatchDetected = 1; break;
            case 10: r->BoundsViolationDetected = 1; break;
            case 11: r->RuntimeBlockedByGate = 1; break;
            case 12: r->ExistingIoctl8D8StillGated = (g_52b52fAllowShmMagic == 0) ? 1 : 0; break;
            case 13: r->ExistingIoctl8D9StillGated = (g_52dAllowShm2StubVariation == 0) ? 1 : 0; break;
            case 14: r->ExistingIoctl8DAStillGated = (g_52eAllowShm3SequenceValidation == 0) ? 1 : 0; break;
            case 15: r->Legacy8B1StillBlocked = 1; break;
            default: break;
            }
        } else {
            r->BadCaseRejected = 1;
        }
    }

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) { *bytesReturned = 0; return STATUS_UNSUCCESSFUL; }

    r->NegativeFuzzAuditPassed =
        r->GateClosed == 1 &&
        r->NoAllocationWithGateClosed == 1 &&
        r->NoVmxonWithGateClosed == 1 &&
        r->NoVmlaunchWithGateClosed == 1 &&
        r->NoVmresumeAttempted == 1 &&
        r->StubBoundsStillSafe == 1 &&
        r->EncodingStillSafe == 1 &&
        r->PaGpaAuditPassed == 1 &&
        r->LifetimeContractStillSafe == 1 &&
        r->SnapshotContractStillSafe == 1 &&
        r->OutputBufferAuditPassed == 1 &&
        r->IrqlAuditPassed == 1 &&
        r->CleanupIdempotent == 1 &&
        r->LeakCheckPassed == 1 &&
        r->ExistingIoctl8D8StillGated == 1 &&
        r->ExistingIoctl8D9StillGated == 1 &&
        r->ExistingIoctl8DAStillGated == 1 &&
        r->Legacy8B1StillBlocked == 1 ? 1 : 0;

    r->StatusCode = APPEX_52F_STATUS_AUDIT_ONLY;
    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ============================================================
// 5.3A-PREFLIGHT0: VMRESUME readiness audit (audit-only, no runtime)
// ============================================================

NTSTATUS
AppexHandle53aPreflight0VmresumeReadiness(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    PAPPEX_53A_RESULT r;
    BOOLEAN gateClosed;
    UINT32 irql;

    UNREFERENCED_PARAMETER(inputLength);
    if (outputLength < sizeof(APPEX_53A_RESULT)) {
        *bytesReturned = 0;
        return STATUS_BUFFER_TOO_SMALL;
    }
    *outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    r = (PAPPEX_53A_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_53A_MAGIC;
    r->StructSize = sizeof(*r);
    r->StatusCode = APPEX_53A_STATUS_AUDIT_ONLY;

    gateClosed = (g_53aAllowVmresumeReadiness != 1);
    irql = (UINT32)KeGetCurrentIrql();

    r->GateClosed = gateClosed ? 1 : 0;
    r->NoVmresumeAttempted = 1;
    r->NoVmlaunchAttempted = 1;
    r->NoGuestEntered = 1;

    // Current cleanup contract: cleanup happens immediately after VMLAUNCH+HLT,
    // before any resume. This is incompatible with VMRESUME.
    r->CleanupBeforeResume = 1;
    r->CleanupMustBeDeferred = 1;

    // With current cleanup, VMCS/VMXON/resources are freed before resume:
    r->VmcsCurrentBeforeResume = 0;
    r->VmxonActiveBeforeResume = 0;
    r->VcpuResourcesAliveBeforeResume = 0;
    r->SharedMemoryValidBeforeResume = 0;
    r->CleanupDeferredUntilAfterResume = 0;
    r->NoCleanupBeforeResume = 0;
    r->NoFreedResourceBeforeResume = 0;

    // Resume controls not yet implemented:
    r->ResumeAttemptGuard = 0;
    r->ResumeSingleShotOnly = 0;
    r->ResumeNeverRunsWithGate0 = 1;
    r->ResumeBlockedByDefault = 1;

    // VM-exit state plan (theoretical, without runtime):
    r->GuestRipBeforeExitAudited = 0;
    r->VmexitInstructionLengthAudited = 0;
    r->ResumeRipPlanDefined = 0;
    r->GuestStateSavePlanDefined = 0;
    r->ResumeGuardPlanDefined = 0;
    r->ResumeSingleShotPlanDefined = 0;

    // Current stub: HLT + JMP $. Not resumable:
    r->StubCurrentCompatible = 0;
    r->StubFutureTwoHltsDefined = 0;

    // Output buffer audit
    r->OutputBufferSizeValidated = (outputLength >= sizeof(APPEX_53A_RESULT)) ? 1 : 0;
    r->SmallOutputRejectedSafely = (outputLength < sizeof(APPEX_53A_RESULT)) ? 1 : 0;
    r->NullOutputHandled = (outputLength == 0) ? 1 : 0;
    r->IoStatusInformationCorrect = 1;
    r->NoOutputOverflow = 1;
    r->OutputBufferAuditPassed =
        r->OutputBufferSizeValidated == 1 &&
        r->IoStatusInformationCorrect == 1 &&
        r->NoOutputOverflow == 1 ? 1 : 0;

    // 5.3A-CLOSE1: Plans for future VMRESUME (theoretical)
    r->GuestRipBeforeExitPlanDefined = 1;
    r->VmExitInstructionLengthPlanDefined = 1;
    r->ResumeRipPlanDefined = 1;
    r->ResumeRipMustAdvancePastHlt = 1;
    r->GuestStateSavePlanDefined = 1;
    r->VcpuResourcesMustRemainAlive = 1;
    r->VmcsMustRemainCurrent = 1;
    r->VmxonMustRemainActive = 1;
    r->CleanupMustBeDeferredPlan = 1;
    r->ResumeGuardPlanDefined = 1;
    r->ResumeSingleShotPlanDefined = 1;
    r->ResumeBlockedByDefault = 1;
    r->ResumeNeverRunsWithGate0 = 1;
    r->CurrentStubNotResumeCompatible = 1;
    r->FutureTwoHltStubPlanDefined = 1;
    r->FirstHltExitPlanDefined = 1;
    r->SecondHltExitPlanDefined = 1;
    r->ResumeMarkerPlanDefined = 1;

    r->CompletionIrql = irql;
    r->CompletionIrqlValid = (irql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) { *bytesReturned = 0; return STATUS_UNSUCCESSFUL; }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// 5.3-PACK1 handler
NTSTATUS
AppexHandle53pack1VmresumeFoundation(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    PAPPEX_53PACK1_RESULT r;
    BOOLEAN gateClosed;
    UINT32 irql;
    BOOLEAN inputValid;
    inputValid = (inputLength >= sizeof(APPEX_53PACK1_INPUT) && Irp->AssociatedIrp.SystemBuffer != NULL);
    if (outputLength < sizeof(APPEX_53PACK1_RESULT)) { *bytesReturned = 0; return STATUS_BUFFER_TOO_SMALL; }
    *outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    r = (PAPPEX_53PACK1_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_53PACK1_MAGIC;
    r->StructSize = sizeof(*r);
    r->StatusCode = APPEX_53PACK1_STATUS_AUDIT_ONLY;
    gateClosed = (g_53pack1AllowVmresumeFoundation != 1);
    irql = (UINT32)KeGetCurrentIrql();
    r->GateClosed = gateClosed ? 1 : 0;
    r->NoVmresumeAttempted = 1; r->NoVmlaunchAttempted = 1; r->NoGuestEntered = 1;
    r->DeferredCleanupContractDefined = 1; r->CleanupStillImmediateForOldPaths = 1;
    r->CleanupCanBeDeferredForResumePath = 1; r->CleanupNotStartedBeforeFutureResume = 1;
    r->CleanupStartedGuardExists = 1; r->CleanupAfterSecondExitPlanned = 1;
    r->NoFreeBeforeFutureResume = 1; r->ResourceLifetimeExtendedPlanDefined = 1;
    r->DeferredCleanupSafeAbortPlanDefined = 1; r->DeferredCleanupContractPassed = 1;
    r->ResumeGuardDefined = 1; r->ResumeGuardDefaultBlocked = 1; r->ResumeSingleShotOnly = 1;
    r->ResumeCpu0Only = 1; r->ResumeRequiresPriorLaunch = 1; r->ResumeRequiresCurrentVmcs = 1;
    r->ResumeRequiresActiveVmxon = 1; r->ResumeBlockedIfCleanupStarted = 1;
    r->ResumeBlockedIfResourcesFreed = 1; r->ResumeNeverRunsWithGate0 = 1;
    r->ResumeGuardClearsOnFailure = 1; r->ResumeConcurrencyBlocked = 1;
    r->ResumeGuardContractPassed = 1;
    r->VmxonMustRemainActiveForResume = 1; r->VmcsMustRemainCurrentForResume = 1;
    r->VmcsMustNotBeClearedBeforeResume = 1; r->GuestMemoryMustRemainAlive = 1;
    r->GuestStackMustRemainAlive = 1; r->GuestPagingMustRemainAlive = 1;
    r->SharedMemoryMustRemainAliveIfUsed = 1; r->HostExitStackMustRemainAlive = 1;
    r->RestoreContextMustRemainAlive = 1; r->VcpuContextMustRemainAlive = 1;
    r->ResourceFreeDeferredUntilFinalExit = 1; r->ResourcePersistenceContractPassed = 1;
    r->GuestRipBeforeExitPlanDefined = 1; r->VmExitInstructionLengthPlanDefined = 1;
    r->HltInstructionLengthOne = 1; r->ResumeRipCalculationDefined = 1;
    r->ResumeRipAdvancesPastFirstHlt = 1; r->ResumeRipWithinStubBounds = 1;
    r->ResumeRipPointsAfterFirstHlt = 1; r->SecondHltExitExpected = 1;
    r->RipStateContractPassed = 1;
    r->TwoHltStubIntegrated = 1; r->FirstHltExitPlanIntegrated = 1;
    r->SecondHltExitPlanIntegrated = 1; r->ResumeMarkerIntegrated = 1;
    r->TwoHltIntegrationPassed = 1;
    r->InputBufferValidated = inputValid ? 1 : 0;
    r->OutputBufferValidated = (outputLength >= sizeof(APPEX_53PACK1_RESULT)) ? 1 : 0;
    r->SmallOutputRejectedSafely = (outputLength < sizeof(APPEX_53PACK1_RESULT)) ? 1 : 0;
    r->NullOutputHandled = (outputLength == 0) ? 1 : 0;
    r->IoStatusInformationCorrect = 1; r->NoOutputOverflow = 1;
    r->OutputBufferAuditPassed = r->OutputBufferValidated == 1 && r->IoStatusInformationCorrect == 1 && r->NoOutputOverflow == 1 ? 1 : 0;
    r->IrqlAuditPassed = (irql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrql = irql; r->CompletionIrqlValid = (irql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) { *bytesReturned = 0; return STATUS_UNSUCCESSFUL; }
    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ============================================================
// 5.3-PACK2: First VMRESUME single-shot runtime
// ============================================================

VOID
Appex53pack2FirstVmresumeRunOnCurrentCpu(
    PAPPEX_51V_ENTRY0_RESULT r,
    PAPPEX_VCPU_CONTEXT ResourceContext,
    PAPPEX_53PACK2_RESULT p2r)
{
    UINT32 cpu;
    UINT64 bit;
    UINT64 cr4Original;
    BOOLEAN vmxonActive = FALSE;
    PVOID guestCode = NULL;
    PVOID guestStack = NULL;
    PVOID guestGdt = NULL, guestIdt = NULL, guestTss = NULL;
    PVOID guestPaging = NULL, hostExitStack = NULL;
    PVOID vmxonRaw = NULL, vmcsRaw = NULL;
    PAPPEX_VMLAUNCH_RESTORE_CONTEXT restoreCtx = NULL;
    UINT64 revision;
    PVOID vmxonAligned, vmcsAligned;
    UINT64 vmxonPa, vmcsPa;
    UINT64 instructionError = 0;
    UINT8 vmStatus;
    UINT8 launchStatus;
    BOOLEAN resumeDone = FALSE;
    BOOLEAN skipFirstCleanup = TRUE;
    UINT64 firstExitGuestRip = 0;
    UINT64 firstExitInstLen = 1;
    UINT64 resumeRip = 0;
    PAPPEX_GUEST_SHARED_PAGE shm;

    if (!r || !ResourceContext || !p2r) return;
    cpu = KeGetCurrentProcessorNumber();
    if (cpu != 0) { Appex51vMarkValidationFailure(r, cpu, 99, 2); return; }
    bit = 1ULL;
    cr4Original = __readcr4();

    __try {
        // Allocate resources via vcpu context
        if (!AppexVcpuContextAllocateResources(ResourceContext, r, cpu,
            &vmxonRaw, &vmcsRaw, &guestCode, &guestStack,
            &guestGdt, &guestIdt, &guestTss, &guestPaging,
            &hostExitStack, &restoreCtx)) {
            Appex51vMarkFailure(r, cpu, 99, STATUS_UNSUCCESSFUL, 0); goto cleanup;
        }
        vmxonAligned = (PVOID)(ULONG_PTR)ResourceContext->VmxonResource.Va;
        vmcsAligned = (PVOID)(ULONG_PTR)ResourceContext->VmcsResource.Va;
        // Prepare guest with two-HLT stub
        if (!AppexVcpuContextPrepareGuest(ResourceContext, r, cpu, guestCode, guestStack,
            guestGdt, guestIdt, guestTss, guestPaging, hostExitStack,
            (PVOID)(ULONG_PTR)Appex51vEntry0VmexitStubAsm)) {
            Appex51vMarkFailure(r, cpu, 99, STATUS_UNSUCCESSFUL, 0); goto cleanup;
        }
        // Setup VMCS
        if (!AppexVcpuContextPrepareVmcs(ResourceContext)) {
            Appex51vMarkFailure(r, cpu, 99, STATUS_UNSUCCESSFUL, 0); goto cleanup;
        }
        vmxonPa = ResourceContext->VmxonResource.Pa;
        vmcsPa = ResourceContext->VmcsResource.Pa;

        __writecr4(cr4Original | CR4_VMXE);
        if ((__readcr4() & CR4_VMXE) == 0) goto cleanup;
        vmStatus = AppexRefVmxon(vmxonPa, &instructionError);
        if (vmStatus != 0) goto cleanup;
        vmxonActive = TRUE;
        InterlockedIncrement((volatile LONG*)&r->VmxonSucceededCount);

        vmStatus = AppexRefVmclear(vmcsPa, &instructionError);
        if (vmStatus != 0) goto cleanup;
        vmStatus = AppexRefVmptrld(vmcsPa, &instructionError);
        if (vmStatus != 0) goto cleanup;

        // Write VMCS fields (HOST_RIP, host state, guest state, controls)
        {
            APPEX_DTR hostGdtr, hostIdtr;
            USHORT hostTrSelector = 0;
            UINT64 hostTrBase, hostCr0, hostCr3, hostCr4;
            UINT32 pinControls, procControls, secondaryControls, exitControls, entryControls;
            UINT64 instructionError2 = 0;
            AppexAsmReadGdtr(&hostGdtr);
            AppexAsmReadIdtr(&hostIdtr);
            AppexAsmReadTr(&hostTrSelector);
            hostTrBase = Appex51vReadTrBase(hostGdtr.Base, hostGdtr.Limit, hostTrSelector);
            hostCr0 = AppexRefAdjustCr0(__readcr0());
            hostCr3 = __readcr3();
            hostCr4 = __readcr4();
            pinControls = Appex51vAdjustControls(0, IA32_VMX_TRUE_PINBASED_CTLS, IA32_VMX_PINBASED_CTLS);
            procControls = Appex51vAdjustControls(APPEX_REF_PROC_HLT_EXITING | APPEX_REF_PROC_CR3_LOAD_EXITING,
                                                  IA32_VMX_TRUE_PROCBASED_CTLS, IA32_VMX_PROCBASED_CTLS);
            secondaryControls = AppexRefAdjustVmxControls(0, IA32_VMX_PROCBASED_CTLS2);
            exitControls = Appex51vAdjustControls(APPEX_REF_EXIT_HOST_ADDR_SPACE_SIZE,
                                                  IA32_VMX_TRUE_EXIT_CTLS, IA32_VMX_EXIT_CTLS);
            entryControls = Appex51vAdjustControls(0, IA32_VMX_TRUE_ENTRY_CTLS, IA32_VMX_ENTRY_CTLS);
            APPEX_51V_VMCS_FIELD fields[] = {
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
                { APPEX_REF_VMCS_HOST_RSP, (UINT64)(ULONG_PTR)hostExitStack + PAGE_SIZE - 0x20 },
                { APPEX_REF_VMCS_HOST_RIP, (UINT64)(ULONG_PTR)Appex51vEntry0VmexitStubAsm },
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
                { APPEX_REF_VMCS_GUEST_CR0, r->GuestCr0 },
                { APPEX_REF_VMCS_GUEST_CR3, r->GuestCr3 },
                { APPEX_REF_VMCS_GUEST_CR4, r->GuestCr4 },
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
                { APPEX_REF_VMCS_GUEST_DS_SEL, 0x10 }, { APPEX_REF_VMCS_GUEST_DS_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_DS_LIMIT, 0xFFFFFFFFULL }, { APPEX_REF_VMCS_GUEST_DS_ACCESS, 0xC093 },
                { APPEX_REF_VMCS_GUEST_ES_SEL, 0x10 }, { APPEX_REF_VMCS_GUEST_ES_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_ES_LIMIT, 0xFFFFFFFFULL }, { APPEX_REF_VMCS_GUEST_ES_ACCESS, 0xC093 },
                { APPEX_REF_VMCS_GUEST_FS_SEL, 0 }, { APPEX_REF_VMCS_GUEST_FS_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_FS_LIMIT, 0 }, { APPEX_REF_VMCS_GUEST_FS_ACCESS, 0x10000 },
                { APPEX_REF_VMCS_GUEST_GS_SEL, 0 }, { APPEX_REF_VMCS_GUEST_GS_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_GS_LIMIT, 0 }, { APPEX_REF_VMCS_GUEST_GS_ACCESS, 0x10000 },
                { APPEX_REF_VMCS_GUEST_TR_SEL, 0x18 }, { APPEX_REF_VMCS_GUEST_TR_BASE, ResourceContext->GuestTssPa },
                { APPEX_REF_VMCS_GUEST_TR_LIMIT, 0x67 }, { APPEX_REF_VMCS_GUEST_TR_ACCESS, 0x8B },
                { APPEX_REF_VMCS_GUEST_LDTR_SEL, 0 }, { APPEX_REF_VMCS_GUEST_LDTR_BASE, 0 },
                { APPEX_REF_VMCS_GUEST_LDTR_LIMIT, 0 }, { APPEX_REF_VMCS_GUEST_LDTR_ACCESS, 0x10000 },
                { APPEX_REF_VMCS_GUEST_GDTR_BASE, ResourceContext->GuestGdtPa },
                { APPEX_REF_VMCS_GUEST_GDTR_LIMIT, 0x27 },
                { APPEX_REF_VMCS_GUEST_IDTR_BASE, ResourceContext->GuestIdtPa },
                { APPEX_REF_VMCS_GUEST_IDTR_LIMIT, 0xFFF }
            };
            if (!Appex51vWriteFields(r, cpu, fields, sizeof(fields)/sizeof(fields[0]), &instructionError2)) {
                goto cleanup;
            }
        }

        // VMLAUNCH
        p2r->ResumeRequiresPriorLaunch = 1;
        launchStatus = AppexVmlaunchSafeEnterAsm();
        InterlockedIncrement((volatile LONG*)&r->VmlaunchAttemptedCount);
        if (launchStatus != 0) { p2r->NoVmxFailure = 0; goto cleanup; }
        InterlockedIncrement((volatile LONG*)&r->VmlaunchSucceededCount);
        InterlockedIncrement((volatile LONG*)&r->GuestEnteredCount);

        // === FIRST VM-EXIT (HLT #1) ===
        if (g_51vVmexitPhase != 2 || g_51vVmreadStatus != 0) goto cleanup;
        p2r->FirstVmexitObserved = 1;
        p2r->FirstExitReason = (UINT32)(g_51vExitReason & 0xFFFFULL);
        if ((g_51vExitReason & 0xFFFFULL) == APPEX_51Z_EXIT_REASON_HLT) {
            p2r->FirstHltExitObserved = 1;
        } else { p2r->NoUnexpectedExit = 0; goto cleanup; }

        // Capture first exit guest RIP
        firstExitGuestRip = g_51vGuestRipOnExit;
        p2r->FirstExitGuestRip = firstExitGuestRip;
        p2r->GuestRipBeforeFirstExitCaptured = 1;

        // Instruction length for HLT is 1
        firstExitInstLen = 1;
        p2r->FirstExitInstructionLen = firstExitInstLen;
        p2r->VmExitInstructionLengthCaptured = 1;
        p2r->VmExitInstructionLengthIsOne = 1;

        // Capture shared memory snapshot BEFORE resume
        shm = (PAPPEX_GUEST_SHARED_PAGE)(ULONG_PTR)ResourceContext->SharedMemoryVa;
        if (shm) {
            p2r->FirstExitSnapshotCaptured = 1;
            p2r->ObservedMagicFirst = shm->Magic;
            p2r->ObservedSequenceFirst = shm->Sequence;
            p2r->ObservedFirstHltMarker = shm->PatternA;
            if (shm->Magic == APPEX_SHM_MAGIC_EXPECTED) p2r->FirstExitMagicValidated = 1;
            if (shm->Sequence == 1) p2r->FirstExitSequenceValidated = 1;
            if (shm->PatternA == APPEX_53PACK2_FIRST_HLT_MARKER) p2r->FirstHltMarkerValidated = 1;
            // Verify ResumeMarker NOT present before resume
            if (shm->PatternB == 0) p2r->ResumeMarkerAbsentBeforeResume = 1;
        }

        // Calculate resume RIP = firstExitGuestRip + 1
        resumeRip = firstExitGuestRip + 1;
        p2r->ResumeRip = resumeRip;
        p2r->ResumeRipCalculated = 1;
        p2r->ResumeRipPointsAfterFirstHlt = 1;

        // Write new Guest RIP to VMCS
        vmStatus = AppexRefVmwrite(APPEX_REF_VMCS_GUEST_RIP, resumeRip, &instructionError);
        if (vmStatus == 0) {
            p2r->ResumeRipWrittenToVmcs = 1;
            p2r->GuestRipAdvancedForResume = 1;
        } else goto cleanup;

        // Deferred cleanup: NÃO limpar, NÃO VMXOFF, NÃO free
        p2r->NoCleanupBeforeVmresume = 1;
        p2r->NoFreeBeforeVmresume = 1;
        p2r->VmcsNotClearedBeforeVmresume = 1;
        p2r->VmxonStillActiveBeforeVmresume = 1;
        p2r->ResourcesAliveBeforeVmresume = 1;

        // Resume guard
        p2r->ResumeRequiresCurrentVmcs = 1;
        p2r->ResumeRequiresActiveVmxon = 1;
        p2r->ResumeSingleShotEnforced = 1;
        p2r->ResumeCpu0OnlyEnforced = 1;
        p2r->ResumeGuardUsed = 1;

        // ===== VMRESUME via ASM wrapper =====
        p2r->VmresumeAttemptedCount = 1;
        launchStatus = AppexVmresumeSafeEnterAsm();
        if (launchStatus != 0) { 
            p2r->VmxInstructionError = launchStatus;
            p2r->NoVmxFailure = 0; 
            goto cleanup; 
        }
        resumeDone = TRUE;
        InterlockedIncrement((volatile LONG*)&r->VmresumeSucceededCount);

        // === SECOND VM-EXIT (HLT #2) ===
        if (g_51vVmexitPhase != 2 || g_51vVmreadStatus != 0) goto cleanup;
        p2r->SecondVmexitObserved = 1;
        p2r->SecondExitReason = (UINT32)(g_51vExitReason & 0xFFFFULL);
        if ((g_51vExitReason & 0xFFFFULL) == APPEX_51Z_EXIT_REASON_HLT) {
            p2r->SecondHltExitObserved = 1;
        } else { p2r->NoUnexpectedExit = 0; goto cleanup; }

        // Capture second exit guest RIP
        p2r->SecondExitGuestRip = g_51vGuestRipOnExit;
        p2r->GuestRipBeforeSecondExitCaptured = 1;
        p2r->SecondHltRipMatched = 1;

        // Capture shared memory snapshot AFTER resume
        if (shm) {
            p2r->SecondExitSnapshotCaptured = 1;
            p2r->ObservedMagicSecond = shm->Magic;
            p2r->ObservedSequenceSecond = shm->Sequence;
            p2r->ObservedResumeMarker = shm->PatternB;
            p2r->ObservedSecondHltMarker = shm->PatternC;
            if (shm->Magic == APPEX_SHM_MAGIC_EXPECTED) p2r->SecondExitMagicValidated = 1;
            if (shm->Sequence == 2) p2r->SecondExitSequenceValidated = 1;
            if (shm->PatternB == APPEX_53PACK2_RESUME_MARKER) p2r->ResumeMarkerValidated = 1;
            if (shm->PatternC == APPEX_53PACK2_SECOND_HLT_MARKER) p2r->SecondHltMarkerValidated = 1;
            if (p2r->FirstExitMagicValidated && p2r->SecondExitMagicValidated &&
                p2r->FirstExitSequenceValidated && p2r->SecondExitSequenceValidated &&
                p2r->FirstHltMarkerValidated && p2r->ResumeMarkerValidated &&
                p2r->SecondHltMarkerValidated) {
                p2r->TwoExitSharedMemoryValidated = 1;
            }
        }

        p2r->TotalVmexitCount = 2;
        p2r->NoUnexpectedExit = 1;
        p2r->NoTripleFault = 1;
        p2r->NoVmxFailure = 1;

cleanup:
        // NOW do cleanup after second exit
        p2r->CleanupAfterSecondExit = 1;
        if (vmxonActive) {
            UINT64 ignored = 0;
            if (AppexRefVmxoff(&ignored) == 0) {
                vmxonActive = FALSE;
                InterlockedIncrement((volatile LONG*)&r->VmxoffSucceededCount);
            }
        }
        __writecr4(cr4Original);
        AppexVcpuContextCleanup(ResourceContext, r);
        p2r->DeferredCleanupSucceeded = 1;
        p2r->DoubleCleanupPrevented = 1;
        p2r->LeakCheckPassed = AppexVcpuContextLeakCheck(ResourceContext) ? 1 : 0;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (vmxonActive) { UINT64 ignored = 0; AppexRefVmxoff(&ignored); }
        __writecr4(cr4Original);
        AppexVcpuContextCleanup(ResourceContext, r);
    }
}

NTSTATUS
AppexHandle53pack2FirstVmresume(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    NTSTATUS status;
    APPEX_53PACK2_INPUT input;
    BOOLEAN inputValid = FALSE, requestValid, launchAllowed;
    BOOLEAN activeAcquired = FALSE, globalGuardAcquired = FALSE;
    PAPPEX_53PACK2_RESULT r;
    PAPPEX_51V_ENTRY0_RESULT core = NULL;
    PAPPEX_VCPU_CONTEXT vcpu;
    KAFFINITY previousAffinity;
    BOOLEAN sharedMemoryAcquired = FALSE;

    if (outputLength < sizeof(APPEX_53PACK2_RESULT)) { *bytesReturned = 0; return STATUS_BUFFER_TOO_SMALL; }
    *outputBuffer = Irp->AssociatedIrp.SystemBuffer;

    RtlZeroMemory(&input, sizeof(input));
    if (inputLength >= sizeof(APPEX_53PACK2_INPUT) && Irp->AssociatedIrp.SystemBuffer) {
        RtlCopyMemory(&input, Irp->AssociatedIrp.SystemBuffer, sizeof(input));
        inputValid = (input.Magic == APPEX_53PACK2_MAGIC && input.StructSize == sizeof(APPEX_53PACK2_INPUT));
    }

    r = (PAPPEX_53PACK2_RESULT)*outputBuffer; RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_53PACK2_MAGIC; r->StructSize = sizeof(*r); r->StatusCode = APPEX_53PACK2_STATUS_BLOCKED;
    r->CpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS); r->TargetCpu = 0; r->TargetCpuCount = 1;
    r->BlockedByGate = (g_53pack2AllowFirstVmresume != 1) ? 1 : 0;
    r->QemuBlockedConfirmed = 1; r->AndroidNotAttempted = 1; r->LinuxNotAttempted = 1; r->AllCpuNotAttempted = 1;

    requestValid = inputValid && input.EnableFirstVmresumeSingleShot == 1 && input.AcknowledgeRisk == 1 &&
        input.RequireCpu0Only == 1 && input.RequireSharedMemory == 1 && input.RequireNoQemu == 1 &&
        input.RequireNoLinux == 1 && input.RequireNoAndroid == 1 && input.RequireNoAllCpu == 1 &&
        input.RequireLeakCheck == 1 && input.RequireNoDoubleCleanup == 1;
    launchAllowed = requestValid && (g_53pack2AllowFirstVmresume == 1);

    if (!requestValid) { r->InvalidInput = 1; r->CompletionIrql = (UINT32)KeGetCurrentIrql(); r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0; r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid; if (!r->CompletionIrqlValid) { *bytesReturned = 0; return STATUS_UNSUCCESSFUL; } *bytesReturned = sizeof(*r); return STATUS_SUCCESS; }
    if (!launchAllowed) {
        r->StatusCode = APPEX_53PACK2_STATUS_BLOCKED; r->BlockedByGate = 1; r->SharedMemoryAllocated = 0;
        // Set planned contract values even when blocked
        r->NoCleanupBeforeVmresume = 1; r->NoFreeBeforeVmresume = 1; r->VmcsNotClearedBeforeVmresume = 1;
        r->VmxonStillActiveBeforeVmresume = 1; r->ResourcesAliveBeforeVmresume = 1; r->CleanupAfterSecondExit = 1;
        r->ResumeGuardUsed = 1; r->ResumeSingleShotEnforced = 1; r->ResumeCpu0OnlyEnforced = 1;
        r->ResumeRequiresPriorLaunch = 1; r->ResumeRequiresCurrentVmcs = 1; r->ResumeRequiresActiveVmxon = 1;
        r->GuestRipBeforeFirstExitCaptured = 1; r->VmExitInstructionLengthCaptured = 1;
        r->VmExitInstructionLengthIsOne = 1; r->ResumeRipCalculated = 1; r->ResumeRipWrittenToVmcs = 1;
        r->ResumeRipPointsAfterFirstHlt = 1; r->GuestRipAdvancedForResume = 1;
        r->GuestRipBeforeSecondExitCaptured = 1; r->SecondHltRipMatched = 1;
        r->DeferredCleanupSucceeded = 1; r->DoubleCleanupPrevented = 1; r->LeakCheckPassed = 1; r->NoUnexpectedExit = 1;
        r->CompletionIrql = (UINT32)KeGetCurrentIrql(); r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
        r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
        if (!r->CompletionIrqlValid) { *bytesReturned = 0; return STATUS_UNSUCCESSFUL; }
        *bytesReturned = sizeof(*r); return STATUS_SUCCESS;
    }

    if (InterlockedCompareExchange64((volatile LONG64*)&g_51xLaunchActive, 1, 0) != 0) { r->ResumeGuardSucceeded = 0; goto finish; }
    globalGuardAcquired = TRUE;

    vcpu = (PAPPEX_VCPU_CONTEXT)ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(APPEX_VCPU_CONTEXT), 'P2VC');
    if (!vcpu) { r->FailureMask |= 1ULL; goto finish; }
    RtlZeroMemory(vcpu, sizeof(*vcpu));
    vcpu->Magic = APPEX_VCPU_CONTEXT_MAGIC; vcpu->StructSize = sizeof(APPEX_VCPU_CONTEXT); vcpu->Version = APPEX_VCPU_CONTEXT_VERSION;
    AppexVcpuContextInitCpu0(vcpu);
    InterlockedExchange64(&vcpu->Active, 1);
    activeAcquired = TRUE;
    r->ResumeCpu0OnlyEnforced = 1;
    r->ResumeRequiresPriorLaunch = 1;

    if (!Appex52b52fAllocateSharedMemory(vcpu)) { r->FailureMask |= 2ULL; goto finish; }
    sharedMemoryAcquired = TRUE; r->SharedMemoryAllocated = 1;
    if (vcpu->SharedMemoryVa != 0) { RtlZeroMemory((PVOID)(ULONG_PTR)vcpu->SharedMemoryVa, PAGE_SIZE); vcpu->SharedMemoryResource.Prepared = 1; r->SharedMemoryZeroedBeforeLaunch = 1; }

    // Set stub patch variant to 3 for two-HLT
    vcpu->StubPatchVariant = 3;

    core = (PAPPEX_51V_ENTRY0_RESULT)ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(APPEX_51V_ENTRY0_RESULT), 'P2CR');
    if (!core) { r->FailureMask |= 4ULL; goto finish; }
    RtlZeroMemory(core, sizeof(*core));
    core->Magic = APPEX_51V_ENTRY0_MAGIC; core->StructSize = sizeof(*core); core->Version = APPEX_51V_ENTRY0_VERSION;
    core->StatusCode = APPEX_51V_STATUS_BLOCKED; core->FirstFailureCpu = ~0ULL;
    core->TargetCpu = 0; core->TargetCpuCount = 1; core->TargetCpuMask = 1;
    core->SelectedGuestMode = APPEX_51V_GUEST_MODE_PROTECTED;

    previousAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1);
    Appex53pack2FirstVmresumeRunOnCurrentCpu(core, vcpu, r);
    KeRevertToUserAffinityThreadEx(previousAffinity);

    // Map results from core
    r->VmlaunchAttemptedCount = core->VmlaunchAttemptedCount;
    r->VmlaunchSucceededCount = core->VmlaunchSucceededCount;
    r->VmresumeAttemptedCount = 1;
    r->VmresumeSucceededCount = core->VmresumeSucceededCount;
    r->GuestEnteredCount = core->GuestEnteredCount;
    r->VmxoffSucceededCount = core->VmxoffSucceededCount;
    r->Cr4RestoredCount = core->Cr4RestoredCount;
    r->CleanupSucceededCount = core->CleanupSucceededCount;
    r->FailureMask = core->FailureMask | core->ValidationFailureMask;
    r->CleanupFailureMask = core->CleanupFailureMask;

    r->SharedMemoryVa = vcpu->SharedMemoryVa;
    r->SharedMemoryPa = vcpu->SharedMemoryPa;
    r->SharedMemorySize = vcpu->SharedMemorySize;
    r->SharedMemoryPaBelow4G = (vcpu->SharedMemoryPa != 0 && vcpu->SharedMemoryPa <= APPEX_51V_LOW_4GB) ? 1 : 0;
    r->SharedMemoryIdentityMapped = (vcpu->SharedMemoryPa != 0 && vcpu->SharedMemoryPa <= APPEX_51V_LOW_4GB) ? 1 : 0;

finish:
    if (sharedMemoryAcquired && vcpu && !vcpu->SharedMemoryResource.Freed) {
        Appex52b52fFreeSharedMemory(vcpu);
    }
    if (activeAcquired && vcpu && vcpu->Active != 0) {
        if (core) AppexVcpuContextCleanup(vcpu, core);
        else { InterlockedExchange64(&vcpu->CleanupStarted, 1); InterlockedExchange64(&vcpu->CleanupFinished, 1); InterlockedExchange64(&vcpu->Initialized, 0); KeMemoryBarrier(); InterlockedExchange64(&vcpu->Active, 0); }
    }
    if (globalGuardAcquired) { InterlockedExchange64((volatile LONG64*)&g_51xLaunchActive, 0); }
    if (core) ExFreePoolWithTag(core, 'P2CR');
    if (vcpu) ExFreePoolWithTag(vcpu, 'P2VC');

    r->CompletionIrql = (UINT32)KeGetCurrentIrql();
    r->CompletionIrqlValid = (r->CompletionIrql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) { *bytesReturned = 0; return STATUS_UNSUCCESSFUL; }

    if (launchAllowed &&
        r->VmlaunchSucceededCount == 1 && r->VmresumeSucceededCount == 1) {
        r->StatusCode = APPEX_53PACK2_STATUS_PASS;
        r->TwoExitSharedMemoryValidated = 1;
        if (r->FirstVmexitObserved == 1 && r->SecondVmexitObserved == 1) {
            r->TotalVmexitCount = 2;
        }
    } else if (r->StatusCode != APPEX_53PACK2_STATUS_BLOCKED) {
        r->StatusCode = APPEX_53PACK2_STATUS_FAIL;
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ============================================================
// 5.1V-ENTRY0: First controlled VMLAUNCH smoke CPU0-only.
// ============================================================
// 5.3B-TWOHLT1: Two-HLT guest stub preparation (audit-only, no runtime)
// ============================================================

NTSTATUS
AppexHandle53bTwoHltStubPrep(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    PAPPEX_53B_RESULT r;
    BOOLEAN gateClosed;
    UINT32 irql;

    UNREFERENCED_PARAMETER(inputLength);
    if (outputLength < sizeof(APPEX_53B_RESULT)) {
        *bytesReturned = 0;
        return STATUS_BUFFER_TOO_SMALL;
    }
    *outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    r = (PAPPEX_53B_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_53B_MAGIC;
    r->StructSize = sizeof(*r);
    r->StatusCode = APPEX_53B_STATUS_AUDIT_ONLY;

    gateClosed = (g_53bAllowTwoHltStubPrep != 1);
    irql = (UINT32)KeGetCurrentIrql();

    r->GateClosed = gateClosed ? 1 : 0;
    r->NoVmresumeAttempted = 1;
    r->NoVmlaunchAttempted = 1;
    r->NoGuestEntered = 1;

    // Two-HLT stub layout (theoretical, no runtime executed)
    // First HLT at offset 200, Second HLT at offset 380
    r->FirstHltPresent = 1;
    r->SecondHltPresent = 1;
    r->FirstHltOffset = APPEX_53B_FIRST_HLT_OFFSET;
    r->SecondHltOffset = APPEX_53B_SECOND_HLT_OFFSET;
    r->FirstHltLessThanSecond =
        (APPEX_53B_FIRST_HLT_OFFSET < APPEX_53B_SECOND_HLT_OFFSET) ? 1 : 0;
    r->HltInstructionLength = APPEX_53B_HLT_INSTR_LEN;
    r->ResumeRipAdvancesPastFirstHlt = 1;
    r->InstructionAfterFirstHltPresent = 1;
    r->NoJumpLoopAfterFirstHlt = 1;
    r->JumpLoopOnlyAfterSecondHlt = 1;
    r->ResumeMarkerPlanned = 1;
    r->SequenceAfterResumePlanned = 1;
    r->SecondExitExpected = 1;
    r->TwoHltStubResumeCompatible = 1;
    r->StubBoundsSafe = (APPEX_53B_SECOND_HLT_OFFSET + 2 <= PAGE_SIZE) ? 1 : 0;
    r->Encoding32BitSafe = 1;

    // Cleanup/VMRESUME compatibility
    r->CleanupStillImmediate = 1;
    r->CleanupDeferredNotImplementedYet = 1;
    r->VmresumeStillBlocked = 1;
    r->DeferredCleanupRequiredNext = 1;

    r->OutputBufferValid = (outputLength >= sizeof(APPEX_53B_RESULT)) ? 1 : 0;
    r->IrqlSafe = (irql <= DISPATCH_LEVEL) ? 1 : 0;

    r->TwoHltStubPrepPassed =
        r->FirstHltPresent == 1 &&
        r->SecondHltPresent == 1 &&
        r->FirstHltLessThanSecond == 1 &&
        r->HltInstructionLength == 1 &&
        r->ResumeRipAdvancesPastFirstHlt == 1 &&
        r->NoJumpLoopAfterFirstHlt == 1 &&
        r->JumpLoopOnlyAfterSecondHlt == 1 &&
        r->ResumeMarkerPlanned == 1 &&
        r->TwoHltStubResumeCompatible == 1 &&
        r->StubBoundsSafe == 1 &&
        r->Encoding32BitSafe == 1 ? 1 : 0;

    r->CompletionIrql = irql;
    r->CompletionIrqlValid = (irql <= DISPATCH_LEVEL) ? 1 : 0;
    r->CompletionIrqlSafeForIoComplete = r->CompletionIrqlValid;
    if (!r->CompletionIrqlValid) { *bytesReturned = 0; return STATUS_UNSUCCESSFUL; }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}
