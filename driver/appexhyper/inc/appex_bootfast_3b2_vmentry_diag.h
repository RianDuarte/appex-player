#pragma once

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
#if !defined(_INC_WINDOWS) && !defined(_WINDOWS_)
typedef void *PVOID;
typedef uint8_t BOOLEAN;
typedef int32_t NTSTATUS;
typedef uint8_t UINT8;
typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef uint64_t UINT64;
typedef uintptr_t ULONG_PTR;
typedef void VOID;
#endif
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_BOOTFAST_3B2_DIAG_VERSION 1

#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_NONE           0U
#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_CR0_FIXED      1U
#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_CR4_FIXED      2U
#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_RFLAGS         3U
#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_SEGMENTS       4U
#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_TR             5U
#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_EFER           6U
#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_RIP_RSP        7U
#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_PG_REQUIRED    8U
#define APPEX_BOOTFAST_3B2_DIAG_BLOCK_NULL_INPUT     9U

#define APPEX_BOOTFAST_3B2_ACCESS_PRESENT   0x80U
#define APPEX_BOOTFAST_3B2_ACCESS_DPL0      0x00U
#define APPEX_BOOTFAST_3B2_ACCESS_S_CODE    0x18U
#define APPEX_BOOTFAST_3B2_ACCESS_S_DATA    0x10U
#define APPEX_BOOTFAST_3B2_ACCESS_S_SYSTEM  0x00U
#define APPEX_BOOTFAST_3B2_ACCESS_EXEC      0x08U
#define APPEX_BOOTFAST_3B2_ACCESS_DATA_W    0x02U
#define APPEX_BOOTFAST_3B2_ACCESS_CODE_R    0x02U
#define APPEX_BOOTFAST_3B2_ACCESS_ACCESSED  0x01U
#define APPEX_BOOTFAST_3B2_ACCESS_TSS_AVAIL 0x09U
#define APPEX_BOOTFAST_3B2_ACCESS_TSS_BUSY  0x0BU
#define APPEX_BOOTFAST_3B2_ACCESS_UNUSABLE  0x10000U

typedef struct _APPEX_BOOTFAST_3B2_FIXED_BITS {
    UINT64 Cr0Fixed0;
    UINT64 Cr0Fixed1;
    UINT64 Cr4Fixed0;
    UINT64 Cr4Fixed1;
    UINT32 Valid;
} APPEX_BOOTFAST_3B2_FIXED_BITS;

typedef struct _APPEX_BOOTFAST_3B2_SEGMENT_DIAG {
    UINT16 Selector;
    UINT64 Base;
    UINT32 Limit;
    UINT32 AccessRights;

    UINT32 Present;
    UINT32 Unusable;
    UINT32 Type;
    UINT32 S;
    UINT32 Dpl;
    UINT32 Db;
    UINT32 G;
    UINT32 L;

    UINT32 Valid;
    UINT32 BlockedReason;
} APPEX_BOOTFAST_3B2_SEGMENT_DIAG;

typedef struct _APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG {
    UINT64 GuestCr0Raw;
    UINT64 GuestCr0Fixed;
    UINT64 GuestCr4Raw;
    UINT64 GuestCr4Fixed;
    UINT64 GuestCr3;
    UINT64 GuestRflags;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 GuestEfer;

    APPEX_BOOTFAST_3B2_SEGMENT_DIAG Cs;
    APPEX_BOOTFAST_3B2_SEGMENT_DIAG Ds;
    APPEX_BOOTFAST_3B2_SEGMENT_DIAG Es;
    APPEX_BOOTFAST_3B2_SEGMENT_DIAG Ss;
    APPEX_BOOTFAST_3B2_SEGMENT_DIAG Tr;
    APPEX_BOOTFAST_3B2_SEGMENT_DIAG Ldtr;

    UINT32 ProtectedMode;
    UINT32 PagingEnabled;
    UINT32 LongModeEnabled;
    UINT32 UnrestrictedGuestEnabled;

    UINT32 Cr0FixedBitsOk;
    UINT32 Cr4FixedBitsOk;
    UINT32 RflagsOk;
    UINT32 RipRspOk;
    UINT32 SegmentsOk;
    UINT32 TrOk;
    UINT32 EferOk;
    UINT32 OverallValid;

    UINT32 BlockedReason;
} APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG;

UINT64
AppexBootfast3b2ApplyFixedBits64(
    _In_ UINT64 Value,
    _In_ UINT64 Fixed0,
    _In_ UINT64 Fixed1
);

BOOLEAN
AppexBootfast3b2ValidateFixedBits64(
    _In_ UINT64 Value,
    _In_ UINT64 Fixed0,
    _In_ UINT64 Fixed1
);

NTSTATUS
AppexBootfast3b2BuildSegmentDiagProtectedFlatCode(
    _Out_ APPEX_BOOTFAST_3B2_SEGMENT_DIAG* Seg,
    _In_ UINT16 Selector
);

NTSTATUS
AppexBootfast3b2BuildSegmentDiagProtectedFlatData(
    _Out_ APPEX_BOOTFAST_3B2_SEGMENT_DIAG* Seg,
    _In_ UINT16 Selector
);

NTSTATUS
AppexBootfast3b2BuildSegmentDiagProtectedTss(
    _Out_ APPEX_BOOTFAST_3B2_SEGMENT_DIAG* Seg,
    _In_ UINT16 Selector,
    _In_ UINT64 Base,
    _In_ UINT32 Limit
);

BOOLEAN
AppexBootfast3b2ValidateProtectedModeSegments(
    _In_ const APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG* Diag
);

NTSTATUS
AppexBootfast3b2BuildGuestStateDiagOffline(
    _Out_ APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG* Diag,
    _In_ const APPEX_BOOTFAST_3B2_FIXED_BITS* Fixed,
    _In_ UINT64 DesiredCr0,
    _In_ UINT64 DesiredCr4,
    _In_ UINT64 GuestCr3,
    _In_ UINT64 GuestRip,
    _In_ UINT64 GuestRsp,
    _In_ UINT64 GuestEfer,
    _In_ UINT32 UnrestrictedGuestEnabled
);

BOOLEAN
AppexBootfast3b2IsGuestStateValidForVmEntryOffline(
    _In_ const APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG* Diag
);

#ifdef __cplusplus
}
#endif
