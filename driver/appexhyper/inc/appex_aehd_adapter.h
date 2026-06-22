#pragma once

#include "appex_device.h"

// APPEX AEHD Adapter
//
// This module provides APPEX-native structs inspired by the KVM/AEHD model for
// VM lifecycle, vCPU state, and memory slot management. These are NOT direct
// copies — they are simplified, APPEX-specific representations.
//
// Reference: https://github.com/google/android-emulator-hypervisor-driver
// Commit: 84d47bedf13301d7ed73a8e46ca2576a96f3c64e
// License: GPL v2
//
// Adapted concepts:
//   - struct kvm          -> APPEX_AEHD_VM_MODEL (VM lifecycle state)
//   - struct kvm_vcpu     -> APPEX_AEHD_VCPU_MODEL (vCPU lifecycle state)
//   - struct kvm_memory_slot -> APPEX_AEHD_MEM_SLOT_MODEL (memory slot model)
//   - kvm_run             -> APPEX_AEHD_RUN_MODEL (shared run state)
//   - kvm_x86_ops         -> dispatch via AppexVmcsQueryPlanNoLaunch (VMX ops abstraction)

#define APPEX_AEHD_REF_COMMIT "84d47bedf13301d7ed73a8e46ca2576a96f3c64e"
#define APPEX_AEHD_REF_DATE   "2025-11-12"
#define APPEX_AEHD_LICENSE    "GPL-2.0"

// AEHD/KVM constants (defined by the architecture, not copyrightable)
#define APPEX_AEHD_MAX_VCPUS        288
#define APPEX_AEHD_SOFT_MAX_VCPUS   240
#define APPEX_AEHD_MAX_VCPU_ID      1023
#define APPEX_AEHD_USER_MEM_SLOTS   509
#define APPEX_AEHD_PRIVATE_MEM_SLOTS 3
#define APPEX_AEHD_MEM_SLOTS_NUM    512
#define APPEX_AEHD_MEM_SLOT_GRANULARITY 0x200000  // 2MB per slot alignment

// APPEX-native adapted VM model
typedef struct _APPEX_AEHD_VM_MODEL {
    UINT64 VmId;
    UINT64 VcpuCount;
    UINT64 CreatedVcpus;
    UINT64 OnlineVcpus;
    UINT64 MemorySlotCount;
    UINT64 MaxMemorySlots;
    UINT64 MaxVcpus;
    UINT64 MemSlotGranularity;
} APPEX_AEHD_VM_MODEL;

// APPEX-native adapted vCPU model
typedef struct _APPEX_AEHD_VCPU_MODEL {
    UINT64 VcpuId;
    UINT64 CpuIndex;
    UINT64 VmxOn;
    UINT64 Launched;
    UINT64 HostStackPresent;
    UINT64 GuestCodePresent;
} APPEX_AEHD_VCPU_MODEL;

// APPEX-native adapted memory slot model
typedef struct _APPEX_AEHD_MEM_SLOT_MODEL {
    UINT64 SlotId;
    UINT64 BaseGfn;
    UINT64 Npages;
    UINT64 UserspaceAddr;
    UINT64 Flags;
} APPEX_AEHD_MEM_SLOT_MODEL;

// APPEX-native adapted run model (mirrors kvm_run exit_reason concept)
typedef struct _APPEX_AEHD_RUN_MODEL {
    UINT64 ExitReason;
    UINT64 ExitQualification;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 InstructionLength;
} APPEX_AEHD_RUN_MODEL;

// Function declaration
NTSTATUS AppexQueryAehdImportModelNoLaunch(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_AEHD_IMPORT_QUERY Query
);
