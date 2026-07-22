#include <windows.h>
#include <stdio.h>
#include "..\..\shared\appexhyper\appexhyper_contract.h"

int main() {
    HANDLE h = CreateFileW(
        APPEXHYPER_USER_PATH_W,
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL
    );
    if (h == INVALID_HANDLE_VALUE) {
        printf("Open FAILED: %lu\n", GetLastError());
        return 1;
    }
    printf("Device opened OK\n");

    printf("sizeof(APPEXHYPER_VMXON_OFF_RESULT)=%llu\n", (ULONGLONG)sizeof(APPEXHYPER_VMXON_OFF_RESULT));

    APPEXHYPER_VMXON_OFF_RESULT r;
    DWORD ret = 0;
    RtlZeroMemory(&r, sizeof(r));

    BOOL ok = DeviceIoControl(h, IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE, NULL, 0, &r, sizeof(r), &ret, NULL);
    DWORD err = GetLastError();
    printf("DeviceIoControl: ok=%d, err=%lu, bytesReturned=%lu\n", ok, err, ret);
    printf("Size=%lu Version=%lu Magic=0x%x\n", r.Size, r.Version, r.Magic);
    printf("NtStatus=0x%x\n", r.NtStatus);
    printf("RuntimeAllowed=%lu FinalHardBlock=%lu\n", r.RuntimeAllowed, r.FinalHardBlock);
    printf("RequestedEnabledOnce=%lu BlockedByDefault=%lu VmxAllowedForNextPhase=%lu\n",
        r.RequestedEnabledOnce, r.BlockedByDefault, r.VmxAllowedForNextPhase);
    printf("CpuidVmxSupported=%lu FeatureControlLocked=%lu FeatureControlVmxOutsideSmx=%lu\n",
        r.CpuidVmxSupported, r.FeatureControlLocked, r.FeatureControlVmxOutsideSmx);
    printf("VmxBasicReadable=%lu VmxRevisionId=%lu VmxRegionSize=%lu\n",
        r.VmxBasicReadable, r.VmxRevisionId, r.VmxRegionSize);
    printf("VmxonRegionAllocated=%lu VmxonRevisionWritten=%lu\n",
        r.VmxonRegionAllocated, r.VmxonRevisionWritten);
    printf("Cr4VmxeSetAttempted=%lu Cr4VmxeSetSucceeded=%lu\n",
        r.Cr4VmxeSetAttempted, r.Cr4VmxeSetSucceeded);
    printf("VmxonAttempted=%lu VmxonSucceeded=%lu\n", r.VmxonAttempted, r.VmxonSucceeded);
    printf("VmxoffAttempted=%lu VmxoffSucceeded=%lu\n", r.VmxoffAttempted, r.VmxoffSucceeded);
    printf("Cr4Restored=%lu VmxonRegionFreed=%lu\n", r.Cr4Restored, r.VmxonRegionFreed);
    printf("VmxEnabledFinal=%lu VmcsAllocatedFinal=%lu VmlaunchAllowed=%lu AndroidBootAllowed=%lu\n",
        r.VmxEnabledFinal, r.VmcsAllocatedFinal, r.VmlaunchAllowed, r.AndroidBootAllowed);
    printf("ErrorStage=%lu\n", r.ErrorStage);
    printf("CR4 Before=0x%llx\n", r.Cr4Before);
    printf("CR4 After Set=0x%llx\n", r.Cr4AfterSet);
    printf("CR4 After Rest=0x%llx\n", r.Cr4AfterRestore);
    printf("VMXON Phys=0x%llx\n", r.VmxonPhysicalAddress);

    CloseHandle(h);
    return 0;
}
