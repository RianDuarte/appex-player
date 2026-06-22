// APPEX AEHD Adapter
//
// Reference: https://github.com/google/android-emulator-hypervisor-driver
// Commit: 84d47bedf13301d7ed73a8e46ca2576a96f3c64e
// License: GPL v2
//
// This file provides APPEX-native query infrastructure to report which AEHD/KVM
// concepts have been adapted into the APPEX architecture. No AEHD source code is
// directly copied — only architecture-defined constants and APPEX-native structs
// are used.

#include <ntddk.h>
#include "inc/appex_aehd_adapter.h"
#include "inc/appex_device.h"

NTSTATUS AppexQueryAehdImportModelNoLaunch(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_AEHD_IMPORT_QUERY Query
)
{
    ULONG i;
    BOOLEAN hasHostStack = FALSE;
    BOOLEAN hasGuestCode = FALSE;

    if (!DevExt || !Query) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Query, sizeof(*Query));

    Query->Size = sizeof(*Query);
    Query->Version = 1;

    // Reference metadata
    RtlCopyMemory(Query->ReferenceCommit, APPEX_AEHD_REF_COMMIT,
                  min(sizeof(Query->ReferenceCommit), sizeof(APPEX_AEHD_REF_COMMIT)));
    RtlCopyMemory(Query->License, APPEX_AEHD_LICENSE,
                  min(sizeof(Query->License), sizeof(APPEX_AEHD_LICENSE)));

    // AEHD model constants
    Query->AehdMaxVcpus = APPEX_AEHD_MAX_VCPUS;
    Query->AehdMaxMemorySlots = APPEX_AEHD_MEM_SLOTS_NUM;
    Query->AehdMaxVcpuId = APPEX_AEHD_MAX_VCPU_ID;
    Query->AehdMemSlotGranularity = APPEX_AEHD_MEM_SLOT_GRANULARITY;

    // APPEX current state
    Query->AppexVcpuCount = DevExt->VmxCore.Initialized
                            ? DevExt->VmxCore.CpuCount
                            : KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    Query->AppexMaxProcessors = APPEX_MAX_PROCESSORS;
    Query->AppexMemSlotCount = 0; // memory slots not yet modeled in APPEX

    // Scan for host stack / guest code presence
    for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].HostStackAllocation) {
            hasHostStack = TRUE;
        }
        if (DevExt->VmxState[i].GuestCodeAllocation) {
            hasGuestCode = TRUE;
        }
    }

    // VM model exists: we have VmxCore with per-CPU state tracking
    Query->VmModelExists = DevExt->VmxCore.Initialized ? 1 : 0;
    Query->VcpuModelExists = (DevExt->VmxCore.Initialized &&
                              DevExt->VmxCore.CpuCount > 0) ? 1 : 0;
    Query->MemorySlotModelExists = 0; // not yet implemented
    Query->RunModelExists = (hasHostStack && hasGuestCode) ? 1 : 0;

    // Flags
    Query->RuntimeExecuted = 0;
    Query->VmxonExecuted = 0;
    Query->VmlaunchExecuted = 0;

    Query->Flags = 0;

    if (Query->VmModelExists) {
        Query->Flags |= APPEX_AEHD_IMPORT_FLAG_VM_MODEL_READY;
    }
    if (Query->VcpuModelExists) {
        Query->Flags |= APPEX_AEHD_IMPORT_FLAG_VCPU_MODEL_READY;
    }
    if (Query->MemorySlotModelExists) {
        Query->Flags |= APPEX_AEHD_IMPORT_FLAG_MEM_SLOT_MODEL_READY;
    }
    if (Query->RunModelExists) {
        Query->Flags |= APPEX_AEHD_IMPORT_FLAG_RUN_MODEL_READY;
    }

    Query->Flags |= APPEX_AEHD_IMPORT_FLAG_NO_RUNTIME_EXECUTED;
    Query->Flags |= APPEX_AEHD_IMPORT_FLAG_NO_VMXON_EXECUTED;
    Query->Flags |= APPEX_AEHD_IMPORT_FLAG_NO_VMLAUNCH_EXECUTED;
    Query->Flags |= APPEX_AEHD_IMPORT_FLAG_APPEX_IS_PRIMARY;
    Query->Flags |= APPEX_AEHD_IMPORT_FLAG_ATTRIBUTION_PRESERVED;

    return STATUS_SUCCESS;
}
