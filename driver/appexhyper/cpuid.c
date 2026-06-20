// APPEXPlayer - Native Hypervisor Driver
// cpuid.c — CPU capability detection via CPUID instruction + MSRs

#include <ntddk.h>
#include <intrin.h>
#include "inc/appexhyper.h"

// VMX capability MSRs (readable at CPL 0 without VMXON)
#define IA32_FEATURE_CONTROL        0x0000003A
#define IA32_VMX_PROCBASED_CTLS    0x00000482
#define IA32_VMX_PROCBASED_CTLS2   0x0000048B
#define IA32_VMX_EPT_VPID_CAP      0x0000048C

// IA32_FEATURE_CONTROL bits
#define FEATURE_CONTROL_LOCK        0x00000001
#define FEATURE_CONTROL_VMXON       0x00000004

// IA32_VMX_PROCBASED_CTLS — bit 63 indicates secondary controls are supported
#define PROCBASED_CTLS2_ENABLE      (1ULL << 63)

// IA32_VMX_PROCBASED_CTLS2 — allowed-1 settings are in bits [63:32]
//   bit 7  of secondary controls = unrestricted guest → MSR bit 39
//   bit 8  of secondary controls = APIC register virtualization → MSR bit 40
#define PROCBASED2_UNRESTRICTED_GUEST (1ULL << 39)
#define PROCBASED2_APIC_REG_VIRT     (1ULL << 40)

// IA32_VMX_EPT_VPID_CAP — bit 0 indicates EPT is supported
#define EPT_VPID_CAP_EPT            (1ULL << 0)

