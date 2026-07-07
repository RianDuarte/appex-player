#pragma once

#include "appex_bootfast_guest_contract.h"

#if defined(_KERNEL_MODE) || defined(_NTDDK_)
#include <ntddk.h>
#else
#include <stdint.h>
#ifndef _Out_
#define _Out_
#endif
#ifndef _In_
#define _In_
#endif
#ifndef _Inout_
#define _Inout_
#endif
#ifndef _Out_writes_
#define _Out_writes_(n)
#endif
#ifndef _In_reads_
#define _In_reads_(n)
#endif
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_BOOTFAST_3B2_PLAN_VERSION 1

#define APPEX_BOOTFAST_3B2_GDT_ENTRIES 4
#define APPEX_BOOTFAST_3B2_GDT_SIZE (APPEX_BOOTFAST_3B2_GDT_ENTRIES * 8)
#define APPEX_BOOTFAST_3B2_TSS_SIZE 104
#define APPEX_BOOTFAST_3B2_MIN_CONTROL_ALLOWED 0U

#define APPEX_BOOTFAST_3B2_BLOCK_NONE             0U
#define APPEX_BOOTFAST_3B2_BLOCK_UNRESTRICTED_REQ  1U
#define APPEX_BOOTFAST_3B2_BLOCK_EPT_REQUIRED      2U
#define APPEX_BOOTFAST_3B2_BLOCK_CONTROL_INVALID   3U
#define APPEX_BOOTFAST_3B2_BLOCK_GDT_INVALID       4U
#define APPEX_BOOTFAST_3B2_BLOCK_TSS_INVALID       5U
#define APPEX_BOOTFAST_3B2_BLOCK_GUEST_INVALID     6U
#define APPEX_BOOTFAST_3B2_BLOCK_MEMORY_INVALID    7U
#define APPEX_BOOTFAST_3B2_BLOCK_HOST_VA_RIP       8U
#define APPEX_BOOTFAST_3B2_BLOCK_HOST_VA_RSP       9U
#define APPEX_BOOTFAST_3B2_BLOCK_HOST_STATE_REUSE  10U
#define APPEX_BOOTFAST_3B2_BLOCK_ZERO_RIP_RSP      11U
#define APPEX_BOOTFAST_3B2_BLOCK_NO_HLT_STUB       12U

typedef struct _APPEX_BOOTFAST_3B2_GDT_PLAN {
    UINT64 GuestGdtGpa;
    UINT16 GuestGdtLimit;

    UINT16 NullSelector;
    UINT16 CodeSelector;
    UINT16 DataSelector;
    UINT16 TssSelector;

    UINT64 CodeDescriptor;
    UINT64 DataDescriptor;
    UINT64 TssDescriptorLow;
    UINT64 TssDescriptorHigh;

    UINT32 HasNullDescriptor;
    UINT32 HasCodeDescriptor;
    UINT32 HasDataDescriptor;
    UINT32 HasTssDescriptor;
    UINT32 Valid;
} APPEX_BOOTFAST_3B2_GDT_PLAN;

typedef struct _APPEX_BOOTFAST_3B2_TSS_PLAN {
    UINT64 GuestTssGpa;
    UINT32 GuestTssSize;
    UINT32 Valid;
} APPEX_BOOTFAST_3B2_TSS_PLAN;

typedef struct _APPEX_BOOTFAST_3B2_CONTROL_PLAN {
    UINT32 PinBased;
    UINT32 PrimaryProcBased;
    UINT32 SecondaryProcBased;
    UINT32 ExitControls;
    UINT32 EntryControls;

    UINT32 UsesTrueControls;
    UINT32 ControlsAdjustedByAllowedMasks;
    UINT32 UnrestrictedGuestRequired;
    UINT32 EptRequired;

    UINT32 Valid;
    UINT32 BlockedReason;
} APPEX_BOOTFAST_3B2_CONTROL_PLAN;

typedef struct _APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN {
    UINT32 Version;
    UINT32 Size;

    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT Memory;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT Guest;
    APPEX_BOOTFAST_3B2_GDT_PLAN Gdt;
    APPEX_BOOTFAST_3B2_TSS_PLAN Tss;
    APPEX_BOOTFAST_3B2_CONTROL_PLAN Controls;

    UINT32 HostStateRequired;
    UINT32 GuestStateRequired;
    UINT32 ControlStateRequired;
    UINT32 ExitHandlerRequired;

    UINT32 HostVaRipRspBlocked;
    UINT32 HostStateReuseBlocked;
    UINT32 VmresumeForbidden;
    UINT32 LoopForbidden;
    UINT32 FourHltForbidden;

    UINT32 SafeFor3B2Vmlaunch;
    UINT32 BlockedReason;
} APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN;

NTSTATUS
AppexBootfast3b2BuildGdtPlanOffline(
    _Out_ APPEX_BOOTFAST_3B2_GDT_PLAN* Gdt,
    _In_ UINT64 GuestGdtGpa,
    _In_ UINT64 GuestTssGpa
);

NTSTATUS
AppexBootfast3b2BuildTssPlanOffline(
    _Out_ APPEX_BOOTFAST_3B2_TSS_PLAN* Tss,
    _In_ UINT64 GuestTssGpa
);

NTSTATUS
AppexBootfast3b2BuildControlPlanOffline(
    _Out_ APPEX_BOOTFAST_3B2_CONTROL_PLAN* Controls,
    _In_ UINT32 PinAllowed0,
    _In_ UINT32 PinAllowed1,
    _In_ UINT32 ProcAllowed0,
    _In_ UINT32 ProcAllowed1,
    _In_ UINT32 ExitAllowed0,
    _In_ UINT32 ExitAllowed1,
    _In_ UINT32 EntryAllowed0,
    _In_ UINT32 EntryAllowed1
);

BOOLEAN
AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Memory,
    _In_ const APPEX_BOOTFAST_GUEST_STATE_CONTRACT* Guest,
    _In_ const APPEX_BOOTFAST_3B2_GDT_PLAN* Gdt,
    _In_ const APPEX_BOOTFAST_3B2_TSS_PLAN* Tss
);

NTSTATUS
AppexBootfast3b2BuildVmcsFieldPlanOffline(
    _Out_ APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN* Plan,
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Memory,
    _In_ const APPEX_BOOTFAST_GUEST_STATE_CONTRACT* Guest,
    _In_ const APPEX_BOOTFAST_3B2_GDT_PLAN* Gdt,
    _In_ const APPEX_BOOTFAST_3B2_TSS_PLAN* Tss,
    _In_ const APPEX_BOOTFAST_3B2_CONTROL_PLAN* Controls
);

BOOLEAN
AppexBootfast3b2IsSafeForVmlaunchOffline(
    _In_ const APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN* Plan
);

#ifdef __cplusplus
}
#endif
