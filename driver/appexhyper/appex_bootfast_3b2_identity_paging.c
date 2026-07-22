#include "inc/appex_bootfast_3b2_identity_paging.h"

#if defined(APPEX_BOOTFAST_USERMODE_TEST)
#include <string.h>
#define APPEX_BOOTFAST_SUCCESS 0
#define APPEX_BOOTFAST_INVALID_PARAMETER ((NTSTATUS)0xC000000DL)
#define AppexBootfastZeroMemory(Destination, Size) memset((Destination), 0, (Size))
#else
#define APPEX_BOOTFAST_SUCCESS STATUS_SUCCESS
#define APPEX_BOOTFAST_INVALID_PARAMETER STATUS_INVALID_PARAMETER
#define AppexBootfastZeroMemory(Destination, Size) RtlZeroMemory((Destination), (Size))
#endif

#define APPEX_BOOTFAST_3B2_PML4_ENTRY_FLAGS \
    (APPEX_BOOTFAST_3B2_PAGE_PRESENT | APPEX_BOOTFAST_3B2_PAGE_RW | APPEX_BOOTFAST_3B2_PAGE_US)
#define APPEX_BOOTFAST_3B2_PDPT_ENTRY_FLAGS \
    (APPEX_BOOTFAST_3B2_PAGE_PRESENT | APPEX_BOOTFAST_3B2_PAGE_RW | APPEX_BOOTFAST_3B2_PAGE_US)
#define APPEX_BOOTFAST_3B2_PD_2MB_FLAGS \
    (APPEX_BOOTFAST_3B2_PAGE_PRESENT | APPEX_BOOTFAST_3B2_PAGE_RW | \
     APPEX_BOOTFAST_3B2_PAGE_US | APPEX_BOOTFAST_3B2_PAGE_PS)

#define APPEX_BOOTFAST_3B2_PAGING_BLOCK_INVALID_INPUT 1U
#define APPEX_BOOTFAST_3B2_PAGING_BLOCK_MISALIGNED    2U
#define APPEX_BOOTFAST_3B2_PAGING_BLOCK_OUT_OF_MEMORY 3U
#define APPEX_BOOTFAST_3B2_PAGING_BLOCK_OVERLAP       4U

NTSTATUS
AppexBootfast3b2BuildIdentityPagingLayoutOffline(
    _Out_ APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT* Layout,
    _In_ UINT64 Pml4Gpa,
    _In_ UINT64 PdptGpa,
    _In_ UINT64 PdGpa,
    _In_ UINT64 GuestPhysicalBase,
    _In_ UINT64 IdentitySize
)
{
    if (Layout == NULL) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Layout, sizeof(*Layout));
    Layout->Pml4Gpa = Pml4Gpa;
    Layout->PdptGpa = PdptGpa;
    Layout->PdGpa = PdGpa;
    Layout->GuestPhysicalBase = GuestPhysicalBase;
    Layout->IdentityBase = GuestPhysicalBase & ~(UINT64)(APPEX_BOOTFAST_3B2_PAGE_2MB - 1);
    Layout->IdentitySize = IdentitySize;
    Layout->UsesPml4 = 1;
    Layout->UsesPdpt = 1;
    Layout->Uses2MbPages = 1;
    Layout->EntriesWritten = 0;
    Layout->Cr3Ready = 0;
    Layout->GuestCr3 = Pml4Gpa;
    Layout->Valid = 0;
    Layout->BlockedReason = 0;

    if (Pml4Gpa == 0 || PdptGpa == 0 || PdGpa == 0 ||
        IdentitySize == 0 || GuestPhysicalBase == 0) {
        Layout->BlockedReason = APPEX_BOOTFAST_3B2_PAGING_BLOCK_INVALID_INPUT;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if ((Pml4Gpa & 0xFFF) != 0 || (PdptGpa & 0xFFF) != 0 || (PdGpa & 0xFFF) != 0) {
        Layout->BlockedReason = APPEX_BOOTFAST_3B2_PAGING_BLOCK_MISALIGNED;
        return APPEX_BOOTFAST_SUCCESS;
    }

    Layout->Valid = 1;
    return APPEX_BOOTFAST_SUCCESS;
}

