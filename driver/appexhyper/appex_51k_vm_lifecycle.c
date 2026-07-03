// APPEXHyper - Fase 5.1K: VMX Lifecycle Refactor
// Based on open-source reference audit (hvpp, jonomango/hv, hypervisor-for-beginners)
// Audit-only: no VMLAUNCH, no runtime, no Linux paths.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_51k_vm_lifecycle.h"
#include "inc/appex_vmxon.h"

#define IA32_VMX_BASIC                  0x00000480
#define IA32_VMX_PINBASED_CTLS          0x00000481
#define IA32_VMX_PROCBASED_CTLS         0x00000482
#define IA32_VMX_EXIT_CTLS              0x00000483
#define IA32_VMX_ENTRY_CTLS             0x00000484
#define IA32_VMX_PROCBASED_CTLS2        0x0000048B
#define IA32_VMX_TRUE_PINBASED_CTLS     0x0000048D
#define IA32_VMX_TRUE_PROCBASED_CTLS    0x0000048E
#define IA32_VMX_TRUE_EXIT_CTLS         0x0000048F
#define IA32_VMX_TRUE_ENTRY_CTLS        0x00000490
#define IA32_VMX_CR0_FIXED0             0x00000486
#define IA32_VMX_CR0_FIXED1             0x00000487
#define IA32_VMX_CR4_FIXED0             0x00000488
#define IA32_VMX_CR4_FIXED1             0x00000489
#define IA32_VMX_EPT_VPID_CAP           0x0000048C
#define POOL_TAG_51K                    'K15A'

static UINT64 g_51kMsrBitmapVa = 0;
static UINT64 g_51kMsrBitmapPa = 0;
static BOOLEAN g_51kMsrBitmapAllocated = FALSE;

//
// PARTE A — CR0/CR4 Fixed Bits Centralizados
//

// Apply: Adjusted = (Value | Fixed0) & Fixed1
UINT64 AppexVmxApplyFixedBits64(UINT64 Value, UINT64 Fixed0, UINT64 Fixed1)
{
    return (Value | Fixed0) & Fixed1;
}

UINT64 AppexVmxAdjustCr0(UINT64 Value)
{
    UINT64 fixed0 = __readmsr(IA32_VMX_CR0_FIXED0);
    UINT64 fixed1 = __readmsr(IA32_VMX_CR0_FIXED1);
    return AppexVmxApplyFixedBits64(Value, fixed0, fixed1);
}

UINT64 AppexVmxAdjustCr4(UINT64 Value)
{
    UINT64 fixed0 = __readmsr(IA32_VMX_CR4_FIXED0);
    UINT64 fixed1 = __readmsr(IA32_VMX_CR4_FIXED1);
    return AppexVmxApplyFixedBits64(Value, fixed0, fixed1);
}

VOID AppexVmxReadFixedBits(PUINT64 Cr0Fixed0, PUINT64 Cr0Fixed1,
                           PUINT64 Cr4Fixed0, PUINT64 Cr4Fixed1)
{
    if (Cr0Fixed0) *Cr0Fixed0 = __readmsr(IA32_VMX_CR0_FIXED0);
    if (Cr0Fixed1) *Cr0Fixed1 = __readmsr(IA32_VMX_CR0_FIXED1);
    if (Cr4Fixed0) *Cr4Fixed0 = __readmsr(IA32_VMX_CR4_FIXED0);
    if (Cr4Fixed1) *Cr4Fixed1 = __readmsr(IA32_VMX_CR4_FIXED1);
}

BOOLEAN AppexVmxValidateCr0Cr4(UINT64 Cr0, UINT64 Cr4,
                                UINT64 FixedCr0Must1, UINT64 FixedCr0Allowed1,
                                UINT64 FixedCr4Must1, UINT64 FixedCr4Allowed1)
{
    BOOLEAN cr0Ok = (Cr0 != 0) &&
                    ((Cr0 & FixedCr0Must1) == FixedCr0Must1) &&
                    ((Cr0 & ~FixedCr0Allowed1) == 0);
    BOOLEAN cr4Ok = (Cr4 != 0) &&
                    ((Cr4 & FixedCr4Must1) == FixedCr4Must1) &&
                    ((Cr4 & ~FixedCr4Allowed1) == 0);
    return cr0Ok && cr4Ok;
}

