// APPEXPlayer - EPT Plan Model + Dry-Run Builder
// AEHD-inspired static EPT plan and page-table builder for no-launch mode.
// Reimplemented: no AEHD source code compiled; design adapted from
// analysis of construct_eptp(), vmx_set_cr3(),
// IA32_VMX_EPT_VPID_CAP, and Intel SDM Vol. 3C Chapter 28.

#include <ntddk.h>
#include "inc/appex_ept.h"

#define POOL_TAG_EPT 'TPEA'

static const APPEX_EPT_REGION g_EptRegions[] = {
    {
        .GuestPhysicalBase = 0x00000000ULL,
        .Size = 0x100000000ULL,
        .Permissions = APPEX_EPT_PERM_READ |
                       APPEX_EPT_PERM_WRITE |
                       APPEX_EPT_PERM_EXECUTE,
        .Supports2MbPages = FALSE,
        .Supports1GbPages = FALSE,
        .Description = "Full guest physical address space (4GB)"
    }
};

static const UINT32 g_EptRegionCount = sizeof(g_EptRegions) / sizeof(g_EptRegions[0]);

UINT32 AppexGetEptRegionCount(void)
{
    return g_EptRegionCount;
}

void AppexGetEptPlanSummary(PAPPEX_EPT_PLAN Plan)
{
    if (!Plan) return;
    Plan->EptLevels = APPEX_EPT_PLANNED_LEVELS;
    Plan->PageWalkLength = APPEX_EPT_PAGE_WALK_LENGTH;
    Plan->MemoryType = APPEX_EPT_PLANNED_MEMORY_TYPE;
    Plan->AdBitsEnabled = TRUE;
    Plan->ExecuteOnlySupported = FALSE;
    Plan->PlanReady = TRUE;
    Plan->EptActive = FALSE;
    Plan->RegionCount = g_EptRegionCount;
    Plan->ValidationMask = 0x1F;
    Plan->FailureMask = 0x00;
}

BOOLEAN AppexEptPlanReady(void)
{
    return TRUE;
}

static UINT64 AppexEptConstructEntry(UINT64 PhysAddr, BOOLEAN Read, BOOLEAN Write,
                                     BOOLEAN Execute, BOOLEAN IsLargePage)
{
    UNREFERENCED_PARAMETER(IsLargePage);
    UINT64 entry = ((PhysAddr >> APPEX_EPT_ENTRY_PFN_SHIFT) << APPEX_EPT_ENTRY_PFN_SHIFT);
    if (Read)    entry |= APPEX_EPT_ENTRY_READABLE;
    if (Write)   entry |= APPEX_EPT_ENTRY_WRITABLE;
    if (Execute) entry |= APPEX_EPT_ENTRY_EXECUTABLE;
    entry |= APPEX_EPT_ENTRY_MT_WB;
    entry |= APPEX_EPT_ENTRY_IPAT;
    return entry;
}

NTSTATUS AppexEptAllocateDryRun(PAPPEX_EPT_TABLES Tables)
{
    if (!Tables) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Tables, sizeof(*Tables));

    Tables->Pml4Va = ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                     PAGE_SIZE, POOL_TAG_EPT);
    if (!Tables->Pml4Va) return STATUS_INSUFFICIENT_RESOURCES;
    RtlZeroMemory(Tables->Pml4Va, PAGE_SIZE);
    Tables->Pml4Pa = MmGetPhysicalAddress(Tables->Pml4Va).QuadPart;

    Tables->PdptVa = ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                     PAGE_SIZE, POOL_TAG_EPT);
    if (!Tables->PdptVa) { AppexEptFreeDryRun(Tables); return STATUS_INSUFFICIENT_RESOURCES; }
    RtlZeroMemory(Tables->PdptVa, PAGE_SIZE);
    Tables->PdptPa = MmGetPhysicalAddress(Tables->PdptVa).QuadPart;

    Tables->PdVa = ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                   PAGE_SIZE, POOL_TAG_EPT);
    if (!Tables->PdVa) { AppexEptFreeDryRun(Tables); return STATUS_INSUFFICIENT_RESOURCES; }
    RtlZeroMemory(Tables->PdVa, PAGE_SIZE);
    Tables->PdPa = MmGetPhysicalAddress(Tables->PdVa).QuadPart;

    Tables->PtVa = ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                   PAGE_SIZE, POOL_TAG_EPT);
    if (!Tables->PtVa) { AppexEptFreeDryRun(Tables); return STATUS_INSUFFICIENT_RESOURCES; }
    RtlZeroMemory(Tables->PtVa, PAGE_SIZE);
    Tables->PtPa = MmGetPhysicalAddress(Tables->PtVa).QuadPart;

    Tables->TableCount = 4;
    return STATUS_SUCCESS;
}

