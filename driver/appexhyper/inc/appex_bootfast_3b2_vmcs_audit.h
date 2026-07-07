#pragma once

#include "appex_bootfast_3b2_runtime_result.h"

#if defined(_KERNEL_MODE) || defined(_NTDDK_)
#include <ntddk.h>
#else
#include <stdint.h>
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#ifndef BOOLEAN
typedef uint8_t BOOLEAN;
#endif
typedef void VOID;
#ifndef NTSTATUS
typedef int32_t NTSTATUS;
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_BOOTFAST_3B2_VMCS_AUDIT_VERSION 1

#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_NONE      0U
#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_CR0        1U
#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_CR4        2U
#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_EFER       3U
#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_SEGMENTS   4U
#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_DESCRIPTORS 5U
#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_ACTIVITY   6U
#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_INTERRUPT  7U
#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_CONTROLS   8U
#define APPEX_BOOTFAST_3B2_AUDIT_BLOCK_PAGING     9U

typedef struct _APPEX_BOOTFAST_3B2_VMCS_AUDIT {
    unsigned int Version;
    unsigned int Size;
    unsigned int GuestStateFieldsValid;
    unsigned int HostStateFieldsValid;
    unsigned int ControlFieldsValid;
    unsigned int Cr0FixedBitsOk;
    unsigned int Cr4FixedBitsOk;
    unsigned int SegmentFieldsOk;
    unsigned int DescriptorTablesOk;
    unsigned int ActivityStateOk;
    unsigned int InterruptibilityOk;
    unsigned int EferOk;
    unsigned int PagingOk;
    unsigned int OverallValid;
    unsigned int BlockedReason;
    unsigned long long GuestCr0;
    unsigned long long GuestCr3;
    unsigned long long GuestCr4;
    unsigned long long GuestRip;
    unsigned long long GuestRsp;
    unsigned long long GuestRflags;
    unsigned long long GuestEfer;
    unsigned int GuestCsSelector;
    unsigned long long GuestCsBase;
    unsigned int GuestCsLimit;
    unsigned int GuestCsAccessRights;
    unsigned int GuestDsSelector;
    unsigned long long GuestDsBase;
    unsigned int GuestDsLimit;
    unsigned int GuestDsAccessRights;
    unsigned int GuestEsSelector;
    unsigned long long GuestEsBase;
    unsigned int GuestEsLimit;
    unsigned int GuestEsAccessRights;
    unsigned int GuestSsSelector;
    unsigned long long GuestSsBase;
    unsigned int GuestSsLimit;
    unsigned int GuestSsAccessRights;
    unsigned int GuestTrSelector;
    unsigned long long GuestTrBase;
    unsigned int GuestTrLimit;
    unsigned int GuestTrAccessRights;
    unsigned int GuestLdtrSelector;
    unsigned long long GuestLdtrBase;
    unsigned int GuestLdtrLimit;
    unsigned int GuestLdtrAccessRights;
    unsigned long long GuestGdtrBase;
    unsigned int GuestGdtrLimit;
    unsigned long long GuestIdtrBase;
    unsigned int GuestIdtrLimit;
    unsigned int GuestActivityState;
    unsigned int GuestInterruptibilityState;
    unsigned int PinControls;
    unsigned int ProcControls;
    unsigned int SecondaryControls;
    unsigned int ExitControls;
    unsigned int EntryControls;
    unsigned long long Pml4Gpa;
    unsigned long long PdptGpa;
    unsigned long long PdGpa;
} APPEX_BOOTFAST_3B2_VMCS_AUDIT;

NTSTATUS
AppexBootfast3b2BuildVmcsAuditOffline(
    _Out_ APPEX_BOOTFAST_3B2_VMCS_AUDIT* Audit,
    _In_ const APPEX_BOOTFAST_3B2_RUNTIME_RESULT* Plan
);

BOOLEAN
AppexBootfast3b2ValidateVmcsAuditOffline(
    _Inout_ APPEX_BOOTFAST_3B2_VMCS_AUDIT* Audit
);

BOOLEAN
AppexBootfast3b2AuditMatchesProtectedModePaging32(
    _In_ const APPEX_BOOTFAST_3B2_VMCS_AUDIT* Audit
);

#ifdef __cplusplus
}
#endif
