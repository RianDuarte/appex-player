#pragma once
#include <ntddk.h>

// BOOTFAST-CORE-DISPATCH-SPLIT1: Thin IOCTL dispatch.
// AppexDeviceControl in driver.c is now a thin wrapper that calls this function.
// Each IOCTL handler is a separate small function in appex_ioctl_dispatch.c
// to avoid _chkstk stack probe failures from large inline switch blocks.

NTSTATUS AppexDispatchIoctl(
    PDEVICE_OBJECT DeviceObject,
    PIRP Irp,
    PIO_STACK_LOCATION IrpSp,
    ULONG ioctlCode,
    ULONG inputLength,
    ULONG outputLength,
    ULONG* bytesReturned
);
