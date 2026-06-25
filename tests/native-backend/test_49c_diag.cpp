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
    UINT32 iocode = IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX;
    printf("IOCTL code from header: 0x%08X\n", iocode);
    APPEX_49C_INTR_DIAG_RESULT r = {}; DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, iocode, buf, sz, &r, sizeof(r), &ret, NULL);
    printf("ok=%d err=%lu ret=%lu\n", ok, ok?0:GetLastError(), ret);
    if (ok) {
        printf("Header=%llu Sections=%llu Text=%llu\n", r.HeaderValid, r.SectionCount, r.TextLoaded);
        printf("Serial=%.16s(exit=%llu resume=%llu)\n", r.SerialBuffer, r.ExitCount, r.VmresumeCount);
        printf("RFLAGS=0x%llX IntState=0x%llX\n", r.GuestRflagsBefore, r.GuestInterruptibilityState);
        printf("EntryCtl=0x%llX ExitCtl=0x%llX\n", r.VmEntryControls, r.VmExitControls);
        printf("PinCtl=0x%llX PrimCtl=0x%llX SecCtl=0x%llX\n", r.PinBasedControls, r.PrimaryProcControls, r.SecondaryProcControls);
        printf("IDT=0x%llX/0x%llX GDT=0x%llX/0x%llX\n", r.IdtBase, r.IdtLimit, r.GdtBase, r.GdtLimit);
        printf("CS=0x%llX AR=0x%llX\n", r.CsSelector, r.CsAccessRights);
    }
    CloseHandle(d); return 0;
}
