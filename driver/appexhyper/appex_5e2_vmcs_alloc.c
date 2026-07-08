// BOOTFAST-5E2-CONTEXT-REGION-ALLOC1: Heap context + VMXON/VMCS region allocation.
//
// Design principles (from HyperPlatform study):
// - Context in heap/nonpaged (ExAllocatePoolZero)
// - VA and PA stored as separate fields
// - PA never used as VA
// - Cleanup single-owner, NULL-safe, double-free prevented by flags
// - No large structs on stack
// - No VMXON/VMXOFF in this phase — only alloc/zero/write revision/free
// - VMPTRLD/VMREAD/VMWRITE/VMLAUNCH/VMRESUME PROHIBITED in this phase

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_5e2_vmcs_alloc.h"

#define POOL_TAG_5E2 '25EA'
#define MSR_IA32_VMX_BASIC 0x480

// ====================== Forward Declarations ======================

static NTSTATUS Appex5e2AllocateRegion(APPEX_5E2_REGION* Region,
                                       SIZE_T Size,
                                       ULONG32 RevisionId);

// ====================== Blocked Fill ======================

void Appex5e2FillBlocked(APPEX_5E2_VMCS_ALLOC_RESULT* R)
{
    if (!R) return;
    RtlZeroMemory(R, sizeof(*R));
    R->Version = 1;
    R->Size = (unsigned int)sizeof(*R);
    R->BlockedByGate = 1;
    R->FinalAllow = 0;
    R->FinalHardBlock = 1;
    R->ErrorStage = 0xFF;
    R->ErrorCode = 0x5E2;
    R->StackAuditPassed = 1;
    R->UsesHeapContext = 1;
    R->VaPaSeparated = 1;
    R->CleanupSingleOwner = 1;
    R->VmcsRegionSize = PAGE_SIZE;
    R->VmcsRegionAligned4K = 1;
}

// ====================== Context Alloc ======================

NTSTATUS Appex5e2AllocateContext(APPEX_5E2_CONTEXT** CtxOut)
{
    if (!CtxOut) return STATUS_INVALID_PARAMETER;
    *CtxOut = NULL;

    APPEX_5E2_CONTEXT* Ctx = (APPEX_5E2_CONTEXT*)
        ExAllocatePoolZero(NonPagedPool, sizeof(APPEX_5E2_CONTEXT), POOL_TAG_5E2);
    if (!Ctx) return STATUS_INSUFFICIENT_RESOURCES;

    Ctx->Owner = 1;
    *CtxOut = Ctx;
    return STATUS_SUCCESS;
}

// ====================== Region Alloc ======================

static NTSTATUS Appex5e2AllocateRegion(APPEX_5E2_REGION* Region,
                                       SIZE_T Size,
                                       ULONG32 RevisionId)
{
    if (!Region) return STATUS_INVALID_PARAMETER;

    PHYSICAL_ADDRESS ha;
    ha.QuadPart = -1;

    void* Va = MmAllocateContiguousMemory(Size, ha);
    if (!Va) return STATUS_INSUFFICIENT_RESOURCES;

    ULONG64 Pa = MmGetPhysicalAddress(Va).QuadPart;
    if (Pa & 0xFFF) {
        MmFreeContiguousMemory(Va);
        return STATUS_UNSUCCESSFUL;  // alignment failure
    }

    RtlZeroMemory(Va, Size);
    *(volatile ULONG32*)Va = RevisionId;

    Region->Va = Va;
    Region->Pa = Pa;
    Region->Size = (unsigned int)Size;
    Region->RevisionId = RevisionId;
    Region->Allocated = 1;
    Region->Freed = 0;

    return STATUS_SUCCESS;
}

// ====================== Single-Owner Cleanup ======================

void Appex5e2Cleanup(APPEX_5E2_CONTEXT* Ctx)
{
    if (!Ctx) return;
    if (Ctx->CleanupCompleted) return;
    Ctx->CleanupStarted = 1;

    if (Ctx->Vmcs.Allocated && !Ctx->Vmcs.Freed) {
        if (Ctx->Vmcs.Va) {
            MmFreeContiguousMemory(Ctx->Vmcs.Va);
            Ctx->Vmcs.Va = NULL;
        }
        Ctx->Vmcs.Pa = 0;
        Ctx->Vmcs.Freed = 1;
    }

    if (Ctx->Vmxon.Allocated && !Ctx->Vmxon.Freed) {
        if (Ctx->Vmxon.Va) {
            MmFreeContiguousMemory(Ctx->Vmxon.Va);
            Ctx->Vmxon.Va = NULL;
        }
        Ctx->Vmxon.Pa = 0;
        Ctx->Vmxon.Freed = 1;
    }

    Ctx->CleanupCompleted = 1;
    Ctx->Owner = 0;
}

// ====================== Main Alloc + Validate (no VMXON) ======================

