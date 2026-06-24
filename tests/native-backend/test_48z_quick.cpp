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
    HANDLE f = CreateFileA("payloads/guest_kernel/build/payload_48z.apxv", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!f) { printf("FAIL: file\n"); return 1; }
    ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
    APPEX_48V_SECTIONED_PAYLOAD_RESULT r = {}; DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_48W_SECTIONED_DATA_PAYLOAD, buf, sz, &r, sizeof(r), &ret, NULL);
    printf("ok=%d err=%lu ret=%lu\n", ok, ok?0:GetLastError(), ret);
    printf("HeaderValid=%llu Sections=%llu Text=%llu Handler=%llu Data=%llu\n", r.HeaderValid, r.SectionCount, r.TextLoaded, r.HandlerLoaded, r.DataLoaded);
    printf("DataByte=0x%02llX('%c')\n", r.DataByteRead, (char)r.DataByteRead);
    printf("VMExec=%llu Exit=%llu Vmresume=%llu\n", r.VmlaunchExecuted, r.ExitCount, r.VmresumeCount);
    char s[17]={}; memcpy(s, r.SerialBuffer, min(r.SerialBufferLength,16));
    printf("Serial='%s'(len=%llu) Match=%llu\n", s, r.SerialBufferLength, r.SerialMatches);
    printf("Failure=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);
    CloseHandle(d);
    return 0;
}
