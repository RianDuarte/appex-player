#pragma once

#include <ntddk.h>
#include "appexhyper.h"

// Forward declarations from appex_51v_entry0.c lifecycle functions
VOID
AppexVcpuContextInitCpu0(
    PAPPEX_VCPU_CONTEXT Context
);

VOID
AppexVcpuContextInitResource(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_VCPU_RESOURCE Resource,
    PVOID RawVa,
    PVOID Va,
    UINT64 Pa,
    UINT64 Size,
    UINT64 Alignment
);

BOOLEAN
AppexVcpuContextAllocateLowPage(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_VCPU_RESOURCE Resource,
    PVOID *Va
);

BOOLEAN
AppexVcpuContextAllocateAlignedRegion(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_VCPU_RESOURCE Resource,
    ULONG Tag,
    UINT64 Size,
    UINT64 Alignment,
    PVOID *RawVa,
    PVOID *AlignedVa
);

BOOLEAN
AppexVcpuContextAllocatePoolResource(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_VCPU_RESOURCE Resource,
    ULONG Tag,
    UINT64 Size,
    UINT64 Alignment,
    PVOID *Va
);

BOOLEAN
AppexVcpuContextAllocateResources(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    PVOID *VmxonRaw,
    PVOID *VmcsRaw,
    PVOID *GuestCode,
    PVOID *GuestStack,
    PVOID *GuestGdt,
    PVOID *GuestIdt,
    PVOID *GuestTss,
    PVOID *GuestPaging,
    PVOID *HostExitStack,
    PAPPEX_VMLAUNCH_RESTORE_CONTEXT *RestoreContext
);

BOOLEAN
AppexVcpuContextPrepareGuest(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Result,
    UINT32 Cpu,
    PVOID GuestCode,
    PVOID GuestStack,
    PVOID GuestGdt,
    PVOID GuestIdt,
    PVOID GuestTss,
    PVOID GuestPaging,
    PVOID HostExitStack,
    PVOID HostExitRip
);

BOOLEAN
AppexVcpuContextPrepareVmcs(
    PAPPEX_VCPU_CONTEXT Context
);

VOID
AppexVcpuContextReleaseOne(
    PAPPEX_VCPU_RESOURCE Resource,
    BOOLEAN Contiguous,
    ULONG PoolTag
);

VOID
AppexVcpuContextReleaseResources(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Result
);

VOID
AppexVcpuContextCleanup(
    PAPPEX_VCPU_CONTEXT Context,
    PAPPEX_51V_ENTRY0_RESULT Result
);

BOOLEAN
AppexVcpuContextLeakCheck(
    PAPPEX_VCPU_CONTEXT Context
);

PVOID
Appex51vAllocLowPage(
    VOID
);

BOOLEAN
Appex51vIsLowAlignedPa(
    UINT64 Pa
);

// 5.2B-5.2F shared memory lifecycle functions
BOOLEAN
Appex52b52fAllocateSharedMemory(
    PAPPEX_VCPU_CONTEXT Context
);

VOID
Appex52b52fFreeSharedMemory(
    PAPPEX_VCPU_CONTEXT Context
);

BOOLEAN
Appex52b52fPatchGuestStubForMagicWrite(
    PVOID GuestCode,
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT32 *PatchSize
);

BOOLEAN
Appex52b52fAuditGuestStubEncoding(
    UINT32 *PatchSize,
    BOOLEAN *KeepsCliBeforeHlt,
    BOOLEAN *UsesPhysicalAddress,
    BOOLEAN *UsesValid32BitEncoding
);

BOOLEAN
Appex52b52fValidateSharedMemory(
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT64 *ObservedMagic,
    UINT64 *ObservedVersion,
    UINT64 *ObservedSequence,
    UINT64 *ObservedGuestState
);

// 5.2D-SHM2: Stub variation patch with multi-field write
BOOLEAN
Appex52dPatchGuestStubForShm2(
    PVOID GuestCode,
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT32 *PatchSize
);

BOOLEAN
Appex52dValidateSharedMemory2(
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT64 *ObservedMagic,
    UINT64 *ObservedVersion,
    UINT64 *ObservedSequence,
    UINT64 *ObservedGuestState,
    UINT64 *ObservedPatternA,
    UINT64 *ObservedPatternB,
    UINT64 *ObservedPatternC,
    UINT64 *ObservedChecksum,
    UINT64 *ObservedStubPhase,
    UINT64 *ObservedStubCompleted
);

// 5.2E-SHM3
BOOLEAN
Appex52ePatchGuestStubForShm3(
    PVOID GuestCode,
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT32 *PatchSize
);

BOOLEAN
Appex52eValidateSharedMemory3(
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT64 *Magic, UINT64 *Version, UINT64 *GuestState,
    UINT64 *SeqStart, UINT64 *SeqStep1, UINT64 *SeqStep2, UINT64 *SeqFinal,
    UINT64 *V0, UINT64 *V1, UINT64 *V2, UINT64 *V3,
    UINT64 *Checksum, UINT64 *SeqStarted, UINT64 *SeqCompleted,
    UINT64 *StubPhase, UINT64 *StubCompleted
);

// 5.3-PACK2: Two-HLT stub for first VMRESUME runtime
BOOLEAN
Appex53pack2PatchGuestStubForTwoHlt(
    PVOID GuestCode,
    PAPPEX_GUEST_SHARED_PAGE SharedPage,
    UINT32 *PatchSize
);
