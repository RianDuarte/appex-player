#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (!d) { printf("FAIL: open\n"); return 1; }
    // Try known-working IOCTL first
    APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT audit = {}; DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME, NULL, 0, &audit, sizeof(audit), &ret, NULL);
    printf("0x864: ok=%d err=%lu ret=%lu\n", ok, ok?0:GetLastError(), ret);
    // Now test 0x875
    UINT32 iocode = IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX;
    UINT32 diff = iocode ^ 0x2221D4;
    printf("0x875 value=0x%08X diff_from_expected=%u\n", iocode, diff);
    CloseHandle(d); return 0;
}
