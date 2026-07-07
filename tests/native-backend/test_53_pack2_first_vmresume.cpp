#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>
#define IOCTL_P2 CTL_CODE(FILE_DEVICE_UNKNOWN,0x8DF,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define MAGIC 0x32485053
static int p=0,f=0;
static void X(const char* n,unsigned long long a,unsigned long long e){if(a==e){++p;printf("  PASS: %s\n",n);}else{++f;printf("  FAIL: %s=%llu exp %llu\n",n,a,e);}}
static void Y(const char* n,unsigned long long v){if(v){++p;printf("  PASS: %s\n",n);}else{++f;printf("  FAIL: %s=%llu\n",n,v);}}
int main(int argc,char*argv[]){
    if(argc<2){printf("usage: --blocked|--audit-only|--deferred-cleanup|--resume-guard|--rip-plan|--twohlt-layout|--asm-wrapper-audit|--full-preflight\n");return 2;}
    const char* md=argv[1];
    bool blk=strcmp(md,"--blocked")==0,aud=strcmp(md,"--audit-only")==0;
    bool dc=strcmp(md,"--deferred-cleanup")==0,rg=strcmp(md,"--resume-guard")==0;
    bool rip=strcmp(md,"--rip-plan")==0,tl=strcmp(md,"--twohlt-layout")==0;
    bool aw=strcmp(md,"--asm-wrapper-audit")==0,fp=strcmp(md,"--full-preflight")==0;
    if(!blk&&!aud&&!dc&&!rg&&!rip&&!tl&&!aw&&!fp){printf("unknown mode\n");return 2;}
    HANDLE h=CreateFileW(L"\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE){printf("FAIL: open\n");return 1;}
    char inBuf[512]={0}; DWORD ret; *(UINT32*)(inBuf+0)=MAGIC; *(UINT32*)(inBuf+4)=sizeof(UINT32)*12;
    for(int i=0;i<12;i++)((UINT32*)(inBuf))[2+i]=1;
    char outBuf[4096]={0};
    BOOL ok=DeviceIoControl(h,IOCTL_P2,inBuf,sizeof(UINT32)*12,outBuf,sizeof(outBuf),&ret,NULL);
    CloseHandle(h);
    if(!ok){printf("FAIL: IOCTL err=%lu\n",GetLastError());return 1;}
    UINT32* u=(UINT32*)outBuf;
    printf("=== 5.3-PACK2 %s ===\n",md+2);
    if(blk){X("StatusCode",u[2],0);Y("GateClosed",u[3]);X("VmlaunchAttempted",u[17],0);X("VmresumeAttempted",u[19],0);X("GuestEntered",u[21],0);X("BlockedByGate",u[6],1);}
    if(aud){X("StatusCode",u[2],0);Y("GateClosed",u[3]);X("VmlaunchAttempted",u[17],0);X("VmresumeAttempted",u[19],0);X("GuestEntered",u[21],0);}
    if(dc){Y("NoCleanupBeforeVmresume",u[41]);Y("NoFreeBeforeVmresume",u[42]);Y("VmcsNotCleared",u[43]);Y("VmxonStillActive",u[44]);Y("ResourcesAlive",u[45]);Y("CleanupAfter2ndExit",u[46]);Y("DeferredCleanupOK",u[47]);}
    if(rg){Y("ResumeGuardUsed",u[48]);Y("SingleShotEnforced",u[49]);Y("Cpu0Only",u[50]);Y("ReqPriorLaunch",u[51]);Y("ReqCurrentVmcs",u[52]);Y("ReqActiveVmxon",u[53]);}
    if(rip){Y("RipCaptured",u[32]);Y("InstLenCaptured",u[33]);Y("InstLenIsOne",u[34]);Y("ResumeRipCalc",u[35]);Y("RipWritten",u[36]);Y("RipAfterFirstHlt",u[37]);Y("RipAdvanced",u[38]);Y("SecondRipCaptured",u[39]);Y("SecondHltMatched",u[40]);}
    if(tl){X("FirstExitReason(blocked)",u[23],0);X("SecondExitReason(blocked)",u[26],0);Y("NoUnexpected(plan)",u[29]);Y("FirstHltAbsent(blocked)",u[24]==0);Y("SecondHltAbsent(blocked)",u[27]==0);}
    if(aw){Y("DoubleCleanupPlan",u[69]);Y("LeakCheckPlan",u[70]);Y("DeferredCleanupPlan",u[47]);Y("IrqlSafe",u[73]);}
    if(fp){X("StatusCode",u[2],0);Y("GateClosed",u[3]);X("VmlaunchAttempted",u[17],0);X("VmresumeAttempted",u[19],0);X("GuestEntered",u[21],0);Y("NoVmresumeFlag",u[74]==0);}
    printf("=== SUM: Pass=%d Fail=%d ===\n",p,f);return f?1:0;
}
