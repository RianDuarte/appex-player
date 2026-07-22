#include <windows.h>
#include <stdio.h>
#include "..\..\shared\appexhyper\appexhyper_contract.h"

int main() {
    HANDLE h = CreateFileW(L"\\\\.\\APPEXHyper", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) { printf("Open FAILED: %lu\n", GetLastError()); return 1; }
    APPEXHYPER_VMXON_OFF_RESULT r;
    DWORD ret = 0;
    RtlZeroMemory(&r, sizeof(r));
    BOOL ok = DeviceIoControl(h, IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE, NULL, 0, &r, sizeof(r), &ret, NULL);
    DWORD err = GetLastError();
    printf("DeviceIoControl: ok=%d err=%lu bytesReturned=%lu\n", ok, err, ret);
    printf("Size=%lu Version=%lu Magic=0x%x\n", r.Size, r.Version, r.Magic);
    printf("NtStatus=0x%08lx\n", r.NtStatus);
    printf("ErrorStage=%lu\n", r.ErrorStage);

    printf("\n-- REGISTERS --\n");
    printf("CR0                     = 0x%016llx\n", r.Cr4Before);
    printf("CR4                     = 0x%016llx\n", r.Cr4AfterSet);

    printf("\n-- CR0 FIXED MSRs --\n");
    printf("CR0_FIXED0              = 0x%016llx\n", (ULONGLONG)r.CpuidVmxSupported | ((ULONGLONG)r.FeatureControlLocked << 32));
    printf("CR0_FIXED1              = 0x%016llx\n", (ULONGLONG)r.FeatureControlVmxOutsideSmx | ((ULONGLONG)r.VmxBasicReadable << 32));

    printf("\n-- CR4 FIXED MSRs --\n");
    printf("CR4_FIXED0              = 0x%016llx\n", (ULONGLONG)r.VmxRevisionId | ((ULONGLONG)r.VmxRegionSize << 32));
    printf("  FIXED0 has VMXE       = %lu\n", r.VmxonRevisionWritten);
    printf("CR4_FIXED1              = 0x%016llx\n", (ULONGLONG)r.VmxMemoryType | ((ULONGLONG)r.VmxonRegionAllocated << 32));
    printf("  FIXED1 has VMXE       = %lu\n", r.Cr4VmxeSetAttempted);

    printf("\n-- FORMULA RESULTS --\n");
    printf("CODE formula VMXE       = %lu\n", r.Cr4VmxeSetSucceeded);
    printf("SDM formula VMXE        = %lu\n", r.VmxonRegionFreed);
    printf("Code formula full       = 0x%016llx\n", r.Cr4AfterRestore);
    printf("SDM formula full        = 0x%016llx\n", r.VmxonPhysicalAddress);

    printf("\n-- WRITE TEST --\n");
    printf("VMXE before write       = %lu\n", r.VmxonAttempted);
    printf("VMXE after write        = %lu\n", r.AndroidBootAllowed);

    printf("\n-- AFTER BackendVMXOn --\n");
    printf("VMXE after call         = %lu\n", r.VmcsAllocatedFinal);

    printf("\n-- IA32_VMX_BASIC --\n");
    printf("Bit 48 (TRUE controls)  = %lu\n", r.VmxonSucceeded);
    printf("Bit 55 (cap reporting)  = %lu\n", r.VmxEnabledFinal);

    printf("\n-- SERVICE --\n");
    printf("RequestedEnabledOnce    = %lu\n", r.RequestedEnabledOnce);
    printf("BlockedByDefault        = %lu\n", r.BlockedByDefault);
    printf("VmxAllowedForNextPhase  = %lu\n", r.VmxAllowedForNextPhase);

    CloseHandle(h);
    return 0;
}
