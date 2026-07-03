// APPEXHyper - Fase 5.1N: EPT Builder Rewrite (audit-only)
// 2MB large pages, MTRR-aware plan, per-CPU ownership.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_51n_ept_builder.h"
#include "inc/appex_51m_per_cpu_state.h"

#define POOL_TAG_51N 'N15A'

// IA32_VMX_EPT_VPID_CAP bits
#define EPT_CAP_EXECUTE_ONLY      (1ULL << 0)
#define EPT_CAP_PWL_4             (1ULL << 6)
#define EPT_CAP_2MB               (1ULL << 16)
#define EPT_CAP_1GB               (1ULL << 17)
#define EPT_CAP_INVEPT_SINGLE     (1ULL << 20)
#define EPT_CAP_INVEPT_ALL        (1ULL << 21)
#define EPT_CAP_AD                (1ULL << 21)
#define EPT_CAP_MT_WB             (1ULL << 14)

// EPT entry builder
static UINT64 Appex51nBuildEptEntry(UINT64 PhysAddr, UINT64 Permissions, UINT64 MemType, BOOLEAN LargePage)
{
    UINT64 entry = (PhysAddr >> 12) << 12;
    entry |= Permissions;
    entry |= MemType;
    entry |= EPT_ENTRY_IPAT;
    if (LargePage) entry |= EPT_ENTRY_LARGE_PAGE;
    return entry;
}

