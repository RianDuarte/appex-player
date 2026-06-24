#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

int main() {
    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (d == INVALID_HANDLE_VALUE) { printf("FAIL: cannot open driver\n"); return 1; }

    // Create minimal IOCTL 0x865 input
    UCHAR buf[256];
    memset(buf, 0xCC, sizeof(buf));  // fill with pattern
    // Put 'APXP' magic at offset 0
    buf[0] = 0x41; buf[1] = 0x50; buf[2] = 0x58; buf[3] = 0x50;
    // Version=3 at offset 4
    buf[4] = 3; buf[5] = 0;
    // HeaderSize=104 at offset 6
    buf[6] = 104; buf[7] = 0;
    // SectionCount=1 at offset 8
    buf[8] = 1; buf[9] = 0; buf[10] = 0; buf[11] = 0;

    // First test: known-working IOCTL 0x864 to verify dispatch
    APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT audit = {};
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME, NULL, 0, &audit, sizeof(audit), &ret, NULL);
    printf("IOCTL 0x864: ok=%s err=%lu ret=%lu\n", ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), ret);
    printf("audit.Runtime=%llu FailureMask=0x%llX\n", audit.Runtime, audit.FailureMask);

    // Now test 0x865
    UCHAR out[512] = {};
    UINT32 ioctlCode = IOCTL_APPEX_48V_SECTIONED_PAYLOAD_LOADER;
    printf("\nIOCTL code: 0x%08X\n", ioctlCode);
    ok = DeviceIoControl(d, ioctlCode, buf, 256, out, sizeof(out), &ret, NULL);
    printf("IOCTL 0x865: ok=%s err=%lu ret=%lu\n", ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), ret);
    if (ret >= 4) {
        UINT32 *raw = (UINT32 *)out;
        printf("First DWORD of output: 0x%08X\n", raw[0]);
    }
    CloseHandle(d);
    return 0;
}
