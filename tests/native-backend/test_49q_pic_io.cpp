// test_49q_pic_io.cpp - Fase 4.9Q-FIX8 Serial Trace
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    printf("\n=== 4.9Q-FIX8 Serial Trace ===\n");
    HANDLE d=CreateFileA("\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!d||d==INVALID_HANDLE_VALUE){printf("FAIL:open\n");return 1;}

    printf("\n--- RUNTIME 0x898 ---\n");
    {UCHAR buf[4096];DWORD sz=0;
     HANDLE f=CreateFileA("payloads/guest_pic_pit_io_timer/build/payload_49q.apxv",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
     if(!f||f==INVALID_HANDLE_VALUE){printf("FAIL:payload\n");CloseHandle(d);return 1;}
     ReadFile(f,buf,sizeof(buf),&sz,NULL);CloseHandle(f);
     APPEX_49F_SAFE_INT20_RESULT r={};DWORD ret=0;
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_49Q_PIC_IO_RUNTIME,buf,sz,&r,sizeof(r),&ret,NULL);
     printf("Vml=%llu Vmxoff=%llu OfficialSerial='%.16s' (len=%llu)\n",r.VmlaunchSucceeded,r.VmxoffSucceeded,r.SerialBuffer,r.SerialBufferLength);
     printf("OfficialHex="); for(UINT32 i=0;i<r.SerialBufferLength&&i<16;i++)printf("%02X ",(unsigned char)r.SerialBuffer[i]); printf("\n");
     printf("Exits=%llu Resumes=%llu ExitRsn=0x%llX\n",r.ExitCount,r.VmresumeCount,r.FinalExitReason);}

    printf("\n--- TRACE 0x899 ---\n");
    {APPEX_49Q_IO_TRACE_RESULT tr={};DWORD ret=0;
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_49Q_IO_TRACE_READ,NULL,0,&tr,sizeof(tr),&ret,NULL);
     if(!ok){printf("FAIL (err=%lu)\n",GetLastError());CloseHandle(d);return 1;}
     printf("TraceCount=%llu\n",tr.TraceCount);
     for(UINT32 i=0;i<tr.TraceCount&&i<64;i++){
         UINT8 v=(UINT8)tr.Entries[i].Value8;
         if(tr.Entries[i].Port!=0||tr.Entries[i].RaxAtEntry!=0){
             printf("  [%2u] port=0x%04llX rax=0x%016llX val=0x%02X",i,tr.Entries[i].Port,tr.Entries[i].RaxAtEntry,v);
             if(tr.Entries[i].Port==0x3F8)printf(" '%c'",v>=32&&v<127?(char)v:'?');
             if(tr.Entries[i].Port==0x20&&v==0x20)printf(" EOI");
             if(tr.Entries[i].Port==0x20&&v==0x11)printf(" ICW1");
             printf("\n");
         }
     }
     printf("\nCleanSerial (len=%llu): '",tr.CleanSerialLen);
     for(UINT32 i=0;i<tr.CleanSerialLen&&i<32;i++){UINT8 c=(UINT8)(tr.CleanSerial[i]&0xFF);printf("%c",c>=32&&c<127?c:'?');}
     printf("'\nCleanSerialHex=");
     for(UINT32 i=0;i<tr.CleanSerialLen&&i<32;i++)printf("%02X ",(unsigned char)(tr.CleanSerial[i]&0xFF));
     printf("\n");}

    CloseHandle(d);return 0;
}
