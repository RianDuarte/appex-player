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
    // Legacy
    UINT64  HostStackVa;
    UINT64  HostStackSize;
    UINT64  HostStackTop;
    UINT64  HostStackAllocated;
    UINT64  HostCr3;
    UINT64  HostCr3Source;
    UINT64  HostCr3Valid;
    UINT64  EptPml4Va;
    UINT64  EptPml4Pa;
    UINT64  EptAssigned;
    UINT64  MsrBitmapVa;
    UINT64  MsrBitmapPa;
    UINT64  MsrBitmapAssigned;
    UINT64  CleanupState;
    UINT64  InUse;
} APPEX_VMX_CPU_STATE;
typedef APPEX_VMX_CPU_STATE *PAPPEX_VMX_CPU_STATE;

// Audit functions
NTSTATUS Appex51mPerCpuVmxStateAudit(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT Result);

// Global per-CPU table (for audit internal use)
extern PAPPEX_VMX_CPU_STATE g_AppexVmxCpuStates;
extern ULONG g_AppexVmxCpuCount;
extern BOOLEAN g_AppexVmxCpuStateInitialized;
