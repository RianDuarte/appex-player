#pragma once

#include <ntddk.h>
#include "ihypervisor_backend.h"

typedef struct _HYPERPLATFORM_BACKEND_CONTEXT {
    BOOLEAN Initialized;
    BOOLEAN VmxOn;
    BOOLEAN VmcsLoaded;
    BOOLEAN VmLaunched;

    void* ProcessorData;
    void* SharedData;
    void* EptData;

    UINT64 GuestRip;
    UINT64 GuestRsp;

    UINT32 VmxBasicMsr;
    UINT32 ProcessorNumber;
} HYPERPLATFORM_BACKEND_CONTEXT, *PHYPERPLATFORM_BACKEND_CONTEXT;

NTSTATUS
HyperPlatformBackendCreate(
    _Out_ PHYPERVISOR_BACKEND* Backend
);

#ifdef __cplusplus
extern "C" {
#endif

PHYPERVISOR_BACKEND
AppexBackendGetActive(
    void
);

NTSTATUS
AppexBackendSelect(
    _In_ BACKEND_KIND Kind
);

#ifdef __cplusplus
}
#endif
