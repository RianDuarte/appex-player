#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>
#define IOCTL_53PACK1 CTL_CODE(FILE_DEVICE_UNKNOWN,0x8DE,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define MAGIC 0x31485053
int main(int argc,char*argv[]){
    const char* md=argc>1?argv[1]:"";
    bool blk=strcmp(md,"--blocked")==0,aud=strcmp(md,"--audit-only")==0,dc=strcmp(md,"--deferred-cleanup")==0;
    bool rg=strcmp(md,"--resume-guard")==0,rp=strcmp(md,"--resource-persistence")==0,rip=strcmp(md,"--rip-plan")==0;
    bool ti=strcmp(md,"--twohlt-integration")==0,fp=strcmp(md,"--full-preflight")==0,al=strcmp(md,"--all")==0||strcmp(md,"")==0;
    if(!blk&&!aud&&!dc&&!rg&&!rp&&!rip&&!ti&&!fp&&!al){printf("usage\n");return 2;}
    HANDLE h=CreateFileW(L"\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE){printf("FAIL: open\n");return 1;}
    printf("=== 5.3-PACK1 VMRESUME Foundation ===\n");
    char inBuf[256]={0}; DWORD ret; *(UINT32*)(inBuf+0)=MAGIC; *(UINT32*)(inBuf+4)=sizeof(UINT32)*8;
    char outBuf[2048]={0}; DeviceIoControl(h,IOCTL_53PACK1,inBuf,sizeof(UINT32)*8,outBuf,sizeof(outBuf),&ret,NULL);
    #define G(x) ((UINT32*)(outBuf))[x]
    #define PF(f,i) if(G(i)){++p;printf("  PASS: %s\n",f);}else{++f2;printf("  FAIL: %s=%u\n",f,G(i));}
    #define Z(f,i) if(G(i)==0){++p;printf("  PASS: %s\n",f);}else{++f2;printf("  FAIL: %s=%u\n",f,G(i));}
    int p=0,f2=0;
    if(blk||al){printf("--- BLOCKED ---\n");PF("GateClosed",3);PF("NoVmresume",4);PF("NoVmlaunch",5);PF("NoGuest",6);}
    if(aud||al){printf("--- AUDIT-ONLY ---\n");PF("GateClosed",3);PF("NoVmresume",4);PF("NoVmlaunch",5);PF("NoGuest",6);}
    if(dc||al){printf("--- DEFERRED-CLEANUP ---\n");
        PF("DeferredCleanupContractDefined",7);PF("CleanupStillImmediateForOldPaths",8);
        PF("CleanupCanBeDeferredForResumePath",9);PF("CleanupNotStartedBeforeFutureResume",10);
        PF("CleanupStartedGuardExists",11);PF("CleanupAfterSecondExitPlanned",12);
        PF("NoFreeBeforeFutureResume",13);PF("ResourceLifetimeExtendedPlanDefined",14);
        PF("DeferredCleanupSafeAbortPlanDefined",15);PF("DeferredCleanupContractPassed",16);}
    if(rg||al){printf("--- RESUME-GUARD ---\n");
        PF("ResumeGuardDefined",17);PF("ResumeGuardDefaultBlocked",18);
        PF("ResumeSingleShotOnly",19);PF("ResumeCpu0Only",20);
        PF("ResumeRequiresPriorLaunch",21);PF("ResumeRequiresCurrentVmcs",22);
        PF("ResumeRequiresActiveVmxon",23);PF("ResumeBlockedIfCleanupStarted",24);
        PF("ResumeBlockedIfResourcesFreed",25);PF("ResumeNeverRunsWithGate0",26);
        PF("ResumeGuardClearsOnFailure",27);PF("ResumeConcurrencyBlocked",28);
        PF("ResumeGuardContractPassed",29);}
    if(rp||al){printf("--- RESOURCE-PERSISTENCE ---\n");
        PF("VmxonMustRemainActive",30);PF("VmcsMustRemainCurrent",31);
        PF("VmcsMustNotBeCleared",32);PF("GuestMemoryMustRemainAlive",33);
        PF("GuestStackMustRemainAlive",34);PF("GuestPagingMustRemainAlive",35);
        PF("SharedMemoryMustRemainAliveIfUsed",36);PF("HostExitStackMustRemainAlive",37);
        PF("RestoreContextMustRemainAlive",38);PF("VcpuContextMustRemainAlive",39);
        PF("ResourceFreeDeferredUntilFinalExit",40);PF("ResourcePersistenceContractPassed",41);}
    if(rip||al){printf("--- RIP-PLAN ---\n");
        PF("GuestRipBeforeExitPlanDefined",42);PF("VmExitInstructionLengthPlanDefined",43);
        PF("HltInstructionLengthOne",44);PF("ResumeRipCalculationDefined",45);
        PF("ResumeRipAdvancesPastFirstHlt",46);PF("ResumeRipWithinStubBounds",47);
        PF("ResumeRipPointsAfterFirstHlt",48);PF("SecondHltExitExpected",49);
        PF("RipStateContractPassed",50);}
    if(ti||al){printf("--- TWOHLT-INTEGRATION ---\n");
        PF("TwoHltStubIntegrated",51);PF("FirstHltExitPlanIntegrated",52);
        PF("SecondHltExitPlanIntegrated",53);PF("ResumeMarkerIntegrated",54);
        PF("TwoHltIntegrationPassed",55);}
    if(fp||al){printf("--- FULL-PREFLIGHT ---\n");
        PF("OutputBufferAuditPassed",62);PF("IrqlAuditPassed",63);
        Z("SmallOutputRejectedSafely",58);Z("NullOutputHandled",59);
        PF("IoStatusInformationCorrect",60);PF("NoOutputOverflow",61);
        printf("  ALL CONTRACTS:\n");
        PF("  DeferredCleanupContractPassed",16);
        PF("  ResumeGuardContractPassed",29);
        PF("  ResourcePersistenceContractPassed",41);
        PF("  RipStateContractPassed",50);
        PF("  TwoHltIntegrationPassed",55);
    }
    CloseHandle(h);printf("\n=== SUM: Pass=%d Fail=%d ===\n",p,f2);return f2?1:0;
}
