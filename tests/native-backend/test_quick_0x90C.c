#include <windows.h>
#include <stdio.h>
#include <stdint.h>

#define CTL_CODE(DeviceType, Function, Method, Access) \
    (((DeviceType) << 16) | ((Access) << 14) | ((Function) << 2) | (Method))

#define IOCTL_0x90C CTL_CODE(0x22, 0x90C, 0, 0)

typedef struct {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG VmxAllowedForNextPhase;
    ULONG VmxonAttempted;
    ULONG VmxonSucceeded;
    ULONG VmxoffAttempted;
    ULONG VmxoffSucceeded;
    ULONG Cr4Restored;
    ULONG VmlaunchAllowed;
    ULONG BlockedByDefault;
    ULONG NtStatus;
    ULONG64 Cr4Before;
    ULONG64 Cr4AfterSet;
    ULONG64 Cr4AfterRestore;
    ULONG64 VmxonPhysicalAddress;
    ULONG VmxRevisionId;
    ULONG VmxRegionSize;
    ULONG RequestedEnabledOnce;
    ULONG VmxonRegionAllocated;
    ULONG VmxonRevisionWritten;
    ULONG Cr4VmxeSetAttempted;
    ULONG Cr4VmxeSetSucceeded;
    ULONG VmxonRegionFreed;
    ULONG ErrorStage;
    ULONG Pad;
} RESULT;

int main() {
    HANDLE h = CreateFileW(
        L"\\\\.\\APPEXHyper",
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL
    );
    if (h == INVALID_HANDLE_VALUE) {
        printf("Open FAILED: %lu\n", GetLastError());
        printf("Try running as Administrator.\n");
        return 1;
    }
    printf("Device opened OK\n");

    RESULT r;
    DWORD ret = 0;
    RtlZeroMemory(&r, sizeof(r));

    BOOL ok = DeviceIoControl(h, IOCTL_0x90C, NULL, 0, &r, sizeof(r), &ret, NULL);
    DWORD err = GetLastError();
    printf("DeviceIoControl returned: %d, err=%lu, bytesReturned=%lu\n", ok, err, ret);
    printf("Size=%lu Version=%lu Magic=0x%x\n", r.Size, r.Version, r.Magic);
    printf("NtStatus=0x%x\n", r.NtStatus);
    printf("VmxAllowedForNextPhase=%lu\n", r.VmxAllowedForNextPhase);
    printf("VmxonAttempted=%lu VmxonSucceeded=%lu\n", r.VmxonAttempted, r.VmxonSucceeded);
    printf("VmxoffAttempted=%lu VmxoffSucceeded=%lu\n", r.VmxoffAttempted, r.VmxoffSucceeded);
    printf("Cr4Restored=%lu\n", r.Cr4Restored);
    printf("VmlaunchAllowed=%lu\n", r.VmlaunchAllowed);
    printf("BlockedByDefault=%lu\n", r.BlockedByDefault);
    printf("CR4 Before=0x%llx\n", r.Cr4Before);
    printf("CR4 After Set=0x%llx\n", r.Cr4AfterSet);
    printf("CR4 After Restore=0x%llx\n", r.Cr4AfterRestore);
    printf("VMXON Phys=0x%llx\n", r.VmxonPhysicalAddress);
    printf("VMX Revision=0x%x\n", r.VmxRevisionId);
    printf("ErrorStage=%lu\n", r.ErrorStage);

    CloseHandle(h);
    return 0;
}
