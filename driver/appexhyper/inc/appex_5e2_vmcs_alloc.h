#pragma once

// BOOTFAST-5E2-OSS-VMCS-ALLOC-IMPL1: HyperPlatform-style VMCS allocation scaffold.
// Replaces failed 5E (0x903) with heap-context, VA/PA-separated design.
// No runtime execution in this phase — dispatch returns blocked by default.

#ifdef __cplusplus
extern "C" {
#endif

#ifndef CTL_CODE
#define CTL_CODE(DeviceType, Function, Method, Access) (((DeviceType)<<16)|((Access)<<14)|((Function)<<2)|(Method))
#endif
#ifndef FILE_DEVICE_UNKNOWN
#define FILE_DEVICE_UNKNOWN 0x00000022
#endif
#ifndef METHOD_BUFFERED
#define METHOD_BUFFERED 0
#endif
#ifndef FILE_ANY_ACCESS
#define FILE_ANY_ACCESS 0
#endif

#define IOCTL_APPEX_5E2_VMCS_ALLOC CTL_CODE(FILE_DEVICE_UNKNOWN, 0x905, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define APPEX_5E2_MAX_CYCLES 1

typedef struct _APPEX_5E2_VMCS_ALLOC_INPUT {
    unsigned int Version;
    unsigned int Size;
    unsigned int RuntimeEnableOnce;
    unsigned int RequestedCycles;
    unsigned int Reserved0;
    unsigned int Reserved1;
} APPEX_5E2_VMCS_ALLOC_INPUT;

typedef struct _APPEX_5E2_VMCS_ALLOC_RESULT {
    unsigned int Version;
    unsigned int Size;

    unsigned int RuntimeRequested;
    unsigned int RuntimeEnabled;
    unsigned int BlockedByGate;

    unsigned int ServiceEntered;
    unsigned int AdapterEntered;
    unsigned int BridgeEntered;

    unsigned int ContextAllocAttempted;
    unsigned int ContextAllocSucceeded;
    unsigned int ContextFreed;

    unsigned int CyclesRequested;
    unsigned int CyclesAttempted;
    unsigned int CyclesSucceeded;

    unsigned int VmxonAttempted;
    unsigned int VmxonSucceeded;
    unsigned int VmxoffAttempted;
    unsigned int VmxoffSucceeded;

    unsigned int VmxonContextAllocated;
    unsigned int VmxonRegionAllocated;
    unsigned int VmxonRegionFreed;

    unsigned int VmcsContextAllocated;
    unsigned int VmcsRegionAllocated;
    unsigned int VmcsRegionFreed;

    unsigned int VmcsRegionSize;
    unsigned int VmcsRegionAligned4K;
    unsigned int VmcsRegionZeroed;
    unsigned int VmcsRevisionWritten;
    unsigned int VmcsRevisionMatchesBasic;
    unsigned int VmcsAbortIndicatorZero;
    unsigned int VmcsVirtualCaptured;
    unsigned int VmcsPhysicalCaptured;

    unsigned int VmptrldAttempted;
    unsigned int VmclearAttempted;
    unsigned int VmreadAttempted;
    unsigned int VmwriteAttempted;
    unsigned int VmlaunchAttempted;
    unsigned int VmresumeAttempted;

    unsigned int CleanupAttempted;
    unsigned int CleanupSucceeded;
    unsigned int CleanupSingleOwner;

    unsigned int StackAuditPassed;
    unsigned int UsesHeapContext;
    unsigned int VaPaSeparated;

    unsigned int FinalAllow;
    unsigned int FinalHardBlock;

    unsigned int ErrorStage;
    unsigned int ErrorCode;
    unsigned int ReservedOut0;
    unsigned int ReservedOut1;
} APPEX_5E2_VMCS_ALLOC_RESULT;

typedef struct _APPEX_5E2_VMCS_ALLOC_INPUT* PAPPEX_5E2_VMCS_ALLOC_INPUT;
typedef struct _APPEX_5E2_VMCS_ALLOC_RESULT* PAPPEX_5E2_VMCS_ALLOC_RESULT;

// Heap-based context for VMXON and VMCS regions (HyperPlatform pattern).
// Never declared on stack — always allocated via ExAllocatePoolZero.
typedef struct _APPEX_5E2_REGION {
    void* Va;
    unsigned long long Pa;
    unsigned int Size;
    unsigned int RevisionId;
    unsigned int Allocated;
    unsigned int Freed;
} APPEX_5E2_REGION;

typedef struct _APPEX_5E2_CONTEXT {
    APPEX_5E2_REGION Vmxon;
    APPEX_5E2_REGION Vmcs;
    unsigned int CleanupStarted;
    unsigned int CleanupCompleted;
    unsigned int Owner;
    unsigned int Reserved;
} APPEX_5E2_CONTEXT;

// === Function prototypes ===

// Fill result struct with FAIL-BLOCKED indicators (safe default dispatch).
void Appex5e2FillBlocked(APPEX_5E2_VMCS_ALLOC_RESULT* Result);

// Allocate and initialize heap context (no VMX operations).
NTSTATUS Appex5e2AllocateContext(APPEX_5E2_CONTEXT** CtxOut);

// Single-owner cleanup: free VMCS, VMXOFF, free VMXON, free context.
void Appex5e2Cleanup(APPEX_5E2_CONTEXT* Ctx);

// Main alloc+validate function — allocates context, VMXON region, VMCS region.
// No VMXON/VMXOFF execution. Validates structures offline.
// Called from driver.c dispatch for IOCTL 0x905.
void Appex5e2VmcsAllocImpl(APPEX_5E2_VMCS_ALLOC_RESULT* Result,
                           unsigned int runtimeEnableOnce,
                           unsigned int requestedCycles);

// Offline shape validation — fills structural fields without VMX.
void Appex5e2VmcsAllocOfflineShape(APPEX_5E2_CONTEXT* Ctx,
                                   APPEX_5E2_VMCS_ALLOC_RESULT* Result);

// Full dispatch handler — currently handled inline in driver.c.
// Will be extracted here in a future runtime phase.
// See docs/bootfast/BOOTFAST-5E2-runtime-rollout-plan.md

#ifdef __cplusplus
}
#endif
