#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_5a_vmxonoff.h"
#include "inc/appex_hyperplatform_bridge.h"

#define IA32_FEATURE_CONTROL 0x3A
#define IA32_VMX_BASIC 0x480
#define CR4_VMXE (1ULL << 13)

static int g_5a_RuntimeEnabled = 0;
static int g_5a_FinalAllow = 0;
static int g_5a_FinalHardBlock = 1;

static void
Appex5aClearResult(APPEX_5A_VMXONOFF_RESULT* Result)
{
    if (!Result) return;
    RtlZeroMemory(Result, sizeof(APPEX_5A_VMXONOFF_RESULT));
    Result->Version = 1;
    Result->Size = (unsigned int)sizeof(APPEX_5A_VMXONOFF_RESULT);
    Result->FinalHardBlock = 1;
}

static int
Appex5aIsVmxAvailable(void)
{
    ULONG64 featureControl = __readmsr(IA32_FEATURE_CONTROL);
    // Bit 0: lock bit
    if (!(featureControl & 0x01)) return 0;
    // Bit 2: enable VMXON outside SMX operation
    if (!(featureControl & 0x04)) return 0;
    return 1;
}

static int
Appex5aVmxonVmxoffOnce(APPEX_5A_VMXONOFF_RESULT* Result)
{
    Result->VmxonAttempted = 1;
    Result->ServiceEntered = 1;

    if (!Appex5aIsVmxAvailable()) {
        Result->ErrorStage = 1;
        Result->ErrorCode = (unsigned int)STATUS_HV_FEATURE_UNAVAILABLE;
        return 0;
    }

    ULONG64 vmxBasic = __readmsr(IA32_VMX_BASIC);
    ULONG32 revisionId = (ULONG32)(vmxBasic & 0x7FFFFFFF);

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
        Result->ErrorCode = (unsigned int)STATUS_UNSUCCESSFUL;
        return 0;
    }

    RtlZeroMemory(vmxonRegion, PAGE_SIZE);
    *(ULONG32*)vmxonRegion = revisionId;

    ULONG64 cr4 = __readcr4();
    cr4 |= CR4_VMXE;
    __writecr4(cr4);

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

    cr4 &= ~CR4_VMXE;
    __writecr4(cr4);

    MmFreeContiguousMemory(vmxonRegion);

    Result->CleanupAttempted = 1;
    Result->CleanupSucceeded = 1;
    return 1;
}

int
AppexHyperPlatformRuntime5aVmxonoffOnce(
    APPEX_5A_VMXONOFF_RESULT* Result)
{
    Appex5aClearResult(Result);

    Result->RuntimeEnabled = (unsigned int)g_5a_RuntimeEnabled;
    Result->AdapterEntered = 1;
    Result->BridgeEntered = AppexHyperPlatformBridgeIsCompiled() ? 1 : 0;
    Result->FinalAllow = (unsigned int)g_5a_FinalAllow;
    Result->FinalHardBlock = (unsigned int)g_5a_FinalHardBlock;

    if (g_5a_RuntimeEnabled == 0) {
        Result->BlockedByGate = 1;
        return 0;
    }

    if (g_5a_FinalHardBlock != 0) {
        Result->BlockedByGate = 1;
        return 0;
    }

    int success = Appex5aVmxonVmxoffOnce(Result);

    g_5a_RuntimeEnabled = 0;
    g_5a_FinalAllow = 0;
    g_5a_FinalHardBlock = 1;

    Result->RuntimeEnabled = 0;
    Result->FinalAllow = 0;
    Result->FinalHardBlock = 1;

    return success;
}

void
Appex5aVmxonoffSetRuntimeEnabled(int enabled)
{
    g_5a_RuntimeEnabled = enabled;
    g_5a_FinalAllow = 0;
    g_5a_FinalHardBlock = (enabled) ? 0 : 1;
}

int
Appex5aVmxonoffIsRuntimeEnabled(void)
{
    return g_5a_RuntimeEnabled;
}
