// APPEXPlayer - BOOTFAST offline VMX lifecycle contract.
// Architecture is inspired by SimpleVisor's small lifecycle ordering and by
// MIT-licensed HyperPlatform/hvpp state separation. No source was copied.

#include "inc/appex_bootfast_vmx.h"

#if defined(APPEX_BOOTFAST_USERMODE_TEST)
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define APPEX_BOOTFAST_SUCCESS 0
#define APPEX_BOOTFAST_INVALID_PARAMETER ((NTSTATUS)0xC000000DL)
#define APPEX_BOOTFAST_NO_MEMORY ((NTSTATUS)0xC0000017L)
#define APPEX_BOOTFAST_ACCESS_DENIED ((NTSTATUS)0xC0000022L)
#define AppexBootfastZeroMemory(Destination, Size) memset((Destination), 0, (Size))
static PVOID AppexBootfastAllocate(UINT32 Size, UINT32 Alignment)
{
    return _aligned_malloc(Size, Alignment);
}
static VOID AppexBootfastFree(PVOID Memory)
{
    if (Memory != NULL) {
        _aligned_free(Memory);
    }
}
static PHYSICAL_ADDRESS AppexBootfastPhysical(PVOID Memory)
{
    PHYSICAL_ADDRESS pa;
    pa.QuadPart = (int64_t)(uintptr_t)Memory;
    return pa;
}
#else
#include <intrin.h>
#define APPEX_BOOTFAST_SUCCESS STATUS_SUCCESS
#define APPEX_BOOTFAST_INVALID_PARAMETER STATUS_INVALID_PARAMETER
#define APPEX_BOOTFAST_NO_MEMORY STATUS_INSUFFICIENT_RESOURCES
#define APPEX_BOOTFAST_ACCESS_DENIED STATUS_ACCESS_DENIED
#define AppexBootfastZeroMemory(Destination, Size) RtlZeroMemory((Destination), (Size))
#define APPEX_BOOTFAST_POOL_TAG 'TFBA'
static PVOID AppexBootfastAllocate(UINT32 Size, UINT32 Alignment)
{
    PVOID memory;
    UNREFERENCED_PARAMETER(Alignment);
    memory = ExAllocatePool2(POOL_FLAG_NON_PAGED, Size, APPEX_BOOTFAST_POOL_TAG);
    if (memory != NULL) {
        RtlZeroMemory(memory, Size);
    }
    return memory;
}
static VOID AppexBootfastFree(PVOID Memory)
{
    if (Memory != NULL) {
        ExFreePoolWithTag(Memory, APPEX_BOOTFAST_POOL_TAG);
    }
}
static PHYSICAL_ADDRESS AppexBootfastPhysical(PVOID Memory)
{
    return MmGetPhysicalAddress(Memory);
}
#endif

#define APPEX_BOOTFAST_REGION_SIZE 0x1000
#define APPEX_BOOTFAST_POOL_TAG_3A 'A3FB'
#define APPEX_BOOTFAST_IA32_VMX_BASIC 0x480
#define APPEX_BOOTFAST_CR4_VMXE 0x2000ULL

#if !defined(APPEX_BOOTFAST_USERMODE_TEST)
volatile LONG g_Bootfast3aAllowVmxonVmxoff = 0;
volatile LONG g_Bootfast3aHardBlockAfterFailure = 1;
#endif

static BOOLEAN
AppexBootfastStatusOk(NTSTATUS Status)
{
    return Status >= 0 ? TRUE : FALSE;
}

static VOID
AppexBootfastRefreshReadiness(APPEX_BOOTFAST_VCPU* Vcpu)
{
    if (Vcpu == NULL) {
        return;
    }

    Vcpu->ReadyForVmxon = AppexBootfastIsReadyForVmxon(Vcpu) ? 1 : 0;
    Vcpu->ReadyForVmcsSetup = AppexBootfastIsReadyForVmcsSetup(Vcpu) ? 1 : 0;
    Vcpu->ReadyForVmlaunch = AppexBootfastIsReadyForVmlaunch(Vcpu) ? 1 : 0;
}