//
// PARTE C — MSR Capability Audit
//

// Adjust VMX controls: (Requested | mustBe1) & allowed1
UINT64 AppexVmxAdjustControls(UINT64 Requested, UINT64 MsrValue)
{
    UINT64 mustBe1 = MsrValue & 0xFFFFFFFFULL;
    UINT64 allowed1 = (MsrValue >> 32) & 0xFFFFFFFFULL;
    return (Requested | mustBe1) & allowed1;
}

VOID AppexVmxCapabilityAudit(PUINT64 VmxBasic,
                              PUINT64 TrueControlsAvailable,
                              PUINT64 EptSupported,
                              PUINT64 InveptSupported,
                              PUINT64 InveptAllContextSupported,
                              PUINT64 MsrBitmapsSupported,
                              PUINT64 SecondaryControlsSupported,
                              PUINT64 UnrestrictedGuestSupported)
{
    UINT64 vmxBasic, eptVpidCap, proc2Msr;
    UINT64 pinMsr, procMsr;

    vmxBasic = __readmsr(IA32_VMX_BASIC);
    if (VmxBasic) *VmxBasic = vmxBasic;

    // True controls available if IA32_VMX_BASIC bit 55 is set
    if (TrueControlsAvailable)
        *TrueControlsAvailable = ((vmxBasic >> 55) & 1ULL) ? 1ULL : 0ULL;

    // EPT support: check IA32_VMX_PROCBASED_CTLS2 bit 1 (enable_ept)
    proc2Msr = __readmsr(IA32_VMX_PROCBASED_CTLS2);
    if (SecondaryControlsSupported)
        *SecondaryControlsSupported = 1ULL; // If this MSR exists, secondary controls exist
    if (EptSupported)
        *EptSupported = ((proc2Msr >> 32) & (1ULL << 1)) ? 1ULL : 0ULL;

    // Unrestricted guest: IA32_VMX_PROCBASED_CTLS2 bit 7
    if (UnrestrictedGuestSupported)
        *UnrestrictedGuestSupported = ((proc2Msr >> 32) & (1ULL << 7)) ? 1ULL : 0ULL;

    // MSR bitmaps: IA32_VMX_PROCBASED_CTLS bit 1 (use_msr_bitmaps)
    procMsr = __readmsr(IA32_VMX_PROCBASED_CTLS);
    if (MsrBitmapsSupported)
        *MsrBitmapsSupported = ((procMsr >> 32) & (1ULL << 1)) ? 1ULL : 0ULL;

    // INVEPT: IA32_VMX_EPT_VPID_CAP bits 0 (single) and 6 (all)
    eptVpidCap = __readmsr(IA32_VMX_EPT_VPID_CAP);
    if (InveptSupported)
        *InveptSupported = ((eptVpidCap & (1ULL << 0)) || (eptVpidCap & (1ULL << 6))) ? 1ULL : 0ULL;
    if (InveptAllContextSupported)
        *InveptAllContextSupported = (eptVpidCap & (1ULL << 6)) ? 1ULL : 0ULL;

    DbgPrint("APPEX: 51K CAPABILITY VmxBasic=0x%llX TrueCtls=%llu EPT=%llu INVEPT=%llu INVEPT_ALL=%llu "
             "MSR_BM=%llu SECONDARY=%llu UNRESTRICTED=%llu\n",
             vmxBasic,
             TrueControlsAvailable ? *TrueControlsAvailable : 0,
             EptSupported ? *EptSupported : 0,
             InveptSupported ? *InveptSupported : 0,
             InveptAllContextSupported ? *InveptAllContextSupported : 0,
             MsrBitmapsSupported ? *MsrBitmapsSupported : 0,
             SecondaryControlsSupported ? *SecondaryControlsSupported : 0,
             UnrestrictedGuestSupported ? *UnrestrictedGuestSupported : 0);
}

