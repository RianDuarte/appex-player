#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_0x90c_vmxon_off.h"
#include "backend/ihypervisor_backend.h"
#include "backend/hyperplatform_backend.h"
#include "..\..\shared\appexhyper\appexhyper_contract.h"

extern NTSTATUS AppexGetBufferedOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp,
    SIZE_T RequiredSize, PVOID* OutBuffer);

NTSTATUS
HandleAppexHyperVmxonOffEnabledOnce(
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
    PAPPEXHYPER_VMXON_OFF_RESULT output = NULL;
    PHYPERVISOR_BACKEND backend = NULL;
    BOOLEAN backendCreated = FALSE;

    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(IoControlCode);
    UNREFERENCED_PARAMETER(InputLength);
    UNREFERENCED_PARAMETER(OutputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp,
        sizeof(APPEXHYPER_VMXON_OFF_RESULT), (PVOID*)&output);
    if (!NT_SUCCESS(status))
    {
        *BytesReturned = 0;
        return status;
    }

    RtlZeroMemory(output, sizeof(*output));
    output->Size = sizeof(*output);
    output->Version = APPEXHYPER_CONTRACT_VERSION;
    output->Magic = APPEXHYPER_CONTRACT_MAGIC;
    output->RequestedEnabledOnce = 1;
    *BytesReturned = sizeof(*output);

    status = AppexBackendSelect(BackendKind_HyperPlatform);
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = APPEXHYPER_VMXON_STAGE_CAPABILITY;
        return STATUS_SUCCESS;
    }
    backendCreated = TRUE;

    backend = AppexBackendGetActive();
    if (!backend)
    {
        output->NtStatus = STATUS_INVALID_DEVICE_STATE;
        output->ErrorStage = APPEXHYPER_VMXON_STAGE_ALLOC;
        return STATUS_SUCCESS;
    }
    output->CpuidVmxSupported = 1;

    {
        ULONG64 vmxBasic = __readmsr(0x480);
        output->VmxBasicReadable = 1;
        output->VmxRevisionId = (ULONG)(vmxBasic & 0x7FFFFFFFULL);
        output->VmxRegionSize = (ULONG)((vmxBasic >> 32) & 0xFFF);
        output->VmxMemoryType = (ULONG)((vmxBasic >> 50) & 0xF);
    }

    {
        ULONG64 featCtl = __readmsr(0x3A);
        output->FeatureControlLocked = (ULONG)(featCtl & 1);
        output->FeatureControlVmxOutsideSmx = (ULONG)((featCtl >> 2) & 1);
    }

    status = BackendInitialize(backend);
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = APPEXHYPER_VMXON_STAGE_ALLOC;
        return STATUS_SUCCESS;
    }

    output->Cr4Before = __readcr4();

    status = BackendVMXOn(backend);
    output->Cr4AfterSet = __readcr4();
    output->VmxonAttempted = 1;
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = APPEXHYPER_VMXON_STAGE_VMXON;
        goto cleanup;
    }
    output->VmxonSucceeded = 1;
    output->VmxonRegionAllocated = 1;
    output->VmxonRevisionWritten = 1;
    output->Cr4VmxeSetAttempted = 1;
    output->Cr4VmxeSetSucceeded = 1;

    output->VmxoffAttempted = 1;
    status = BackendVMXOff(backend);
    if (NT_SUCCESS(status))
    {
        output->VmxoffSucceeded = 1;
    }
    output->Cr4AfterRestore = __readcr4();
    output->Cr4Restored = 1;
    output->VmxonRegionFreed = 1;

cleanup:
    if (backendCreated)
    {
        BackendDestroy(backend);
    }

    output->VmxEnabledFinal = output->VmxoffSucceeded;
    output->VmcsAllocatedFinal = 0;
    output->VmlaunchAllowed = output->VmxEnabledFinal;
    output->AndroidBootAllowed = 0;

    return STATUS_SUCCESS;
}
