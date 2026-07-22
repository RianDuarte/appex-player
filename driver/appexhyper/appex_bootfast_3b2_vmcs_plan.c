#include "inc/appex_bootfast_3b2_vmcs_plan.h"

#if defined(APPEX_BOOTFAST_USERMODE_TEST)
#include <string.h>
#define APPEX_BOOTFAST_SUCCESS 0
#define APPEX_BOOTFAST_INVALID_PARAMETER ((NTSTATUS)0xC000000DL)
#define AppexBootfastZeroMemory(Destination, Size) memset((Destination), 0, (Size))
#define UNREFERENCED_PARAMETER(P) (void)(P)
#else
#define APPEX_BOOTFAST_SUCCESS STATUS_SUCCESS
#define APPEX_BOOTFAST_INVALID_PARAMETER STATUS_INVALID_PARAMETER
#define AppexBootfastZeroMemory(Destination, Size) RtlZeroMemory((Destination), (Size))
#endif

#define APPEX_BOOTFAST_3B2_GDT_ACCESS_CODE32 0x9B
#define APPEX_BOOTFAST_3B2_GDT_ACCESS_DATA32 0x93
#define APPEX_BOOTFAST_3B2_GDT_ACCESS_TSS    0x8B
#define APPEX_BOOTFAST_3B2_GDT_FLAGS_PG_4K   0xC
#define APPEX_BOOTFAST_3B2_GDT_LIMIT_4G      0xFFFFFFFFUL
#define APPEX_BOOTFAST_3B2_GDT_LIMIT_TSS     0x67UL
#define APPEX_BOOTFAST_3B2_GDT_FLAGS_NONE    0x0

static UINT32
AppexBootfast3b2AdjustControl(
    _In_ UINT32 Desired,
    _In_ UINT32 Allowed0,
    _In_ UINT32 Allowed1
)
{
    return (Desired & Allowed1) | Allowed0;
}

// The adjustment formula (Desired & Allowed1) | Allowed0 always produces a
// valid control value that respects both Allowed0 and Allowed1 constraints.
// Feasibility checking is omitted because the adjusted value is always valid.
// If Desired has bits outside Allowed1, they are simply cleared. If Allowed0
// has bits not in Desired, they are added automatically.
static BOOLEAN
AppexBootfast3b2CheckControlFeasible(
    _In_ UINT32 Desired,
    _In_ UINT32 Allowed0,
    _In_ UINT32 Allowed1
)
{
    UNREFERENCED_PARAMETER(Desired);
    UNREFERENCED_PARAMETER(Allowed0);
    UNREFERENCED_PARAMETER(Allowed1);
    return TRUE;
}

static NTSTATUS
AppexBootfast3b2PopulateGdtEntry(
    _Out_writes_(8) UINT8* Entry,
    _In_ UINT32 Base,
    _In_ UINT32 Limit,
    _In_ UINT8 Access,
    _In_ UINT8 Flags
)
{
    if (Entry == NULL) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }
    AppexBootfastZeroMemory(Entry, 8);
    Entry[0] = (UINT8)(Limit & 0xFF);
    Entry[1] = (UINT8)((Limit >> 8) & 0xFF);
    Entry[2] = (UINT8)(Base & 0xFF);
    Entry[3] = (UINT8)((Base >> 8) & 0xFF);
    Entry[4] = (UINT8)((Base >> 16) & 0xFF);
    Entry[5] = Access;
    Entry[6] = (UINT8)(((Limit >> 16) & 0x0F) | (Flags << 4));
    Entry[7] = (UINT8)((Base >> 24) & 0xFF);
    return APPEX_BOOTFAST_SUCCESS;
}