static NTSTATUS
AppexBootfastPrepareRegion(
    APPEX_BOOTFAST_VCPU* Vcpu,
    APPEX_BOOTFAST_VMX_REGION* Region,
    UINT32 RevisionId
)
{
    if (!AppexBootfastVcpuValidate(Vcpu) || Region == NULL || RevisionId == 0) {
        AppexBootfastVcpuAbort(Vcpu, APPEX_BOOTFAST_ABORT_INVALID_INPUT,
            APPEX_BOOTFAST_INVALID_PARAMETER);
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    if (Region->Va != NULL) {
        AppexBootfastFree(Region->Va);
        AppexBootfastZeroMemory(Region, sizeof(*Region));
    }

    Region->Va = AppexBootfastAllocate(APPEX_BOOTFAST_REGION_SIZE, APPEX_BOOTFAST_REGION_SIZE);
    if (Region->Va == NULL) {
        AppexBootfastVcpuAbort(Vcpu, APPEX_BOOTFAST_ABORT_ALLOCATION_FAILED,
            APPEX_BOOTFAST_NO_MEMORY);
        return APPEX_BOOTFAST_NO_MEMORY;
    }

    AppexBootfastZeroMemory(Region->Va, APPEX_BOOTFAST_REGION_SIZE);
    *((UINT32*)Region->Va) = RevisionId;
    Region->Pa = AppexBootfastPhysical(Region->Va);
    Region->Size = APPEX_BOOTFAST_REGION_SIZE;
    Region->RevisionId = RevisionId;
    Region->Valid = 1;
    Vcpu->LastStatus = APPEX_BOOTFAST_SUCCESS;
    AppexBootfastRefreshReadiness(Vcpu);
    return APPEX_BOOTFAST_SUCCESS;
}

NTSTATUS
AppexBootfastVcpuInitialize(
    _Out_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT32 CpuIndex
)
{
    if (Vcpu == NULL) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Vcpu, sizeof(*Vcpu));
    Vcpu->Magic = APPEX_BOOTFAST_VMX_MAGIC;
    Vcpu->Version = APPEX_BOOTFAST_VMX_VERSION;
    Vcpu->CpuIndex = CpuIndex;
    Vcpu->Initialized = 1;
    Vcpu->LastStatus = APPEX_BOOTFAST_SUCCESS;
    Vcpu->AbortReason = APPEX_BOOTFAST_ABORT_NONE;
    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfastVcpuValidate(
    _In_ const APPEX_BOOTFAST_VCPU* Vcpu
)
{
    return (Vcpu != NULL &&
            Vcpu->Magic == APPEX_BOOTFAST_VMX_MAGIC &&
            Vcpu->Version == APPEX_BOOTFAST_VMX_VERSION &&
            Vcpu->Initialized == 1) ? TRUE : FALSE;
}

NTSTATUS
AppexBootfastPrepareVmxonRegionOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT32 RevisionId
)
{
    NTSTATUS status;
    if (Vcpu == NULL) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }
    status = AppexBootfastPrepareRegion(Vcpu, &Vcpu->Vmxon, RevisionId);
    if (AppexBootfastStatusOk(status)) {
        Vcpu->VmxonPrepared = 1;
        AppexBootfastRefreshReadiness(Vcpu);
    }
    return status;
}

NTSTATUS
AppexBootfastPrepareVmcsRegionOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT32 RevisionId
)
{
    NTSTATUS status;
    if (Vcpu == NULL) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }
    status = AppexBootfastPrepareRegion(Vcpu, &Vcpu->Vmcs, RevisionId);
    if (AppexBootfastStatusOk(status)) {
        Vcpu->VmcsPrepared = 1;
        AppexBootfastRefreshReadiness(Vcpu);
    }
    return status;
}

