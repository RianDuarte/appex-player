#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_5c_vmxon_controls.h"
#include "inc/appex_hyperplatform_bridge.h"

#define MSR_IA32_FEATURE_CONTROL  0x3A
#define MSR_IA32_VMX_BASIC        0x480
#define MSR_IA32_VMX_PINBASED_CTLS  0x481
#define MSR_IA32_VMX_PROCBASED_CTLS 0x482
#define MSR_IA32_VMX_EXIT_CTLS      0x483
#define MSR_IA32_VMX_ENTRY_CTLS     0x484
#define MSR_IA32_VMX_MISC           0x485
#define MSR_IA32_VMX_CR0_FIXED0     0x486
#define MSR_IA32_VMX_CR0_FIXED1     0x487
#define MSR_IA32_VMX_CR4_FIXED0     0x488
#define MSR_IA32_VMX_CR4_FIXED1     0x489
#define MSR_IA32_VMX_VMCS_ENUM      0x48A
#define MSR_IA32_VMX_PROCBASED_CTLS2 0x48B
#define MSR_IA32_VMX_EPT_VPID_CAP   0x48C
#define MSR_IA32_VMX_TRUE_PINBASED_CTLS  0x48D
#define MSR_IA32_VMX_TRUE_PROCBASED_CTLS 0x48E
#define MSR_IA32_VMX_TRUE_EXIT_CTLS      0x48F
#define MSR_IA32_VMX_TRUE_ENTRY_CTLS     0x490
#define MSR_IA32_VMX_VMFUNC              0x491

#define CR4_VMXE (1ULL << 13)

static int g_5c_RuntimeEnabled = 0;
static int g_5c_FinalAllow = 0;
static int g_5c_FinalHardBlock = 1;

static void
Appex5cClearResult(APPEX_5C_VMXON_CONTROLS_RESULT* R)
{
    if (!R) return;
    RtlZeroMemory(R, sizeof(APPEX_5C_VMXON_CONTROLS_RESULT));
    R->Version = 1;
    R->Size = (unsigned int)sizeof(APPEX_5C_VMXON_CONTROLS_RESULT);
    R->FinalHardBlock = 1;
}

void
Appex5cSetRuntimeEnabled(int enabled)
{
    g_5c_RuntimeEnabled = enabled;
    g_5c_FinalAllow = 0;
    g_5c_FinalHardBlock = (enabled) ? 0 : 1;
}

static void
Appex5cCpuid(unsigned int leaf, unsigned int subleaf,
    unsigned int* a, unsigned int* b, unsigned int* c, unsigned int* d)
{
    int info[4] = {0,0,0,0};
    __cpuidex(info, (int)leaf, (int)subleaf);
    if (a) *a = (unsigned int)info[0];
    if (b) *b = (unsigned int)info[1];
    if (c) *c = (unsigned int)info[2];
    if (d) *d = (unsigned int)info[3];
}

static unsigned int
Appex5cApplyMask(unsigned int desired, unsigned long long capMsr)
{
    unsigned int allowed0 = (unsigned int)(capMsr & 0xFFFFFFFF);
    unsigned int allowed1 = (unsigned int)((capMsr >> 32) & 0xFFFFFFFF);
    return (desired & allowed1) | allowed0;
}

