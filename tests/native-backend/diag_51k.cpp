#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!d||d==INVALID_HANDLE_VALUE){printf("FAIL: open err=%d\n",GetLastError());return 1;}
    APPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT r;
    memset(&r,0,sizeof(r));
    DWORD ret=0;
    BOOL ok=DeviceIoControl(d,IOCTL_APPEX_51K_VMX_LIFECYCLE_AUDIT,NULL,0,&r,sizeof(r),&ret,NULL);
    if(!ok){printf("IOCTL FAIL err=%d\n",GetLastError());CloseHandle(d);return 1;}
    printf("HostCr0Raw=0x%llX\n",r.HostCr0Raw);
    printf("HostCr4Raw=0x%llX\n",r.HostCr4Raw);
    printf("Cr0Fixed0=0x%llX\n",r.Cr0Fixed0);
    printf("Cr0Fixed1=0x%llX\n",r.Cr0Fixed1);
    printf("Cr4Fixed0=0x%llX\n",r.Cr4Fixed0);
    printf("Cr4Fixed1=0x%llX\n",r.Cr4Fixed1);
    printf("HostCr0Adjusted=0x%llX\n",r.HostCr0Adjusted);
    printf("HostCr4Adjusted=0x%llX\n",r.HostCr4Adjusted);
    printf("FailureMask=0x%llX\n",r.FailureMask);
    printf("VmxLifecycleAuditPassed=%llu\n",r.VmxLifecycleAuditPassed);
    UINT64 cr0Ok = ((r.HostCr0Raw != 0) && ((r.HostCr0Raw & r.Cr0Fixed0) == r.Cr0Fixed0) && ((r.HostCr0Raw & ~r.Cr0Fixed1) == 0)) ? 1 : 0;
    UINT64 cr4Ok = ((r.HostCr4Raw != 0) && ((r.HostCr4Raw & r.Cr4Fixed0) == r.Cr4Fixed0) && ((r.HostCr4Raw & ~r.Cr4Fixed1) == 0)) ? 1 : 0;
    printf("Manual cr0Ok=%llu cr4Ok=%llu\n", cr0Ok, cr4Ok);
    printf("~Cr0Fixed1 & HostCr0Raw = 0x%llX\n", (~r.Cr0Fixed1 & r.HostCr0Raw));
    printf("~Cr4Fixed1 & HostCr4Raw = 0x%llX\n", (~r.Cr4Fixed1 & r.HostCr4Raw));
    printf("Cr0Fixed0 & ~HostCr0Raw = 0x%llX\n", (r.Cr0Fixed0 & ~r.HostCr0Raw));
    printf("Cr4Fixed0 & ~HostCr4Raw = 0x%llX\n", (r.Cr4Fixed0 & ~r.HostCr4Raw));
    CloseHandle(d);
    return 0;
}
