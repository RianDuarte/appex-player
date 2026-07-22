#pragma once
#include <ntddk.h>

typedef struct _HYPERVISOR_BACKEND_VTABLE HYPERVISOR_BACKEND_VTABLE, *PHYPERVISOR_BACKEND_VTABLE;

typedef struct _HYPERVISOR_BACKEND {
    PHYPERVISOR_BACKEND_VTABLE vtable;
    void* context;
} HYPERVISOR_BACKEND, *PHYPERVISOR_BACKEND;

struct _HYPERVISOR_BACKEND_VTABLE {
    NTSTATUS(*Initialize)(PHYPERVISOR_BACKEND Backend);
    NTSTATUS(*VMXOn)(PHYPERVISOR_BACKEND Backend);
    NTSTATUS(*VMXOff)(PHYPERVISOR_BACKEND Backend);
    NTSTATUS(*CreateVM)(PHYPERVISOR_BACKEND Backend);
    NTSTATUS(*SetupVMCS)(PHYPERVISOR_BACKEND Backend, UINT64 GuestRip, UINT64 GuestRsp);
    NTSTATUS(*Run)(PHYPERVISOR_BACKEND Backend);
    VOID(*Destroy)(PHYPERVISOR_BACKEND Backend);
    BOOLEAN(*IsAvailable)(PHYPERVISOR_BACKEND Backend);
    const char* (*GetName)(PHYPERVISOR_BACKEND Backend);
    NTSTATUS(*EptInit)(PHYPERVISOR_BACKEND Backend, UINT64 MaxPhysicalAddress);
};

static inline NTSTATUS BackendInitialize(PHYPERVISOR_BACKEND Backend)
{
    return Backend->vtable->Initialize(Backend);
}

static inline NTSTATUS BackendVMXOn(PHYPERVISOR_BACKEND Backend)
{
    return Backend->vtable->VMXOn(Backend);
}

static inline NTSTATUS BackendVMXOff(PHYPERVISOR_BACKEND Backend)
{
    return Backend->vtable->VMXOff(Backend);
}

static inline NTSTATUS BackendCreateVM(PHYPERVISOR_BACKEND Backend)
{
    return Backend->vtable->CreateVM(Backend);
}

static inline NTSTATUS BackendSetupVMCS(PHYPERVISOR_BACKEND Backend, UINT64 GuestRip, UINT64 GuestRsp)
{
    return Backend->vtable->SetupVMCS(Backend, GuestRip, GuestRsp);
}

static inline NTSTATUS BackendRun(PHYPERVISOR_BACKEND Backend)
{
    return Backend->vtable->Run(Backend);
}

static inline VOID BackendDestroy(PHYPERVISOR_BACKEND Backend)
{
    Backend->vtable->Destroy(Backend);
}

static inline BOOLEAN BackendIsAvailable(PHYPERVISOR_BACKEND Backend)
{
    return Backend->vtable->IsAvailable(Backend);
}

static inline const char* BackendGetName(PHYPERVISOR_BACKEND Backend)
{
    return Backend->vtable->GetName(Backend);
}

static inline NTSTATUS BackendEptInit(PHYPERVISOR_BACKEND Backend, UINT64 MaxPhysicalAddress)
{
    return Backend->vtable->EptInit(Backend, MaxPhysicalAddress);
}

typedef enum _BACKEND_KIND {
    BackendKind_None = 0,
    BackendKind_HyperPlatform = 1,
    BackendKind_Legacy = 2
} BACKEND_KIND;

NTSTATUS
BackendCreate(
    _Out_ PHYPERVISOR_BACKEND* Backend,
    _In_ BACKEND_KIND Kind
);

VOID
BackendDelete(
    _In_ PHYPERVISOR_BACKEND Backend
);
