#pragma once
#include <ntddk.h>

NTSTATUS
HandleAppexHyperVmxonOffEnabledOnce(
    PDEVICE_OBJECT DeviceObject,
    PIRP Irp,
    PIO_STACK_LOCATION IrpSp,
    ULONG IoControlCode,
    ULONG InputLength,
    ULONG OutputLength,
    PULONG BytesReturned
);
