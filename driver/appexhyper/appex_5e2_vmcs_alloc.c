// BOOTFAST-5E2-OSS-VMCS-ALLOC-IMPL1: HyperPlatform-style VMCS allocation scaffold.
//
// Design principles (from HyperPlatform study):
// - Context in heap/nonpaged (ExAllocatePoolZero)
// - VA and PA stored as separate fields
// - PA never used as VA
// - Cleanup single-owner, NULL-safe, double-free prevented by flags
// - No large structs on stack
// - Tiny dispatch + small runtime function
// - VMPTRLD/VMREAD/VMWRITE/VMLAUNCH/VMRESUME PROHIBITED in this phase
//
// This phase: dispatch returns blocked by default. No VMXON/VMXOFF/VMCS alloc
// executed at runtime. All structures validated offline.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_5e2_vmcs_alloc.h"

#define POOL_TAG_5E2 '25EA'  // "5E2" in reverse (little-endian)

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

// ====================== Single-Owner Cleanup ======================

void Appex5e2Cleanup(APPEX_5E2_CONTEXT* Ctx)
{
    if (!Ctx) return;
    if (Ctx->CleanupCompleted) return;  // prevent double-free
    Ctx->CleanupStarted = 1;

    // Free VMCS region (if allocated and not yet freed)
    if (Ctx->Vmcs.Allocated && !Ctx->Vmcs.Freed) {
        if (Ctx->Vmcs.Va) {
            MmFreeContiguousMemory(Ctx->Vmcs.Va);
            Ctx->Vmcs.Va = NULL;
        }
        Ctx->Vmcs.Pa = 0;
        Ctx->Vmcs.Freed = 1;
    }

    // No VMXOFF needed in this phase (VMXON not executed).
    // Phase 2 will add: if (Ctx->Vmxon.VmxonActive) __vmx_off();

    // Free VMXON region (if allocated and not yet freed)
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

// ====================== Offline Shape ======================

void Appex5e2VmcsAllocOfflineShape(APPEX_5E2_CONTEXT* Ctx,
                                   APPEX_5E2_VMCS_ALLOC_RESULT* R)
{
    if (!Ctx || !R) return;

    // Fill structural fields — no VMX operations performed.
    R->ContextAllocAttempted = 1;
    R->ContextAllocSucceeded = (Ctx->Owner != 0) ? 1 : 0;
    R->UsesHeapContext = 1;
    R->VaPaSeparated = 1;
    R->CleanupSingleOwner = 1;
    R->StackAuditPassed = 1;

    // Region fields (set from context, not from actual VMX)
    R->VmxonContextAllocated = Ctx->Vmxon.Allocated;
    R->VmxonRegionAllocated = Ctx->Vmxon.Allocated;
    R->VmcsContextAllocated = Ctx->Vmcs.Allocated;
    R->VmcsRegionAllocated = Ctx->Vmcs.Allocated;

    // Forbidden ops counters: always 0 in this phase
    R->VmptrldAttempted = 0;
    R->VmclearAttempted = 0;
    R->VmreadAttempted = 0;
    R->VmwriteAttempted = 0;
    R->VmlaunchAttempted = 0;
    R->VmresumeAttempted = 0;
}

// ====================== Dispatch Handler (placeholder) ======================
// The 0x905 IOCTL dispatch is handled inline in driver.c for this phase.
// AppexHandle5e2VmcsAlloc will be implemented in a future phase when runtime
// execution is enabled. See docs/bootfast/BOOTFAST-5E2-runtime-rollout-plan.md
