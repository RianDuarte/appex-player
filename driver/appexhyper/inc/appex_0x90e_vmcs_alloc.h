#pragma once
#include <ntddk.h>

NTSTATUS
HandleAppexHyperVmcsAllocLoadOnce(
    PDEVICE_OBJECT DeviceObject,
    PIRP Irp,
    PIO_STACK_LOCATION IrpSp,
    ULONG IoControlCode,
    ULONG InputLength,
    ULONG OutputLength,
    PULONG BytesReturned
);
