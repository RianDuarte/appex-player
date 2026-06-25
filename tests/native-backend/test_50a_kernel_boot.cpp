// test_50a_kernel_boot.cpp - Fase 5.0A-FIX16
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    printf("\n=== 5.0A-FIX16 ===\n");
    HANDLE d=CreateFileA("\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!d||d==INVALID_HANDLE_VALUE){printf("FAIL: open err=%d\n",GetLastError());return 1;}
    printf("\n--- INJECTION-ENABLED 0x8AD ---\n");
    {UCHAR buf[4096];DWORD sz=0;
     HANDLE f=CreateFileA("C:\\Users\\Rian\\Desktop\\appex player\\tests\\native-backend\\payloads\\guest_pic_pit_io_timer\\build\\payload_49q.apxv",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
     if(!f||f==INVALID_HANDLE_VALUE){printf("FAIL: open payload err=%d\n",GetLastError());CloseHandle(d);return 1;}
     ReadFile(f,buf,sizeof(buf),&sz,NULL);CloseHandle(f);
     APPEX_50A_KERNEL_BOOT_RESULT r={};
     DWORD ret=0;
     printf("InputSize=%u OutputSize=%u\n",sz,(UINT32)sizeof(r));
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_50A_KERNEL_BOOT_RUNTIME,buf,sz,&r,sizeof(r),&ret,NULL);
     printf("ok=%d err=%d Vml=%llu Exits=%llu ExitRsn=0x%llX VmxErr=%llu\n",
            ok,GetLastError(),r.VmlaunchSucceeded,r.ExitCount,r.FinalExitReason,r.VmInstructionError);
     printf("Magic=0x%llX FirstCom1=0x%02X '%c'\n",
            r.StructMagic,(UINT32)r.FirstCom1OutputByte,r.FirstCom1OutputByte>=32?(char)r.FirstCom1OutputByte:'?');
     printf("FirstExitRip=0x%04llX\n",r.FirstExitGuestRip);
     printf("CountSet=%llu CountDec=%llu LapicGen=%llu LapicDel=%llu VirqInj=%llu LapicEoi=%llu\n",
            r.CountSet,r.CountDec,r.LapicTimerGeneratedCount,r.LapicTimerDeliveredCount,
            r.VirtualIrqInjectedCount,r.LapicEoiWriteCount);
     printf("HitJ=%llu HitK=%llu HitN=%llu HitM=%llu HitL=%llu\n",r.HitJ,r.HitK,r.HitN,r.HitM,r.HitL);
     printf("CleanSerial='");
     for(UINT32 i=0;i<r.CleanSerialLength&&i<127;i++){UINT8 c=r.CleanSerial[i];printf("%c",c>=32&&c<127?c:'?');}
     printf("' (len=%llu)\n",r.CleanSerialLength);
     printf("\n--- EXIT TRACE (%llu entries) ---\n",r.ExitTraceCount);
     for(UINT32 i=0;i<r.ExitTraceCount&&i<16;i++){
         UINT8 v=(UINT8)r.ExitTraceValue8[i]; UINT64 rip=r.ExitTraceRip[i]; UINT64 p=r.ExitTracePort[i];
         UINT64 reason=r.ExitTraceReason[i]; UINT64 basic=reason&0xFFFF;
         printf("  [%2u] reason=0x%04llX rip=0x%04llX port=0x%04llX val=0x%02X",i,basic,rip,p,v);
         if(p==0x3F8)printf(" '%c'",v>=32&&v<127?(char)v:'?');
         if(basic==0x1E)printf(" I/O");
         else if(basic==0x0A)printf(" CPUID");
         else if(basic==0x0C)printf(" HLT");
         else if(basic==0x30)printf(" EPT");
         else if(basic==0x1F)printf(" RDMSR");
         else if(basic==0x20)printf(" WRMSR");
         else if(basic==0x00)printf(" EXCP");
         printf("\n");
     }
     printf("SerialBuffer='");
     for(UINT32 i=0;i<64;i++){UINT8 c=(UINT8)r.SerialBuffer[i];if(c)printf("%c",c>=32&&c<127?c:'?');}
     printf("'\n");
    }
    CloseHandle(d);return 0;
}