NTSTATUS
AppexBootfast3b2InstallIdentityPagingTables(
    _Inout_ APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT* Layout,
    _In_ PVOID GuestMemoryHostVa,
    _In_ UINT32 GuestMemorySize,
    _In_ UINT64 GuestMemoryBaseGpa
)
{
    UINT64 pdEntry;
    PUCHAR pml4Dest, pdptDest, pdDest;
    UINT64 pml4Offset, pdptOffset, pdOffset;

    if (Layout == NULL || GuestMemoryHostVa == NULL || Layout->Valid != 1) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    if (Layout->Pml4Gpa < GuestMemoryBaseGpa ||
        Layout->PdptGpa < GuestMemoryBaseGpa ||
        Layout->PdGpa < GuestMemoryBaseGpa) {
        Layout->BlockedReason = APPEX_BOOTFAST_3B2_PAGING_BLOCK_OUT_OF_MEMORY;
        return APPEX_BOOTFAST_SUCCESS;
    }

    pml4Offset = Layout->Pml4Gpa - GuestMemoryBaseGpa;
    pdptOffset = Layout->PdptGpa - GuestMemoryBaseGpa;
    pdOffset = Layout->PdGpa - GuestMemoryBaseGpa;

    if (pml4Offset + APPEX_BOOTFAST_3B2_PAGE_SIZE > GuestMemorySize ||
        pdptOffset + APPEX_BOOTFAST_3B2_PAGE_SIZE > GuestMemorySize ||
        pdOffset + APPEX_BOOTFAST_3B2_PAGE_SIZE > GuestMemorySize) {
        Layout->BlockedReason = APPEX_BOOTFAST_3B2_PAGING_BLOCK_OUT_OF_MEMORY;
        return APPEX_BOOTFAST_SUCCESS;
    }

    pml4Dest = (PUCHAR)GuestMemoryHostVa + pml4Offset;
    pdptDest = (PUCHAR)GuestMemoryHostVa + pdptOffset;
    pdDest = (PUCHAR)GuestMemoryHostVa + pdOffset;

    AppexBootfastZeroMemory(pml4Dest, APPEX_BOOTFAST_3B2_PAGE_SIZE);
    AppexBootfastZeroMemory(pdptDest, APPEX_BOOTFAST_3B2_PAGE_SIZE);
    AppexBootfastZeroMemory(pdDest, APPEX_BOOTFAST_3B2_PAGE_SIZE);

    // Compute page table indices for identity mapping based on GuestPhysicalBase.
    // The guest runs in PAE mode (CR4.PAE=1, EFER.LME=0), which uses a 3-level
    // hierarchy: PDPT (4 entries at CR3) -> PD (512 entries) -> 2MB pages.
    // No PML4 level in PAE mode. We write all 4 PDPT entries (indices 0-3) to
    // ensure VM-entry PDPTE validation passes (all must be Present).
    {
        UINT64 physBase = Layout->GuestPhysicalBase;
        UINT64 pdIdx   = (physBase >> 21) & 0x1FF;
        UINT64 pdBase  = physBase & ~(UINT64)(APPEX_BOOTFAST_3B2_PAGE_2MB - 1);
        UINT64 i;

        // Write all 4 PDPT entries (indices 0-3) pointing to the same PD.
        // In PAE mode, CR3 points to a 32-byte PDPT; entries are indexed by VA[31:30].
        for (i = 0; i < 4; i++) {
            *((UINT64*)pml4Dest + i) = Layout->PdGpa | APPEX_BOOTFAST_3B2_PML4_ENTRY_FLAGS;
            Layout->EntriesWritten++;
        }

        // Write PDE with PS=1 for 2MB identity page.
        pdEntry = pdBase | APPEX_BOOTFAST_3B2_PD_2MB_FLAGS;
        *((UINT64*)pdDest + pdIdx) = pdEntry;
        Layout->EntriesWritten++;
    }

    Layout->Cr3Ready = 1;
    Layout->GuestCr3 = Layout->Pml4Gpa;
    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfast3b2ValidateIdentityPagingLayout(
    _In_ const APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT* Layout
)
{
    if (Layout == NULL) return FALSE;
    if (Layout->Valid != 1) return FALSE;
    if (Layout->Cr3Ready != 1) return FALSE;
    if (Layout->UsesPml4 != 1 || Layout->UsesPdpt != 1 || Layout->Uses2MbPages != 1) {
        return FALSE;
    }
    if (Layout->GuestCr3 != Layout->Pml4Gpa) return FALSE;
    if (Layout->EntriesWritten < 3) return FALSE;
    return TRUE;
}
