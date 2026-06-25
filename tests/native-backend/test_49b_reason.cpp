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
    BOOL ok = DeviceIoControl(d, 0x2221CC, buf, sz, &r, sizeof(r), &ret, NULL);
    printf("ok=%d\nSerial='%.16s'(len=%llu)\n", ok, r.SerialBuffer, r.SerialBufferLength);
    printf("Exit=%llu Resume=%llu\nLastExit=0x%llX\nFinalGuestRip=0x%llX\nVmError=%llu\nFailure=0x%llX\n",
        r.ExitCount, r.VmresumeCount, r.FinalExitReason, r.FinalGuestRip, r.VmInstructionErrorAfterResume, r.FailureMask);
    CloseHandle(d); return 0;
}
