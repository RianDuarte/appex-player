#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_5b_vmxon_state.h"
#include "inc/appex_hyperplatform_bridge.h"

#define IA32_FEATURE_CONTROL 0x3A
#define IA32_VMX_BASIC 0x480
#define CR4_VMXE (1ULL << 13)

static int g_5b_RuntimeEnabled = 0;
static int g_5b_FinalAllow = 0;
static int g_5b_FinalHardBlock = 1;

static void
Appex5bClearResult(APPEX_5B_VMXON_STATE_RESULT* Result)
{
    if (!Result) return;
    RtlZeroMemory(Result, sizeof(APPEX_5B_VMXON_STATE_RESULT));
    Result->Version = 1;
    Result->Size = (unsigned int)sizeof(APPEX_5B_VMXON_STATE_RESULT);
    Result->FinalHardBlock = 1;
}

void
Appex5bSetRuntimeEnabled(int enabled)
{
    g_5b_RuntimeEnabled = enabled;
    g_5b_FinalAllow = 0;
    g_5b_FinalHardBlock = (enabled) ? 0 : 1;
}

static void
Appex5bCpuid(unsigned int leaf, unsigned int subleaf,
    unsigned int* a, unsigned int* b, unsigned int* c, unsigned int* d)
{
    int info[4] = {0, 0, 0, 0};
    __cpuidex(info, (int)leaf, (int)subleaf);
    if (a) *a = (unsigned int)info[0];
    if (b) *b = (unsigned int)info[1];
    if (c) *c = (unsigned int)info[2];
    if (d) *d = (unsigned int)info[3];
}

int
Appex5bVmxonStateOnce(APPEX_5B_VMXON_STATE_RESULT* Result)
{
    Result->ServiceEntered = 1;
    Result->CyclesAttempted = 1;

    /* ---- CPUID before VMXON ---- */
    unsigned int cpuLeaf1Ecx = 0;
    Appex5bCpuid(1, 0, 0, 0, &cpuLeaf1Ecx, 0);
    Result->CpuidBeforeChecked = 1;
    Result->VmxCpuidBitPresent = (cpuLeaf1Ecx >> 5) & 1;

    /* ---- Read IA32_FEATURE_CONTROL ---- */
    Result->FeatureControlRead = 1;
    ULONG64 fc = __readmsr(IA32_FEATURE_CONTROL);
    Result->FeatureControlLocked = (fc & 0x01) ? 1 : 0;
    Result->FeatureControlVmxOutsideSmx = (fc & 0x04) ? 1 : 0;

    if (!(fc & 0x01) || !(fc & 0x04)) {
        Result->ErrorStage = 1;
        Result->ErrorCode = (unsigned int)STATUS_HV_FEATURE_UNAVAILABLE;
        return 0;
    }

    /* ---- Read IA32_VMX_BASIC ---- */
    ULONG64 vmxBasic = __readmsr(IA32_VMX_BASIC);
    Result->VmxBasicRead = 1;
    ULONG32 revisionId = (ULONG32)(vmxBasic & 0x7FFFFFFF);
    Result->VmxBasicRevisionId = revisionId;
    ULONG32 memType = (ULONG32)((vmxBasic >> 50) & 0x0F);
    Result->VmxBasicMemoryType = memType;
    Result->VmxBasicMemoryTypeValid = (memType == 6) ? 1 : 0;

    /* ---- Allocate VMXON region ---- */
    PHYSICAL_ADDRESS highestAddr;
    highestAddr.QuadPart = -1;
    void* vmxonRegion = MmAllocateContiguousMemory(PAGE_SIZE, highestAddr);
    if (!vmxonRegion) {
        Result->ErrorStage = 2;
        Result->ErrorCode = (unsigned int)STATUS_INSUFFICIENT_RESOURCES;
        return 0;
    }

    PHYSICAL_ADDRESS physAddr = MmGetPhysicalAddress(vmxonRegion);
    ULONG64 vmxonPa = physAddr.QuadPart;

    if (vmxonPa & 0xFFF) {
        MmFreeContiguousMemory(vmxonRegion);
        Result->ErrorStage = 3;
        return 0;
    }

    RtlZeroMemory(vmxonRegion, PAGE_SIZE);
    *(ULONG32*)vmxonRegion = revisionId;

    /* ---- VMXON ---- */
    ULONG64 cr4 = __readcr4();
    cr4 |= CR4_VMXE;
    __writecr4(cr4);

    Result->VmxonAttempted = 1;
    unsigned char vmxStatus = 0;
    __try {
        vmxStatus = __vmx_on(&vmxonPa);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        vmxStatus = 2;
    }

    if (vmxStatus != 0) {
        cr4 &= ~CR4_VMXE;
        __writecr4(cr4);
        MmFreeContiguousMemory(vmxonRegion);
        Result->ErrorStage = 4;
        Result->ErrorCode = (unsigned int)vmxStatus;
        return 0;
    }
    Result->VmxonSucceeded = 1;

    /* ---- Validations during VMXON window ---- */
    unsigned int cpuLeaf1EcxPost = 0;
    Appex5bCpuid(1, 0, 0, 0, &cpuLeaf1EcxPost, 0);
    Result->CpuidAfterChecked = 1;
    /* HypervisorPresent bit (bit 31) should NOT be set while in VMX root */
    Result->HypervisorBitUnexpected = (cpuLeaf1EcxPost >> 31) & 1;

    /* ---- VMXOFF ---- */
    Result->VmxoffAttempted = 1;
    __try {
        __vmx_off();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->ErrorStage = 10;
        Result->ErrorCode = (unsigned int)GetExceptionCode();
        MmFreeContiguousMemory(vmxonRegion);
        return 0;
    }
    Result->VmxoffSucceeded = 1;

    /* ---- Cleanup ---- */
    cr4 &= ~CR4_VMXE;
    __writecr4(cr4);
    MmFreeContiguousMemory(vmxonRegion);

    Result->CyclesSucceeded = 1;
    Result->CleanupAttempted = 1;
    Result->CleanupSucceeded = 1;
    return 1;
}

int
Appex5bVmxonState(APPEX_5B_VMXON_STATE_RESULT* Result)
{
    Appex5bClearResult(Result);

    Result->RuntimeEnabled = (unsigned int)g_5b_RuntimeEnabled;
    Result->AdapterEntered = 1;
    Result->BridgeEntered = AppexHyperPlatformBridgeIsCompiled() ? 1 : 0;
    Result->FinalAllow = (unsigned int)g_5b_FinalAllow;
    Result->FinalHardBlock = (unsigned int)g_5b_FinalHardBlock;

    if (g_5b_RuntimeEnabled == 0) {
        Result->BlockedByGate = 1;
        return 0;
    }
    if (g_5b_FinalHardBlock != 0) {
        Result->BlockedByGate = 1;
        return 0;
    }

    int success = Appex5bVmxonStateOnce(Result);

    g_5b_RuntimeEnabled = 0;
    g_5b_FinalAllow = 0;
    g_5b_FinalHardBlock = 1;

    Result->RuntimeEnabled = 0;
    Result->FinalAllow = 0;
    Result->FinalHardBlock = 1;

    return success;
}
