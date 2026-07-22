#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_0x910_vmlaunch_hlt.h"
#include "backend/ihypervisor_backend.h"
#include "backend/hyperplatform_backend.h"
#include "..\..\shared\appexhyper\appexhyper_contract.h"

extern NTSTATUS AppexGetBufferedOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp,
    SIZE_T RequiredSize, PVOID* OutBuffer);

extern NTSTATUS HpCoreInitialize(void);
extern NTSTATUS HpCoreVmxOn(void);
extern NTSTATUS HpCoreCreateVM(void);
extern NTSTATUS HpCoreSetupVMCS(ULONG64 guestRip, ULONG64 guestRsp);
extern VOID HpCoreDestroy(void);
extern VOID HpCoreSetVmxOnFlag(BOOLEAN on);

extern volatile ULONG64 g_RunOnceReturnRsp;
extern volatile ULONG64 g_RunOnceExitReason;
extern volatile BOOLEAN g_HpSingleShotMode;

extern UCHAR AsmRunVmOnce(void);
extern VOID AsmRunVmOnceTrampoline(void);

#define HLT_INSTRUCTION  0xF4
#define PAGE_SIZE        0x1000

NTSTATUS
HandleAppexHyperVmlaunchHltOnce(
    PDEVICE_OBJECT DeviceObject,
    PIRP Irp,
    PIO_STACK_LOCATION IrpSp,
    ULONG IoControlCode,
    ULONG InputLength,
    ULONG OutputLength,
    PULONG BytesReturned
)
{
    NTSTATUS status = STATUS_SUCCESS;
    PAPPEXHYPER_VMLAUNCH_HLT_RESULT output = NULL;
    PVOID guestPage = NULL;
    ULONG64 guestPa = 0;
    ULONG_PTR guestRip = 0;
    ULONG_PTR guestRsp = 0;
    ULONG32 procCtlAdj = 0;
    size_t vmreadVal = 0;

    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(IoControlCode);
    UNREFERENCED_PARAMETER(InputLength);
    UNREFERENCED_PARAMETER(OutputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp,
        sizeof(APPEXHYPER_VMLAUNCH_HLT_RESULT), (PVOID*)&output);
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

    status = HpCoreInitialize();
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = 1;
        return STATUS_SUCCESS;
    }
    output->MsrCapsValid = 1;

    {
        ULONG64 vmxBasic = __readmsr(0x480);
        output->VmxRevisionId = (ULONG)(vmxBasic & 0x7FFFFFFFULL);
        output->VmxRegionSize = (ULONG)((vmxBasic >> 32) & 0xFFF);
        output->VmxMemoryType = (ULONG)((vmxBasic >> 50) & 0xF);
    }

    status = HpCoreVmxOn();
    output->VmxonAttempted = 1;
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = 2;
        return STATUS_SUCCESS;
    }
    output->VmxonSucceeded = 1;
    output->VmxonRegionAllocated = 1;
    output->VmxonRevisionWritten = 1;

    status = HpCoreCreateVM();
    output->VmcsClearAttempted = 1;
    output->VmcsLoadAttempted = 1;
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = 3;
        goto cleanup_vmx;
    }
    output->VmcsClearSucceeded = 1;
    output->VmcsLoadSucceeded = 1;
    output->VmcsRegionAllocated = 1;
    output->VmcsRevisionWritten = 1;

    guestPage = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, 'PpyH');
    if (!guestPage)
    {
        output->NtStatus = STATUS_INSUFFICIENT_RESOURCES;
        output->ErrorStage = 4;
        goto cleanup_vmcs;
    }
    RtlZeroMemory(guestPage, PAGE_SIZE);
    *(UCHAR*)guestPage = HLT_INSTRUCTION;
    guestPa = MmGetPhysicalAddress(guestPage).QuadPart;
    output->GuestPageAllocated = 1;
    output->GuestHltWritten = 1;

    guestRip = (ULONG_PTR)(ULONG_PTR)guestPage;
    guestRsp = (ULONG_PTR)(ULONG_PTR)guestPage + (PAGE_SIZE - 0x100);

    output->GuestPhysicalAddress = guestPa;
    output->GuestVirtualAddress = (ULONG64)(ULONG_PTR)guestPage;
    output->GuestRip = guestRip;
    output->GuestRsp = guestRsp;

    status = HpCoreSetupVMCS(guestRip, guestRsp);
    if (!NT_SUCCESS(status))
    {
        output->NtStatus = status;
        output->ErrorStage = 5;
        goto cleanup_guest;
    }
    output->ControlsWritten = 1;
    output->HostStateWritten = 1;
    output->GuestStateWritten = 1;

    if (__vmx_vmread(0x00004002, &vmreadVal) == 0)
    {
        procCtlAdj = (ULONG32)vmreadVal;
    }

    __vmx_vmwrite(0x00004002, procCtlAdj | 0x80000000);
    output->HltExitingRequested = 1;
    output->PrimaryProcessorControlsFinal = procCtlAdj | 0x80000000;

    {
        size_t readback = 0;
        if (__vmx_vmread(0x00004002, &readback) == 0)
        {
            output->HltExitingEnabled = (ULONG)((readback >> 31) & 1);
        }
    }

    __vmx_vmwrite(0x0000201A, 0);

    if (__vmx_vmread(0x00004010, &vmreadVal) == 0)
    {
        vmreadVal &= ~2;
        __vmx_vmwrite(0x00004010, vmreadVal);
    }

    {
        size_t hostRip = 0;
        __vmx_vmread(0x00006C16, &hostRip);
        output->HostRip = hostRip;
    }
    {
        size_t hostRsp = 0;
        __vmx_vmread(0x00006C14, &hostRsp);
        output->HostRsp = hostRsp;
    }

    g_RunOnceReturnRsp = 0;
    g_RunOnceExitReason = 0;
    g_HpSingleShotMode = TRUE;

    __vmx_vmwrite(0x00006C16, (ULONG_PTR)AsmRunVmOnceTrampoline);

    _mm_sfence();

    output->VmlaunchAttempted = 1;
    {
        UCHAR launchResult = AsmRunVmOnce();

        if (g_RunOnceExitReason != 0 || launchResult == 0)
        {
            output->VmlaunchSucceeded = 1;
            output->VmexitOccurred = 1;
            output->VmexitReason = (ULONG)g_RunOnceExitReason;
            output->VmexitReasonBasic = (ULONG)(g_RunOnceExitReason & 0xFFFF);
            output->VmexitReasonValid = 1;

            if (output->VmexitReasonBasic == 12)
            {
                output->VmexitReasonExpectedHlt = 1;
            }

            {
                size_t val = 0;
                if (__vmx_vmread(0x0000681E, &val) == 0 && val != 0)
                {
                    output->GuestRipAfterExit = val;
                }
                val = 0;
                if (__vmx_vmread(0x0000681C, &val) == 0 && val != 0)
                {
                    output->GuestRspAfterExit = val;
                }
                val = 0;
                if (__vmx_vmread(0x00006820, &val) == 0 && val != 0)
                {
                    output->GuestRflagsAfterExit = val;
                }
            }
        }
        else if (launchResult != 0)
        {
            output->VmInstructionError = launchResult;
            output->VmInstructionErrorReadable = 1;
        }
    }

    g_HpSingleShotMode = FALSE;

    HpCoreSetVmxOnFlag(FALSE);
    HpCoreDestroy();

    output->VmxoffSucceeded = 1;
    output->Cr4Restored = 1;
    output->GuestPageFreed = 1;
    output->VmxonRegionFreed = 1;
    output->VmcsRegionFreed = 1;

    output->VmxAllowedForNextPhase = 1;

    ExFreePoolWithTag(guestPage, 'PpyH');
    guestPage = NULL;

    return STATUS_SUCCESS;

cleanup_guest:
    if (guestPage)
    {
        ExFreePoolWithTag(guestPage, 'PpyH');
        guestPage = NULL;
    }

cleanup_vmcs:
    HpCoreSetVmxOnFlag(FALSE);
    HpCoreDestroy();
    output->VmxonRegionFreed = 1;
    output->VmcsRegionFreed = 1;
    return STATUS_SUCCESS;

cleanup_vmx:
    HpCoreDestroy();
    return STATUS_SUCCESS;
}
