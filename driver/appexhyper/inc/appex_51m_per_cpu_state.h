#pragma once

#include <ntddk.h>
#include "appex_device.h"

//
// Fase 5.1M — Per-CPU VMX State + System CR3 Strategy Audit
//

#define APPEX_VMX_CPU_STATE_TAG 'M15A'

typedef struct _APPEX_VMX_CPU_STATE {
    ULONG   CpuIndex;
    ULONG   ProcessorNumber;
    BOOLEAN Initialized;
    BOOLEAN VmxSupported;
    // VMXON region (5.1M-FIX2)
    UINT64  VmxonRegionRawVa;
    UINT64  VmxonRegionAlignedVa;
    UINT64  VmxonRegionPa;
    UINT64  VmxonRegionSize;
    UINT64  VmxonRegionAligned;
    UINT64  VmxonRegionAllocated;
    UINT64  VmxonRevisionIdWritten;
    UINT64  VmxonRegionFreed;
    // VMCS region (5.1M-FIX2)
    UINT64  VmcsRegionRawVa;
    UINT64  VmcsRegionAlignedVa;
    UINT64  VmcsRegionPa;
    UINT64  VmcsRegionSize;
    UINT64  VmcsRegionAligned;
    UINT64  VmcsRegionAllocated;
    UINT64  VmcsRevisionIdWritten;
    UINT64  VmcsRegionFreed;
    // Revision ID
    UINT64  VmxRevisionId;
    UINT64  VmxRegionAuditPassed;
    // VMX instructions executed (must be 0 in audit)
    UINT64  VmxonInstructionExecuted;
    UINT64  VmptrldInstructionExecuted;
    UINT64  VmclearInstructionExecuted;
    // Host stack per-CPU (5.1M-FIX3)
    UINT64  HostStackRawVa;
    UINT64  HostStackAlignedVa;
    UINT64  HostStackPa;
    UINT64  HostStackSize;
    UINT64  HostStackTop;
    UINT64  HostStackAllocated;
    UINT64  HostStackAligned;
    UINT64  HostStackCanaryLow;
    UINT64  HostStackCanaryHigh;
    UINT64  HostStackCanaryLowOk;
    UINT64  HostStackCanaryHighOk;
    UINT64  HostStackFreed;
    UINT64  HostStackAuditPassed;
    // MSR bitmap per-CPU (5.1M-FIX3)
    UINT64  MsrBitmapRawVa;
    UINT64  MsrBitmapAlignedVa;
    UINT64  MsrBitmapPa;
    UINT64  MsrBitmapSize;
    UINT64  MsrBitmapAllocated;
    UINT64  MsrBitmapAligned;
    UINT64  MsrBitmapInitialized;
    UINT64  MsrBitmapFreed;
    UINT64  MsrBitmapAuditPassed;
    // EPT pointer per-CPU (5.1M-FIX3, audit-only placeholder)
    UINT64  EptPml4RawVa;
    UINT64  EptPml4AlignedVa;
    UINT64  EptPml4Pa;
    UINT64  EptPml4Allocated;
    UINT64  EptPml4Aligned;
    UINT64  EptPml4Freed;
    UINT64  EptPointerAuditPassed;
    UINT64  EptOwnershipPlanned;
    UINT64  EptPerCpuPlanned;
    UINT64  EptBuilderRewriteRequired;
    // Legacy / common
    UINT64  HostCr3;
    UINT64  HostCr3Source;
    UINT64  HostCr3Valid;
    UINT64  CleanupState;
    UINT64  InUse;
} APPEX_VMX_CPU_STATE;
typedef APPEX_VMX_CPU_STATE *PAPPEX_VMX_CPU_STATE;

// Accessor functions (5.1M-FIX4)
PAPPEX_VMX_CPU_STATE AppexGetCpuStateByIndex(ULONG CpuIndex);
PAPPEX_VMX_CPU_STATE AppexGetCurrentCpuState(void);
ULONG AppexGetCpuStateCount(void);
BOOLEAN AppexIsCpuStateInitialized(void);

NTSTATUS AppexGetPerCpuVmxonRegion(ULONG CpuIndex, PUINT64 AlignedVa, PUINT64 Pa);
NTSTATUS AppexGetPerCpuVmcsRegion(ULONG CpuIndex, PUINT64 AlignedVa, PUINT64 Pa);
NTSTATUS AppexGetPerCpuHostStack(ULONG CpuIndex, PUINT64 AlignedVa, PUINT64 Top, PUINT64 Size);
NTSTATUS AppexGetPerCpuMsrBitmap(ULONG CpuIndex, PUINT64 AlignedVa, PUINT64 Pa);
NTSTATUS AppexGetPerCpuEptPml4(ULONG CpuIndex, PUINT64 AlignedVa, PUINT64 Pa);

// Audit functions
NTSTATUS Appex51mPerCpuVmxStateAudit(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT Result);

// Global per-CPU table (for audit internal use)
extern PAPPEX_VMX_CPU_STATE g_AppexVmxCpuStates;
extern ULONG g_AppexVmxCpuCount;
extern BOOLEAN g_AppexVmxCpuStateInitialized;
