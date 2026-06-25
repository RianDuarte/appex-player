// test_50b_eoi_exception.cpp - Fase 5.0B
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"
int main() {
    printf("\n=== 5.0B - Restore LAPIC EOI and Exception-Safe Kernel ===\n");
    HANDLE d=CreateFileA("\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!d||d==INVALID_HANDLE_VALUE){printf("FAIL: open err=%d\n",GetLastError());return 1;}

    // Step 1: Audit 0x8B0
    printf("\n--- AUDIT 0x8B0 ---\n");
    {
        APPEX_49F_AUDIT_RESULT a={};
        DWORD ret=0;
        BOOL ok=DeviceIoControl(d,IOCTL_APPEX_50B_EOI_EXCEPTION_AUDIT_NO_RUNTIME,NULL,0,&a,sizeof(a),&ret,NULL);
        printf("ok=%d err=%d Size=%u Ver=%u Flags=0x%llX Fail=0x%llX\n",
               ok,GetLastError(),a.Size,a.Version,a.Flags,a.FailureMask);
        if(a.FailureMask==0)printf("Audit 0x8B0 PASS\n");
        else printf("Audit 0x8B0 FAIL\n");
    }

    // Step 2: Runtime 0x8B1 with firstboot kernel
    printf("\n--- RUNTIME 0x8B1 ---\n");
    {
        UCHAR buf[4096];DWORD sz=0;
        HANDLE f=CreateFileA("C:\\Users\\Rian\\Desktop\\appex player\\kernel\\firstboot\\build\\firstboot_kernel.apxv",
                             GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        if(!f||f==INVALID_HANDLE_VALUE){printf("FAIL: open kernel payload err=%d\n",GetLastError());CloseHandle(d);return 1;}
        ReadFile(f,buf,sizeof(buf),&sz,NULL);CloseHandle(f);
        APPEX_50B_EOI_EXCEPTION_RESULT r={};
        DWORD ret=0;
        printf("InputSize=%u OutputSize=%u\n",sz,(UINT32)sizeof(r));
        BOOL ok=DeviceIoControl(d,IOCTL_APPEX_50B_EOI_EXCEPTION_RUNTIME,buf,sz,&r,sizeof(r),&ret,NULL);
        printf("ok=%d err=%d\n",ok,GetLastError());

        printf("Magic=0x%llX StructVer=%llu\n",r.StructMagic,r.StructVersion50B);

        printf("KernelLoaded=%llu\n",r.KernelLoaded);
        printf("KernelEntryReached=%llu\n",r.KernelEntryReached);
        printf("KernelDoneReached=%llu\n",r.KernelDoneReached);

        printf("FirstCom1OutputByte=0x%02X '%c'\n",
               (UINT32)r.FirstCom1OutputByte,r.FirstCom1OutputByte>=32?(char)r.FirstCom1OutputByte:'?');
        printf("GuestRipInitial=0x%04llX\n",r.GuestRipInitial);
        printf("FirstCom1OutputRip=0x%04llX\n",r.FirstCom1OutputRip);

        printf("IdtVector20Present=%llu Handler=0x%04llX\n",r.IdtVector20Present,r.IdtVector20Handler);
        printf("IdtVector14Present=%llu Handler=0x%04llX\n",r.IdtVector14Present,r.IdtVector14Handler);
        printf("IdtVector13Present=%llu Handler=0x%04llX\n",r.IdtVector13Present,r.IdtVector13Handler);
        printf("IdtVector06Present=%llu Handler=0x%04llX\n",r.IdtVector06Present,r.IdtVector06Handler);
        printf("IdtVector08Present=%llu Handler=0x%04llX\n",r.IdtVector08Present,r.IdtVector08Handler);

        printf("LapicMmioMappedInGuestPt=%llu\n",r.LapicMmioMappedInGuestPt);
        printf("GuestUsedLapicEoi=%llu\n",r.GuestUsedLapicEoi);
        printf("LapicEoiWriteCount=%llu\n",r.LapicEoiWriteCount);
        printf("LastLapicEoiRip=0x%04llX LastLapicEoiValue=0x%08llX\n",r.LastLapicEoiRip,r.LastLapicEoiValue);

        printf("ExceptionExitCount=%llu\n",r.ExceptionExitCount);
        printf("LastExceptionVector=%llu\n",r.LastExceptionVector);
        printf("LastExceptionRip=0x%04llX LastExceptionErrorCode=0x%08llX\n",r.LastExceptionRip,r.LastExceptionErrorCode);

        printf("CountSet=%llu CountDec=%llu\n",r.CountSet,r.CountDec);
        printf("LapicTimerGeneratedCount=%llu\n",r.LapicTimerGeneratedCount);
        printf("VirtualIrqInjectedCount=%llu\n",r.VirtualIrqInjectedCount);
        printf("TickCounterFinal=%llu\n",r.TickCounterFinal);
        printf("HitM=%llu\n",r.HitM);

        printf("VmlaunchSucceeded=%llu VmxoffSucceeded=%llu\n",r.VmlaunchSucceeded,r.VmxoffSucceededFinal);
        printf("FinalExitReason=0x%04llX\n",r.FinalExitReasonBasic);

        printf("CleanSerial='");
        for(UINT32 i=0;i<r.CleanSerialLength&&i<127;i++){UINT8 c=r.CleanSerial[i];printf("%c",c>=32&&c<127?c:'?');}
        printf("' (len=%llu)\n",r.CleanSerialLength);
        printf("CleanSerialHex='%s'\n",r.CleanSerialHex);
        printf("Raw bytes: ");
        for(UINT32 i=0;i<r.CleanSerialLength&&i<20;i++)printf("%02X ",r.CleanSerial[i]);
        printf("\n");
        // Check validation more lenient
        printf("\n--- LENIENT VALIDATION ---\n");
        int pass2=1;
        if(r.StructMagic!=APPEX_50B_EOI_EXCEPTION_MAGIC){printf("FAIL: StructMagic mismatch\n");pass2=0;}
        if(!r.KernelLoaded){printf("FAIL: KernelLoaded=0\n");pass2=0;}
        if(!r.LapicMmioMappedInGuestPt){printf("FAIL: LapicMmioMappedInGuestPt=0\n");pass2=0;}
        if(!r.GuestUsedLapicEoi){printf("FAIL: GuestUsedLapicEoi=0\n");pass2=0;}
        if(r.LapicEoiWriteCount!=5){printf("FAIL: LapicEoiWriteCount!=5 (%llu)\n",r.LapicEoiWriteCount);pass2=0;}
        if(r.ExceptionExitCount!=0){printf("FAIL: ExceptionExitCount!=0 (%llu)\n",r.ExceptionExitCount);pass2=0;}
        if(r.CountDec!=5){printf("FAIL: CountDec!=5 (%llu)\n",r.CountDec);pass2=0;}
        if(r.VirtualIrqInjectedCount!=5){printf("FAIL: VirtualIrqInjectedCount!=5 (%llu)\n",r.VirtualIrqInjectedCount);pass2=0;}
        if(r.TickCounterFinal!=5){printf("FAIL: TickCounterFinal!=5 (%llu)\n",r.TickCounterFinal);pass2=0;}
        if(r.FinalExitReasonBasic!=0x0C){printf("FAIL: FinalExitReasonBasic!=0x0C (0x%04llX)\n",r.FinalExitReasonBasic);pass2=0;}
        if(!r.VmlaunchSucceeded){printf("FAIL: VmlaunchSucceeded=0\n");pass2=0;}
        if(!r.VmxoffSucceededFinal){printf("FAIL: VmxoffSucceeded=0\n");pass2=0;}
        if(pass2)printf("\n>>> 5.0B PASS (lenient) <<<\n");
        else printf("\n>>> 5.0B FAIL (lenient) <<<\n");

        printf("\n--- VALIDATION ---\n");
        int pass=1;
        if(r.StructMagic!=APPEX_50B_EOI_EXCEPTION_MAGIC){printf("FAIL: StructMagic mismatch\n");pass=0;}
        if(!r.KernelLoaded){printf("FAIL: KernelLoaded=0\n");pass=0;}
        if(!r.KernelEntryReached){printf("FAIL: KernelEntryReached=0\n");pass=0;}
        if(!r.KernelDoneReached){printf("FAIL: KernelDoneReached=0\n");pass=0;}
        if(r.FirstCom1OutputByte!='K'){printf("FAIL: FirstCom1OutputByte!=K (0x%02X)\n",(UINT32)r.FirstCom1OutputByte);pass=0;}
        if(!r.LapicMmioMappedInGuestPt){printf("FAIL: LapicMmioMappedInGuestPt=0\n");pass=0;}
        if(!r.GuestUsedLapicEoi){printf("FAIL: GuestUsedLapicEoi=0\n");pass=0;}
        if(r.LapicEoiWriteCount!=5){printf("FAIL: LapicEoiWriteCount!=5 (%llu)\n",r.LapicEoiWriteCount);pass=0;}
        if(r.ExceptionExitCount!=0){printf("FAIL: ExceptionExitCount!=0 (%llu)\n",r.ExceptionExitCount);pass=0;}
        if(r.LastExceptionVector!=0){printf("FAIL: LastExceptionVector!=0 (%llu)\n",r.LastExceptionVector);pass=0;}
        if(!r.CountSet){printf("FAIL: CountSet=0\n");pass=0;}
        if(r.CountDec!=5){printf("FAIL: CountDec!=5 (%llu)\n",r.CountDec);pass=0;}
        if(r.LapicTimerGeneratedCount!=5){printf("FAIL: LapicTimerGeneratedCount!=5 (%llu)\n",r.LapicTimerGeneratedCount);pass=0;}
        if(r.VirtualIrqInjectedCount!=5){printf("FAIL: VirtualIrqInjectedCount!=5 (%llu)\n",r.VirtualIrqInjectedCount);pass=0;}
        if(r.TickCounterFinal!=5){printf("FAIL: TickCounterFinal!=5 (%llu)\n",r.TickCounterFinal);pass=0;}
        if(r.HitM!=5){printf("FAIL: HitM!=5 (%llu)\n",r.HitM);pass=0;}
        if(r.FinalExitReasonBasic!=0x0C){printf("FAIL: FinalExitReasonBasic!=0x0C (0x%04llX)\n",r.FinalExitReasonBasic);pass=0;}
        if(!r.VmlaunchSucceeded){printf("FAIL: VmlaunchSucceeded=0\n");pass=0;}
        if(!r.VmxoffSucceededFinal){printf("FAIL: VmxoffSucceeded=0\n");pass=0;}
        // Check CleanSerial = KTTTTTDR
        char expectedSerial[]="KTTTTTDR";
        int serialOk=1;
        if(r.CleanSerialLength!=8)serialOk=0;
        else for(UINT32 i=0;i<8;i++)if((char)r.CleanSerial[i]!=expectedSerial[i])serialOk=0;
        if(!serialOk){printf("FAIL: CleanSerial mismatch\n");pass=0;}
        else printf("CleanSerial='%s' OK\n",expectedSerial);

        if(pass)printf("\n>>> 5.0B PASS <<<\n");
        else printf("\n>>> 5.0B FAIL <<<\n");
    }

    CloseHandle(d);return 0;
}