// Safe MSR read: returns 0 on #GP (e.g. MSR not present or intercepted)
static ULONG64 AppexReadMsrSafe(ULONG MsrIndex)
{
    __try {
        return __readmsr(MsrIndex);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

static VOID AppexCpuId(OUT INT CpuInfo[4], IN INT Leaf)
{
    __cpuid(CpuInfo, Leaf);
}

static VOID AppexCpuIdEx(OUT INT CpuInfo[4], IN INT Leaf, IN INT Subleaf)
{
    UNREFERENCED_PARAMETER(Subleaf);
    __cpuid(CpuInfo, Leaf);
}

NTSTATUS AppexDetectCpuCapabilities(OUT PAPPEX_CPU_CAPABILITIES Caps)
{
    INT cpuInfo[4] = { 0 };
    INT maxLeaf = 0;
    INT maxExtended = 0;

    if (!Caps) {
        return STATUS_INVALID_PARAMETER;
    }

    RtlZeroMemory(Caps, sizeof(APPEX_CPU_CAPABILITIES));

    // ============================================================
    // Leaf 0x00000000 â€” Max standard leaf + Vendor string
    // CPUID vendor string is in EBX, EDX, ECX (in that order!)
    // ============================================================
    AppexCpuId(cpuInfo, 0x00000000);
    maxLeaf = cpuInfo[0];
    Caps->MaxLeaf = maxLeaf;
    // Vendor string: EBX[0-3], EDX[4-7], ECX[8-11]
    RtlCopyMemory(Caps->VendorString, &cpuInfo[1], 4);      // EBX
    RtlCopyMemory(Caps->VendorString + 4, &cpuInfo[3], 4);  // EDX
    RtlCopyMemory(Caps->VendorString + 8, &cpuInfo[2], 4);  // ECX
    Caps->VendorString[12] = '\0';

    // ============================================================
    // Leaf 0x00000001 â€” CPU features + VMX/SVM detection
    // ============================================================
    if (maxLeaf >= 1) {
        AppexCpuId(cpuInfo, 0x00000001);

        Caps->Stepping = cpuInfo[0] & 0xF;
        Caps->Model = (cpuInfo[0] >> 4) & 0xF;
        Caps->Family = (cpuInfo[0] >> 8) & 0xF;
        Caps->Type = (cpuInfo[0] >> 12) & 0x3;
        Caps->ExtendedModel = (cpuInfo[0] >> 16) & 0xF;
        Caps->ExtendedFamily = (cpuInfo[0] >> 20) & 0xFF;

        // ECX features
        Caps->VmxSupported = (cpuInfo[2] >> 5) & 1;
        Caps->X2ApicSupported = (cpuInfo[2] >> 21) & 1;

        // EDX features
        Caps->NxSupported = (cpuInfo[3] >> 20) & 1;
    }

    // ============================================================
    // Leaf 0x00000007 â€” Structured Extended Feature Flags
    // ============================================================
    if (maxLeaf >= 7) {
        AppexCpuIdEx(cpuInfo, 0x00000007, 0);
        Caps->SmepSupported = (cpuInfo[1] >> 7) & 1;
        Caps->SmapSupported = (cpuInfo[1] >> 20) & 1;
        Caps->UmipSupported = (cpuInfo[2] >> 2) & 1;
        Caps->MpxSupported = (cpuInfo[1] >> 14) & 1;
    }

    // ============================================================
    // Leaf 0x80000000 â€” Maximum extended leaf
    // ============================================================
    AppexCpuId(cpuInfo, 0x80000000);
    maxExtended = cpuInfo[0];
    Caps->MaxExtendedLeaf = maxExtended;

    // ============================================================
    // Leaf 0x80000001 â€” Extended features (SVM, NX confirm, page sizes)
    // ============================================================
    if (maxExtended >= 0x80000001) {
        AppexCpuId(cpuInfo, 0x80000001);

        // AMD SVM
        Caps->SvpSupported = (cpuInfo[2] >> 2) & 1;
        Caps->NripSupported = (cpuInfo[2] >> 3) & 1;

        // NX (confirm if not already set)
        if (!Caps->NxSupported) {
            Caps->NxSupported = (cpuInfo[3] >> 20) & 1;
        }

        // 1GB pages
        Caps->Page1GSupported = (cpuInfo[3] >> 26) & 1;
    }

    // ============================================================
    // Leaf 0x80000002-0x80000004 â€” Brand string (48 chars)
    // ============================================================
    if (maxExtended >= 0x80000004) {
        INT brand[12] = { 0 };
        AppexCpuId(&brand[0], 0x80000002);
        AppexCpuId(&brand[4], 0x80000003);
        AppexCpuId(&brand[8], 0x80000004);
        RtlCopyMemory(Caps->BrandString, brand, 48);
        Caps->BrandString[48] = '\0';
    }

    // ============================================================
    // Intel VMX capabilities via MSR (EPT, unrestricted guest, APICv)
    // MSRs are readable at CPL 0 without VMXON.
    // ============================================================
    if (Caps->VmxSupported &&
        RtlEqualMemory(Caps->VendorString, "GenuineIntel", 12)) {

        Caps->Page2MSupported = TRUE;

        // IA32_FEATURE_CONTROL — check VMX lock and enable
        ULONG64 featureControl = AppexReadMsrSafe(IA32_FEATURE_CONTROL);
        Caps->FeatureControlLocked = (featureControl & FEATURE_CONTROL_LOCK) ? TRUE : FALSE;
        Caps->FeatureControlVmxEnabled = (featureControl & FEATURE_CONTROL_VMXON) ? TRUE : FALSE;

        if (!featureControl) {
            DbgPrint("APPEX: WARNING — IA32_FEATURE_CONTROL returned 0 "
                     "(MSR inaccessible, possibly under hypervisor?)\n");
        }

        // IA32_VMX_EPT_VPID_CAP — EPT support
        ULONG64 eptVpidCap = AppexReadMsrSafe(IA32_VMX_EPT_VPID_CAP);
        Caps->EptSupported = (eptVpidCap & EPT_VPID_CAP_EPT) ? TRUE : FALSE;

        // IA32_VMX_PROCBASED_CTLS — check if secondary controls are available
        ULONG64 procbasedCtls = AppexReadMsrSafe(IA32_VMX_PROCBASED_CTLS);
        if (procbasedCtls & PROCBASED_CTLS2_ENABLE) {
            // IA32_VMX_PROCBASED_CTLS2 — unrestricted guest and APICv
            ULONG64 procbasedCtls2 = AppexReadMsrSafe(IA32_VMX_PROCBASED_CTLS2);
            Caps->UnrestrictedGuestSupported =
                (procbasedCtls2 & PROCBASED2_UNRESTRICTED_GUEST) ? TRUE : FALSE;
            Caps->ApicvSupported =
                (procbasedCtls2 & PROCBASED2_APIC_REG_VIRT) ? TRUE : FALSE;
        } else {
            DbgPrint("APPEX: WARNING — secondary processor-based controls "
                     "not supported by this CPU\n");
        }
    }

    // ============================================================
    // AMD NPT (Nested Page Tables)
    // ============================================================
    if (Caps->SvpSupported &&
        RtlEqualMemory(Caps->VendorString, "AuthenticAMD", 12)) {
        if (maxExtended >= 0x8000000A) {
            AppexCpuId(cpuInfo, 0x8000000A);
            Caps->NptSupported = (cpuInfo[3] >> 0) & 1;
        }
        Caps->Page2MSupported = TRUE;
    }

    // ============================================================
    // Hypervisor detection via CPUID
    // ============================================================
    AppexCpuId(cpuInfo, 0x00000001);
    Caps->RunningUnderHypervisor = (cpuInfo[2] >> 31) & 1;

    if (Caps->RunningUnderHypervisor && maxLeaf >= 0x40000000) {
        AppexCpuId(cpuInfo, 0x40000000);
        RtlCopyMemory(Caps->HypervisorVendor, &cpuInfo[1], 12);
        Caps->HypervisorVendor[12] = '\0';
    } else {
        RtlCopyMemory(Caps->HypervisorVendor, "NONE", 5);
    }

    DbgPrint("APPEX: CPU detection complete\n");
    DbgPrint("APPEX:   Vendor: %s\n", Caps->VendorString);
    DbgPrint("APPEX:   Brand:  %s\n", Caps->BrandString);
    DbgPrint("APPEX:   Family %u, Model %u, Stepping %u\n",
             Caps->Family, Caps->Model, Caps->Stepping);
    DbgPrint("APPEX:   FeatureControl: lock=%s vmxon=%s\n",
             Caps->FeatureControlLocked ? "YES" : "NO",
             Caps->FeatureControlVmxEnabled ? "YES" : "NO");
    DbgPrint("APPEX:   VMX=%s SVM=%s EPT=%s NPT=%s\n",
             Caps->VmxSupported ? "YES" : "NO",
             Caps->SvpSupported ? "YES" : "NO",
             Caps->EptSupported ? "YES" : "NO",
             Caps->NptSupported ? "YES" : "NO");
    DbgPrint("APPEX:   UnrestrictedGuest=%s APICv=%s\n",
             Caps->UnrestrictedGuestSupported ? "YES" : "NO",
             Caps->ApicvSupported ? "YES" : "NO");
    DbgPrint("APPEX:   Hypervisor: %s (%s)\n",
             Caps->RunningUnderHypervisor ? "YES" : "NO",
             Caps->HypervisorVendor);

    return STATUS_SUCCESS;
}






