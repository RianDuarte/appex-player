// APPEXPlayer - Native Hypervisor Driver
// appexhyper.sys — Kernel-mode driver entry point

#include <ntddk.h>
#include "inc/appexhyper.h"

DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD AppexDriverUnload;
DRIVER_DISPATCH AppexCreateClose;
DRIVER_DISPATCH AppexDeviceControl;

NTSTATUS AppexDetectCpuCapabilities(OUT PAPPEX_CPU_CAPABILITIES Caps);

typedef struct _APPEX_DEVICE_EXTENSION {
    PDEVICE_OBJECT          DeviceObject;
    UNICODE_STRING          SymbolicLink;
    APPEX_CPU_CAPABILITIES CpuCaps;
    APPEX_DRIVER_VERSION   DriverVersion;
    LONG                    OpenCount;
} APPEX_DEVICE_EXTENSION;

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
    NTSTATUS status;
    PDEVICE_OBJECT deviceObject = NULL;
    APPEX_DEVICE_EXTENSION* devExt = NULL;
    UNICODE_STRING deviceName;
    UNICODE_STRING symbolicLink;

    UNREFERENCED_PARAMETER(RegistryPath);

    DbgPrint("APPEX: DriverEntry v%u.%u.%u starting\n",
             APPEX_DRIVER_VERSION_MAJOR,
             APPEX_DRIVER_VERSION_MINOR,
             APPEX_DRIVER_VERSION_PATCH);

    // Register IRP handlers
    DriverObject->DriverUnload = AppexDriverUnload;
    DriverObject->MajorFunction[IRP_MJ_CREATE] = AppexCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = AppexCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = AppexDeviceControl;

    // Create device
    RtlInitUnicodeString(&deviceName, APPEX_DEVICE_NAME);

    status = IoCreateDevice(
        DriverObject,
        sizeof(APPEX_DEVICE_EXTENSION),
        &deviceName,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &deviceObject
    );

    if (!NT_SUCCESS(status)) {
        DbgPrint("APPEX: IoCreateDevice failed: 0x%08lX\n", status);
        return status;
    }

    devExt = (APPEX_DEVICE_EXTENSION*)deviceObject->DeviceExtension;
    RtlZeroMemory(devExt, sizeof(APPEX_DEVICE_EXTENSION));
    devExt->DeviceObject = deviceObject;

    // Create symbolic link
    RtlInitUnicodeString(&symbolicLink, APPEX_SYMBOLIC_LINK_NAME);

    status = IoCreateSymbolicLink(&symbolicLink, &deviceName);
    if (!NT_SUCCESS(status)) {
        DbgPrint("APPEX: IoCreateSymbolicLink failed: 0x%08lX\n", status);
        IoDeleteDevice(deviceObject);
        return status;
    }

    devExt->SymbolicLink = symbolicLink;

    // Initialize version
    devExt->DriverVersion.Major = APPEX_DRIVER_VERSION_MAJOR;
    devExt->DriverVersion.Minor = APPEX_DRIVER_VERSION_MINOR;
    devExt->DriverVersion.Patch = APPEX_DRIVER_VERSION_PATCH;
    devExt->DriverVersion.Reserved = 0;

    // Convert build date/time to wide char
    {
        ANSI_STRING ansiDate;
        ANSI_STRING ansiTime;
        UNICODE_STRING uniDate = { 0 };
        UNICODE_STRING uniTime = { 0 };

        RtlInitAnsiString(&ansiDate, __DATE__);
        RtlInitAnsiString(&ansiTime, __TIME__);

        status = RtlAnsiStringToUnicodeString(&uniDate, &ansiDate, TRUE);
        if (NT_SUCCESS(status)) {
            RtlCopyMemory(devExt->DriverVersion.BuildDate, uniDate.Buffer,
                          min(uniDate.Length, (USHORT)(sizeof(devExt->DriverVersion.BuildDate) - sizeof(WCHAR))));
            RtlFreeUnicodeString(&uniDate);
        }

        status = RtlAnsiStringToUnicodeString(&uniTime, &ansiTime, TRUE);
        if (NT_SUCCESS(status)) {
            RtlCopyMemory(devExt->DriverVersion.BuildTime, uniTime.Buffer,
                          min(uniTime.Length, (USHORT)(sizeof(devExt->DriverVersion.BuildTime) - sizeof(WCHAR))));
            RtlFreeUnicodeString(&uniTime);
        }
    }

    // Detect CPU capabilities
    status = AppexDetectCpuCapabilities(&devExt->CpuCaps);
    if (!NT_SUCCESS(status)) {
        DbgPrint("APPEX: CPU detection failed: 0x%08lX (continuing)\n", status);
        RtlZeroMemory(&devExt->CpuCaps, sizeof(devExt->CpuCaps));
    }

    deviceObject->Flags &= ~DO_DEVICE_INITIALIZING;

    DbgPrint("APPEX: Driver loaded. Device: %ws\n", APPEX_DEVICE_NAME);
    return STATUS_SUCCESS;
}