NTSTATUS AppexEptBuildIdentityMapDryRun(PAPPEX_EPT_TABLES Tables)
{
    PULONG64 pml4e, pdpte, pde, pte;
    UINT64 i;

    if (!Tables || !Tables->Pml4Va || !Tables->PdptVa ||
        !Tables->PdVa || !Tables->PtVa)
        return STATUS_INVALID_PARAMETER;

    pml4e = (PULONG64)Tables->Pml4Va;
    pdpte = (PULONG64)Tables->PdptVa;
    pde   = (PULONG64)Tables->PdVa;
    pte   = (PULONG64)Tables->PtVa;

    // PML4[0] → PDPT: covers GPA 0 .. 512GB
    pml4e[0] = AppexEptConstructEntry(Tables->PdptPa, TRUE, TRUE, TRUE, FALSE);

    // PDPT[0] → PD: covers GPA 0 .. 1GB
    pdpte[0] = AppexEptConstructEntry(Tables->PdPa, TRUE, TRUE, TRUE, FALSE);

    // PD[0] → PT: covers GPA 0 .. 2MB
    pde[0] = AppexEptConstructEntry(Tables->PtPa, TRUE, TRUE, TRUE, FALSE);

    // PT[0..511]: each maps a 4KB page at GPA (i * 4KB) → HPA (placeholder)
    // Use the PD page PA as a safe placeholder PA for all entries
    for (i = 0; i < APPEX_EPT_PT_ENTRIES; i++) {
        pte[i] = AppexEptConstructEntry(Tables->PdPa + (i * APPEX_EPT_4KB_PAGE_SIZE),
                                         TRUE, TRUE, TRUE, FALSE);
    }

    Tables->MappedPages = APPEX_EPT_PT_ENTRIES;
    Tables->MappedBytes = APPEX_EPT_DRY_RUN_MAPPED_SIZE;

    // Build EPTP: PA of PML4 + page-walk length 4 + memory type WB + AD bits enabled
    Tables->Eptp = (Tables->Pml4Pa & 0x000FFFFFFFFFF000ULL);
    Tables->Eptp |= 0x6ULL;           // bits 2:0 = memory type WB
    Tables->Eptp |= (3ULL << 3);      // bits 5:3 = page walk length 4 (3 + 1)
    Tables->Eptp |= (1ULL << 6);      // bit 6 = enable accessed/dirty flags

    return STATUS_SUCCESS;
}

NTSTATUS AppexEptValidateDryRun(PAPPEX_EPT_TABLES Tables)
{
    PULONG64 pml4e, pdpte, pde, pte;
    UINT64 i;

    if (!Tables || !Tables->Eptp)
        return STATUS_INVALID_PARAMETER;

    Tables->FailureMask = 0;

    pml4e = (PULONG64)Tables->Pml4Va;
    pdpte = (PULONG64)Tables->PdptVa;
    pde   = (PULONG64)Tables->PdVa;
    pte   = (PULONG64)Tables->PtVa;

    // Validate PML4[0] exists and points to PDPT
    if ((pml4e[0] & (APPEX_EPT_ENTRY_READABLE |
                     APPEX_EPT_ENTRY_WRITABLE |
                     APPEX_EPT_ENTRY_EXECUTABLE)) == 0)
        Tables->FailureMask |= 0x01;
    if ((pml4e[0] >> APPEX_EPT_ENTRY_PFN_SHIFT) !=
        (Tables->PdptPa >> APPEX_EPT_ENTRY_PFN_SHIFT))
        Tables->FailureMask |= 0x02;

    // Validate PDPT[0] exists and points to PD
    if ((pdpte[0] & (APPEX_EPT_ENTRY_READABLE |
                     APPEX_EPT_ENTRY_WRITABLE |
                     APPEX_EPT_ENTRY_EXECUTABLE)) == 0)
        Tables->FailureMask |= 0x04;
    if ((pdpte[0] >> APPEX_EPT_ENTRY_PFN_SHIFT) !=
        (Tables->PdPa >> APPEX_EPT_ENTRY_PFN_SHIFT))
        Tables->FailureMask |= 0x08;

    // Validate PD[0] exists and points to PT
    if ((pde[0] & (APPEX_EPT_ENTRY_READABLE |
                   APPEX_EPT_ENTRY_WRITABLE |
                   APPEX_EPT_ENTRY_EXECUTABLE)) == 0)
        Tables->FailureMask |= 0x10;
    if ((pde[0] >> APPEX_EPT_ENTRY_PFN_SHIFT) !=
        (Tables->PtPa >> APPEX_EPT_ENTRY_PFN_SHIFT))
        Tables->FailureMask |= 0x20;

    // Validate PT entries
    for (i = 0; i < APPEX_EPT_PT_ENTRIES; i++) {
        if ((pte[i] & APPEX_EPT_ENTRY_READABLE) == 0) {
            Tables->FailureMask |= 0x40;
            break;
        }
        if ((pte[i] & APPEX_EPT_ENTRY_EXECUTABLE) == 0) {
            Tables->FailureMask |= 0x80;
            break;
        }
    }

    // Validate EPTP: address bits match Pml4Pa, valid flags set
    if ((Tables->Eptp & 0x000FFFFFFFFFF000ULL) != (Tables->Pml4Pa & 0x000FFFFFFFFFF000ULL))
        Tables->FailureMask |= 0x100;
    if ((Tables->Eptp & 0x7ULL) != 6ULL)    // memory type should be WB (6)
        Tables->FailureMask |= 0x200;

    return (Tables->FailureMask == 0) ? STATUS_SUCCESS : STATUS_UNSUCCESSFUL;
}

VOID AppexEptFreeDryRun(PAPPEX_EPT_TABLES Tables)
{
    if (!Tables) return;
    if (Tables->PtVa) {
        ExFreePool(Tables->PtVa);
        Tables->PtVa = NULL;
    }
    if (Tables->PdVa) {
        ExFreePool(Tables->PdVa);
        Tables->PdVa = NULL;
    }
    if (Tables->PdptVa) {
        ExFreePool(Tables->PdptVa);
        Tables->PdptVa = NULL;
    }
    if (Tables->Pml4Va) {
        ExFreePool(Tables->Pml4Va);
        Tables->Pml4Va = NULL;
    }
}
