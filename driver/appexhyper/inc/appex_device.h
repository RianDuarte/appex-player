#pragma once

#include <ntddk.h>
#include "appexhyper.h"
#include "appex_vcpu.h"

#define APPEX_MAX_PROCESSORS 64

typedef struct _APPEX_VMX_PROC_STATE {
    BOOLEAN VmxOn;
    ULONG   ProcessorNumber;
    NTSTATUS LastError;
    PVOID   Allocation;
    PVOID   VmxonRegion;
    UINT64  VmxonRegionPa;
    ULONG   CleanupFailed;
    BOOLEAN VmcsLoaded;
    PVOID   VmcsAllocation;
    PVOID   VmcsRegion;
    UINT64  VmcsRegionPa;
    PVOID   HostStackAllocation;
    PVOID   GuestCodeAllocation;
    PVOID   GuestStackAllocation;
    UINT32  GuestCodeSource;
    UINT32  GuestCodeSize;
    PVOID   PreviousGuestPoolCodeAllocation;
    UINT64  PreviousGuestPoolCodePa;
    PAPPEX_VMLAUNCH_RESULT VmlaunchResult;
    BOOLEAN Stage0Executed;
    BOOLEAN ArmedSafeExit;
    BOOLEAN SafeExitSeen;
    BOOLEAN SafeLaunched;
    UINT64  SafeExitReason;
    UINT64  SafeExitQualification;
    UINT64  SafeGuestRip;
    UINT64  SafeGuestRsp;
    UINT64  SafeGuestRflags;
    UINT64  SafeInstructionLen;
    UINT64  SafeVmxoffStatus;
} APPEX_VMX_PROC_STATE;

typedef struct _APPEX_DEVICE_EXTENSION {
    PDEVICE_OBJECT          DeviceObject;
    UNICODE_STRING          SymbolicLink;
    APPEX_CPU_CAPABILITIES CpuCaps;
    APPEX_DRIVER_VERSION   DriverVersion;
    LONG                    OpenCount;
    KSPIN_LOCK              VmxLock;
    APPEX_VMX_PROC_STATE    VmxState[APPEX_MAX_PROCESSORS];
    APPEX_VMX_CORE          VmxCore;
} APPEX_DEVICE_EXTENSION;
typedef APPEX_DEVICE_EXTENSION *PAPPEX_DEVICE_EXTENSION;