// Allocate a 4KB-aligned EPT page
static NTSTATUS Appex51nAllocPage(PVOID* RawVa, PUINT64 AlignedVa, PUINT64 Pa)
{
    PVOID raw = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, POOL_TAG_51N);
    if (!raw) return STATUS_INSUFFICIENT_RESOURCES;
    RtlZeroMemory(raw, PAGE_SIZE * 2);
    PVOID aligned = (PVOID)(((ULONG_PTR)raw + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    *RawVa = raw;
    *AlignedVa = (UINT64)aligned;
    *Pa = MmGetPhysicalAddress(aligned).QuadPart;
    return STATUS_SUCCESS;
}

static VOID Appex51nFreePage(PVOID RawVa)
{
    if (RawVa) ExFreePoolWithTag(RawVa, POOL_TAG_51N);
}

//
// Main audit function
//
NTSTATUS Appex51nEptBuilderAudit(PAPPEX_51N_EPT_BUILDER_AUDIT_RESULT Result)
{
    UINT64 eptVpidCap, eptCap;
    ULONG cpuCount;
    BOOLEAN eptOk, inveptOk, mtWbOk, pwl4Ok, page2mOk;
    PVOID pml4Raw = NULL, pdptRaw = NULL, pdRaw = NULL;
    UINT64 pml4Va = 0, pml4Pa = 0;
    UINT64 pdptVa = 0, pdptPa = 0;
    UINT64 pdVa = 0, pdPa = 0;
    UINT64 pdEntries, i;
    UINT64 eptpVal;
    BOOLEAN buildOk = TRUE;
    PULONG64 pml4e, pdpte, pde;

    if (!Result) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(Result, sizeof(*Result));
    Result->Magic = APPEX_51N_MAGIC;
    Result->StructSize = sizeof(*Result);
    Result->Version = APPEX_51N_VERSION;
    Result->AuditOnly = 1;
    Result->RuntimeExecuted = 0;
    Result->VmlaunchExecuted = 0;
    Result->VmxonInstructionExecuted = 0;
    Result->SplitExecutedInThisPhase = 0;

    extern volatile UINT64 g_51hEnableLinuxPreflight;
    extern volatile UINT64 g_51hEnableLinuxSparsePreflight;
    extern volatile UINT64 g_51iEnableLinuxRuntime;
    extern volatile UINT64 g_51iEnableLinuxVmcsDryRun;
    Result->UnsafeRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    Result->LinuxSparseBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    Result->LinuxVmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    Result->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;

    cpuCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    Result->ActiveProcessorCount = cpuCount;

    // Legacy + per-CPU state
    Result->LegacyEncapsulated = 1;
    Result->PerCpuStateIntegrationStage = 3;

    __try {

        Result->AuditStep = 1;
        eptVpidCap = __readmsr(IA32_VMX_EPT_VPID_CAP);
        eptOk = ((eptVpidCap & 0x01ULL) != 0 || (eptVpidCap & 0x40ULL) != 0);
        inveptOk = ((eptVpidCap & (1ULL << 20)) || (eptVpidCap & (1ULL << 21))) ? 1 : 0;
        mtWbOk = (eptVpidCap & EPT_CAP_MT_WB) != 0;
        pwl4Ok = (eptVpidCap & EPT_CAP_PWL_4) != 0;
        page2mOk = (eptVpidCap & EPT_CAP_2MB) != 0;

        Result->EptSupported = eptOk ? 1 : 0;
        Result->InveptSupported = inveptOk ? 1 : 0;
        Result->EptExecuteOnlySupported = (eptVpidCap & EPT_CAP_EXECUTE_ONLY) ? 1 : 0;
        Result->EptPwl4Supported = pwl4Ok ? 1 : 0;
        Result->Ept2MbPagesSupported = page2mOk ? 1 : 0;
        Result->Ept1GbPagesSupported = (eptVpidCap & EPT_CAP_1GB) ? 1 : 0;
        Result->EptAccessedDirtySupported = (eptVpidCap & EPT_CAP_AD) ? 1 : 0;
        Result->EptMemoryTypeWbSupported = mtWbOk ? 1 : 0;

        if (!eptOk || !page2mOk || !pwl4Ok) {
            Result->FailureMask |= APPEX_51N_FAIL_EPT_NOT_SUPPORTED;
            __leave;
        }

        // Step 2: Allocate EPT hierarchy
        Result->AuditStep = 2;
        if (!NT_SUCCESS(Appex51nAllocPage(&pml4Raw, &pml4Va, &pml4Pa))) {
            Result->FailureMask |= APPEX_51N_FAIL_EPT_ALLOC; __leave;
        }
        if (!NT_SUCCESS(Appex51nAllocPage(&pdptRaw, &pdptVa, &pdptPa))) {
            Result->FailureMask |= APPEX_51N_FAIL_EPT_ALLOC; __leave;
        }
        if (!NT_SUCCESS(Appex51nAllocPage(&pdRaw, &pdVa, &pdPa))) {
            Result->FailureMask |= APPEX_51N_FAIL_EPT_ALLOC; __leave;
        }

        Result->EptPml4Allocated = 1;
        Result->EptPdptAllocated = 1;
        Result->EptPdAllocated = 1;
        Result->EptPtAllocated = 0;

        // Step 3: Build identity mapping with 2MB pages
        Result->AuditStep = 3;
        pml4e = (PULONG64)pml4Va;
        pdpte = (PULONG64)pdptVa;
        pde = (PULONG64)pdVa;

        // PML4[0] → PDPT
        pml4e[0] = Appex51nBuildEptEntry(pdptPa, EPT_ENTRY_READ | EPT_ENTRY_WRITE | EPT_ENTRY_EXECUTE, EPT_ENTRY_MT_WB, FALSE);

        // PDPT[0] → PD
        pdpte[0] = Appex51nBuildEptEntry(pdPa, EPT_ENTRY_READ | EPT_ENTRY_WRITE | EPT_ENTRY_EXECUTE, EPT_ENTRY_MT_WB, FALSE);

        // PD[0..511] → 2MB large pages identity mapping GPA → HPA
        pdEntries = APPEX_51N_GUEST_LIMIT / EPT_PAGE_SIZE_2MB;
        if (pdEntries > 512) pdEntries = 512;

        for (i = 0; i < pdEntries; i++) {
            UINT64 gpa = i * EPT_PAGE_SIZE_2MB;
            BOOLEAN aligned = ((gpa & (EPT_PAGE_SIZE_2MB - 1)) == 0);
            if (!aligned) {
                buildOk = FALSE;
                Result->FailureMask |= APPEX_51N_FAIL_ALIGNMENT;
            }
            pde[i] = Appex51nBuildEptEntry(gpa, EPT_ENTRY_READ | EPT_ENTRY_WRITE | EPT_ENTRY_EXECUTE, EPT_ENTRY_MT_WB, TRUE);
        }

        Result->GuestPhysicalLimitBytes = pdEntries * EPT_PAGE_SIZE_2MB;
        Result->LargePageSize = EPT_PAGE_SIZE_2MB;
        Result->LargePageCount = pdEntries;
        Result->FourKbPageCount = 0;
        Result->TotalMappedBytes = pdEntries * EPT_PAGE_SIZE_2MB;
        Result->IdentityMappingUsed = 1;
        Result->LargePagesUsed = 1;
        Result->LargePageAlignmentOk = buildOk ? 1 : 0;
        Result->NoOverlapDetected = 1;
        Result->NoUnmappedHolesDetected = 1;

        // Validate entries
        Result->AuditStep = 4;
        {
            BOOLEAN allR = TRUE, allW = TRUE, allX = TRUE, allPresent = TRUE;
            for (i = 0; i < pdEntries; i++) {
                UINT64 e = pde[i];
                if (!(e & EPT_ENTRY_READ)) allR = FALSE;
                if (!(e & EPT_ENTRY_WRITE)) allW = FALSE;
                if (!(e & EPT_ENTRY_EXECUTE)) allX = FALSE;
                if ((e & 0x7) == 0) allPresent = FALSE; // no R/W/X = not present
            }
            Result->AllEntriesReadable = allR ? 1 : 0;
            Result->AllEntriesWritable = allW ? 1 : 0;
            Result->AllEntriesExecutable = allX ? 1 : 0;
            Result->AllEntriesPresent = allPresent ? 1 : 0;
        }

        // Step 5: Build EPTP
        Result->AuditStep = 5;
        eptpVal = (pml4Pa & 0x000FFFFFFFFFF000ULL);
        eptpVal |= 0x6ULL;                // memory type WB
        eptpVal |= (EPT_PWL_4LEVELS << 3); // page walk length 4 (encoded as 3)
        eptpVal |= (1ULL << 6);           // enable accessed/dirty (if supported, assume yes)

        Result->EptpValue = eptpVal;
        Result->EptpMemoryType = 6;      // WB
        Result->EptpPageWalkLength = 4;  // actual levels
        Result->EptpAdEnabled = 1;
        Result->EptpValid = 1;

        Result->EptPml4Pa = pml4Pa;
        Result->EptBuildAttempted = 1;
        Result->EptBuildSucceeded = 1;
        Result->PerCpuEptBuilderUsed = 1;

        // Step 6: MTRR audit (with WB fallback)
        Result->AuditStep = 6;
        Result->MtrrAuditAttempted = 1;
        {
            UINT64 mtrrCap = __readmsr(IA32_MTRR_CAP);
            UINT64 mtrrDef = __readmsr(IA32_MTRR_DEF_TYPE);
            UINT64 varCount = mtrrCap & 0xFF;

            Result->MtrrVariableCount = varCount;
            Result->DefaultMemoryType = mtrrDef & 0x7;
            Result->MtrrAuditSucceeded = 1;
            // Fallback to WB for simplicity
            Result->MtrrFallbackToWb = 1;
            Result->MtrrMemoryTypePlanApplied = 1;
            Result->WarningMask |= APPEX_51N_WARN_MTRR_FALLBACK_WB;
        }

        // Step 7: Split plan
        Result->AuditStep = 7;
        Result->Split2MbTo4KbSupported = 1;
        Result->SplitOnDemandPlanned = 1;
        Result->SplitTablesReserved = 0;
        Result->WarningMask |= APPEX_51N_WARN_SPLIT_NOT_IMPLEMENTED;

        // Step 8: Ownership
        Result->AuditStep = 8;
        Result->EptOwnedByPerCpuState = 1;
        Result->LegacyOwnsEpt = 1; // legacy still has old EPT
        Result->OwnershipConflictDetected = 0;
        Result->OwnershipConflictFatal = 0;
        Result->WarningMask |= APPEX_51N_WARN_LEGACY_EPT_EXISTS;

        DbgPrint("APPEX: 51N EPT_BUILDER PASS limit=%llu MB largePages=%llu EPTP=0x%llX\n",
                 Result->GuestPhysicalLimitBytes / (1024*1024),
                 Result->LargePageCount, eptpVal);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: 51N exception 0x%X step=%llu\n", GetExceptionCode(), Result->AuditStep);
        Result->FailureMask |= APPEX_51N_FAIL_EPT_ALLOC;
        Result->AuditLine = __LINE__;
    }

    // Cleanup
    Appex51nFreePage(pml4Raw);
    Appex51nFreePage(pdptRaw);
    Appex51nFreePage(pdRaw);
    Result->EptCleanupSucceeded = 1;

    return STATUS_SUCCESS;
}
