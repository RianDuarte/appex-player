// APPEX Player HyperPlatform Backend Implementation
// Wraps HyperPlatform core functions in the IHypervisorBackend interface.

#include <ntddk.h>
#include <intrin.h>
#include "hyperplatform_backend.h"
#include "ihypervisor_backend.h"

// Forward declarations of HP core functions (from hp_core.cpp, hp_ept.cpp)
extern "C" {
    NTSTATUS HpCoreInitialize();
    NTSTATUS HpCoreVmxOn();
    NTSTATUS HpCoreVmxOff();
    NTSTATUS HpCoreCreateVM();
    NTSTATUS HpCoreSetupVMCS(ULONG64 guestRip, ULONG64 guestRsp);
    NTSTATUS HpCoreRun();
    VOID HpCoreDestroy();
    BOOLEAN HpCoreIsAvailable();
    const char* HpCoreGetName();

    NTSTATUS HpEptInit(ULONG64 maxPhysicalAddress);
    ULONG64 HpEptGetPointer();
    NTSTATUS HpEptActivate();
    VOID HpEptTerminate();
}

// VTable implementation
static NTSTATUS HpBackend_Initialize(PHYPERVISOR_BACKEND Backend)
{
    auto ctx = (PHYPERPLATFORM_BACKEND_CONTEXT)Backend->context;
    if (!ctx) return STATUS_INVALID_PARAMETER;

    NTSTATUS status = HpCoreInitialize();
    if (NT_SUCCESS(status)) {
        ctx->Initialized = TRUE;
    }
    return status;
}

static NTSTATUS HpBackend_VMXOn(PHYPERVISOR_BACKEND Backend)
{
    DbgPrint("[HP] HpBackend_VMXOn entry\n");
    auto ctx = (PHYPERPLATFORM_BACKEND_CONTEXT)Backend->context;
    if (!ctx) {
        DbgPrint("[HP] HpBackend_VMXOn: no context\n");
        return STATUS_INVALID_PARAMETER;
    }

    DbgPrint("[HP] HpBackend_VMXOn: ctx=0x%p ProcessorNumber=%d VmxBasicMsr=0x%x\n",
        ctx, ctx->ProcessorNumber, ctx->VmxBasicMsr);
    DbgPrint("[HP] HpBackend_VMXOn: PRE: CR0=0x%llx CR4=0x%llx VMXE=%d\n",
        __readcr0(), __readcr4(), (__readcr4() >> 13) & 1);

    if (ctx->VmxOn) {
        DbgPrint("[HP] HpBackend_VMXOn: already in VMX mode, skipping\n");
        return STATUS_SUCCESS;
    }

    NTSTATUS status = HpCoreVmxOn();
    if (NT_SUCCESS(status)) {
        ctx->VmxOn = TRUE;
        DbgPrint("[HP] HpBackend_VMXOn: VMXOn SUCCESS\n");
    } else {
        DbgPrint("[HP] HpBackend_VMXOn: VMXOn FAILED with 0x%x on processor %d\n",
            status, ctx->ProcessorNumber);
        DbgPrint("[HP] HpBackend_VMXOn: POST-FAIL: CR0=0x%llx CR4=0x%llx\n",
            __readcr0(), __readcr4());
    }
    return status;
}

static NTSTATUS HpBackend_VMXOff(PHYPERVISOR_BACKEND Backend)
{
    DbgPrint("[HP] HpBackend_VMXOff entry\n");
    auto ctx = (PHYPERPLATFORM_BACKEND_CONTEXT)Backend->context;
    if (!ctx) {
        DbgPrint("[HP] HpBackend_VMXOff: no context\n");
        return STATUS_INVALID_PARAMETER;
    }

    HpCoreVmxOff();
    HpEptTerminate();
    ctx->VmxOn = FALSE;
    ctx->VmcsLoaded = FALSE;
    ctx->VmLaunched = FALSE;

    DbgPrint("[HP] HpBackend_VMXOff: done\n");
    return STATUS_SUCCESS;
}

static NTSTATUS HpBackend_CreateVM(PHYPERVISOR_BACKEND Backend)
{
    auto ctx = (PHYPERPLATFORM_BACKEND_CONTEXT)Backend->context;
    if (!ctx) return STATUS_INVALID_PARAMETER;

    NTSTATUS status = HpCoreCreateVM();
    if (NT_SUCCESS(status)) {
        ctx->VmcsLoaded = TRUE;
    }
    return status;
}

static NTSTATUS HpBackend_SetupVMCS(
    PHYPERVISOR_BACKEND Backend,
    ULONG64 GuestRip,
    ULONG64 GuestRsp)
{
    auto ctx = (PHYPERPLATFORM_BACKEND_CONTEXT)Backend->context;
    if (!ctx) return STATUS_INVALID_PARAMETER;

    ctx->GuestRip = GuestRip;
    ctx->GuestRsp = GuestRsp;

    // Initialize EPT if not already done
    NTSTATUS eptStatus = HpEptInit(0x40000000); // 1GB identity map
    if (!NT_SUCCESS(eptStatus)) {
        DbgPrint("APPEX HP: EPT init failed (non-fatal) 0x%x\n", eptStatus);
    }

    NTSTATUS status = HpCoreSetupVMCS(GuestRip, GuestRsp);
    if (NT_SUCCESS(status)) {
        // Activate EPT if available
        if (HpEptGetPointer() != 0) {
            HpEptActivate();
        }
    }
    return status;
}

