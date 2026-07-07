#include "inc/appex_bootfast_guest_contract.h"

#if defined(APPEX_BOOTFAST_USERMODE_TEST)
#include <malloc.h>
#include <string.h>
#define APPEX_BOOTFAST_SUCCESS 0
#define APPEX_BOOTFAST_INVALID_PARAMETER ((NTSTATUS)0xC000000DL)
#define APPEX_BOOTFAST_NO_MEMORY ((NTSTATUS)0xC0000017L)
#define AppexBootfastZeroMemory(Destination, Size) memset((Destination), 0, (Size))
#else
#define APPEX_BOOTFAST_SUCCESS STATUS_SUCCESS
#define APPEX_BOOTFAST_INVALID_PARAMETER STATUS_INVALID_PARAMETER
#define APPEX_BOOTFAST_NO_MEMORY STATUS_INSUFFICIENT_RESOURCES
#define AppexBootfastZeroMemory(Destination, Size) RtlZeroMemory((Destination), (Size))
#endif

#define APPEX_BOOTFAST_GUEST_1HLT_BYTE 0xF4
#define APPEX_BOOTFAST_GUEST_DEFAULT_SIZE 0x4000
#define APPEX_BOOTFAST_GUEST_STACK_OFFSET 0x20
#define APPEX_BOOTFAST_GUEST_STACK_ALIGN 0xFULL

#define APPEX_BOOTFAST_GDT_NULL 0
#define APPEX_BOOTFAST_GDT_CODE32 1
#define APPEX_BOOTFAST_GDT_DATA32 2
#define APPEX_BOOTFAST_GDT_TSS 3
#define APPEX_BOOTFAST_GDT_ENTRIES 4
#define APPEX_BOOTFAST_GDT_SIZE (APPEX_BOOTFAST_GDT_ENTRIES * 8)

static BOOLEAN
AppexBootfastGuestStatusOk(NTSTATUS Status)
{
    return Status >= 0 ? TRUE : FALSE;
}

static UINT32
AppexBootfastGuestBuildGdtEntry(
    _Out_writes_(8) UINT8* Entry,
    _In_ UINT32 BaseLow16,
    _In_ UINT8 BaseMid8,
    _In_ UINT8 BaseHigh8,
    _In_ UINT32 Limit,
    _In_ UINT8 Access,
    _In_ UINT8 Flags
)
{
    if (Entry == NULL) {
        return 0;
    }

    AppexBootfastZeroMemory(Entry, 8);
    Entry[0] = (UINT8)(Limit & 0xFF);
    Entry[1] = (UINT8)((Limit >> 8) & 0xFF);
    Entry[2] = (UINT8)(BaseLow16 & 0xFF);
    Entry[3] = (UINT8)((BaseLow16 >> 8) & 0xFF);
    Entry[4] = BaseMid8;
    Entry[5] = Access;
    Entry[6] = (UINT8)(((Limit >> 16) & 0x0F) | (Flags << 4));
    Entry[7] = BaseHigh8;
    return 8;
}

static NTSTATUS
AppexBootfastGuestBuildGdt(
    _Out_writes_(GdtSize) UINT8* Gdt,
    _In_ UINT32 GdtSize
)
{
    if (Gdt == NULL || GdtSize < APPEX_BOOTFAST_GDT_SIZE) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Gdt, GdtSize);

    AppexBootfastGuestBuildGdtEntry(Gdt + 0,  0, 0, 0, 0, 0x00, 0);
    AppexBootfastGuestBuildGdtEntry(Gdt + 8,  0, 0, 0, 0xFFFFFFFF, 0x9B, 0xC);
    AppexBootfastGuestBuildGdtEntry(Gdt + 16, 0, 0, 0, 0xFFFFFFFF, 0x93, 0xC);
    AppexBootfastGuestBuildGdtEntry(Gdt + 24, 0, 0, 0, 0x00000067, 0x8B, 0x0);

    return APPEX_BOOTFAST_SUCCESS;
}

