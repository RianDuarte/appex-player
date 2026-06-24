#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (d == INVALID_HANDLE_VALUE) { printf("FAIL: Cannot open driver\n"); return 1; }
    printf("sizeof(APPEX_48O_BASIC_COM1_UART_RESULT)=%zu\n", sizeof(APPEX_48O_BASIC_COM1_UART_RESULT));
    
    // First test with GET_VERSION to check driver is working
    APPEX_DRIVER_VERSION ver = {};
    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_GET_VERSION, NULL, 0, &ver, sizeof(ver), &bytes, NULL);
    printf("GET_VERSION: ok=%d err=%lu bytes=%lu\n", ok, ok ? 0 : GetLastError(), bytes);
    
    // Now try the 4.8O IOCTL with the exact output length the driver expects
    char buf[1024] = {};
    ULONG outLen = sizeof(APPEX_48O_BASIC_COM1_UART_RESULT);
    bytes = 0;
    ok = DeviceIoControl(d, IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT, NULL, 0, buf, outLen, &bytes, NULL);
    printf("4.8O: ok=%d err=%lu bytes=%lu outLen=%lu\n", ok, ok ? 0 : GetLastError(), bytes, outLen);
    if (ok && bytes >= sizeof(APPEX_48O_BASIC_COM1_UART_RESULT)) {
        APPEX_48O_BASIC_COM1_UART_RESULT* r = (APPEX_48O_BASIC_COM1_UART_RESULT*)buf;
        printf("  VmlaunchExecuted=%llu FailureMask=0x%llX\n", r->VmlaunchExecuted, r->FailureMask);
        printf("  ExitCount=%llu VmresumeCount=%llu\n", r->ExitCount, r->VmresumeCount);
    }
    
    // Try 4.8N to confirm driver still works
    APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT r48n = {};
    bytes = 0;
    ok = DeviceIoControl(d, IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1, NULL, 0, &r48n, sizeof(r48n), &bytes, NULL);
    printf("4.8N: ok=%d err=%lu bytes=%lu Vmlaunch=%llu Fail=0x%llX\n", ok, ok ? 0 : GetLastError(), bytes, r48n.VmlaunchExecuted, r48n.FailureMask);
    
    CloseHandle(d);
    return 0;
}