static NTSTATUS HpBackend_Run(PHYPERVISOR_BACKEND Backend)
{
    auto ctx = (PHYPERPLATFORM_BACKEND_CONTEXT)Backend->context;
    if (!ctx) return STATUS_INVALID_PARAMETER;

    NTSTATUS status = HpCoreRun();
    if (NT_SUCCESS(status)) {
        ctx->VmLaunched = TRUE;
    }
    return status;
}

static VOID HpBackend_Destroy(PHYPERVISOR_BACKEND Backend)
{
    auto ctx = (PHYPERPLATFORM_BACKEND_CONTEXT)Backend->context;
    if (!ctx) return;

    HpCoreDestroy();
    HpEptTerminate();

    ctx->Initialized = FALSE;
    ctx->VmxOn = FALSE;
    ctx->VmcsLoaded = FALSE;
    ctx->VmLaunched = FALSE;

    ExFreePool(ctx);
    Backend->context = nullptr;
    ExFreePool(Backend);
}

static BOOLEAN HpBackend_IsAvailable(PHYPERVISOR_BACKEND Backend)
{
    return HpCoreIsAvailable();
}

static const char* HpBackend_GetName(PHYPERVISOR_BACKEND Backend)
{
    return HpCoreGetName();
}

static NTSTATUS HpBackend_EptInit(
    PHYPERVISOR_BACKEND Backend,
    ULONG64 MaxPhysicalAddress)
{
    return HpEptInit(MaxPhysicalAddress);
}

static HYPERVISOR_BACKEND_VTABLE g_HpBackendVTable = {
    HpBackend_Initialize,
    HpBackend_VMXOn,
    HpBackend_VMXOff,
    HpBackend_CreateVM,
    HpBackend_SetupVMCS,
    HpBackend_Run,
    HpBackend_Destroy,
    HpBackend_IsAvailable,
    HpBackend_GetName,
    HpBackend_EptInit,
};

NTSTATUS HyperPlatformBackendCreate(PHYPERVISOR_BACKEND* OutBackend)
{
    if (!OutBackend) {
        return STATUS_INVALID_PARAMETER;
    }

    auto backend = (PHYPERVISOR_BACKEND)ExAllocatePoolZero(
        NonPagedPool, sizeof(HYPERVISOR_BACKEND), 'PpyH');
    if (!backend) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    auto ctx = (PHYPERPLATFORM_BACKEND_CONTEXT)ExAllocatePoolZero(
        NonPagedPool, sizeof(HYPERPLATFORM_BACKEND_CONTEXT), 'PpyH');
    if (!ctx) {
        ExFreePool(backend);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    ctx->Initialized = FALSE;
    ctx->VmxOn = FALSE;
    ctx->VmcsLoaded = FALSE;
    ctx->VmLaunched = FALSE;
    ctx->ProcessorData = nullptr;
    ctx->SharedData = nullptr;
    ctx->EptData = nullptr;
    ctx->GuestRip = 0;
    ctx->GuestRsp = 0;
    ctx->ProcessorNumber = KeGetCurrentProcessorNumberEx(nullptr);

    // Read VMX basic MSR info
    ctx->VmxBasicMsr = (ULONG32)__readmsr(0x480);
    {
        ULONG64 featCtl = __readmsr(0x3A);
        DbgPrint("[HP] HyperPlatformBackendCreate: processor=%d CR0=0x%llx CR4=0x%llx FEAT_CTL=0x%llx VMX_BASIC=0x%llx\n",
            ctx->ProcessorNumber, __readcr0(), __readcr4(), featCtl, ctx->VmxBasicMsr);
        DbgPrint("[HP] HyperPlatformBackendCreate: FEAT_CTL.lock=%d FEAT_CTL.vmxon=%d\n",
            (int)(featCtl & 1), (int)((featCtl >> 2) & 1));
    }

    backend->vtable = &g_HpBackendVTable;
    backend->context = ctx;

    *OutBackend = backend;
    return STATUS_SUCCESS;
}

//==============================================================================
// Backend factory (implements ihypervisor_backend.h factory)
//==============================================================================

NTSTATUS BackendCreate(PHYPERVISOR_BACKEND* Backend, BACKEND_KIND Kind)
{
    if (!Backend) {
        return STATUS_INVALID_PARAMETER;
    }

    switch (Kind) {
    case BackendKind_HyperPlatform:
        return HyperPlatformBackendCreate(Backend);
    case BackendKind_Legacy:
        // Legacy backend not yet implemented in this interface
        // Falls through to unsupported
    default:
        return STATUS_NOT_SUPPORTED;
    }
}

VOID BackendDelete(PHYPERVISOR_BACKEND Backend)
{
    if (Backend) {
        BackendDestroy(Backend);
    }
}

// Global backend singleton
static PHYPERVISOR_BACKEND g_ActiveBackend = nullptr;

extern "C" NTSTATUS AppexBackendSelect(BACKEND_KIND Kind)
{
    if (g_ActiveBackend) {
        BackendDelete(g_ActiveBackend);
        g_ActiveBackend = nullptr;
    }

    if (Kind == BackendKind_None) {
        return STATUS_SUCCESS;
    }

    return BackendCreate(&g_ActiveBackend, Kind);
}

extern "C" PHYPERVISOR_BACKEND AppexBackendGetActive()
{
    return g_ActiveBackend;
}
