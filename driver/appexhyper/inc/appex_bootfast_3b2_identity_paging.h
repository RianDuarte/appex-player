#pragma once

#if defined(_KERNEL_MODE) || defined(_NTDDK_)
#include <ntddk.h>
#else
#include <stdint.h>
#if !defined(_INC_WINDOWS) && !defined(_WINDOWS_)
typedef void *PVOID;
typedef uint8_t BOOLEAN;
typedef int32_t NTSTATUS;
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

#define APPEX_BOOTFAST_3B2_PAGE_PRESENT 0x01ULL
#define APPEX_BOOTFAST_3B2_PAGE_RW     0x02ULL
#define APPEX_BOOTFAST_3B2_PAGE_US     0x04ULL
#define APPEX_BOOTFAST_3B2_PAGE_PS     0x80ULL
#define APPEX_BOOTFAST_3B2_PAGE_2MB    0x200000ULL
#define APPEX_BOOTFAST_3B2_PAGE_SIZE  0x1000
#define APPEX_BOOTFAST_3B2_PML4_OFFSET 0x1000
#define APPEX_BOOTFAST_3B2_PDPT_OFFSET 0x2000
#define APPEX_BOOTFAST_3B2_PD_OFFSET   0x3000
#define APPEX_BOOTFAST_3B2_PAGE_TABLE_ALIGN 0x100

typedef struct _APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT {
    UINT64 Pml4Gpa;
    UINT64 PdptGpa;
    UINT64 PdGpa;
    UINT64 GuestPhysicalBase;
    UINT64 IdentityBase;
    UINT64 IdentitySize;
    UINT32 UsesPml4;
    UINT32 UsesPdpt;
    UINT32 Uses2MbPages;
    UINT32 EntriesWritten;
    UINT32 Cr3Ready;
    UINT64 GuestCr3;
    UINT32 Valid;
    UINT32 BlockedReason;
} APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT;

NTSTATUS
AppexBootfast3b2BuildIdentityPagingLayoutOffline(
    _Out_ APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT* Layout,
    _In_ UINT64 Pml4Gpa,
    _In_ UINT64 PdptGpa,
    _In_ UINT64 PdGpa,
    _In_ UINT64 IdentityBase,
    _In_ UINT64 IdentitySize
);

NTSTATUS
AppexBootfast3b2InstallIdentityPagingTables(
    _Inout_ APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT* Layout,
    _In_ PVOID GuestMemoryHostVa,
    _In_ UINT32 GuestMemorySize,
    _In_ UINT64 GuestMemoryBaseGpa
);

BOOLEAN
AppexBootfast3b2ValidateIdentityPagingLayout(
    _In_ const APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT* Layout
);

#ifdef __cplusplus
}
#endif
