#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>
#define IOCTL_53B CTL_CODE(FILE_DEVICE_UNKNOWN,0x8DD,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define MAGIC 0x30424853
int main(int argc,char*argv[]){
    const char* md=argc>1?argv[1]:"";
    bool blk=strcmp(md,"--blocked")==0,aud=strcmp(md,"--audit-only")==0,lay=strcmp(md,"--stub-layout")==0,comp=strcmp(md,"--resume-compat-plan")==0,al=strcmp(md,"--all")==0||strcmp(md,"")==0;
    if(!blk&&!aud&&!lay&&!comp&&!al){printf("usage: --blocked|--audit-only|--stub-layout|--resume-compat-plan|--all\n");return 2;}
    HANDLE h=CreateFileW(L"\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE){printf("FAIL: open\n");return 1;}
    printf("=== 5.3B-TWOHLT1 Two-HLT Stub Prep ===\n");
    char inBuf[256]={0}; DWORD ret; *(UINT32*)(inBuf+0)=MAGIC; *(UINT32*)(inBuf+4)=sizeof(UINT32)*8;
    char outBuf[1024]={0}; DeviceIoControl(h,IOCTL_53B,inBuf,sizeof(UINT32)*8,outBuf,sizeof(outBuf),&ret,NULL);
    #define G(x) ((UINT32*)(outBuf))[x]
    #define PF(f,i) if(G(i)){++p;printf("  PASS: %s\n",f);}else{++f2;printf("  FAIL: %s\n",f);}
    int p=0,f2=0;
    if(blk||al){printf("--- BLOCKED ---\n");PF("GateClosed",3);PF("NoVmresume",4);PF("NoVmlaunch",5);PF("NoGuest",6);}
    if(aud||al){printf("--- AUDIT-ONLY ---\n");PF("GateClosed",3);PF("NoVmresume",4);PF("NoVmlaunch",5);PF("NoGuest",6);PF("TwoHltPrepPassed",31);PF("StubBoundsSafe",20);PF("EncodingSafe",21);}
    if(lay||al){printf("--- STUB-LAYOUT ---\n");
        PF("FirstHltPresent",7);PF("SecondHltPresent",8);
        if(G(9)==200&&G(10)==380){++p;printf("  PASS: Offsets 200 < 380\n");}else{++f2;printf("  FAIL: Offsets %u %u\n",G(9),G(10));}
        PF("FirstHlt<SecondHlt",11);if(G(12)==1){++p;printf("  PASS: HltLen=1\n");}else{++f2;printf("  FAIL: HltLen=%u\n",G(12));}
        PF("ResumeRipAdvances",13);PF("InstrAfterFirstHlt",14);PF("NoJmpAfterFirstHlt",15);PF("JmpOnlyAfterSecond",16);
        PF("ResumeMarker",17);PF("SeqAfterResume",18);PF("SecondExit",19);PF("TwoHltCompat",20);
    }
    if(comp||al){printf("--- RESUME-COMPAT ---\n");
        PF("CleanupStillImmediate",22);PF("CleanupDeferredNotYet",23);PF("VmresumeStillBlocked",24);PF("DeferredCleanupNext",25);
        PF("OutBufValid",26);PF("IrqlSafe",27);
        if(G(31)){++p;printf("  PASS: TwoHltStubPrepPassed\n");}else{++f2;printf("  FAIL: TwoHltStubPrepPassed=%u\n",G(31));}
    }
    CloseHandle(h);printf("\n=== SUM: Pass=%d Fail=%d ===\n",p,f2);return f2?1:0;
}
