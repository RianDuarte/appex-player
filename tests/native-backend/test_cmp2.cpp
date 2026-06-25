#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
UCHAR buf[4096];DWORD sz;
void load(){HANDLE f=CreateFileA("payloads/guest_prog_timer/build/payload_49k.apxv",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);ReadFile(f,buf,sizeof(buf),&sz,NULL);CloseHandle(f);}
int main() {
    HANDLE d = CreateFileA("\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!d){printf("FAIL:open\n");return 1;}
    load(); printf("Payload:%lu\n",sz);
    printf("===49F===\n");
    {APPEX_49F_SAFE_INT20_RESULT r={};DWORD ret=0;
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_INJECT,buf,sz,&r,sizeof(r),&ret,NULL);
     printf("ok=%d err=%lu Vml=%llu Vmxoff=%llu Fail=0x%llX Serial='%.16s'\n",
            ok,ok?0:GetLastError(),r.VmlaunchSucceeded,r.VmxoffSucceeded,r.FailureMask,r.SerialBuffer);}
    load(); printf("===49K===\n");
    {APPEX_49I_TICK_LOOP_RESULT r={};DWORD ret=0;
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_RUNTIME,buf,sz,&r,sizeof(r),&ret,NULL);
     printf("ok=%d err=%lu Vml=%llu Vmxoff=%llu Fail=0x%llX Serial='%.16s'\n",
            ok,ok?0:GetLastError(),r.VmlaunchSucceeded,r.VmxoffSucceeded,r.FailureMask,r.SerialBuffer);}
    CloseHandle(d);return 0;
}
