#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>
#define IOCTL_53A CTL_CODE(FILE_DEVICE_UNKNOWN,0x8DC,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define MAGIC 0x30414853
int main(int argc,char*argv[]){
    const char* md=argc>1?argv[1]:"";bool blk=strcmp(md,"--blocked")==0,aud=strcmp(md,"--audit-only")==0,cln=strcmp(md,"--cleanup-contract")==0,stb=strcmp(md,"--stub-readiness")==0,al=strcmp(md,"--all")==0||strcmp(md,"")==0;
    if(!blk&&!aud&&!cln&&!stb&&!al){printf("usage\n");return 2;}
    HANDLE h=CreateFileW(L"\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE){printf("FAIL: open\n");return 1;}
    printf("=== 5.3A-PREFLIGHT0 VMRESUME Readiness ===\n");
    char inBuf[256]={0}; DWORD ret; *(UINT32*)(inBuf+0)=MAGIC; *(UINT32*)(inBuf+4)=sizeof(UINT32)*8;
    char outBuf[1024]={0}; DeviceIoControl(h,IOCTL_53A,inBuf,sizeof(UINT32)*8,outBuf,sizeof(outBuf),&ret,NULL);
    #define G(x) ((UINT32*)(outBuf))[x]
    #define PF(f,i) if(G(i)){++p;printf("  PASS: %s\n",f);}else{++f2;printf("  FAIL: %s\n",f);}
    int p=0,f2=0;
    if(blk||al){printf("--- BLOCKED ---\n");PF("GateClosed",3);PF("NoVmresume",4);PF("NoVmlaunch",5);PF("NoGuest",6);}
    if(aud||al){printf("--- AUDIT ---\n");PF("GateClosed",3);PF("NoVmresume",4);PF("NoVmlaunch",5);PF("NoGuest",6);PF("CleanB4Resume",7);PF("DeferClean",8);PF("ResumeBlocked",19);PF("ResumeGate0",18);}
    if(cln||al){printf("--- CLEANUP ---\n");PF("CleanB4Resume",7);PF("DeferClean",8);if(G(9)==0){++p;printf("  PASS: VmcsCur\n");}else{++f2;printf("  FAIL: VmcsCur=%u\n",G(9));}if(G(10)==0){++p;printf("  PASS: VmxonAct\n");}else{++f2;printf("  FAIL: VmxonAct=%u\n",G(10));}if(G(11)==0){++p;printf("  PASS: VcpuAlive\n");}else{++f2;printf("  FAIL: VcpuAlive=%u\n",G(11));}if(G(12)==0){++p;printf("  PASS: CleanDefer2\n");}else{++f2;printf("  FAIL: CleanDefer2=%u\n",G(12));}if(G(13)==0){++p;printf("  PASS: NoCleanB4\n");}else{++f2;printf("  FAIL: NoCleanB4=%u\n",G(13));}if(G(14)==0){++p;printf("  PASS: NoFreedB4\n");}else{++f2;printf("  FAIL: NoFreedB4=%u\n",G(14));}}
    if(stb||al){printf("--- STUB ---\n");if(G(26)==0){++p;printf("  PASS: StubCompat\n");}else{++f2;printf("  FAIL: StubCompat=%u\n",G(26));}if(G(27)==0){++p;printf("  PASS: StubTwoHlts\n");}else{++f2;printf("  FAIL: StubTwoHlts=%u\n",G(27));}if(G(20)==0){++p;printf("  PASS: RipNotAuditedYet\n");}else{++f2;printf("  FAIL: RipAudited=%u\n",G(20));}if(G(21)==0){++p;printf("  PASS: InstLenNotAuditedYet\n");}else{++f2;printf("  FAIL: InstLenAud=%u\n",G(21));}if(G(22)==1){++p;printf("  PASS: RipPlanDefined\n");}else{++f2;printf("  FAIL: RipPlanDef=%u\n",G(22));}if(G(23)==1){++p;printf("  PASS: StateSavePlanDef\n");}else{++f2;printf("  FAIL: StateSavePlan=%u\n",G(23));}if(G(24)==1){++p;printf("  PASS: GuardPlanDef\n");}else{++f2;printf("  FAIL: GuardPlan=%u\n",G(24));}if(G(25)==1){++p;printf("  PASS: SinglePlanDef\n");}else{++f2;printf("  FAIL: SinglePlan=%u\n",G(25));}}
    CloseHandle(h);printf("\n=== SUM: Pass=%d Fail=%d ===\n",p,f2);return f2?1:0;
}