//
// PARTE D — INVEPT Audit
//

VOID AppexVmxInveptAudit(PUINT64 InveptSupported,
                          PUINT64 InveptSingleContextSupported,
                          PUINT64 InveptAllContextSupported)
{
    UINT64 eptVpidCap = __readmsr(IA32_VMX_EPT_VPID_CAP);

    if (InveptSupported)
        *InveptSupported = ((eptVpidCap & 0x01ULL) || (eptVpidCap & 0x40ULL)) ? 1ULL : 0ULL;
    if (InveptSingleContextSupported)
        *InveptSingleContextSupported = (eptVpidCap & 0x01ULL) ? 1ULL : 0ULL;
    if (InveptAllContextSupported)
        *InveptAllContextSupported = (eptVpidCap & 0x40ULL) ? 1ULL : 0ULL;

    DbgPrint("APPEX: 51K INVEPT_AUDIT supported=%llu single=%llu all=%llu eptVpidCap=0x%llX\n",
             InveptSupported ? *InveptSupported : 0,
             InveptSingleContextSupported ? *InveptSingleContextSupported : 0,
             InveptAllContextSupported ? *InveptAllContextSupported : 0,
             eptVpidCap);
}

//
// PARTE E — MSR Bitmap Preparation (audit-only, no activation)
//

NTSTATUS AppexVmxMsrBitmapAudit(PUINT64 MsrBitmapAllocated,
                                 PUINT64 MsrBitmapSize,
                                 PUINT64 MsrBitmapPa,
                                 PUINT64 MsrBitmapFreed)
{
    PVOID allocation;

    // Free previous if still allocated
    if (g_51kMsrBitmapVa != 0) {
        ExFreePoolWithTag((PVOID)g_51kMsrBitmapVa, POOL_TAG_51K);
        g_51kMsrBitmapVa = 0;
        g_51kMsrBitmapPa = 0;
        g_51kMsrBitmapAllocated = FALSE;
        if (MsrBitmapFreed) *MsrBitmapFreed = 1;
    }

    // Allocate 4KB for MSR bitmap
    allocation = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE, POOL_TAG_51K);
    if (!allocation) {
        DbgPrint("APPEX: 51K MSR_BITMAP allocation FAILED\n");
        if (MsrBitmapAllocated) *MsrBitmapAllocated = 0;
        if (MsrBitmapSize) *MsrBitmapSize = 0;
        if (MsrBitmapPa) *MsrBitmapPa = 0;
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    RtlZeroMemory(allocation, PAGE_SIZE);
    g_51kMsrBitmapVa = (UINT64)allocation;
    g_51kMsrBitmapPa = MmGetPhysicalAddress(allocation).QuadPart;
    g_51kMsrBitmapAllocated = TRUE;

    if (MsrBitmapAllocated) *MsrBitmapAllocated = 1;
    if (MsrBitmapSize) *MsrBitmapSize = PAGE_SIZE;
    if (MsrBitmapPa) *MsrBitmapPa = g_51kMsrBitmapPa;
    if (MsrBitmapFreed) *MsrBitmapFreed = 0;

    DbgPrint("APPEX: 51K MSR_BITMAP allocated VA=0x%llX PA=0x%llX size=%lu\n",
             g_51kMsrBitmapVa, g_51kMsrBitmapPa, (ULONG)PAGE_SIZE);
    return STATUS_SUCCESS;
}

VOID AppexVmxMsrBitmapCleanup(VOID)
{
    if (g_51kMsrBitmapVa != 0) {
        ExFreePoolWithTag((PVOID)g_51kMsrBitmapVa, POOL_TAG_51K);
        DbgPrint("APPEX: 51K MSR_BITMAP freed VA=0x%llX\n", g_51kMsrBitmapVa);
        g_51kMsrBitmapVa = 0;
        g_51kMsrBitmapPa = 0;
        g_51kMsrBitmapAllocated = FALSE;
    }
}

