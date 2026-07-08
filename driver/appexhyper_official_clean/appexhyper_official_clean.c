#include <ntddk.h>
#include <ntstrsafe.h>
#include "appexhyper_official_clean.h"

PDEVICE_OBJECT g_AppexHyperDeviceObject = NULL;
UNICODE_STRING g_AppexHyperDeviceName;
UNICODE_STRING g_AppexHyperSymbolicLinkName;
volatile LONG64 g_AppexHyperPingCounter = 0;

static VOID AppexHyperOfficialCleanUnload(PDRIVER_OBJECT DriverObject);
static NTSTATUS AppexHyperOfficialCleanCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp);
static NTSTATUS AppexHyperOfficialCleanDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp);

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath) {
    NTSTATUS status;
    UNREFERENCED_PARAMETER(RegistryPath);

    RtlInitUnicodeString(&g_AppexHyperDeviceName, L"\\Device\\APPEXHyper");
    RtlInitUnicodeString(&g_AppexHyperSymbolicLinkName, L"\\DosDevices\\APPEXHyper");

    status = IoCreateDevice(
        DriverObject,
        0,
        &g_AppexHyperDeviceName,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &g_AppexHyperDeviceObject
    );
    if (!NT_SUCCESS(status)) {
        return status;
    }

    status = IoCreateSymbolicLink(&g_AppexHyperSymbolicLinkName, &g_AppexHyperDeviceName);
    if (!NT_SUCCESS(status)) {
        IoDeleteDevice(g_AppexHyperDeviceObject);
        g_AppexHyperDeviceObject = NULL;
        return status;
    }

    DriverObject->DriverUnload = AppexHyperOfficialCleanUnload;
    DriverObject->MajorFunction[IRP_MJ_CREATE] = AppexHyperOfficialCleanCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = AppexHyperOfficialCleanCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = AppexHyperOfficialCleanDeviceControl;

    return STATUS_SUCCESS;
}

static VOID AppexHyperOfficialCleanUnload(PDRIVER_OBJECT DriverObject) {
    UNREFERENCED_PARAMETER(DriverObject);

    IoDeleteSymbolicLink(&g_AppexHyperSymbolicLinkName);
    if (g_AppexHyperDeviceObject != NULL) {
        IoDeleteDevice(g_AppexHyperDeviceObject);
        g_AppexHyperDeviceObject = NULL;
    }
}

static NTSTATUS AppexHyperOfficialCleanCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
    UNREFERENCED_PARAMETER(DeviceObject);
    Irp->IoStatus.Status = STATUS_SUCCESS;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return STATUS_SUCCESS;
}

static NTSTATUS AppexHyperOfficialCleanDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp) {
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
        case IOCTL_APPEXHYPER_OFFICIAL_BUILD_IDENTITY:
            if (outputLength < sizeof(APPEXHYPER_OFFICIAL_BUILD_IDENTITY)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_OFFICIAL_BUILD_IDENTITY));
            {
                PAPPEXHYPER_OFFICIAL_BUILD_IDENTITY bi = (PAPPEXHYPER_OFFICIAL_BUILD_IDENTITY)systemBuffer;
                bi->Size = (ULONG)sizeof(*bi);
                bi->Version = APPEXHYPER_OFFICIAL_CLEAN_VERSION;
                bi->Magic = APPEXHYPER_OFFICIAL_CLEAN_MAGIC;
                bi->RuntimeAllowed = 0;
                bi->FinalHardBlock = 1;
                RtlStringCbCopyA(bi->DriverName, sizeof(bi->DriverName), "APPEXHyper");
                RtlStringCbCopyA(bi->PhaseName, sizeof(bi->PhaseName), "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1");
                RtlStringCbCopyA(bi->BuildId, sizeof(bi->BuildId), __DATE__);
                RtlStringCbCatA(bi->BuildId, sizeof(bi->BuildId), " ");
                RtlStringCbCatA(bi->BuildId, sizeof(bi->BuildId), __TIME__);
                bytesReturned = sizeof(*bi);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_PING:
            if (outputLength < sizeof(APPEXHYPER_OFFICIAL_PING_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_OFFICIAL_PING_RESULT));
            {
                PAPPEXHYPER_OFFICIAL_PING_RESULT pr = (PAPPEXHYPER_OFFICIAL_PING_RESULT)systemBuffer;
                pr->Size = (ULONG)sizeof(*pr);
                pr->Version = APPEXHYPER_OFFICIAL_CLEAN_VERSION;
                pr->Magic = APPEXHYPER_OFFICIAL_CLEAN_MAGIC;
                pr->PingOk = 1;
                pr->RuntimeAllowed = 0;
                pr->FinalHardBlock = 1;
                pr->Counter = (ULONGLONG)InterlockedIncrement64(&g_AppexHyperPingCounter);
                bytesReturned = sizeof(*pr);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_VERSION:
            if (outputLength < sizeof(APPEXHYPER_OFFICIAL_VERSION_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_OFFICIAL_VERSION_RESULT));
            {
                PAPPEXHYPER_OFFICIAL_VERSION_RESULT vr = (PAPPEXHYPER_OFFICIAL_VERSION_RESULT)systemBuffer;
                vr->Size = (ULONG)sizeof(*vr);
                vr->Version = APPEXHYPER_OFFICIAL_CLEAN_VERSION;
                vr->Magic = APPEXHYPER_OFFICIAL_CLEAN_MAGIC;
                vr->Major = 1;
                vr->Minor = 0;
                vr->Patch = 0;
                vr->RuntimeAllowed = 0;
                vr->FinalHardBlock = 1;
                bytesReturned = sizeof(*vr);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_STATUS:
            if (outputLength < sizeof(APPEXHYPER_OFFICIAL_STATUS_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_OFFICIAL_STATUS_RESULT));
            {
                PAPPEXHYPER_OFFICIAL_STATUS_RESULT sr = (PAPPEXHYPER_OFFICIAL_STATUS_RESULT)systemBuffer;
                sr->Size = (ULONG)sizeof(*sr);
                sr->Version = APPEXHYPER_OFFICIAL_CLEAN_VERSION;
                sr->Magic = APPEXHYPER_OFFICIAL_CLEAN_MAGIC;
                sr->DriverLoaded = 1;
                sr->DeviceReady = 1;
                sr->RuntimeAllowed = 0;
                sr->FinalHardBlock = 1;
                sr->VmxAvailableReported = 0;
                sr->VmxEnabled = 0;
                sr->VmcsAllocated = 0;
                sr->HyperPlatformLinked = 0;
                bytesReturned = sizeof(*sr);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_SAFETY_FLAGS:
            if (outputLength < sizeof(APPEXHYPER_OFFICIAL_SAFETY_FLAGS_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_OFFICIAL_SAFETY_FLAGS_RESULT));
            {
                PAPPEXHYPER_OFFICIAL_SAFETY_FLAGS_RESULT sf = (PAPPEXHYPER_OFFICIAL_SAFETY_FLAGS_RESULT)systemBuffer;
                sf->Size = (ULONG)sizeof(*sf);
                sf->Version = APPEXHYPER_OFFICIAL_CLEAN_VERSION;
                sf->Magic = APPEXHYPER_OFFICIAL_CLEAN_MAGIC;
                sf->RuntimeAllowed = 0;
                sf->FinalHardBlock = 1;
                sf->LegacyDriverCompiled = 0;
                sf->LegacyDriverLoaded = 0;
                sf->HyperPlatformLinked = 0;
                sf->VmxCodePresent = 0;
                sf->VmcsCodePresent = 0;
                sf->AndroidBootAllowed = 0;
                sf->Reserved = 0;
                bytesReturned = sizeof(*sf);
                status = STATUS_SUCCESS;
            }
            break;

        case IOCTL_APPEXHYPER_OFFICIAL_GET_BUILD_INFO:
            if (outputLength < sizeof(APPEXHYPER_OFFICIAL_BUILD_INFO_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            RtlZeroMemory(systemBuffer, sizeof(APPEXHYPER_OFFICIAL_BUILD_INFO_RESULT));
            {
                PAPPEXHYPER_OFFICIAL_BUILD_INFO_RESULT bi2 = (PAPPEXHYPER_OFFICIAL_BUILD_INFO_RESULT)systemBuffer;
                bi2->Size = (ULONG)sizeof(*bi2);
                bi2->Version = APPEXHYPER_OFFICIAL_CLEAN_VERSION;
                bi2->Magic = APPEXHYPER_OFFICIAL_CLEAN_MAGIC;
                bi2->RuntimeAllowed = 0;
                bi2->FinalHardBlock = 1;
                RtlStringCbCopyA(bi2->DriverName, sizeof(bi2->DriverName), "APPEXHyper");
                RtlStringCbCopyA(bi2->PhaseName, sizeof(bi2->PhaseName), "BOOTFAST-CORE-CLEAN-INTEGRATION-EXTENDED1");
                RtlStringCbCopyA(bi2->BuildId, sizeof(bi2->BuildId), __DATE__);
                RtlStringCbCatA(bi2->BuildId, sizeof(bi2->BuildId), " ");
                RtlStringCbCatA(bi2->BuildId, sizeof(bi2->BuildId), __TIME__);
                RtlStringCbCopyA(bi2->SourceMode, sizeof(bi2->SourceMode), "OFFICIAL_CLEAN_CORE");
                RtlStringCbCopyA(bi2->SafetyMode, sizeof(bi2->SafetyMode), "NO_VMX_NO_RUNTIME_FINAL_HARDBLOCK");
                bytesReturned = sizeof(*bi2);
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
