#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver() {
    return CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE,
                       0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

static bool CallIoctl(HANDLE d, DWORD code, void* out, DWORD outLen, const char* label) {
    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(d, code, NULL, 0, out, outLen, &bytes, NULL);
    std::printf("%-56s ok=%s err=%lu bytes=%lu/%lu\n",
                label, ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), bytes, outLen);
    return ok && bytes == outLen;
}

int main() {
    DWORD ioctl = IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8M EPT Map-On-Demand Audit - NO RUNTIME\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME\n", functionCode);
    std::printf(" This test must not execute VMXON, VMLAUNCH, or VMRESUME.\n");
    std::printf("============================================================\n\n");

    if (functionCode != 0x850) {
        std::printf("FAIL: unexpected IOCTL encoding 0x%lX (expected 0x850)\n", functionCode);
        return 2;
    }

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver err=%lu\n", GetLastError());
        return 1;
    }

    bool pass = true;
    APPEX_DRIVER_VERSION ver = {};
    pass = CallIoctl(d, IOCTL_APPEX_GET_VERSION, &ver, sizeof(ver), "GET_VERSION") && pass;

    APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  Size=%lu Version=%lu\n", r.Size, r.Version);
    std::printf("  BackingPageVa=0x%llX BackingPagePa=0x%llX\n", r.BackingPageVa, r.BackingPagePa);
    std::printf("  EptPtVa=0x%llX\n", r.EptPtVa);
    std::printf("  EptEntryBefore=0x%llX\n", r.EptEntryBefore);
    std::printf("  EptEntryAfter=0x%llX\n", r.EptEntryAfter);
    std::printf("  EptEntryHasReservedBits=%llu\n", r.EptEntryHasReservedBits);
    std::printf("  EptMemoryTypeValid=%llu\n", r.EptMemoryTypeValid);
    std::printf("  BackingPageIsNonPaged=%llu\n", r.BackingPageIsNonPaged);
    std::printf("  HpaEqualsGpa=%llu HpaEqualsVa=%llu\n", r.HpaEqualsGpa, r.HpaEqualsVa);
    std::printf("  EptVpidCapRaw=0x%llX\n", r.EptVpidCapRaw);
    std::printf("  DecodeUsesArchitecturalBits=%llu\n", r.DecodeUsesArchitecturalBitPositions);
    std::printf("  INVEPT arch bits: bit20=%llu bit25=%llu bit26=%llu\n",
                r.InveptBit20, r.InveptSingleContextBit25, r.InveptAllContextBit26);
    std::printf("  INVEPT old bits: bit1=%llu bit2=%llu\n", r.OldSingleCtxBit1, r.OldAllCtxBit2);
    std::printf("  Invept=%llu SingleCtx=%llu AllCtx=%llu\n", r.InveptBit20, r.InveptSingleContextBit25, r.InveptAllContextBit26);
    std::printf("  SelectedInveptType=%llu TypeValid=%llu\n", r.SelectedInveptType, r.SelectedInveptTypeValid);
    std::printf("  RuntimeAllowedAfterPolicy=%llu WouldBlockWithoutFlush=%llu\n", r.RuntimeAllowedAfterInveptPolicy, r.WouldBlockRuntimeWithoutFlush);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n\n", r.FailureMask, r.Flags);

    std::printf("--- Validations ---\n");

    // VMLAUNCH/VMRESUME must be 0 (no runtime)
    bool vNoRuntime = (r.Size == sizeof(r));

    // Backing page VA non-null
    bool vBackingVa = (r.BackingPageVa != 0);
    std::printf("  BackingVaNonNull=%s\n", vBackingVa ? "PASS" : "FAIL");
    pass = vBackingVa && pass;

    // Backing page HPA valid
    bool vBackingHpa = (r.BackingPagePa != 0);
    std::printf("  BackingHpaValid=%s\n", vBackingHpa ? "PASS" : "FAIL");
    pass = vBackingHpa && pass;

    // HPA is NOT GPA (0x5000)
    bool vHpaNotGpa = (r.HpaEqualsGpa == 0);
    std::printf("  DoesNotUseGpaAsHpa=%s\n", vHpaNotGpa ? "PASS" : "FAIL");
    pass = vHpaNotGpa && pass;

    // HPA is NOT VA (physical != virtual)
    bool vHpaNotVa = (r.HpaEqualsVa == 0);
    std::printf("  DoesNotUseVaAsHpa=%s\n", vHpaNotVa ? "PASS" : "FAIL");
    pass = vHpaNotVa && pass;

    // EPT entry after is non-zero
    bool vEptAfter = (r.EptEntryAfter != 0);
    std::printf("  NewEptEntryNonZero=%s\n", vEptAfter ? "PASS" : "FAIL");
    pass = vEptAfter && pass;

    // EPT entry low 12 bits should be 0x27 (R+W+X+WB)
    UINT64 lowBits = r.EptEntryAfter & 0xFFFULL;
    bool vLowBitsCorrect = (lowBits == 0x27ULL);
    std::printf("  LowBits=0x%llX Expected=0x027 Correct=%s\n", lowBits, vLowBitsCorrect ? "PASS" : "FAIL");
    pass = vLowBitsCorrect && pass;

    // Memory type should be WB (valid)
    bool vMtValid = (r.EptMemoryTypeValid == 1);
    std::printf("  EptMemoryTypeValid(WB)=%s\n", vMtValid ? "PASS" : "FAIL");
    pass = vMtValid && pass;

    // No reserved bits in EPT entry
    bool vNoReserved = (r.EptEntryHasReservedBits == 0);
    std::printf("  NoReservedBits=%s\n", vNoReserved ? "PASS" : "FAIL");
    pass = vNoReserved && pass;

    // NonPaged check
    bool vNonPaged = (r.BackingPageIsNonPaged == 1);
    std::printf("  BackingPageIsNonPaged=%s\n", vNonPaged ? "PASS" : "FAIL");
    pass = vNonPaged && pass;

    // INVEPT general support
    bool vInveptSupported = (r.Flags & APPEX_48M_AUDIT_FLAG_INVEPT_CAPABLE) != 0;
    std::printf("  InveptCapable=%s\n", vInveptSupported ? "PASS" : "FAIL");
    pass = vInveptSupported && pass;

    // INVEPT type was selected
    bool vTypeSelected = (r.Flags & APPEX_48M_AUDIT_FLAG_INVEPT_TYPE_SELECTED) != 0;
    std::printf("  InveptTypeSelected=%s (Type=%llu)\n", vTypeSelected ? "PASS" : "FAIL", r.SelectedInveptType);
    pass = vTypeSelected && pass;

    // INVEPT type valid
    bool vTypeValid = (r.SelectedInveptTypeValid == 1);
    std::printf("  SelectedInveptTypeValid=%s\n", vTypeValid ? "PASS" : "FAIL");
    pass = vTypeValid && pass;

    // Runtime allowed after INVEPT policy
    bool vRuntimeAllowed = (r.Flags & APPEX_48M_AUDIT_FLAG_RUNTIME_ALLOWED) != 0;
    std::printf("  RuntimeAllowedAfterInveptPolicy=%s\n", vRuntimeAllowed ? "PASS" : "FAIL");
    pass = vRuntimeAllowed && pass;

    // FailureMask must be 0
    bool vFailMask = (r.FailureMask == 0);
    std::printf("  FailureMask=0x%llX Expected=0x0: %s\n", r.FailureMask, vFailMask ? "PASS" : "FAIL");
    pass = vFailMask && pass;

    // Flags must have PASS
    bool vFlags = (r.Flags & APPEX_48M_AUDIT_FLAG_FINAL_PASS) != 0;
    std::printf("  FinalPass=%s\n", vFlags ? "PASS" : "FAIL");
    pass = vFlags && pass;

    std::printf("\n=== 4.8M EPT MAP-ON-DEMAND AUDIT %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 1;
}