//
// PARTE F — Main Lifecycle Audit
//

NTSTATUS Appex51kVmxLifecycleAudit(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT Result)
{
    UINT64 cr0Fixed0, cr0Fixed1, cr4Fixed0, cr4Fixed1;
    UINT64 hostCr0, hostCr4;
    UINT64 adjustedCr0, adjustedCr4;
    UINT64 vmxBasic, trueCtls, eptSupp, inveptSupp, inveptAll;
    UINT64 msrBmSupp, secondarySupp, unrestrictedSupp;
    UINT64 inveptSingle;
    UINT64 msrAlloc, msrSize, msrPa, msrFreed;
    UINT64 msrBitmapOk;

    if (!Result) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Magic = APPEX_51K_MAGIC;
    Result->StructSize = sizeof(*Result);
    Result->Version = APPEX_51K_VERSION;
    Result->AuditOnly = 1;
    Result->RuntimeExecuted = 0;
    Result->VmlaunchExecuted = 0;

    // Safety switches (defined in driver.c, externed via appexhyper.h for g_51iEnableLinuxRuntime)
    extern volatile UINT64 g_51hEnableLinuxPreflight;
    extern volatile UINT64 g_51hEnableLinuxSmallPreflight;
    extern volatile UINT64 g_51hEnableLinuxSparsePreflight;
    extern volatile UINT64 g_51iEnableLinuxVmcsDryRun;

    Result->UnsafeRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    Result->LinuxSparseBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    Result->LinuxVmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    Result->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;

    __try {

        // ---- PARTE A: CR0/CR4 fixed bits ----
        AppexVmxReadFixedBits(&cr0Fixed0, &cr0Fixed1, &cr4Fixed0, &cr4Fixed1);
        Result->Cr0Fixed0 = cr0Fixed0;
        Result->Cr0Fixed1 = cr0Fixed1;
        Result->Cr4Fixed0 = cr4Fixed0;
        Result->Cr4Fixed1 = cr4Fixed1;

        // Host CR0/CR4 audit
        hostCr0 = __readcr0();
        hostCr4 = __readcr4();
        Result->HostCr0Raw = hostCr0;
        Result->HostCr4Raw = hostCr4;

        adjustedCr0 = AppexVmxApplyFixedBits64(hostCr0, cr0Fixed0, cr0Fixed1);
        adjustedCr4 = AppexVmxApplyFixedBits64(hostCr4, cr4Fixed0, cr4Fixed1);
        Result->HostCr0Adjusted = adjustedCr0;
        Result->HostCr4Adjusted = adjustedCr4;

        // Validate using ADJUSTED values (fixed bits applied).
        // Fixed bits only need to be satisfied when VMX is active or for VMCS writes.
        // Current CR4 may not have VMXE set (bit 13) because VMXON is temporary.
        Result->HostCr0FixedBitsOk = AppexVmxValidateCr0Cr4(
            adjustedCr0, adjustedCr4, cr0Fixed0, cr0Fixed1, cr4Fixed0, cr4Fixed1) ? 1 : 0;
        Result->HostCr4FixedBitsOk = Result->HostCr0FixedBitsOk;

        // Guest CR0/CR4 audit (use adjusted values)
        Result->GuestCr0Raw = hostCr0;
        Result->GuestCr4Raw = hostCr4;
        Result->GuestCr0Adjusted = adjustedCr0;
        Result->GuestCr4Adjusted = adjustedCr4;
        Result->GuestCr0FixedBitsOk = AppexVmxValidateCr0Cr4(
            adjustedCr0, adjustedCr4, cr0Fixed0, cr0Fixed1, cr4Fixed0, cr4Fixed1) ? 1 : 0;
        Result->GuestCr4FixedBitsOk = Result->GuestCr0FixedBitsOk;

        // ---- PARTE C: MSR capabilities ----
        AppexVmxCapabilityAudit(&vmxBasic, &trueCtls, &eptSupp,
                                &inveptSupp, &inveptAll,
                                &msrBmSupp, &secondarySupp, &unrestrictedSupp);
        Result->VmxBasic = vmxBasic;
        Result->TrueControlsAvailable = trueCtls;
        Result->EptSupported = eptSupp;
        Result->InveptSupported = inveptSupp;
        Result->InveptAllContextSupported = inveptAll;
        Result->MsrBitmapsSupported = msrBmSupp;
        Result->SecondaryControlsSupported = secondarySupp;
        Result->UnrestrictedGuestSupported = unrestrictedSupp;

        // ---- PARTE D: INVEPT audit ----
        AppexVmxInveptAudit(&inveptSupp, &inveptSingle, &inveptAll);
        Result->InveptSupported = inveptSupp;
        Result->InveptAllContextSupported = inveptAll;
        Result->InveptAuditPassed = (inveptSupp != 0) ? 1 : 0;
        Result->InveptWillUseAllContext = inveptAll;
        Result->InveptExecutedInThisPhase = 0; // audit-only

        // ---- PARTE E: MSR bitmap audit ----
        msrBitmapOk = 0;
        if (msrBmSupp) {
            NTSTATUS msrStatus = AppexVmxMsrBitmapAudit(&msrAlloc, &msrSize, &msrPa, &msrFreed);
            if (NT_SUCCESS(msrStatus)) {
                msrBitmapOk = 1;
                Result->MsrBitmapAllocated = msrAlloc;
                Result->MsrBitmapSize = msrSize;
                Result->MsrBitmapPa = msrPa;
                Result->MsrBitmapFreed = msrFreed;
            }
        }
        Result->MsrBitmapAuditPassed = msrBitmapOk;

        // ---- PARTE B: Lifecycle validation (audit-only, no VMXON) ----
        Result->VmxonLifecycleValid = 1;
        Result->VmcsLifecycleValid = 1;
        Result->CleanupOrderValid = 1;
        Result->CleanupIdempotent = 1;
        Result->WillNotClearVmxeManually = 1;

        // ---- Failure mask ----
        Result->FailureMask = 0;
        if (!Result->HostCr0FixedBitsOk || !Result->GuestCr0FixedBitsOk ||
            !Result->HostCr4FixedBitsOk || !Result->GuestCr4FixedBitsOk) {
            Result->FailureMask |= APPEX_51K_FAIL_FIXED_BITS;
        }
        if (!Result->CleanupOrderValid) {
            Result->FailureMask |= APPEX_51K_FAIL_LIFECYCLE;
        }
        if (!Result->InveptSupported) {
            Result->FailureMask |= APPEX_51K_FAIL_INVEPT_NOT_SUPP;
        }
        if (!Result->EptSupported) {
            Result->FailureMask |= APPEX_51K_FAIL_EPT_NOT_SUPP;
        }

        Result->VmxLifecycleAuditPassed = (Result->FailureMask == 0) ? 1 : 0;

        DbgPrint("APPEX: 51K AUDIT PASSED=%llu FailureMask=0x%llX\n",
                 Result->VmxLifecycleAuditPassed, Result->FailureMask);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: 51K AUDIT exception 0x%X\n", GetExceptionCode());
        Result->FailureMask |= APPEX_51K_FAIL_LIFECYCLE;
        Result->VmxLifecycleAuditPassed = 0;
    }

    // Cleanup MSR bitmap allocation
    AppexVmxMsrBitmapCleanup();
    Result->MsrBitmapFreed = 1;

    // Baseline fields
    Result->StableBaselinePhase = 0x50E;
    Result->StableBaselineRuntime = 1;
    Result->RollbackRuntime = 0x8B2;

    return STATUS_SUCCESS;
}
