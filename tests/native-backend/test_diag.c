#include <windows.h>
#include <stdio.h>

#define CTL_CODE(DeviceType, Function, Method, Access) \
    (((DeviceType) << 16) | ((Access) << 14) | ((Function) << 2) | (Method))
#define FILE_DEVICE_UNKNOWN 0x00000022
#define METHOD_BUFFERED 0
#define FILE_ANY_ACCESS 0

#define IOCTL_90C CTL_CODE(FILE_DEVICE_UNKNOWN, 0x90C, METHOD_BUFFERED, FILE_ANY_ACCESS)

int main() {
    printf("CTL_CODE(0x22, 0x90C, 0, 0) = 0x%08lX\n", IOCTL_90C);
    printf("sizeof(OUTPUT)=%llu\n", (ULONGLONG)sizeof(struct {
        ULONG a[36]; ULONGLONG b[4];
    }));

    HANDLE h = CreateFileW(L"\\\\.\\APPEXHyper", GENERIC_READ|GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("Open FAILED: %lu\n", GetLastError());
        return 1;
    }
    printf("Device opened OK\n");

    // Try old known-good IOCTL 0x900 (BUILD_IDENTITY)
    #define IOCTL_900 CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900, METHOD_BUFFERED, FILE_ANY_ACCESS)
    printf("\n--- Testing IOCTL 0x900 (BUILD_IDENTITY) ---\n");
    printf("IOCTL code = 0x%08lX\n", IOCTL_900);
    {
        char buf[256] = {0};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(h, IOCTL_900, NULL, 0, buf, sizeof(buf), &ret, NULL);
        printf("Result: ok=%d err=%lu ret=%lu\n", ok, GetLastError(), ret);
    }

    // Try IOCTL 0x90C
    printf("\n--- Testing IOCTL 0x90C (VMXON_OFF) ---\n");
    printf("IOCTL code = 0x%08lX\n", IOCTL_90C);
    {
        char buf[256] = {0};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(h, IOCTL_90C, NULL, 0, buf, sizeof(buf), &ret, NULL);
        printf("Result: ok=%d err=%lu ret=%lu\n", ok, GetLastError(), ret);
    }

    CloseHandle(h);
    return 0;
}