VOID AppexDriverUnload(PDRIVER_OBJECT DriverObject)
{
    APPEX_DEVICE_EXTENSION* devExt;
    PDEVICE_OBJECT deviceObject = DriverObject->DeviceObject;

    if (deviceObject) {
        devExt = (APPEX_DEVICE_EXTENSION*)deviceObject->DeviceExtension;
        if (devExt->SymbolicLink.Buffer) {
            IoDeleteSymbolicLink(&devExt->SymbolicLink);
        }
        IoDeleteDevice(deviceObject);
    }

    DbgPrint("APPEX: Driver unloaded\n");
}

NTSTATUS AppexCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    APPEX_DEVICE_EXTENSION* devExt;
    PIO_STACK_LOCATION irpSp;
    NTSTATUS status = STATUS_SUCCESS;

    devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    irpSp = IoGetCurrentIrpStackLocation(Irp);

    if (irpSp->MajorFunction == IRP_MJ_CREATE) {
        InterlockedIncrement(&devExt->OpenCount);
        DbgPrint("APPEX: Device opened (count=%ld)\n", devExt->OpenCount);
    } else {
        InterlockedDecrement(&devExt->OpenCount);
        DbgPrint("APPEX: Device closed (count=%ld)\n", devExt->OpenCount);
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

NTSTATUS AppexDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    APPEX_DEVICE_EXTENSION* devExt;
    PIO_STACK_LOCATION irpSp;
    NTSTATUS status = STATUS_SUCCESS;
    ULONG bytesReturned = 0;

    devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    irpSp = IoGetCurrentIrpStackLocation(Irp);

    ULONG ioctlCode = irpSp->Parameters.DeviceIoControl.IoControlCode;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    ULONG inputLength = irpSp->Parameters.DeviceIoControl.InputBufferLength;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    ULONG outputLength = irpSp->Parameters.DeviceIoControl.OutputBufferLength;

    switch (ioctlCode) {

        case IOCTL_APPEX_PING:
        {
            if (inputLength < sizeof(APPEX_PING_INPUT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }

            PAPPEX_PING_INPUT pingInput = (PAPPEX_PING_INPUT)inputBuffer;
            if (pingInput->Magic != 0x41505045) {
                status = STATUS_INVALID_PARAMETER;
                break;
            }

            if (outputLength >= sizeof(APPEX_PING_OUTPUT)) {
                PAPPEX_PING_OUTPUT pingOutput = (PAPPEX_PING_OUTPUT)outputBuffer;
                pingOutput->Magic = 0x41505045;
                pingOutput->DriverStatus = STATUS_SUCCESS;
                KeQuerySystemTime(&pingOutput->Timestamp);
                pingOutput->ProcessId = PsGetCurrentProcessId();
                pingOutput->ThreadId = PsGetCurrentThreadId();
                bytesReturned = sizeof(APPEX_PING_OUTPUT);

                DbgPrint("APPEX: PING from PID=%p, TID=%p\n",
                         pingOutput->ProcessId, pingOutput->ThreadId);
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;
        }

        case IOCTL_APPEX_GET_VERSION:
        {
            if (outputLength >= sizeof(APPEX_DRIVER_VERSION)) {
                RtlCopyMemory(outputBuffer, &devExt->DriverVersion,
                              sizeof(APPEX_DRIVER_VERSION));
                bytesReturned = sizeof(APPEX_DRIVER_VERSION);
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;
        }

        case IOCTL_APPEX_GET_CAPABILITIES:
        {
            if (outputLength >= sizeof(APPEX_CPU_CAPABILITIES)) {
                RtlCopyMemory(outputBuffer, &devExt->CpuCaps,
                              sizeof(APPEX_CPU_CAPABILITIES));
                bytesReturned = sizeof(APPEX_CPU_CAPABILITIES);
            } else {
                status = STATUS_BUFFER_TOO_SMALL;
            }
            break;
        }

        default:
            status = STATUS_INVALID_DEVICE_REQUEST;
            break;
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = bytesReturned;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}
