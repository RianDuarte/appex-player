#include <ntddk.h>
#include <ntstrsafe.h>
#include "appexhyper_clean.h"

PDEVICE_OBJECT g_AppexHyperCleanDeviceObject = NULL;
UNICODE_STRING g_AppexHyperCleanDeviceName;
UNICODE_STRING g_AppexHyperCleanSymbolicLinkName;
volatile LONG64 g_AppexHyperCleanPingCounter = 0;

static VOID AppexHyperCleanUnload(PDRIVER_OBJECT DriverObject);
static NTSTATUS AppexHyperCleanCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp);
static NTSTATUS AppexHyperCleanDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp);

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    NTSTATUS status;
    UNREFERENCED_PARAMETER(RegistryPath);

    RtlInitUnicodeString(&g_AppexHyperCleanDeviceName, L"\\Device\\APPEXHyper");
    RtlInitUnicodeString(&g_AppexHyperCleanSymbolicLinkName, L"\\DosDevices\\APPEXHyper");

    status = IoCreateDevice(
        DriverObject,
        0,
        &g_AppexHyperCleanDeviceName,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &g_AppexHyperCleanDeviceObject
    );
    if (!NT_SUCCESS(status)) {
        return status;
    }

    status = IoCreateSymbolicLink(&g_AppexHyperCleanSymbolicLinkName, &g_AppexHyperCleanDeviceName);
    if (!NT_SUCCESS(status)) {
        IoDeleteDevice(g_AppexHyperCleanDeviceObject);
        g_AppexHyperCleanDeviceObject = NULL;
        return status;
    }

    DriverObject->DriverUnload = AppexHyperCleanUnload;
    DriverObject->MajorFunction[IRP_MJ_CREATE] = AppexHyperCleanCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = AppexHyperCleanCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = AppexHyperCleanDeviceControl;

    return STATUS_SUCCESS;
}

static VOID AppexHyperCleanUnload(PDRIVER_OBJECT DriverObject) {
    UNREFERENCED_PARAMETER(DriverObject);

    IoDeleteSymbolicLink(&g_AppexHyperCleanSymbolicLinkName);
    if (g_AppexHyperCleanDeviceObject != NULL) {
        IoDeleteDevice(g_AppexHyperCleanDeviceObject);
        g_AppexHyperCleanDeviceObject = NULL;
    }
}

static NTSTATUS AppexHyperCleanCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);
    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

static NTSTATUS AppexHyperCleanDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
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
        case IOCTL_APPEXHYPER_CLEAN_BUILD_IDENTITY:
            if (outputLength < sizeof(APPEXHYPER_CLEAN_BUILD_IDENTITY)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_CLEAN_BUILD_IDENTITY));
            {
                PAPPEXHYPER_CLEAN_BUILD_IDENTITY bi = (PAPPEXHYPER_CLEAN_BUILD_IDENTITY)systemBuffer;
                bi->Size = (ULONG)sizeof(*bi);
                bi->Version = APPEXHYPER_CLEAN_VERSION;
                bi->Magic = APPEXHYPER_CLEAN_MAGIC;
                bi->RuntimeAllowed = 0;
                bi->FinalHardBlock = 1;
                RtlStringCbCopyA(bi->DriverName, sizeof(bi->DriverName), "APPEXHyperClean");
                RtlStringCbCopyA(bi->PhaseName, sizeof(bi->PhaseName), "BOOTFAST-CORE-CLEAN-SCAFFOLD1");
                RtlStringCbCopyA(bi->BuildId, sizeof(bi->BuildId), __DATE__);
                RtlStringCbCatA(bi->BuildId, sizeof(bi->BuildId), " ");
                RtlStringCbCatA(bi->BuildId, sizeof(bi->BuildId), __TIME__);
                bytesReturned = sizeof(*bi);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_CLEAN_PING:
            if (outputLength < sizeof(APPEXHYPER_CLEAN_PING_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_CLEAN_PING_RESULT));
            {
                PAPPEXHYPER_CLEAN_PING_RESULT pr = (PAPPEXHYPER_CLEAN_PING_RESULT)systemBuffer;
                pr->Size = (ULONG)sizeof(*pr);
                pr->Version = APPEXHYPER_CLEAN_VERSION;
                pr->Magic = APPEXHYPER_CLEAN_MAGIC;
                pr->PingOk = 1;
                pr->RuntimeAllowed = 0;
                pr->FinalHardBlock = 1;
                pr->Counter = (ULONGLONG)InterlockedIncrement64(&g_AppexHyperCleanPingCounter);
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