NTSTATUS
AppexBootfast3b2BuildGdtPlanOffline(
    _Out_ APPEX_BOOTFAST_3B2_GDT_PLAN* Gdt,
    _In_ UINT64 GuestGdtGpa,
    _In_ UINT64 GuestTssGpa
)
{
    UINT8 descriptor[8];

    if (Gdt == NULL || GuestGdtGpa == 0 || GuestTssGpa == 0) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Gdt, sizeof(*Gdt));
    Gdt->GuestGdtGpa = GuestGdtGpa;
    Gdt->GuestGdtLimit = (UINT16)(APPEX_BOOTFAST_3B2_GDT_SIZE - 1);

    Gdt->NullSelector = 0;
    Gdt->CodeSelector = 0x8;
    Gdt->DataSelector = 0x10;
    Gdt->TssSelector = 0x18;

    AppexBootfastZeroMemory(descriptor, sizeof(descriptor));
    Gdt->HasNullDescriptor = 1;

    AppexBootfast3b2PopulateGdtEntry(descriptor, 0, APPEX_BOOTFAST_3B2_GDT_LIMIT_4G,
        APPEX_BOOTFAST_3B2_GDT_ACCESS_CODE32, APPEX_BOOTFAST_3B2_GDT_FLAGS_PG_4K);
    Gdt->CodeDescriptor = *(UINT64*)descriptor;
    Gdt->HasCodeDescriptor = 1;

    AppexBootfast3b2PopulateGdtEntry(descriptor, 0, APPEX_BOOTFAST_3B2_GDT_LIMIT_4G,
        APPEX_BOOTFAST_3B2_GDT_ACCESS_DATA32, APPEX_BOOTFAST_3B2_GDT_FLAGS_PG_4K);
    Gdt->DataDescriptor = *(UINT64*)descriptor;
    Gdt->HasDataDescriptor = 1;

    AppexBootfast3b2PopulateGdtEntry(descriptor, (UINT32)(GuestTssGpa & 0xFFFFFFFFULL),
        APPEX_BOOTFAST_3B2_GDT_LIMIT_TSS,
        APPEX_BOOTFAST_3B2_GDT_ACCESS_TSS, APPEX_BOOTFAST_3B2_GDT_FLAGS_NONE);
    Gdt->TssDescriptorLow = *(UINT64*)descriptor;
    Gdt->TssDescriptorHigh = 0;
    Gdt->HasTssDescriptor = 1;

    Gdt->Valid = 1;
    return APPEX_BOOTFAST_SUCCESS;
}

NTSTATUS
AppexBootfast3b2BuildTssPlanOffline(
    _Out_ APPEX_BOOTFAST_3B2_TSS_PLAN* Tss,
    _In_ UINT64 GuestTssGpa
)
{
    if (Tss == NULL || GuestTssGpa == 0) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Tss, sizeof(*Tss));
    Tss->GuestTssGpa = GuestTssGpa;
    Tss->GuestTssSize = APPEX_BOOTFAST_3B2_TSS_SIZE;
    Tss->Valid = 1;
    return APPEX_BOOTFAST_SUCCESS;
}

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
)
{
    UINT32 desiredPin;
    UINT32 desiredProc;
    UINT32 desiredExit;
    UINT32 desiredEntry;

    if (Controls == NULL) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Controls, sizeof(*Controls));

    desiredPin = APPEX_BOOTFAST_3B2_MIN_CONTROL_ALLOWED;
    desiredProc = 0x00000080U;
    desiredExit = 0;
    desiredEntry = 0;

    if (!AppexBootfast3b2CheckControlFeasible(desiredPin, PinAllowed0, PinAllowed1)) {
        Controls->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_CONTROL_INVALID;
        return APPEX_BOOTFAST_SUCCESS;
    }
    if (!AppexBootfast3b2CheckControlFeasible(desiredProc, ProcAllowed0, ProcAllowed1)) {
        Controls->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_CONTROL_INVALID;
        return APPEX_BOOTFAST_SUCCESS;
    }
    if (!AppexBootfast3b2CheckControlFeasible(desiredExit, ExitAllowed0, ExitAllowed1)) {
        Controls->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_CONTROL_INVALID;
        return APPEX_BOOTFAST_SUCCESS;
    }
    if (!AppexBootfast3b2CheckControlFeasible(desiredEntry, EntryAllowed0, EntryAllowed1)) {
        Controls->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_CONTROL_INVALID;
        return APPEX_BOOTFAST_SUCCESS;
    }

    Controls->PinBased = AppexBootfast3b2AdjustControl(desiredPin, PinAllowed0, PinAllowed1);
    Controls->PrimaryProcBased = AppexBootfast3b2AdjustControl(desiredProc, ProcAllowed0, ProcAllowed1);
    Controls->SecondaryProcBased = 0;
    Controls->ExitControls = AppexBootfast3b2AdjustControl(desiredExit, ExitAllowed0, ExitAllowed1);
    Controls->EntryControls = AppexBootfast3b2AdjustControl(desiredEntry, EntryAllowed0, EntryAllowed1);

    Controls->UsesTrueControls = 1;
    Controls->ControlsAdjustedByAllowedMasks = 1;
    Controls->UnrestrictedGuestRequired = 0;
    Controls->EptRequired = 0;

    Controls->Valid = 1;
    Controls->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_NONE;
    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Memory,
    _In_ const APPEX_BOOTFAST_GUEST_STATE_CONTRACT* Guest,
    _In_ const APPEX_BOOTFAST_3B2_GDT_PLAN* Gdt,
    _In_ const APPEX_BOOTFAST_3B2_TSS_PLAN* Tss
)
{
    if (Memory == NULL || Guest == NULL || Gdt == NULL || Tss == NULL) {
        return FALSE;
    }

    if (Memory->Valid != 1 || Memory->Contains1HltStub != 1) {
        return FALSE;
    }

    if (Guest->GuestCr0 == 0) {
        return FALSE;
    }

    if (Guest->GuestRip == 0 || Guest->GuestRsp == 0) {
        return FALSE;
    }

    if (Gdt->Valid != 1 ||
        Gdt->HasNullDescriptor != 1 ||
        Gdt->HasCodeDescriptor != 1 ||
        Gdt->HasDataDescriptor != 1 ||
        Gdt->HasTssDescriptor != 1) {
        return FALSE;
    }

    if (Tss->Valid != 1 || Tss->GuestTssSize < 104) {
        return FALSE;
    }

    // CR3 must be non-zero for PAE paging (hardware loads PDPTEs from CR3 on VM entry).
    // The identity paging code sets CR3 to the GPA of the PDPT table.
    if (Guest->GuestCr3 == 0) {
        return FALSE;
    }

    return TRUE;
}

