#pragma once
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

#define IOCTL_APPEX_5E_VMCS_ALLOC CTL_CODE(FILE_DEVICE_UNKNOWN, 0x903, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define APPEX_5E_MAX_CYCLES 1

typedef struct _APPEX_5E_VMCS_ALLOC_INPUT {
    unsigned int Version;
    unsigned int Size;
    unsigned int RuntimeEnableOnce;
    unsigned int RequestedCycles;
    unsigned int Reserved0;
    unsigned int Reserved1;
} APPEX_5E_VMCS_ALLOC_INPUT;

typedef struct _APPEX_5E_VMCS_ALLOC_RESULT {
    unsigned int Version;
    unsigned int Size;
    unsigned int RuntimeRequested;
    unsigned int RuntimeEnabled;
    unsigned int BlockedByGate;
    unsigned int ServiceEntered;
    unsigned int AdapterEntered;
    unsigned int BridgeEntered;
    unsigned int CyclesRequested;
    unsigned int CyclesAttempted;
    unsigned int CyclesSucceeded;
    unsigned int VmxonAttempted;
    unsigned int VmxonSucceeded;
    unsigned int VmxoffAttempted;
    unsigned int VmxoffSucceeded;
    unsigned int VmptrldAttempted;
    unsigned int VmclearAttempted;
    unsigned int VmreadAttempted;
    unsigned int VmwriteAttempted;
    unsigned int VmlaunchAttempted;
    unsigned int VmresumeAttempted;
    unsigned int VmxBasicRead;
    unsigned int VmxBasicRevisionId;
    unsigned int VmcsAllocAttempted;
    unsigned int VmcsAllocSucceeded;
    unsigned int VmcsRegionSize;
    unsigned int VmcsRegionAligned4K;
    unsigned int VmcsRegionZeroed;
    unsigned int VmcsRevisionWritten;
    unsigned int VmcsRevisionMatchesBasic;
    unsigned int VmcsAbortIndicatorZero;
    unsigned int VmcsPhysicalCaptured;
    unsigned int VmcsFreeAttempted;
    unsigned int VmcsFreeSucceeded;
    unsigned int CleanupAttempted;
    unsigned int CleanupSucceeded;
    unsigned int FinalAllow;
    unsigned int FinalHardBlock;
    unsigned int ErrorStage;
    unsigned int ErrorCode;
    unsigned int Reserved0;
    unsigned int Reserved1;
} APPEX_5E_VMCS_ALLOC_RESULT;

typedef struct _APPEX_5E_VMCS_ALLOC_INPUT* PAPPEX_5E_VMCS_ALLOC_INPUT;
typedef struct _APPEX_5E_VMCS_ALLOC_RESULT* PAPPEX_5E_VMCS_ALLOC_RESULT;

// BOOTFAST-5E2-FAIL-BLOCKED1: Fill 5E result struct with FAIL-BLOCKED indicators.
// Sets runtime-blocked flags, error stage/code, and hard-block final state.
// Does NOT call ClearResult — no input struct dependency required.
static __inline void AppexFill5eFailBlocked(void* ResultBuffer)
{
    if (!ResultBuffer) return;
    PAPPEX_5E_VMCS_ALLOC_RESULT r = (PAPPEX_5E_VMCS_ALLOC_RESULT)ResultBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Version = 1;
    r->Size = sizeof(*r);
    r->RuntimeEnabled = 0;
    r->BlockedByGate = 1;
    r->AdapterEntered = 0;
    r->BridgeEntered = 0;
    r->FinalAllow = 0;
    r->FinalHardBlock = 1;
    r->ErrorStage = 0xFF;
    r->ErrorCode = 0x5E2;
}

#ifdef __cplusplus
}
#endif
