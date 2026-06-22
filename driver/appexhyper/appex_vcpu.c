#include <ntddk.h>
#include "inc/appex_vcpu.h"

VOID AppexVcpuInitialize(PAPPEX_VCPU Vcpu, ULONG CpuIndex)
{
    if (!Vcpu) {
        return;
    }

    RtlZeroMemory(Vcpu, sizeof(*Vcpu));
    Vcpu->CpuIndex = CpuIndex;
}

NTSTATUS AppexVcpuAllocateRegions(PAPPEX_VCPU Vcpu)
{
    if (!Vcpu) {
        return STATUS_INVALID_PARAMETER;
    }

    return STATUS_SUCCESS;
}

VOID AppexVcpuFreeRegions(PAPPEX_VCPU Vcpu)
{
    if (!Vcpu) {
        return;
    }

    Vcpu->VmxonRegionVa = NULL;
    Vcpu->VmxonRegionPa.QuadPart = 0;
    Vcpu->VmcsRegionVa = NULL;
    Vcpu->VmcsRegionPa.QuadPart = 0;
    Vcpu->HostStackVa = NULL;
    Vcpu->HostStackSize = 0;
    Vcpu->HostRsp = 0;
    Vcpu->HostRip = 0;
    Vcpu->GuestRip = 0;
    Vcpu->GuestRsp = 0;
}

VOID AppexVcpuReset(PAPPEX_VCPU Vcpu)
{
    ULONG cpuIndex;

    if (!Vcpu) {
        return;
    }

    cpuIndex = Vcpu->CpuIndex;
    RtlZeroMemory(Vcpu, sizeof(*Vcpu));
    Vcpu->CpuIndex = cpuIndex;
}

NTSTATUS AppexVcpuQueryState(PAPPEX_VMX_CORE Core,
                             PAPPEX_VCPU_QUERY_STATE Query)
{
    ULONG i;
    ULONG count;

    if (!Core || !Query) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Query, sizeof(*Query));
    Query->DriverStatus = STATUS_SUCCESS;
    Query->CpuCount = Core->CpuCount;
    Query->VcpuStructSize = (UINT32)sizeof(APPEX_VCPU);
    Query->VmxCoreInitialized = Core->Initialized ? 1U : 0U;

    count = Core->CpuCount;
    if (count > APPEX_MAX_VCPU_SNAPSHOTS) {
        count = APPEX_MAX_VCPU_SNAPSHOTS;
    }
    Query->SnapshotCount = count;

    for (i = 0; i < count; ++i) {
        PAPPEX_VCPU vcpu = &Core->Vcpus[i];
        PAPPEX_VCPU_SNAPSHOT snap = &Query->Snapshots[i];

        snap->CpuIndex = vcpu->CpuIndex;
        snap->VmxOn = vcpu->VmxOn ? 1U : 0U;
        snap->VmcsLoaded = vcpu->VmcsLoaded ? 1U : 0U;
        snap->Launched = vcpu->Launched ? 1U : 0U;
        snap->VmxonRegionVa = (UINT64)vcpu->VmxonRegionVa;
        snap->VmxonRegionPa = (UINT64)vcpu->VmxonRegionPa.QuadPart;
        snap->VmcsRegionVa = (UINT64)vcpu->VmcsRegionVa;
        snap->VmcsRegionPa = (UINT64)vcpu->VmcsRegionPa.QuadPart;
        snap->HostStackVa = (UINT64)vcpu->HostStackVa;
        snap->HostStackSize = (UINT64)vcpu->HostStackSize;
        snap->HostRsp = vcpu->HostRsp;
        snap->HostRip = vcpu->HostRip;
        snap->GuestRip = vcpu->GuestRip;
        snap->GuestRsp = vcpu->GuestRsp;
        snap->LastExitReason = vcpu->LastExitReason;
        snap->LastVmInstructionError = vcpu->LastVmInstructionError;

        if (vcpu->VmxOn) {
            Query->AnyVmxOn = 1;
        }
        if (vcpu->Launched) {
            Query->AnyLaunched = 1;
        }
    }

    return STATUS_SUCCESS;
}

VOID AppexVmxCoreInitialize(PAPPEX_VMX_CORE Core)
{
    ULONG i;
    ULONG cpuCount;

    if (!Core) {
        return;
    }

    RtlZeroMemory(Core, sizeof(*Core));

    cpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    if (cpuCount > APPEX_VCPU_MAXIMUM) {
        cpuCount = APPEX_VCPU_MAXIMUM;
    }
    if (cpuCount == 0) {
        cpuCount = 1;
    }

    Core->CpuCount = cpuCount;
    Core->VcpuStructSize = sizeof(APPEX_VCPU);
    Core->Initialized = TRUE;

    for (i = 0; i < APPEX_VCPU_MAXIMUM; ++i) {
        AppexVcpuInitialize(&Core->Vcpus[i], i);
    }
}

VOID AppexVmxCoreShutdown(PAPPEX_VMX_CORE Core)
{
    ULONG i;

    if (!Core) {
        return;
    }

    for (i = 0; i < APPEX_VCPU_MAXIMUM; ++i) {
        AppexVcpuFreeRegions(&Core->Vcpus[i]);
        AppexVcpuReset(&Core->Vcpus[i]);
    }

    Core->Initialized = FALSE;
    Core->CpuCount = 0;
    Core->VcpuStructSize = sizeof(APPEX_VCPU);
}