NTSTATUS
AppexBootfastPrepareHostStateOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu
)
{
    if (!AppexBootfastVcpuValidate(Vcpu)) {
        AppexBootfastVcpuAbort(Vcpu, APPEX_BOOTFAST_ABORT_INVALID_INPUT,
            APPEX_BOOTFAST_INVALID_PARAMETER);
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    if (Vcpu->HostStackVa == NULL) {
        Vcpu->HostStackVa = AppexBootfastAllocate(APPEX_BOOTFAST_HOST_STACK_SIZE, 16);
        if (Vcpu->HostStackVa == NULL) {
            AppexBootfastVcpuAbort(Vcpu, APPEX_BOOTFAST_ABORT_ALLOCATION_FAILED,
                APPEX_BOOTFAST_NO_MEMORY);
            return APPEX_BOOTFAST_NO_MEMORY;
        }
        Vcpu->HostStackSize = APPEX_BOOTFAST_HOST_STACK_SIZE;
    }

    AppexBootfastZeroMemory(&Vcpu->Host, sizeof(Vcpu->Host));
    Vcpu->HostRsp = (((UINT64)(ULONG_PTR)Vcpu->HostStackVa + Vcpu->HostStackSize) & ~0xFULL);
    Vcpu->Host.Cr0 = 0x80000011ULL;
    Vcpu->Host.Cr3 = 0;
    Vcpu->Host.Cr4 = 0x2000ULL;
    Vcpu->Host.Rsp = Vcpu->HostRsp;
    Vcpu->Host.Rip = 0;
    Vcpu->Host.Cs = 0x10;
    Vcpu->Host.Ds = 0x2B;
    Vcpu->Host.Es = 0x2B;
    Vcpu->Host.Ss = 0x18;
    Vcpu->Host.Fs = 0x53;
    Vcpu->Host.Gs = 0x2B;
    Vcpu->Host.Tr = 0x40;
    Vcpu->HostStatePrepared = 1;
    Vcpu->LastStatus = APPEX_BOOTFAST_SUCCESS;
    AppexBootfastRefreshReadiness(Vcpu);
    return APPEX_BOOTFAST_SUCCESS;
}

NTSTATUS
AppexBootfastPrepareGuestStateOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT64 GuestRip,
    _In_ UINT64 GuestRsp
)
{
    if (!AppexBootfastVcpuValidate(Vcpu) || GuestRip == 0 || GuestRsp == 0) {
        AppexBootfastVcpuAbort(Vcpu, APPEX_BOOTFAST_ABORT_INVALID_INPUT,
            APPEX_BOOTFAST_INVALID_PARAMETER);
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    if (Vcpu->GuestMemoryVa == NULL) {
        Vcpu->GuestMemoryVa = AppexBootfastAllocate(APPEX_BOOTFAST_GUEST_MEM_SIZE, 16);
        if (Vcpu->GuestMemoryVa == NULL) {
            AppexBootfastVcpuAbort(Vcpu, APPEX_BOOTFAST_ABORT_ALLOCATION_FAILED,
                APPEX_BOOTFAST_NO_MEMORY);
            return APPEX_BOOTFAST_NO_MEMORY;
        }
        Vcpu->GuestMemorySize = APPEX_BOOTFAST_GUEST_MEM_SIZE;
        Vcpu->GuestMemoryPa = AppexBootfastPhysical(Vcpu->GuestMemoryVa);
    }

    AppexBootfastZeroMemory(&Vcpu->Guest, sizeof(Vcpu->Guest));
    Vcpu->Guest.Cr0 = 0x1;
    Vcpu->Guest.Cr3 = 0;
    Vcpu->Guest.Cr4 = 0;
    Vcpu->Guest.Rsp = GuestRsp;
    Vcpu->Guest.Rip = GuestRip;
    Vcpu->Guest.Rflags = 0x2;
    Vcpu->Guest.Cs = 0x10;
    Vcpu->Guest.Ds = 0x18;
    Vcpu->Guest.Es = 0x18;
    Vcpu->Guest.Ss = 0x18;
    Vcpu->GuestStatePrepared = 1;
    Vcpu->LastStatus = APPEX_BOOTFAST_SUCCESS;
    AppexBootfastRefreshReadiness(Vcpu);
    return APPEX_BOOTFAST_SUCCESS;
}

NTSTATUS
AppexBootfastPrepareControlsOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu
)
{
    if (!AppexBootfastVcpuValidate(Vcpu) ||
        Vcpu->VmxonPrepared != 1 ||
        Vcpu->VmcsPrepared != 1 ||
        Vcpu->HostStatePrepared != 1 ||
        Vcpu->GuestStatePrepared != 1) {
        AppexBootfastVcpuAbort(Vcpu, APPEX_BOOTFAST_ABORT_BAD_STATE,
            APPEX_BOOTFAST_ACCESS_DENIED);
        return APPEX_BOOTFAST_ACCESS_DENIED;
    }

    Vcpu->ControlsPrepared = 1;
    Vcpu->LastStatus = APPEX_BOOTFAST_SUCCESS;
    AppexBootfastRefreshReadiness(Vcpu);
    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfastIsReadyForVmxon(
    _In_ const APPEX_BOOTFAST_VCPU* Vcpu
)
{
    return (AppexBootfastVcpuValidate(Vcpu) &&
            Vcpu->VmxonPrepared == 1 &&
            Vcpu->Vmxon.Valid == 1 &&
            Vcpu->Vmxon.Va != NULL &&
            Vcpu->Vmxon.RevisionId != 0 &&
            Vcpu->VmxonAttempted == 0) ? TRUE : FALSE;
}

BOOLEAN
AppexBootfastIsReadyForVmcsSetup(
    _In_ const APPEX_BOOTFAST_VCPU* Vcpu
)
{
    return (AppexBootfastIsReadyForVmxon(Vcpu) &&
            Vcpu->VmcsPrepared == 1 &&
            Vcpu->Vmcs.Valid == 1 &&
            Vcpu->Vmcs.Va != NULL &&
            Vcpu->Vmcs.RevisionId != 0 &&
            Vcpu->HostStatePrepared == 1 &&
            Vcpu->HostStackVa != NULL &&
            Vcpu->HostRsp != 0) ? TRUE : FALSE;
}

BOOLEAN
AppexBootfastIsReadyForVmlaunch(
    _In_ const APPEX_BOOTFAST_VCPU* Vcpu
)
{
    return (AppexBootfastIsReadyForVmcsSetup(Vcpu) &&
            Vcpu->GuestStatePrepared == 1 &&
            Vcpu->ControlsPrepared == 1 &&
            Vcpu->GuestMemoryVa != NULL &&
            Vcpu->Guest.Rip != 0 &&
            Vcpu->Guest.Rsp != 0 &&
            Vcpu->VmlaunchAttempted == 0 &&
            Vcpu->VmresumeAttempted == 0) ? TRUE : FALSE;
}

VOID
AppexBootfastVcpuAbort(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT32 AbortReason,
    _In_ NTSTATUS Status
)
{
    if (Vcpu == NULL) {
        return;
    }

    Vcpu->AbortReason = AbortReason;
    Vcpu->LastStatus = Status;
    Vcpu->ReadyForVmxon = 0;
    Vcpu->ReadyForVmcsSetup = 0;
    Vcpu->ReadyForVmlaunch = 0;
}

VOID
AppexBootfastVcpuCleanupOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu
)
{
    if (Vcpu == NULL) {
        return;
    }

    Vcpu->CleanupStarted = 1;

    if (Vcpu->Vmxon.Va != NULL) {
        AppexBootfastFree(Vcpu->Vmxon.Va);
    }
    if (Vcpu->Vmcs.Va != NULL) {
        AppexBootfastFree(Vcpu->Vmcs.Va);
    }
    if (Vcpu->HostStackVa != NULL) {
        AppexBootfastFree(Vcpu->HostStackVa);
    }
    if (Vcpu->GuestMemoryVa != NULL) {
        AppexBootfastFree(Vcpu->GuestMemoryVa);
    }

    AppexBootfastZeroMemory(&Vcpu->Vmxon, sizeof(Vcpu->Vmxon));
    AppexBootfastZeroMemory(&Vcpu->Vmcs, sizeof(Vcpu->Vmcs));
    AppexBootfastZeroMemory(&Vcpu->Host, sizeof(Vcpu->Host));
    AppexBootfastZeroMemory(&Vcpu->Guest, sizeof(Vcpu->Guest));
    Vcpu->HostStackVa = NULL;
    Vcpu->HostStackSize = 0;
    Vcpu->HostRsp = 0;
    Vcpu->GuestMemoryVa = NULL;
    Vcpu->GuestMemorySize = 0;
    Vcpu->GuestMemoryPa.QuadPart = 0;
    Vcpu->VmxonPrepared = 0;
    Vcpu->VmcsPrepared = 0;
    Vcpu->HostStatePrepared = 0;
    Vcpu->GuestStatePrepared = 0;
    Vcpu->ControlsPrepared = 0;
    Vcpu->ReadyForVmxon = 0;
    Vcpu->ReadyForVmcsSetup = 0;
    Vcpu->ReadyForVmlaunch = 0;
    Vcpu->VmxoffDone = 0;
    Vcpu->ResourcesFreed = 1;
    Vcpu->CleanupCompleted = 1;
}

