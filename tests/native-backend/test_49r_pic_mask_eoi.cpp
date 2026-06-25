// test_49r_pic_mask_eoi.cpp - Fase 4.9R
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    printf("\n=== 4.9R PIC Mask+EOI ===\n");
    HANDLE d=CreateFileA("\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!d||d==INVALID_HANDLE_VALUE){printf("FAIL:open\n");return 1;}

    printf("\n--- AUDIT 0x89A ---\n");
    {APPEX_49F_AUDIT_RESULT a={};DWORD ret=0;
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_49R_PIC_MASK_EOI_AUDIT_NO_RUNTIME,NULL,0,&a,sizeof(a),&ret,NULL);
     printf("ok=%d Fail=%llu %s\n",ok,a.FailureMask,a.FailureMask==0?"[PASS]":"[FAIL]");}

    printf("\n--- RUNTIME 0x89B ---\n");
    {UCHAR buf[4096];DWORD sz=0;
     HANDLE f=CreateFileA("payloads/guest_pic_mask_eoi_timer/build/payload_49r.apxv",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
     if(!f||f==INVALID_HANDLE_VALUE){printf("FAIL:payload\n");CloseHandle(d);return 1;}
     ReadFile(f,buf,sizeof(buf),&sz,NULL);CloseHandle(f);
     printf("[OK] Payload: %lu bytes\n",sz);
     APPEX_49F_SAFE_INT20_RESULT r={};DWORD ret=0;
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_49R_PIC_MASK_EOI_RUNTIME,buf,sz,&r,sizeof(r),&ret,NULL);
     printf("ok=%d ret=%lu\n",ok,ret);if(!ok){CloseHandle(d);return 1;}
     printf("Vml=%llu Vmxoff=%llu Exits=%llu Resumes=%llu ExitRsn=0x%llX\n",r.VmlaunchSucceeded,r.VmxoffSucceeded,r.ExitCount,r.VmresumeCount,r.FinalExitReason);
     printf("Fail=0x%llX\n",r.FailureMask);}

    printf("\n--- TRACE 0x899 ---\n");
    {APPEX_49Q_IO_TRACE_RESULT tr={};DWORD ret=0;
     BOOL ok=DeviceIoControl(d,IOCTL_APPEX_49Q_IO_TRACE_READ,NULL,0,&tr,sizeof(tr),&ret,NULL);
     if(!ok){printf("FAIL\n");CloseHandle(d);return 1;}
     printf("TraceCount=%llu CleanSerial='",tr.TraceCount);
     for(UINT32 i=0;i<tr.CleanSerialLen&&i<32;i++){UINT8 c=(UINT8)(tr.CleanSerial[i]&0xFF);printf("%c",c>=32&&c<127?c:'?');}
     printf("' (len=%llu)\nCleanHex=",tr.CleanSerialLen);
     for(UINT32 i=0;i<tr.CleanSerialLen&&i<32;i++)printf("%02X ",(unsigned char)(tr.CleanSerial[i]&0xFF));
     printf("\n");}

    CloseHandle(d);return 0;
}