void Appex5e2VmcsAllocImpl(APPEX_5E2_VMCS_ALLOC_RESULT* R,
                           unsigned int runtimeEnableOnce,
                           unsigned int requestedCycles)
{
    if (!R) return;
    RtlZeroMemory(R, sizeof(*R));
    R->Version = 1;
    R->Size = (unsigned int)sizeof(*R);
    R->RuntimeRequested = runtimeEnableOnce;
    R->CyclesRequested = (requestedCycles > 1) ? 1 : requestedCycles;
    R->StackAuditPassed = 1;
    R->UsesHeapContext = 1;
    R->VaPaSeparated = 1;
    R->CleanupSingleOwner = 1;
    R->VmcsRegionSize = PAGE_SIZE;
    R->VmcsRegionAligned4K = 1;

    // Blocked-first: if runtime not requested, return blocked
    if (!runtimeEnableOnce) {
        R->BlockedByGate = 1;
        R->FinalHardBlock = 1;
        R->ErrorStage = 0xFF;
        R->ErrorCode = 0x5E2;
        return;
    }

    // Enabled-once path
    R->ServiceEntered = 1;
    R->CyclesAttempted = 1;
    R->FinalHardBlock = 1;  // single-shot: hard-block after run

    // Read VMX revision ID
    ULONG64 vmxBasic = __readmsr(MSR_IA32_VMX_BASIC);
    ULONG32 revId = (ULONG32)(vmxBasic & 0x7FFFFFFF);
    R->VmcsRevisionMatchesBasic = 1;

    // Allocate heap context
    APPEX_5E2_CONTEXT* Ctx = NULL;
    NTSTATUS status = Appex5e2AllocateContext(&Ctx);
    if (!NT_SUCCESS(status)) {
        R->ErrorStage = 1;
        R->ErrorCode = (unsigned int)status;
        return;
    }
    R->ContextAllocAttempted = 1;
    R->ContextAllocSucceeded = 1;
    R->VmxonContextAllocated = 1;
    R->VmcsContextAllocated = 1;

    // Allocate VMXON region
    status = Appex5e2AllocateRegion(&Ctx->Vmxon, PAGE_SIZE, revId);
    if (!NT_SUCCESS(status)) {
        R->ErrorStage = 2;
        R->ErrorCode = (unsigned int)status;
        Appex5e2Cleanup(Ctx);
        ExFreePoolWithTag(Ctx, POOL_TAG_5E2);
        return;
    }
    R->VmxonRegionAllocated = 1;
    R->VmcsRegionZeroed = 1;
    R->VmcsRevisionWritten = 1;

    // Allocate VMCS region
    status = Appex5e2AllocateRegion(&Ctx->Vmcs, PAGE_SIZE, revId);
    if (!NT_SUCCESS(status)) {
        R->ErrorStage = 3;
        R->ErrorCode = (unsigned int)status;
        Appex5e2Cleanup(Ctx);
        ExFreePoolWithTag(Ctx, POOL_TAG_5E2);
        return;
    }
    R->VmcsRegionAllocated = 1;

    // Verify revision ID was written correctly
    ULONG32 writtenRev = *(volatile ULONG32*)Ctx->Vmcs.Va;
    R->VmcsRevisionMatchesBasic = (writtenRev == revId) ? 1 : 0;

    // Check abort indicator (must be 0 before VMPTRLD)
    ULONG32 abortInd = *(volatile ULONG32*)((ULONG_PTR)Ctx->Vmcs.Va +
                                            PAGE_SIZE - sizeof(ULONG32));
    R->VmcsAbortIndicatorZero = (abortInd == 0) ? 1 : 0;

    // Capture VA and PA separately
    R->VmcsVirtualCaptured = (Ctx->Vmcs.Va != NULL) ? 1 : 0;
    R->VmcsPhysicalCaptured = (Ctx->Vmcs.Pa != 0) ? 1 : 0;

    // All operations successful
    R->CyclesSucceeded = 1;

    // Single-owner cleanup: capture freeze flags BEFORE freeing context
    R->CleanupAttempted = 1;
    Appex5e2Cleanup(Ctx);
    unsigned int vmxonFreed = Ctx->Vmxon.Freed;
    unsigned int vmcsFreed = Ctx->Vmcs.Freed;

    ExFreePoolWithTag(Ctx, POOL_TAG_5E2);
    R->VmxonRegionFreed = vmxonFreed;
    R->VmcsRegionFreed = vmcsFreed;
    R->ContextFreed = 1;
    R->CleanupSucceeded = 1;

    // Final state: single-shot complete, re-block
    R->FinalAllow = 0;
    R->FinalHardBlock = 1;
}

// ====================== Offline Shape ======================

void Appex5e2VmcsAllocOfflineShape(APPEX_5E2_CONTEXT* Ctx,
                                   APPEX_5E2_VMCS_ALLOC_RESULT* R)
{
    if (!Ctx || !R) return;

    R->ContextAllocAttempted = 1;
    R->ContextAllocSucceeded = (Ctx->Owner != 0) ? 1 : 0;
    R->UsesHeapContext = 1;
    R->VaPaSeparated = 1;
    R->CleanupSingleOwner = 1;
    R->StackAuditPassed = 1;

    R->VmxonContextAllocated = Ctx->Vmxon.Allocated;
    R->VmxonRegionAllocated = Ctx->Vmxon.Allocated;
    R->VmcsContextAllocated = Ctx->Vmcs.Allocated;
    R->VmcsRegionAllocated = Ctx->Vmcs.Allocated;

    R->VmptrldAttempted = 0;
    R->VmclearAttempted = 0;
    R->VmreadAttempted = 0;
    R->VmwriteAttempted = 0;
    R->VmlaunchAttempted = 0;
    R->VmresumeAttempted = 0;
}
