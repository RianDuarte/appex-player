// APPEXCoreProbe — Isolated Minimal Signed Driver Probe
// appexcoreprobe.c — Kernel driver source
//
// BOOTFAST-CORE-MICRODRIVER-PROBE1
// This driver is isolated from the main APPEXHyper driver.
// No runtime, no VMX, no HyperPlatform, no APPEXHyper legacy code.
// Only: DriverEntry, Unload, CreateClose, DeviceControl
// Only IOCTLs: BUILD_IDENTITY (0x900) and PING (0x901)

#include <ntddk.h>
#include <ntstrsafe.h>
#include "appexcoreprobe.h"

// ===========================================================================
// Globals
// ===========================================================================
PDEVICE_OBJECT g_DeviceObject = NULL;
UNICODE_STRING g_DeviceName;
UNICODE_STRING g_SymbolicLinkName;
volatile LONG64 g_PingCounter = 0;

// ===========================================================================
// Forward declarations
// ===========================================================================
static VOID AppexCoreProbeUnload(PDRIVER_OBJECT DriverObject);
static NTSTATUS AppexCoreProbeCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp);
static NTSTATUS AppexCoreProbeDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp);

// ===========================================================================
// DriverEntry
// ===========================================================================
NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    NTSTATUS status;
    UNREFERENCED_PARAMETER(RegistryPath);

    RtlInitUnicodeString(&g_DeviceName, L"\\Device\\APPEXCoreProbe");
    RtlInitUnicodeString(&g_SymbolicLinkName, L"\\DosDevices\\APPEXCoreProbe");

    status = IoCreateDevice(
        DriverObject,
        0,
        &g_DeviceName,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &g_DeviceObject
    );
    if (!NT_SUCCESS(status)) {
        return status;
    }

    status = IoCreateSymbolicLink(&g_SymbolicLinkName, &g_DeviceName);
    if (!NT_SUCCESS(status)) {
        IoDeleteDevice(g_DeviceObject);
        g_DeviceObject = NULL;
        return status;
    }

    DriverObject->DriverUnload = AppexCoreProbeUnload;
    DriverObject->MajorFunction[IRP_MJ_CREATE] = AppexCoreProbeCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = AppexCoreProbeCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = AppexCoreProbeDeviceControl;

    return STATUS_SUCCESS;
}

// ===========================================================================
// Unload
// ===========================================================================
static VOID AppexCoreProbeUnload(PDRIVER_OBJECT DriverObject) {
    UNREFERENCED_PARAMETER(DriverObject);

    IoDeleteSymbolicLink(&g_SymbolicLinkName);
    if (g_DeviceObject != NULL) {
        IoDeleteDevice(g_DeviceObject);
        g_DeviceObject = NULL;
    }
}

// ===========================================================================
// CreateClose
// ===========================================================================
static NTSTATUS AppexCoreProbeCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);
    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

// ===========================================================================
// DeviceControl
// ===========================================================================
static NTSTATUS AppexCoreProbeDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);

    PIO_STACK_LOCATION irpSp = IoGetCurrentIrpStackLocation(Irp);
    ULONG ioctlCode = irpSp->Parameters.DeviceIoControl.IoControlCode;
    ULONG outputLength = irpSp->Parameters.DeviceIoControl.OutputBufferLength;
    PVOID systemBuffer = Irp->AssociatedIrp.SystemBuffer;
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    ULONG bytesReturned = 0;

    if (systemBuffer == NULL && outputLength > 0) {
        Irp->IoStatus.Status = STATUS_INVALID_USER_BUFFER;
        Irp->IoStatus.Information = 0;
        IoCompleteRequest(Irp, IO_NO_INCREMENT);
        return STATUS_INVALID_USER_BUFFER;
    }

    switch (ioctlCode) {
        case IOCTL_APPEX_COREPROBE_BUILD_IDENTITY:
            if (outputLength < sizeof(APPEX_COREPROBE_BUILD_IDENTITY)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEX_COREPROBE_BUILD_IDENTITY));
            {
                PAPPEX_COREPROBE_BUILD_IDENTITY bi = (PAPPEX_COREPROBE_BUILD_IDENTITY)systemBuffer;
                bi->Size = (ULONG)sizeof(*bi);
                bi->Version = APPEX_COREPROBE_VERSION;
                bi->Magic = APPEX_COREPROBE_MAGIC;
                bi->RuntimeAllowed = 0;
                bi->FinalHardBlock = 1;
                RtlStringCbCopyA(bi->DriverName, sizeof(bi->DriverName), "APPEXCoreProbe");
                RtlStringCbCopyA(bi->PhaseName, sizeof(bi->PhaseName), "BOOTFAST-CORE-MICRODRIVER-PROBE1");
                RtlStringCbCopyA(bi->BuildId, sizeof(bi->BuildId), __DATE__);
                RtlStringCbCatA(bi->BuildId, sizeof(bi->BuildId), " ");
                RtlStringCbCatA(bi->BuildId, sizeof(bi->BuildId), __TIME__);
                bytesReturned = sizeof(*bi);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEX_COREPROBE_PING:
            if (outputLength < sizeof(APPEX_COREPROBE_PING_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEX_COREPROBE_PING_RESULT));
            {
                PAPPEX_COREPROBE_PING_RESULT pr = (PAPPEX_COREPROBE_PING_RESULT)systemBuffer;
                pr->Size = (ULONG)sizeof(*pr);
                pr->Version = APPEX_COREPROBE_VERSION;
                pr->Magic = APPEX_COREPROBE_MAGIC;
                pr->PingOk = 1;
                pr->RuntimeAllowed = 0;
                pr->FinalHardBlock = 1;
                pr->Counter = (ULONGLONG)InterlockedIncrement64(&g_PingCounter);
                bytesReturned = sizeof(*pr);
                status = STATUS_SUCCESS;
            }
            break;

        default:
            status = STATUS_NOT_SUPPORTED;
            bytesReturned = 0;
            break;
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = bytesReturned;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}
