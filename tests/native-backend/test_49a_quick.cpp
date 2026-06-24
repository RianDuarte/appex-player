#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (!d) { printf("FAIL: open\n"); return 1; }
    UCHAR buf[2048]; DWORD sz;
    HANDLE f = CreateFileA("payloads/guest_kernel_timer/build/payload_49a.apxv", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!f) { printf("FAIL: file\n"); return 1; }
    ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
    APPEX_49A_TIMER_INTERRUPT_RESULT r = {}; DWORD ret = 0;
    printf("sizeof(r)=%zu\n", sizeof(r));
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49A_TIMER_INTERRUPT_INJECTION, buf, sz, &r, sizeof(r), &ret, NULL);
    printf("ok=%d err=%lu ret=%lu\n", ok, ok?0:GetLastError(), ret);
    printf("Header=%llu Timer=%llu Injected=%llu Reached=%llu Returned=%llu\n", r.HeaderValid, r.TimerHandlerLoaded, r.TimerInterruptInjected, r.TimerHandlerReached, r.ReturnedAfterInterrupt);
    char s[17]={}; memcpy(s, r.SerialBuffer, min(r.SerialBufferLength,16));
    printf("Serial='%s'(len=%llu) ExitReason=0x%llX\n", s, r.SerialBufferLength, r.FirstExitReason);
    printf("VMLAUNCH=%llu/%llu Exit=%llu Vmresume=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded, r.ExitCount, r.VmresumeCount);
    printf("Failure=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);
    CloseHandle(d); return 0;
}
