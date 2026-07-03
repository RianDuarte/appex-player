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

#define APPEX_REF_HOST_STACK_SIZE       (PAGE_SIZE * 4)
#define APPEX_REF_MSR_BITMAP_SIZE      PAGE_SIZE
#define APPEX_REF_VMXON_REGION_SIZE    PAGE_SIZE
#define APPEX_REF_VMCS_REGION_SIZE     PAGE_SIZE

typedef struct _APPEX_REF_PER_CPU_PLAN {
    ULONG   ProcessorNumber;
    UINT64  SystemCr3;
    UINT64  HostStackVa;
    UINT64  HostStackPa;
    UINT64  VmxonRegionVa;
    UINT64  VmxonRegionPa;
    UINT64  VmcsRegionVa;
    UINT64  VmcsRegionPa;
    UINT64  MsrBitmapVa;
    UINT64  MsrBitmapPa;
    UINT64  EptPml4Pa;
    UINT64  VmcsRevisionId;
    UINT32  VmxBasicMsr;
    BOOLEAN VmxonRegionAllocated;
    BOOLEAN VmcsRegionAllocated;
    BOOLEAN HostStackAllocated;
    BOOLEAN MsrBitmapAllocated;
} APPEX_REF_PER_CPU_PLAN;
typedef APPEX_REF_PER_CPU_PLAN *PAPPEX_REF_PER_CPU_PLAN;

NTSTATUS
NTAPI
AppexRefCpuStatePlan(
    _In_ ULONG ProcessorNumber,
    _Out_ PAPPEX_REF_PER_CPU_PLAN Plan
);

BOOLEAN
NTAPI
AppexRefValidatePerCpuState(
    _In_ PAPPEX_REF_PER_CPU_PLAN Plan
);

BOOLEAN
NTAPI
AppexRefValidateSystemCr3(
    _In_ UINT64 SystemCr3
);

BOOLEAN
NTAPI
AppexRefValidateHostStack(
    _In_ UINT64 HostStackVa,
    _In_ UINT64 HostStackPa
);

BOOLEAN
NTAPI
AppexRefValidateMsrBitmap(
    _In_ UINT64 MsrBitmapVa,
    _In_ UINT64 MsrBitmapPa
);

#ifdef __cplusplus
}
#endif
