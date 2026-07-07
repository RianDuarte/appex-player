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
#ifndef _Out_writes_
#define _Out_writes_(n)
#endif
#ifndef _In_reads_
#define _In_reads_(n)
#endif
#if !defined(_INC_WINDOWS) && !defined(_WINDOWS_)
typedef void *PVOID;
typedef uint8_t BOOLEAN;
typedef uint8_t UINT8;
typedef unsigned char UCHAR;
typedef unsigned char *PUCHAR;
typedef int32_t NTSTATUS;
typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef uint64_t UINT64;
typedef uintptr_t ULONG_PTR;
typedef void VOID;
#endif
typedef struct _PHYSICAL_ADDRESS {
    int64_t QuadPart;
} PHYSICAL_ADDRESS;
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_BOOTFAST_GUEST_CONTRACT_MAGIC 0x4150504547435443ULL
#define APPEX_BOOTFAST_GUEST_CONTRACT_VERSION 1

#define APPEX_BOOTFAST_GUEST_CONTRACT_BLOCK_HOST_VA_RIP 0x00000001U
#define APPEX_BOOTFAST_GUEST_CONTRACT_BLOCK_HOST_VA_RSP 0x00000002U
#define APPEX_BOOTFAST_GUEST_CONTRACT_BLOCK_HOST_CR3   0x00000004U
#define APPEX_BOOTFAST_GUEST_CONTRACT_BLOCK_HOST_GDTR  0x00000008U
#define APPEX_BOOTFAST_GUEST_CONTRACT_BLOCK_HOST_IDTR  0x00000010U
#define APPEX_BOOTFAST_GUEST_CONTRACT_BLOCK_HOST_TR    0x00000020U
#define APPEX_BOOTFAST_GUEST_CONTRACT_BLOCK_ALL        0x0000003FU

#define APPEX_BOOTFAST_GUEST_CONTRACT_REASON_NONE         0U
#define APPEX_BOOTFAST_GUEST_CONTRACT_REASON_HOST_VA_RIP  1U
#define APPEX_BOOTFAST_GUEST_CONTRACT_REASON_HOST_VA_RSP  2U
#define APPEX_BOOTFAST_GUEST_CONTRACT_REASON_HOST_CR3     3U
#define APPEX_BOOTFAST_GUEST_CONTRACT_REASON_HOST_GDTR    4U
#define APPEX_BOOTFAST_GUEST_CONTRACT_REASON_HOST_IDTR    5U
#define APPEX_BOOTFAST_GUEST_CONTRACT_REASON_HOST_TR      6U
#define APPEX_BOOTFAST_GUEST_CONTRACT_REASON_NULL_INPUT   7U

typedef struct _APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT {
    PVOID HostVa;
    PHYSICAL_ADDRESS HostPa;
    UINT32 Size;

    UINT64 GuestPhysicalBase;
    UINT64 GuestRipGpa;
    UINT64 GuestRspGpa;

    UINT32 Contains1HltStub;
    UINT32 HostVaUsedAsGuestRip;
    UINT32 HostVaUsedAsGuestRsp;

    UINT32 Valid;
} APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT;

typedef struct _APPEX_BOOTFAST_GUEST_STATE_CONTRACT {
    UINT64 GuestCr0;
    UINT64 GuestCr3;
    UINT64 GuestCr4;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 GuestRflags;

    UINT16 CsSelector;
    UINT16 DsSelector;
    UINT16 EsSelector;
    UINT16 SsSelector;
    UINT16 TrSelector;

    UINT64 GdtrBase;
    UINT16 GdtrLimit;
    UINT64 IdtrBase;
    UINT16 IdtrLimit;

    UINT32 UsesHostCr3;
    UINT32 UsesHostGdtr;
    UINT32 UsesHostIdtr;
    UINT32 UsesHostTr;
    UINT32 UsesHostVaForRipRsp;

    UINT32 ValidForVmlaunch;
    UINT32 BlockedReason;
} APPEX_BOOTFAST_GUEST_STATE_CONTRACT;

NTSTATUS
AppexBootfastGuestBuild1HltMemoryContractOffline(
    _Out_ APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Contract,
    _In_ PVOID HostVa,
    _In_ PHYSICAL_ADDRESS HostPa,
    _In_ UINT32 Size
);

BOOLEAN
AppexBootfastGuestValidateNoHostVaRipRsp(
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Contract
);

NTSTATUS
AppexBootfastGuestBuildFlatProtectedModeContractOffline(
    _Out_ APPEX_BOOTFAST_GUEST_STATE_CONTRACT* Contract,
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Memory
);

BOOLEAN
AppexBootfastGuestValidateNoBlindHostStateReuse(
    _In_ const APPEX_BOOTFAST_GUEST_STATE_CONTRACT* Contract
);

BOOLEAN
AppexBootfastGuestIsSafeForVmlaunchAttempt(
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Memory,
    _In_ const APPEX_BOOTFAST_GUEST_STATE_CONTRACT* State
);

#ifdef __cplusplus
}
#endif
