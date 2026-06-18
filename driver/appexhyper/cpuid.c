// APPEXPlayer - Native Hypervisor Driver
// cpuid.c â€” CPU capability detection via CPUID instruction

#include <ntddk.h>
#include <intrin.h>
#include "inc/appexhyper.h"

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
    // Intel EPT, unrestricted guest, APICv â€” inferred from CPU model
    // ============================================================
    if (Caps->VmxSupported &&
        RtlEqualMemory(Caps->VendorString, "GenuineIntel", 12)) {
        // EPT: Nehalem+ (Family 6, Model >= 26)
        if (Caps->Family == 6) {
            if (Caps->Model >= 26) {
                Caps->EptSupported = TRUE;
            }
            // Unrestricted guest: Westmere+ (Model >= 37)
            if (Caps->Model >= 37) {
                Caps->UnrestrictedGuestSupported = TRUE;
            }
            // APICv: Haswell+ (Model >= 60)
            if (Caps->Model >= 60) {
                Caps->ApicvSupported = TRUE;
            }
        }
        Caps->Page2MSupported = TRUE;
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
    DbgPrint("APPEX:   VMX=%s SVM=%s EPT=%s NPT=%s\n",
             Caps->VmxSupported ? "YES" : "NO",
             Caps->SvpSupported ? "YES" : "NO",
             Caps->EptSupported ? "YES" : "NO",
             Caps->NptSupported ? "YES" : "NO");
    DbgPrint("APPEX:   Hypervisor: %s (%s)\n",
             Caps->RunningUnderHypervisor ? "YES" : "NO",
             Caps->HypervisorVendor);

    return STATUS_SUCCESS;
}






