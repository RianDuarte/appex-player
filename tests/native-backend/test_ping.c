#include <windows.h>
#include <stdio.h>

#define CTL_CODE(DeviceType, Function, Method, Access) \
    (((DeviceType) << 16) | ((Access) << 14) | ((Function) << 2) | (Method))

#define IOCTL_PING CTL_CODE(0x22, 0x800, 0, 0)
#define IOCTL_900 CTL_CODE(0x22, 0x900, 0, 0)
#define IOCTL_90C CTL_CODE(0x22, 0x90C, 0, 0)
#define IOCTL_911 CTL_CODE(0x22, 0x911, 0, 0)

typedef struct {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG Vmxenabled;
    ULONG VmcsLoaded;
    ULONG Pad[50];
    ULONGLONG Data[8];
} OUTBUF;

int main() {
    HANDLE h = CreateFileW(L"\\\\.\\APPEXHyper", GENERIC_READ|GENERIC_WRITE,
        0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("Open FAILED: %lu\n", GetLastError());
        return 1;
    }
    printf("Device opened OK\n");
    printf("IOCTL_PING  = 0x%08lX\n", IOCTL_PING);
    printf("IOCTL_900   = 0x%08lX\n", IOCTL_900);
    printf("IOCTL_90C   = 0x%08lX\n", IOCTL_90C);
    printf("IOCTL_911   = 0x%08lX\n\n", IOCTL_911);

    // Test IOCTL 0x800 (old PING)
    {
        OUTBUF buf = {0};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(h, IOCTL_PING, NULL, 0, &buf, sizeof(buf), &ret, NULL);
        printf("IOCTL 0x800 PING: ok=%d err=%lu ret=%lu\n", ok, GetLastError(), ret);
        printf("  Magic=0x%x Size=%lu\n", buf.Magic, buf.Size);
    }

    // Test IOCTL 0x900 (BUILD_IDENTITY)
    {
        OUTBUF buf = {0};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(h, IOCTL_900, NULL, 0, &buf, 512, &ret, NULL);
        printf("IOCTL 0x900 BUILD_IDENTITY: ok=%d err=%lu ret=%lu\n", ok, GetLastError(), ret);
    }

    // Test IOCTL 0x90C (VMXON_OFF)
    {
        OUTBUF buf = {0};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(h, IOCTL_90C, NULL, 0, &buf, sizeof(buf), &ret, NULL);
        printf("IOCTL 0x90C VMXON_OFF: ok=%d err=%lu ret=%lu\n", ok, GetLastError(), ret);
    }

    // Test IOCTL 0x911 (VMCS_AUDIT)
    {
        OUTBUF buf = {0};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(h, IOCTL_911, NULL, 0, &buf, sizeof(buf), &ret, NULL);
        printf("IOCTL 0x911 VMCS_AUDIT: ok=%d err=%lu ret=%lu\n", ok, GetLastError(), ret);
    }

    CloseHandle(h);
    return 0;
}