NTSTATUS
AppexBootfastGuestBuild1HltMemoryContractOffline(
    _Out_ APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Contract,
    _In_ PVOID HostVa,
    _In_ PHYSICAL_ADDRESS HostPa,
    _In_ UINT32 Size
)
{
    PUCHAR guestBase;

    if (Contract == NULL || HostVa == NULL || HostPa.QuadPart == 0) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Contract, sizeof(*Contract));
    Contract->HostVa = HostVa;
    Contract->HostPa = HostPa;
    Contract->Size = Size;
    Contract->GuestPhysicalBase = (UINT64)HostPa.QuadPart;
    guestBase = (PUCHAR)HostVa;

    guestBase[0] = APPEX_BOOTFAST_GUEST_1HLT_BYTE;
    Contract->Contains1HltStub = 1;

    Contract->GuestRipGpa = (UINT64)HostPa.QuadPart;
    Contract->GuestRspGpa = (((UINT64)HostPa.QuadPart + Size - APPEX_BOOTFAST_GUEST_STACK_OFFSET) & ~APPEX_BOOTFAST_GUEST_STACK_ALIGN);

    Contract->HostVaUsedAsGuestRip = 0;
    Contract->HostVaUsedAsGuestRsp = 0;
    Contract->Valid = 1;

    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfastGuestValidateNoHostVaRipRsp(
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Contract
)
{
    UINT64 hostVaUint;

    if (Contract == NULL || Contract->Valid != 1) {
        return FALSE;
    }

    hostVaUint = (UINT64)(ULONG_PTR)Contract->HostVa;

    if (Contract->GuestRipGpa == hostVaUint) {
        return FALSE;
    }

    if (Contract->GuestRspGpa == hostVaUint) {
        return FALSE;
    }

    if (Contract->HostVaUsedAsGuestRip != 0 || Contract->HostVaUsedAsGuestRsp != 0) {
        return FALSE;
    }

    return TRUE;
}

NTSTATUS
AppexBootfastGuestBuildFlatProtectedModeContractOffline(
    _Out_ APPEX_BOOTFAST_GUEST_STATE_CONTRACT* Contract,
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Memory
)
{
    if (Contract == NULL || Memory == NULL || Memory->Valid != 1) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Contract, sizeof(*Contract));

    Contract->GuestCr0 = 0x80000021ULL;
    Contract->GuestCr3 = 0;
    Contract->GuestCr4 = 0;
    Contract->GuestRip = Memory->GuestRipGpa;
    Contract->GuestRsp = Memory->GuestRspGpa;
    Contract->GuestRflags = 0x2;

    Contract->CsSelector = 0x8;
    Contract->SsSelector = 0x10;
    Contract->DsSelector = 0x10;
    Contract->EsSelector = 0x10;
    Contract->TrSelector = 0x18;

    Contract->GdtrBase = Memory->GuestPhysicalBase + APPEX_BOOTFAST_GDT_SIZE;
    Contract->GdtrLimit = (UINT16)(APPEX_BOOTFAST_GDT_SIZE - 1);
    Contract->IdtrBase = 0;
    Contract->IdtrLimit = 0xFFFF;

    Contract->UsesHostCr3 = 0;
    Contract->UsesHostGdtr = 0;
    Contract->UsesHostIdtr = 0;
    Contract->UsesHostTr = 0;
    Contract->UsesHostVaForRipRsp = 0;

    Contract->ValidForVmlaunch = 0;
    Contract->BlockedReason = APPEX_BOOTFAST_GUEST_CONTRACT_REASON_NONE;

    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfastGuestValidateNoBlindHostStateReuse(
    _In_ const APPEX_BOOTFAST_GUEST_STATE_CONTRACT* Contract
)
{
    if (Contract == NULL) {
        return FALSE;
    }

    if (Contract->UsesHostCr3 != 0) {
        return FALSE;
    }

    if (Contract->UsesHostGdtr != 0) {
        return FALSE;
    }

    if (Contract->UsesHostIdtr != 0) {
        return FALSE;
    }

    if (Contract->UsesHostTr != 0) {
        return FALSE;
    }

    if (Contract->UsesHostVaForRipRsp != 0) {
        return FALSE;
    }

    return TRUE;
}

BOOLEAN
AppexBootfastGuestIsSafeForVmlaunchAttempt(
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Memory,
    _In_ const APPEX_BOOTFAST_GUEST_STATE_CONTRACT* State
)
{
    if (Memory == NULL || State == NULL) {
        return FALSE;
    }

    if (Memory->Valid != 1) {
        return FALSE;
    }

    if (Memory->Contains1HltStub != 1) {
        return FALSE;
    }

    if (!AppexBootfastGuestValidateNoHostVaRipRsp(Memory)) {
        return FALSE;
    }

    if (!AppexBootfastGuestValidateNoBlindHostStateReuse(State)) {
        return FALSE;
    }

    if (State->GuestRip == 0 || State->GuestRsp == 0) {
        return FALSE;
    }

    if (State->GuestCr3 != 0) {
        return FALSE;
    }

    return TRUE;
}
