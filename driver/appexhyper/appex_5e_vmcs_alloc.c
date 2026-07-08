#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_5e_vmcs_alloc.h"
#include "inc/appex_hyperplatform_bridge.h"

#define MSR_IA32_FEATURE_CONTROL 0x3A
#define MSR_IA32_VMX_BASIC 0x480
#define CR4_VMXE (1ULL << 13)

static int g_5e_RuntimeEnabled = 0;
static int g_5e_FinalHardBlock = 1;

static void ClearResult(APPEX_5E_VMCS_ALLOC_RESULT* R)
{
    if (!R) return;
    RtlZeroMemory(R, sizeof(APPEX_5E_VMCS_ALLOC_RESULT));
    R->Version = 1; R->Size = (unsigned int)sizeof(APPEX_5E_VMCS_ALLOC_RESULT);
    R->FinalHardBlock = 1;
}

void Appex5eSetRuntimeEnabled(int en) { g_5e_RuntimeEnabled = en; g_5e_FinalHardBlock = en ? 0 : 1; }

int Appex5eVmcsAlloc(APPEX_5E_VMCS_ALLOC_RESULT* R, const APPEX_5E_VMCS_ALLOC_INPUT* In)
{
    // BOOTFAST-5E-BUILD-ID-PROVENANCE1: Save input BEFORE ClearResult to prevent
    // METHOD_BUFFERED zero-loss bug. Input values must be captured before
    // RtlZeroMemory in ClearResult destroys them.
    unsigned int savedRuntimeEnableOnce = In ? In->RuntimeEnableOnce : 0;
    unsigned int savedRequestedCycles = In ? In->RequestedCycles : 0;

    ClearResult(R);
    R->RuntimeEnabled = (unsigned int)g_5e_RuntimeEnabled;
    R->AdapterEntered = 1;
    R->BridgeEntered = AppexHyperPlatformBridgeIsCompiled() ? 1 : 0;
    R->FinalHardBlock = (unsigned int)g_5e_FinalHardBlock;
    R->CyclesRequested = savedRequestedCycles;
    R->RuntimeRequested = savedRuntimeEnableOnce;

    if (!g_5e_RuntimeEnabled || g_5e_FinalHardBlock) { R->BlockedByGate = 1; return 0; }
    R->ServiceEntered = 1; R->CyclesAttempted = 1;

    ULONG64 fc = __readmsr(MSR_IA32_FEATURE_CONTROL);
    if (!(fc & 0x01) || !(fc & 0x04)) { R->ErrorStage = 1; R->ErrorCode = (unsigned int)STATUS_HV_FEATURE_UNAVAILABLE; goto done; }

    ULONG64 vmxBasic = __readmsr(MSR_IA32_VMX_BASIC);
    R->VmxBasicRead = 1;
    ULONG32 revId = (ULONG32)(vmxBasic & 0x7FFFFFFF);
    R->VmxBasicRevisionId = revId;

    PHYSICAL_ADDRESS ha; ha.QuadPart = -1;
    void* vmxonRegion = MmAllocateContiguousMemory(PAGE_SIZE, ha);
    if (!vmxonRegion) { R->ErrorStage = 2; R->ErrorCode = (unsigned int)STATUS_INSUFFICIENT_RESOURCES; goto done; }
    ULONG64 vmxonPa = MmGetPhysicalAddress(vmxonRegion).QuadPart;
    if (vmxonPa & 0xFFF) { MmFreeContiguousMemory(vmxonRegion); R->ErrorStage = 3; goto done; }
    RtlZeroMemory(vmxonRegion, PAGE_SIZE);
    *(ULONG32*)vmxonRegion = revId;

    ULONG64 cr4 = __readcr4(); cr4 |= CR4_VMXE; __writecr4(cr4);
    R->VmxonAttempted = 1;
    unsigned char vs = 0;
    __try { vs = __vmx_on(&vmxonPa); } __except(EXCEPTION_EXECUTE_HANDLER) { vs = 2; }
    if (vs != 0) { cr4 &= ~CR4_VMXE; __writecr4(cr4); MmFreeContiguousMemory(vmxonRegion); R->ErrorStage = 4; R->ErrorCode = (unsigned int)vs; goto done; }
    R->VmxonSucceeded = 1;

    /* --- Allocate VMCS region --- */
    R->VmcsAllocAttempted = 1;
    R->VmcsRegionSize = PAGE_SIZE;

    void* vmcsRegion = MmAllocateContiguousMemory(PAGE_SIZE, ha);
    if (!vmcsRegion) { R->ErrorStage = 10; R->ErrorCode = (unsigned int)STATUS_INSUFFICIENT_RESOURCES; goto vmxoff; }

    ULONG64 vmcsPa = MmGetPhysicalAddress(vmcsRegion).QuadPart;
    R->VmcsRegionAligned4K = (vmcsPa & 0xFFF) ? 0 : 1;

    RtlZeroMemory(vmcsRegion, PAGE_SIZE);
    R->VmcsRegionZeroed = 1;

    *(ULONG32*)vmcsRegion = revId;
    R->VmcsRevisionWritten = 1;

    ULONG32 writtenRev = *(volatile ULONG32*)vmcsRegion;
    R->VmcsRevisionMatchesBasic = (writtenRev == revId) ? 1 : 0;

    ULONG32 abortInd = *(volatile ULONG32*)((ULONG_PTR)vmcsRegion + PAGE_SIZE - sizeof(ULONG32));
    R->VmcsAbortIndicatorZero = (abortInd == 0) ? 1 : 0;

    R->VmcsPhysicalCaptured = 1; /* captured successfully, but NOT passed to VMPTRLD */

    R->VmcsAllocSucceeded = 1;

    /* --- Free VMCS region before VMXOFF --- */
    R->VmcsFreeAttempted = 1;
    MmFreeContiguousMemory(vmcsRegion);
    R->VmcsFreeSucceeded = 1;

vmxoff:
    R->VmxoffAttempted = 1;
    __try { __vmx_off(); } __except(EXCEPTION_EXECUTE_HANDLER) { R->ErrorStage = 20; R->ErrorCode = (unsigned int)GetExceptionCode(); goto done; }
    R->VmxoffSucceeded = 1;
    cr4 &= ~CR4_VMXE; __writecr4(cr4);
    MmFreeContiguousMemory(vmxonRegion);
    R->CyclesSucceeded = 1;

done:
    R->CleanupAttempted = 1;
    R->CleanupSucceeded = (R->ErrorStage == 0) ? 1 : 0;
    g_5e_RuntimeEnabled = 0; g_5e_FinalHardBlock = 1;
    R->RuntimeEnabled = 0; R->FinalAllow = 0; R->FinalHardBlock = 1;
    return (R->ErrorStage == 0) ? 1 : 0;
}
