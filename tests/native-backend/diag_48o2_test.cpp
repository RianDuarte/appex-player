#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (d == INVALID_HANDLE_VALUE) { printf("FAIL: Cannot open driver\n"); return 1; }
    
    // Try the 4.8O IOCTL  
    char buf[600] = {};
    ULONG outLen = 600;
    DWORD bytes = 0;
    DWORD err = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT, NULL, 0, buf, outLen, &bytes, &err);
    printf("ok=%d err=%lu bytes=%lu outLen=%lu\n", ok, err, bytes, outLen);
    APPEX_48O_BASIC_COM1_UART_RESULT* r = (APPEX_48O_BASIC_COM1_UART_RESULT*)buf;
    printf("  Size=%lu Vmlaunch=%llu Fail=0x%llX\n", r->Size, r->VmlaunchExecuted, r->FailureMask);
    printf("  ExitCnt=%llu VmresumeCnt=%llu\n", r->ExitCount, r->VmresumeCount);
    printf("  FirstByte=0x%02llX CR4=0x%llX\n", r->SerialBufferFirstByte, r->Cr4Original);
    
    // Now try with 4.8N to confirm
    APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT r48n = {};
    bytes = 0;
    ok = DeviceIoControl(d, IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1, NULL, 0, &r48n, sizeof(r48n), &bytes, NULL);
    printf("4.8N: ok=%d Vmlaunch=%llu Fail=0x%llX\n", ok, r48n.VmlaunchExecuted, r48n.FailureMask);
    
    CloseHandle(d);
    return 0;
}