int
Appex5cVmxonControls(APPEX_5C_VMXON_CONTROLS_RESULT* R,
    const APPEX_5C_VMXON_CONTROLS_INPUT* In)
{
    Appex5cClearResult(R);
    R->RuntimeEnabled = (unsigned int)g_5c_RuntimeEnabled;
    R->AdapterEntered = 1;
    R->BridgeEntered = AppexHyperPlatformBridgeIsCompiled() ? 1 : 0;
    R->FinalAllow = (unsigned int)g_5c_FinalAllow;
    R->FinalHardBlock = (unsigned int)g_5c_FinalHardBlock;

    R->CyclesRequested = (In) ? In->RequestedCycles : 0;
    R->RuntimeRequested = (In) ? In->RuntimeEnableOnce : 0;

    if (g_5c_RuntimeEnabled == 0) { R->BlockedByGate = 1; return 0; }
    if (g_5c_FinalHardBlock != 0) { R->BlockedByGate = 1; return 0; }

    R->ServiceEntered = 1;
    R->CyclesAttempted = 1;

    /* CPUID check */
    unsigned int leaf1Ecx = 0;
    Appex5cCpuid(1, 0, 0, 0, &leaf1Ecx, 0);
    R->CpuidChecked = 1;
    R->VmxCpuidBitPresent = (leaf1Ecx >> 5) & 1;
    R->HypervisorBitUnexpected = (leaf1Ecx >> 31) & 1;

    /* IA32_FEATURE_CONTROL */
    ULONG64 fc = __readmsr(MSR_IA32_FEATURE_CONTROL);
    R->FeatureControlRead = 1;
    R->FeatureControlLocked = (fc & 0x01) ? 1 : 0;
    R->FeatureControlVmxOutsideSmx = (fc & 0x04) ? 1 : 0;
    if (!(fc & 0x01) || !(fc & 0x04)) {
        R->ErrorStage = 1;
        R->ErrorCode = (unsigned int)STATUS_HV_FEATURE_UNAVAILABLE;
        goto done;
    }

    /* IA32_VMX_BASIC */
    ULONG64 vmxBasic = __readmsr(MSR_IA32_VMX_BASIC);
    R->VmxBasicRead = 1;
    R->VmxBasicRevisionId = (unsigned int)(vmxBasic & 0x7FFFFFFF);
    R->VmxBasicMemoryType = (unsigned int)((vmxBasic >> 50) & 0x0F);
    R->VmxBasicMemoryTypeValid = (R->VmxBasicMemoryType == 6) ? 1 : 0;
    R->TrueControlsAvailable = (vmxBasic >> 55) & 1;

    /* Allocate VMXON region */
    PHYSICAL_ADDRESS ha; ha.QuadPart = -1;
    void* vmxonRegion = MmAllocateContiguousMemory(PAGE_SIZE, ha);
    if (!vmxonRegion) { R->ErrorStage = 2; R->ErrorCode = (unsigned int)STATUS_INSUFFICIENT_RESOURCES; goto done; }
    PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(vmxonRegion);
    ULONG64 vmxonPa = pa.QuadPart;
    if (vmxonPa & 0xFFF) { MmFreeContiguousMemory(vmxonRegion); R->ErrorStage = 3; goto done; }
    RtlZeroMemory(vmxonRegion, PAGE_SIZE);
    *(ULONG32*)vmxonRegion = R->VmxBasicRevisionId;

    /* VMXON */
    ULONG64 cr4 = __readcr4(); cr4 |= CR4_VMXE; __writecr4(cr4);
    R->VmxonAttempted = 1;
    unsigned char vs = 0;
    __try { vs = __vmx_on(&vmxonPa); } __except(EXCEPTION_EXECUTE_HANDLER) { vs = 2; }
    if (vs != 0) { cr4 &= ~CR4_VMXE; __writecr4(cr4); MmFreeContiguousMemory(vmxonRegion); R->ErrorStage = 4; R->ErrorCode = (unsigned int)vs; goto done; }
    R->VmxonSucceeded = 1;

    /* --- Read VMX capability MSRs --- */
    ULONG64 pinbased  = __readmsr(MSR_IA32_VMX_PINBASED_CTLS);   R->PinbasedRead = 1;
    ULONG64 procbased = __readmsr(MSR_IA32_VMX_PROCBASED_CTLS);  R->ProcbasedRead = 1;
    ULONG64 exitCtls  = __readmsr(MSR_IA32_VMX_EXIT_CTLS);       R->ExitCtlsRead = 1;
    ULONG64 entryCtls = __readmsr(MSR_IA32_VMX_ENTRY_CTLS);      R->EntryCtlsRead = 1;
    ULONG64 misc      = __readmsr(MSR_IA32_VMX_MISC);            R->MiscRead = 1;
    ULONG64 cr0f0     = __readmsr(MSR_IA32_VMX_CR0_FIXED0);      R->Cr0FixedRead = 1;
    ULONG64 cr0f1     = __readmsr(MSR_IA32_VMX_CR0_FIXED1);      R->Cr0FixedRead = 1;
    ULONG64 cr4f0     = __readmsr(MSR_IA32_VMX_CR4_FIXED0);      R->Cr4FixedRead = 1;
    ULONG64 cr4f1     = __readmsr(MSR_IA32_VMX_CR4_FIXED1);      R->Cr4FixedRead = 1;
    ULONG64 vmcsEnum  = __readmsr(MSR_IA32_VMX_VMCS_ENUM);       R->VmcsEnumRead = 1;
    ULONG64 procbased2 = 0;  R->Procbased2Read = 0;
    procbased2 = __readmsr(MSR_IA32_VMX_PROCBASED_CTLS2);        R->Procbased2Read = 1;
    R->EptSupported = (procbased2 >> 1) & 0x1;
    R->VpidSupported = (procbased2 >> 5) & 0x1;
    R->UnrestrictedGuestSupported = (procbased2 >> 7) & 0x1;
    ULONG64 eptVpidCap = 0;
    eptVpidCap = __readmsr(MSR_IA32_VMX_EPT_VPID_CAP);           R->EptVpidCapRead = 1;

    /* True controls */
    if (R->TrueControlsAvailable) {
        pinbased  = __readmsr(MSR_IA32_VMX_TRUE_PINBASED_CTLS);  R->TruePinbasedRead = 1;
        procbased = __readmsr(MSR_IA32_VMX_TRUE_PROCBASED_CTLS); R->TrueProcbasedRead = 1;
        exitCtls  = __readmsr(MSR_IA32_VMX_TRUE_EXIT_CTLS);      R->TrueExitCtlsRead = 1;
        entryCtls = __readmsr(MSR_IA32_VMX_TRUE_ENTRY_CTLS);     R->TrueEntryCtlsRead = 1;
    }
    ULONG64 vmfunc = 0;
    vmfunc = __readmsr(MSR_IA32_VMX_VMFUNC);                     R->VmfuncRead = 1;

    /* --- Apply allowed masks --- */
    unsigned int desiredPin  = (In) ? In->DesiredPinbased : 0;
    unsigned int desiredProc = (In) ? In->DesiredProcbased : 0;
    unsigned int desiredProc2 = (In) ? In->DesiredProcbased2 : 0;
    unsigned int desiredExit = (In) ? In->DesiredExitControls : 0;
    unsigned int desiredEntry = (In) ? In->DesiredEntryControls : 0;

    R->PinbasedCandidate = Appex5cApplyMask(desiredPin, pinbased);
    R->ProcbasedCandidate = Appex5cApplyMask(desiredProc, procbased);
    R->Procbased2Candidate = Appex5cApplyMask(desiredProc2, procbased2);
    R->ExitControlsCandidate = Appex5cApplyMask(desiredExit, exitCtls);
    R->EntryControlsCandidate = Appex5cApplyMask(desiredEntry, entryCtls);
    R->AllowedMaskApplied = 1;

    R->PinbasedCandidateValid = 1;
    R->ProcbasedCandidateValid = 1;
    R->Procbased2CandidateValid = 1;
    R->ExitControlsCandidateValid = 1;
    R->EntryControlsCandidateValid = 1;
    R->CandidateValidationSucceeded = 1;

    /* VMXOFF */
    R->VmxoffAttempted = 1;
    __try { __vmx_off(); } __except(EXCEPTION_EXECUTE_HANDLER) { R->ErrorStage = 10; R->ErrorCode = (unsigned int)GetExceptionCode(); MmFreeContiguousMemory(vmxonRegion); goto done; }
    R->VmxoffSucceeded = 1;

    cr4 &= ~CR4_VMXE; __writecr4(cr4);
    MmFreeContiguousMemory(vmxonRegion);
    R->CyclesSucceeded = 1;

done:
    R->CleanupAttempted = 1;
    R->CleanupSucceeded = (R->ErrorStage == 0) ? 1 : 0;
    g_5c_RuntimeEnabled = 0; g_5c_FinalAllow = 0; g_5c_FinalHardBlock = 1;
    R->RuntimeEnabled = 0; R->FinalAllow = 0; R->FinalHardBlock = 1;
    return (R->ErrorStage == 0) ? 1 : 0;
}