#if !defined(APPEX_BOOTFAST_USERMODE_TEST)
static VOID
AppexBootfast3aCloseGate(VOID)
{
    InterlockedExchange(&g_Bootfast3aAllowVmxonVmxoff, 0);
    InterlockedExchange(&g_Bootfast3aHardBlockAfterFailure, 1);
}

static BOOLEAN
AppexBootfast3aInputAllowsOnce(
    _In_opt_ const APPEX_BOOTFAST_3A_INPUT* Input,
    _In_ UINT32 InputLength
)
{
    return (Input != NULL &&
            InputLength >= sizeof(APPEX_BOOTFAST_3A_INPUT) &&
            Input->Version == APPEX_BOOTFAST_3A_VERSION &&
            Input->Size == sizeof(APPEX_BOOTFAST_3A_INPUT) &&
            Input->Magic == APPEX_BOOTFAST_3A_INPUT_MAGIC &&
            Input->AckMagic == APPEX_BOOTFAST_3A_ACK_MAGIC &&
            Input->EnableOnce == 1 &&
            Input->AcknowledgeRisk == 1 &&
            Input->RequireCpu0Only == 1 &&
            Input->RequireNoVmlaunch == 1 &&
            Input->RequireNoVmresume == 1 &&
            Input->RequireNoVmwrite == 1) ? TRUE : FALSE;
}

