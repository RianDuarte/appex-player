#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_0x90e_vmcs_alloc.h"
#include "backend/ihypervisor_backend.h"
#include "backend/hyperplatform_backend.h"
#include "..\..\shared\appexhyper\appexhyper_contract.h"

extern NTSTATUS AppexGetBufferedOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp,
    SIZE_T RequiredSize, PVOID* OutBuffer);

NTSTATUS
HandleAppexHyperVmcsAllocLoadOnce(
    PDEVICE_OBJECT DeviceObject,
    PIRP Irp,
    PIO_STACK_LOCATION IrpSp,
    ULONG IoControlCode,
    ULONG InputLength,
    ULONG OutputLength,
    PULONG BytesReturned
)
{
    NTSTATUS status;
    PAPPEXHYPER_VMCS_ALLOC_LOAD_RESULT output = NULL;
    PHYPERVISOR_BACKEND backend = NULL;
    BOOLEAN backendCreated = FALSE;

    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(IoControlCode);
    UNREFERENCED_PARAMETER(InputLength);
    UNREFERENCED_PARAMETER(OutputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp,
        sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT), (PVOID*)&output);
    if (!NT_SUCCESS(status))
    {
        *BytesReturned = 0;
        return status;
    }

    RtlZeroMemory(output, sizeof(*output));
    output->Size = sizeof(*output);
    output->Version = APPEXHYPER_CONTRACT_VERSION;
    output->Magic = APPEXHYPER_CONTRACT_MAGIC;
    *BytesReturned = sizeof(*output);

    status = AppexBackendSelect(BackendKind_HyperPlatform);
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = 1;
        return STATUS_SUCCESS;
    }
    backendCreated = TRUE;

    backend = AppexBackendGetActive();
    if (!backend)
    {
        output->NtStatus = STATUS_INVALID_DEVICE_STATE;
        output->ErrorStage = 2;
        return STATUS_SUCCESS;
    }

    status = BackendInitialize(backend);
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = 3;
        return STATUS_SUCCESS;
    }

    {
        ULONG64 vmxBasic = __readmsr(0x480);
        output->VmxRevisionId = (ULONG)(vmxBasic & 0x7FFFFFFFULL);
        output->VmxRegionSize = (ULONG)((vmxBasic >> 32) & 0xFFF);
        output->VmxMemoryType = (ULONG)((vmxBasic >> 50) & 0xF);
    }

    output->Cr4Before = __readcr4();

    status = BackendVMXOn(backend);
    output->Cr4AfterSet = __readcr4();
    output->VmxonAttempted = 1;
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = 4;
        goto cleanup;
    }
    output->VmxonSucceeded = 1;
    output->VmxonRegionAllocated = 1;
    output->VmxonRevisionWritten = 1;
    output->Cr4VmxeSetAttempted = 1;
    output->Cr4VmxeSetSucceeded = 1;

    status = BackendCreateVM(backend);
    output->VmcsClearAttempted = 1;
    output->VmcsLoadAttempted = 1;
    if (NT_SUCCESS(status))
    {
        output->VmcsClearSucceeded = 1;
        output->VmcsLoadSucceeded = 1;
        output->VmcsRegionAllocated = 1;
        output->VmcsRevisionWritten = 1;
    }
    else
    {
        output->NtStatus = status;
        output->ErrorStage = 5;
        goto cleanup;
    }

    status = BackendVMXOff(backend);
    if (NT_SUCCESS(status))
    {
        output->VmxoffSucceeded = 1;
    }

    output->Cr4AfterRestore = __readcr4();
    output->Cr4Restored = 1;
    output->VmxonRegionFreed = 1;
    output->VmcsRegionFreed = 1;

cleanup:
    if (backendCreated)
    {
        BackendDestroy(backend);
    }

    output->VmxEnabledFinal = output->VmxoffSucceeded;
    output->VmcsAllocatedFinal = output->VmcsClearSucceeded;
    output->VmcsLoadedFinal = output->VmcsLoadSucceeded;
    output->VmlaunchAllowed = (output->VmcsLoadedFinal && output->VmxEnabledFinal);

    return STATUS_SUCCESS;
}
