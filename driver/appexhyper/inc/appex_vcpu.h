#pragma once

#include <ntddk.h>
#include "appexhyper.h"

#define APPEX_VCPU_MAXIMUM APPEX_MAX_VCPU_SNAPSHOTS

typedef struct _APPEX_VCPU {
    ULONG CpuIndex;
    BOOLEAN VmxOn;
    BOOLEAN VmcsLoaded;
    BOOLEAN Launched;
    BOOLEAN Reserved0;
    PVOID VmxonRegionVa;
    PHYSICAL_ADDRESS VmxonRegionPa;
    PVOID VmcsRegionVa;
    PHYSICAL_ADDRESS VmcsRegionPa;
    PVOID HostStackVa;
    SIZE_T HostStackSize;
    UINT64 HostRsp;
    UINT64 HostRip;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 LastExitReason;
    UINT64 LastVmInstructionError;
} APPEX_VCPU;
typedef APPEX_VCPU *PAPPEX_VCPU;

typedef struct _APPEX_VMX_CORE {
    BOOLEAN Initialized;
    ULONG CpuCount;
    SIZE_T VcpuStructSize;
    APPEX_VCPU Vcpus[APPEX_VCPU_MAXIMUM];
} APPEX_VMX_CORE;
typedef APPEX_VMX_CORE *PAPPEX_VMX_CORE;

VOID AppexVcpuInitialize(PAPPEX_VCPU Vcpu, ULONG CpuIndex);
NTSTATUS AppexVcpuAllocateRegions(PAPPEX_VCPU Vcpu);
VOID AppexVcpuFreeRegions(PAPPEX_VCPU Vcpu);
VOID AppexVcpuReset(PAPPEX_VCPU Vcpu);
NTSTATUS AppexVcpuQueryState(PAPPEX_VMX_CORE Core,
                             PAPPEX_VCPU_QUERY_STATE Query);
VOID AppexVmxCoreInitialize(PAPPEX_VMX_CORE Core);
VOID AppexVmxCoreShutdown(PAPPEX_VMX_CORE Core);