NTSTATUS
AppexBootfast3aRunVmxonVmxoffOnce(
    _Out_ APPEX_BOOTFAST_3A_RESULT* Result
)
{
    PVOID rawRegion;
    PVOID vmxonRegion;
    UINT64 vmxonPa;
    UINT64 vmxBasic;
    UINT32 revisionId;
    UINT64 originalCr4;
    BOOLEAN cr4Changed;
    BOOLEAN vmxonSucceeded;
    unsigned char vmxStatus;
    NTSTATUS status;

    if (Result == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    status = STATUS_SUCCESS;
    rawRegion = NULL;
    vmxonRegion = NULL;
    vmxonPa = 0;
    originalCr4 = 0;
    cr4Changed = FALSE;
    vmxonSucceeded = FALSE;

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

    rawRegion = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, APPEX_BOOTFAST_POOL_TAG_3A);
    if (rawRegion == NULL) {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_ALLOCATION_FAILED;
        status = STATUS_INSUFFICIENT_RESOURCES;
        goto cleanup;
    }

    RtlZeroMemory(rawRegion, PAGE_SIZE * 2);
    vmxonRegion = (PVOID)(((ULONG_PTR)rawRegion + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    vmxBasic = __readmsr(APPEX_BOOTFAST_IA32_VMX_BASIC);
    revisionId = (UINT32)(vmxBasic & 0x7FFFFFFFULL);
    *((UINT32*)vmxonRegion) = revisionId;
    vmxonPa = (UINT64)MmGetPhysicalAddress(vmxonRegion).QuadPart;

    originalCr4 = __readcr4();
    if ((originalCr4 & APPEX_BOOTFAST_CR4_VMXE) == 0) {
        __writecr4(originalCr4 | APPEX_BOOTFAST_CR4_VMXE);
        cr4Changed = TRUE;
    }

    Result->VmxonAttempted = 1;
    vmxStatus = __vmx_on(&vmxonPa);
    if (vmxStatus != 0) {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_VMXON_FAILED;
        status = STATUS_UNSUCCESSFUL;
        goto cleanup;
    }

    vmxonSucceeded = TRUE;
    Result->VmxonSucceeded = 1;

cleanup:
    Result->CleanupStarted = 1;

    if (vmxonSucceeded) {
        Result->VmxoffAttempted = 1;
        __vmx_off();
        Result->VmxoffSucceeded = 1;
    }

    if (cr4Changed) {
        __writecr4(originalCr4);
    }

    if (rawRegion != NULL) {
        ExFreePoolWithTag(rawRegion, APPEX_BOOTFAST_POOL_TAG_3A);
    }

    Result->VmlaunchAttempted = 0;
    Result->VmresumeAttempted = 0;
    Result->VmwriteAttempted = 0;
    Result->VmexitObserved = 0;
    Result->CleanupCompleted = 1;
    Result->ResourcesFreed = 1;
    Result->Status = status;
    return status;
}

NTSTATUS
AppexBootfast3aHandleIoctl(
    _In_opt_ const APPEX_BOOTFAST_3A_INPUT* Input,
    _In_ UINT32 InputLength,
    _Out_ APPEX_BOOTFAST_3A_RESULT* Result
)
{
    NTSTATUS status;
    BOOLEAN enableOnce;

    if (Result == NULL) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Version = APPEX_BOOTFAST_3A_VERSION;
    Result->Size = sizeof(*Result);
    Result->GateInitial = (UINT32)g_Bootfast3aAllowVmxonVmxoff;
    Result->HardBlockInitial = (UINT32)g_Bootfast3aHardBlockAfterFailure;

    enableOnce = AppexBootfast3aInputAllowsOnce(Input, InputLength);
    if (enableOnce) {
        InterlockedExchange(&g_Bootfast3aAllowVmxonVmxoff, 1);
        InterlockedExchange(&g_Bootfast3aHardBlockAfterFailure, 0);
    }

    if (g_Bootfast3aAllowVmxonVmxoff != 1) {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_GATE_CLOSED;
        status = STATUS_ACCESS_DENIED;
        goto done;
    }

    if (g_Bootfast3aHardBlockAfterFailure == 1) {
        Result->AbortReason = APPEX_BOOTFAST_ABORT_HARDBLOCK_ACTIVE;
        status = STATUS_ACCESS_DENIED;
        goto done;
    }

    status = AppexBootfast3aRunVmxonVmxoffOnce(Result);

done:
    AppexBootfast3aCloseGate();
    Result->GateFinal = (UINT32)g_Bootfast3aAllowVmxonVmxoff;
    Result->HardBlockFinal = (UINT32)g_Bootfast3aHardBlockAfterFailure;
    if (Result->Status == 0 && !NT_SUCCESS(status)) {
        Result->Status = status;
    }
    return STATUS_SUCCESS;
}
#endif
