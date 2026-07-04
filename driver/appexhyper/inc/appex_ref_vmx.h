/*
 * APPEXHyper OSS RefCore
 * Portions adapted from:
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 */
#pragma once

#include <ntddk.h>

#ifdef __cplusplus
extern "C" {
#endif

//
// CR0/CR4 fixed bits — adapted from hvpp ia32/msr/vmx.h (MIT)
//
// IA32_VMX_CR0_FIXED0 = 0x486
// IA32_VMX_CR0_FIXED1 = 0x487
// IA32_VMX_CR4_FIXED0 = 0x488
// IA32_VMX_CR4_FIXED1 = 0x489
//

#define IA32_VMX_BASIC       0x480
#define IA32_VMX_CR0_FIXED0  0x486
#define IA32_VMX_CR0_FIXED1  0x487
#define IA32_VMX_CR4_FIXED0  0x488
#define IA32_VMX_CR4_FIXED1  0x489

typedef struct _APPEX_REF_CR0_FIXED {
    UINT64 MustBe1;
    UINT64 MustBe0;
} APPEX_REF_CR0_FIXED;
typedef APPEX_REF_CR0_FIXED *PAPPEX_REF_CR0_FIXED;

typedef struct _APPEX_REF_CR4_FIXED {
    UINT64 MustBe1;
    UINT64 MustBe0;
} APPEX_REF_CR4_FIXED;
typedef APPEX_REF_CR4_FIXED *PAPPEX_REF_CR4_FIXED;

//
// Adjust CR0/CR4 per VMX fixed-bit requirements.
// Pattern from hvpp: desired.flags |= fixed0; desired.flags &= fixed1;
//
UINT64
NTAPI
AppexRefAdjustCr0(
    _In_ UINT64 DesiredCr0
);

UINT64
NTAPI
AppexRefAdjustCr4(
    _In_ UINT64 DesiredCr4
);

//
// Validate that current CR0/CR4 satisfy VMX fixed bits.
//
BOOLEAN
NTAPI
AppexRefValidateCr0(
    _In_ UINT64 CurrentCr0
);

BOOLEAN
NTAPI
AppexRefValidateCr4(
    _In_ UINT64 CurrentCr4
);

//
// Read fixed bits from MSRs and store for audit.
//
VOID
NTAPI
AppexRefReadCrFixedBits(
    _Out_ PAPPEX_REF_CR0_FIXED Cr0,
    _Out_ PAPPEX_REF_CR4_FIXED Cr4
);

//
// VMXON region helpers
//
#define APPEX_REF_VMXON_REGION_TAG     'RXVX'
#define APPEX_REF_VMXON_ALLOC_SIZE     (PAGE_SIZE * 2)
#define APPEX_REF_VMXON_CANARY         0x4E4F4D58564D58ULL

typedef struct _APPEX_REF_VMXON_REGION {
    PVOID   RawAllocation;
    PVOID   AlignedRegion;
    UINT64  PhysicalAddress;
    UINT32  RevisionId;
    UINT64  Canary;
    BOOLEAN Initialized;
    BOOLEAN Freed;
} APPEX_REF_VMXON_REGION;
typedef APPEX_REF_VMXON_REGION *PAPPEX_REF_VMXON_REGION;

NTSTATUS
NTAPI
AppexRefAllocateVmxonRegion(
    _Out_ PAPPEX_REF_VMXON_REGION Region
);

VOID
NTAPI
AppexRefFreeVmxonRegion(
    _Inout_ PAPPEX_REF_VMXON_REGION Region
);

BOOLEAN
NTAPI
AppexRefPrepareVmxonRegion(
    _Inout_ PAPPEX_REF_VMXON_REGION Region
);

BOOLEAN
NTAPI
AppexRefValidateVmxonRegion(
    _In_ PAPPEX_REF_VMXON_REGION Region
);

//
// 5.1OSS-REFCORE2-FIX7: VMXON/VMXOFF wrappers
//
UINT8
NTAPI
AppexRefVmxon(
    _In_ UINT64 VmxonRegionPa,
    _Out_opt_ UINT64* InstructionError
);

UINT8
NTAPI
AppexRefVmxoff(
    _Out_opt_ UINT64* InstructionError
);

//
// 5.1OSS-REFCORE2-FIX2: Per-CPU VMX Lifecycle Plan
//
typedef struct _APPEX_REF_VMX_CPU_LIFECYCLE {
    UINT32 CpuIndex;
    UINT64 VmxonRegionRawVa;
    UINT64 VmxonRegionAlignedVa;
    UINT64 VmxonRegionPa;
    UINT64 VmxonRevisionId;
    UINT64 Cr4Before;
    UINT64 Cr4WithVmxe;
    UINT64 Cr4After;
    UINT8  VmxonActive;
    UINT8  VmxoffRequired;
    UINT8  CleanupRequired;
    UINT8  SameCpuRequired;
} APPEX_REF_VMX_CPU_LIFECYCLE;

typedef APPEX_REF_VMX_CPU_LIFECYCLE *PAPPEX_REF_VMX_CPU_LIFECYCLE;

BOOLEAN
NTAPI
AppexRefPlanPerCpuVmxLifecycle(
    _In_ UINT32 CpuIndex,
    _Out_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
);

BOOLEAN
NTAPI
AppexRefValidatePerCpuVmxLifecycle(
    _In_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
);

BOOLEAN
NTAPI
AppexRefValidateSameCpuRequirement(
    _In_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
);

BOOLEAN
NTAPI
AppexRefValidateCr4LifecyclePlan(
    _In_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
);

BOOLEAN
NTAPI
AppexRefValidateVmxonRegionPerCpuPlan(
    _In_ PAPPEX_REF_VMX_CPU_LIFECYCLE Lifecycle
);

//
// 5.1Q-VMCS1: VMCLEAR/VMPTRLD wrappers
//
UINT8
NTAPI
AppexRefVmclear(
    _In_ UINT64 VmcsRegionPa,
    _Out_opt_ UINT64* InstructionError
);

UINT8
NTAPI
AppexRefVmptrld(
    _In_ UINT64 VmcsRegionPa,
    _Out_opt_ UINT64* InstructionError
);

//
// 5.1Q-VMCS2: VMWRITE/VMREAD wrappers
//
UINT8
NTAPI
AppexRefVmwrite(
    _In_ UINT64 Field,
    _In_ UINT64 Value,
    _Out_opt_ UINT64* InstructionError
);

UINT8
NTAPI
AppexRefVmread(
    _In_ UINT64 Field,
    _Out_ UINT64* Value,
    _Out_opt_ UINT64* InstructionError
);

#ifdef __cplusplus
}
#endif
