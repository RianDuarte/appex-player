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
    UCHAR buf[512]; DWORD sz;
    HANDLE f = CreateFileA("payloads/guest_sectioned/build/payload_48w.apxv", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!f) { printf("FAIL: file\n"); return 1; }
    ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
    APPEX_48V_SECTIONED_PAYLOAD_RESULT r = {}; DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, 0x222194, buf, sz, &r, sizeof(r), &ret, NULL);
    printf("0x865 with 4.8W: ok=%d err=%lu ret=%lu\n", ok, ok?0:GetLastError(), ret);
    printf("HeaderValid=%llu Text=%llu Handler=%llu Data=%llu\n", r.HeaderValid, r.TextLoaded, r.HandlerLoaded, r.DataLoaded);
    printf("VMExec=%llu VMSucc=%llu Exit=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded, r.ExitCount);
    printf("Failure=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);
    CloseHandle(d);
    return 0;
}
