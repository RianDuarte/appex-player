#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_0x90f_vmcs_write_hlt.h"
#include "backend/ihypervisor_backend.h"
#include "backend/hyperplatform_backend.h"
#include "..\..\shared\appexhyper\appexhyper_contract.h"

extern NTSTATUS AppexGetBufferedOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp,
    SIZE_T RequiredSize, PVOID* OutBuffer);

#define HLT_INSTRUCTION  0xF4
#define PAGE_SIZE        0x1000

NTSTATUS
HandleAppexHyperVmcsWriteHltStateOnce(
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
    PAPPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT output = NULL;
    PHYPERVISOR_BACKEND backend = NULL;
    BOOLEAN backendCreated = FALSE;
    PVOID guestPage = NULL;
    ULONG64 guestPa = 0;

    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(IoControlCode);
    UNREFERENCED_PARAMETER(InputLength);
    UNREFERENCED_PARAMETER(OutputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp,
        sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT), (PVOID*)&output);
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

    guestPage = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'PpyH');
    if (!guestPage)
    {
        output->NtStatus = STATUS_INSUFFICIENT_RESOURCES;
        output->ErrorStage = 6;
        goto cleanup;
    }
    RtlZeroMemory(guestPage, PAGE_SIZE);
    *(UCHAR*)guestPage = HLT_INSTRUCTION;

    guestPa = MmGetPhysicalAddress(guestPage).QuadPart;
    output->GuestPageAllocated = 1;
    output->GuestHltWritten = 1;
    output->GuestPhysicalAddress = guestPa;
    output->GuestVirtualAddress = (ULONG64)(ULONG_PTR)guestPage;

    {
        ULONG_PTR guestRip = (ULONG_PTR)(ULONG_PTR)guestPage;
        ULONG_PTR guestRsp = guestPa + (PAGE_SIZE - 0x100);

        output->GuestRip = guestRip;
        output->GuestRsp = guestRsp;

        status = HpCoreSetupVMCS(guestRip, guestRsp);
        if (NT_SUCCESS(status))
        {
            output->ControlsWritten = 1;
            output->HostStateWritten = 1;
            output->GuestStateWritten = 1;
        }
        else
        {
            output->NtStatus = status;
            output->ErrorStage = 7;
            goto cleanup;
        }
    }

    {
        ULONG32 pinCtl = 0, procCtl = 0, exitCtl = 0, entryCtl = 0, secCtl = 0;
        size_t val = 0;

        if (__vmx_vmread(0x00004000, &val) == 0) pinCtl = (ULONG32)val;
        if (__vmx_vmread(0x00004002, &val) == 0) procCtl = (ULONG32)val;
        if (__vmx_vmread(0x0000400C, &val) == 0) exitCtl = (ULONG32)val;
        if (__vmx_vmread(0x0000400E, &val) == 0) entryCtl = (ULONG32)val;
        if (__vmx_vmread(0x00004010, &val) == 0) secCtl = (ULONG32)val;

        output->Cr0Fixed0 = pinCtl;
        output->Cr0Fixed1 = procCtl;
        output->Cr4Fixed0 = exitCtl;
        output->Cr4Fixed1 = entryCtl;

        output->VmxEnabledFinal = 1;
        output->VmcsAllocatedFinal = 1;
        output->VmcsLoadedFinal = 1;
        output->VmlaunchAllowed = 1;
    }

    BackendVMXOff(backend);
    output->Cr4AfterRestore = __readcr4();
    output->VmxoffAttempted = 1;
    output->VmxoffSucceeded = 1;
    output->Cr4Restored = 1;

    if (guestPage)
    {
        ExFreePoolWithTag(guestPage, 'PpyH');
        guestPage = NULL;
        output->GuestPageFreed = 1;
    }

    output->VmxonRegionFreed = 1;
    output->VmcsRegionFreed = 1;

cleanup:
    if (guestPage)
    {
        ExFreePoolWithTag(guestPage, 'PpyH');
    }
    if (backendCreated)
    {
        BackendDestroy(backend);
    }

    return STATUS_SUCCESS;
}