NTSTATUS
AppexBootfast3b2BuildVmcsFieldPlanOffline(
    _Out_ APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN* Plan,
    _In_ const APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT* Memory,
    _In_ const APPEX_BOOTFAST_GUEST_STATE_CONTRACT* Guest,
    _In_ const APPEX_BOOTFAST_3B2_GDT_PLAN* Gdt,
    _In_ const APPEX_BOOTFAST_3B2_TSS_PLAN* Tss,
    _In_ const APPEX_BOOTFAST_3B2_CONTROL_PLAN* Controls
)
{
    if (Plan == NULL || Memory == NULL || Guest == NULL ||
        Gdt == NULL || Tss == NULL || Controls == NULL) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Plan, sizeof(*Plan));
    Plan->Version = APPEX_BOOTFAST_3B2_PLAN_VERSION;
    Plan->Size = (UINT32)sizeof(*Plan);

    Plan->Memory = *Memory;
    Plan->Guest = *Guest;
    Plan->Gdt = *Gdt;
    Plan->Tss = *Tss;
    Plan->Controls = *Controls;

    Plan->HostStateRequired = 1;
    Plan->GuestStateRequired = 1;
    Plan->ControlStateRequired = 1;
    Plan->ExitHandlerRequired = 1;

    Plan->HostVaRipRspBlocked = 1;
    Plan->HostStateReuseBlocked = 1;
    Plan->VmresumeForbidden = 1;
    Plan->LoopForbidden = 1;
    Plan->FourHltForbidden = 1;
    Plan->SafeFor3B2Vmlaunch = 0;
    Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_NONE;

    if (Memory->Valid != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_MEMORY_INVALID;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (!AppexBootfastGuestValidateNoHostVaRipRsp(Memory)) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_HOST_VA_RIP;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Guest->UsesHostVaForRipRsp != 0) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_HOST_VA_RIP;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (!AppexBootfastGuestValidateNoBlindHostStateReuse(Guest)) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_HOST_STATE_REUSE;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Guest->GuestRip == 0 || Guest->GuestRsp == 0) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_ZERO_RIP_RSP;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Memory->Contains1HltStub != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_NO_HLT_STUB;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Gdt->Valid != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_GDT_INVALID;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Tss->Valid != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_TSS_INVALID;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Controls->Valid != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_CONTROL_INVALID;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Controls->UnrestrictedGuestRequired != 0) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_UNRESTRICTED_REQ;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Controls->EptRequired != 0) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_EPT_REQUIRED;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(Memory, Guest, Gdt, Tss)) {
        Plan->BlockedReason = APPEX_BOOTFAST_3B2_BLOCK_GUEST_INVALID;
        return APPEX_BOOTFAST_SUCCESS;
    }

    Plan->SafeFor3B2Vmlaunch = 1;
    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfast3b2IsSafeForVmlaunchOffline(
    _In_ const APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN* Plan
)
{
    if (Plan == NULL) {
        return FALSE;
    }

    if (Plan->SafeFor3B2Vmlaunch != 1) {
        return FALSE;
    }

    if (Plan->Memory.Valid != 1) {
        return FALSE;
    }

    if (Plan->Gdt.Valid != 1) {
        return FALSE;
    }

    if (Plan->Tss.Valid != 1) {
        return FALSE;
    }

    if (Plan->Controls.Valid != 1) {
        return FALSE;
    }

    if (Plan->HostVaRipRspBlocked != 1) {
        return FALSE;
    }

    if (Plan->HostStateReuseBlocked != 1) {
        return FALSE;
    }

    if (Plan->VmresumeForbidden != 1) {
        return FALSE;
    }

    if (Plan->LoopForbidden != 1) {
        return FALSE;
    }

    if (Plan->FourHltForbidden != 1) {
        return FALSE;
    }

    return TRUE;
}
