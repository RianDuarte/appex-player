#include <windows.h>
#include <stdio.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_50B_EOI_EXCEPTION_RUNTIME CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8B1, METHOD_BUFFERED, FILE_ANY_ACCESS)

int main() {
    HANDLE h = CreateFileW(APPEX_DEVICE, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: open err=%lu\n", GetLastError());
        return 1;
    }
    char buf[256];
    DWORD ret;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_50B_EOI_EXCEPTION_RUNTIME, buf, sizeof(buf), buf, sizeof(buf), &ret, NULL);
    DWORD err = GetLastError();
    CloseHandle(h);
    if (!ok && err == ERROR_ACCESS_DENIED) {
        printf("PASS: 0x8B1 blocked (ACCESS_DENIED)\n");
        return 0;
    }
    printf("FAIL: ok=%d err=%lu (expected ACCESS_DENIED=5)\n", ok, err);
    return 1;
}
