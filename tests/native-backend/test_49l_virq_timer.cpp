// test_49l_virq_timer.cpp - Fase 4.9L Virtual IRQ Controller
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    printf("\n=== 4.9L Virtual IRQ Controller ===\n");
    HANDLE d = CreateFileA("\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!d||d==INVALID_HANDLE_VALUE){printf("FAIL:open\n");return 1;}
    printf("[OK] Driver opened\n");
    printf("\n--- AUDIT 0x88D ---\n");
    {APPEX_49F_AUDIT_RESULT a={};DWORD ret=0;
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_49L_VIRQ_AUDIT_NO_RUNTIME,NULL,0,&a,sizeof(a),&ret,NULL);
     printf("ok=%d Fail=%llu %s\n",ok,a.FailureMask,a.FailureMask==0?"[PASS]":"[FAIL]");}
    printf("\n--- RUNTIME 0x88E (TargetTicks=5) ---\n");
    {UCHAR buf[4096];DWORD sz=0;
     HANDLE f=CreateFileA("payloads/guest_prog_timer/build/payload_49k.apxv",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
     if(!f||f==INVALID_HANDLE_VALUE){printf("FAIL:payload\n");CloseHandle(d);return 1;}
     ReadFile(f,buf,sizeof(buf),&sz,NULL);CloseHandle(f);
     printf("[OK] Payload: %lu bytes\n",sz);
     APPEX_49F_SAFE_INT20_RESULT r={};DWORD ret=0;
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_49L_VIRQ_TIMER_RUNTIME,buf,sz,&r,sizeof(r),&ret,NULL);
     printf("ok=%d ret=%lu\n",ok,ret);
     if(!ok){printf("err=%lu\n",GetLastError());CloseHandle(d);return 1;}
     printf("  Vmlaunch=%llu Vmxoff=%llu\n",r.VmlaunchSucceeded,r.VmxoffSucceeded);
     printf("  Serial='%.16s' (len=%llu)\n",r.SerialBuffer,r.SerialBufferLength);
     printf("  TimerHandlerReached=%llu Returned=%llu\n",r.TimerHandlerReached,r.ReturnedAfterInterrupt);
     printf("  ExitRsn=0x%llX Exits=%llu Resumes=%llu\n",r.FinalExitReason,r.ExitCount,r.VmresumeCount);
     printf("  SafetyChecksPassed=%llu InjectionPrepared=%llu\n",r.SafetyChecksPassed,r.InjectionPrepared);
     printf("  Fail=0x%llX Flags=0x%llX\n",r.FailureMask,r.Flags);
     printf("\n--- Result ---\n");
     if(r.VmlaunchSucceeded&&r.VmxoffSucceeded&&r.FinalExitReason==12)
         printf("[PASS] 4.9L: Virq layer working, guest completed\n");
     else printf("[FAIL]\n");}
    CloseHandle(d);return 0;
}
