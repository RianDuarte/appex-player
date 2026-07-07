// 5.4-FRANKENPORT6: VMXON + VMCS HOST_RSP write audit (no VMLAUNCH, no VMRESUME)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

#define IOCTL_APPEX_54_FRANKENPORT6_VMCS_HOST_RSP_WRITE_AUDIT CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8E3, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define APPEX_FRANKENPORT6_HOST_RSP_WRITE_AUDIT_MAGIC 0x365246415F505850ULL
#define APPEX_HOST_RSP_SOURCE_DEDICATED_STACK 1

typedef struct _R {
    UINT64 Magic, Version; UINT32 Status, IoctlAuditOnly, CpuIndex, SingleCpuOnly, Old54LoopAbsent;
    UINT32 HostStackAllocateAttempted, HostStackAllocated, HostStackValidated, HostStackFreed, HostStackPoisoned;
    UINT32 CanariesValidBeforeFree, StackAlignmentValid;
    UINT64 PreparedHostRsp; UINT32 PreparedHostRspValid, PreparedHostRspSource;
    UINT32 CallerStackRejected, CallerRspUsedAsHostRsp;
    UINT32 VmxonAttempted, VmxonSucceeded, VmcsAllocated, VmcsLoaded;
    UINT32 VmptrldAttempted, VmptrldSucceeded;
    UINT32 VmcsHostRspWriteAttempted, VmcsHostRspWriteSucceeded, VmcsHostRspWriteFailed;
    UINT32 VmcsHostRspField; UINT64 VmcsHostRspWriteValue;
    UINT32 VmcsHostRspMatchesPrepared, VmInstructionError;
    UINT32 VmclearAttempted, VmclearSucceeded, VmxoffAttempted, VmxoffSucceeded, CleanupSucceeded;
    UINT32 VmlaunchAttempted, VmlaunchSucceeded, VmresumeAttempted, VmresumeSucceeded;
    UINT32 GuestEntered, GuestExitObserved, AsmStubExecuted;
    UINT32 NoVmlaunch, NoVmresume, NoGuestEntry, NoAsmExecution, RuntimeEnabled;
    UINT32 Reserved[8];
} R;

static const char* DEV = "\\\\.\\AppexHyper";
static int g_fail = 0;

#define CHECK(c,m) do { if(!(c)){printf("[FAIL] %s\n",m);g_fail++;}else printf("[PASS] %s\n",m); } while(0)

BOOL Open(HANDLE* h) { *h = CreateFileA(DEV, GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL); return *h != INVALID_HANDLE_VALUE; }
BOOL Send(HANDLE h, R* r) { DWORD ret=0; return DeviceIoControl(h, IOCTL_APPEX_54_FRANKENPORT6_VMCS_HOST_RSP_WRITE_AUDIT, NULL, 0, r, sizeof(*r), &ret, NULL); }

int Run(const char* mode) {
    HANDLE h; R r; memset(&r,0,sizeof(r));
    if(!Open(&h)){printf("[FAIL] Open\n");return 1;}
    if(!Send(h,&r)){printf("[FAIL] IOCTL err=%u\n",GetLastError());CloseHandle(h);return 1;}
    auto m = [&](const char* n)->int{return strcmp(mode,n)==0;};
    if(m("--audit-ioctl")){
        printf("=== --audit-ioctl ===\n  Status=0x%X VMXON=%u VMPTRLD=%u Wr=%u RdOk=%u\n",r.Status,r.VmxonSucceeded,r.VmptrldSucceeded,r.VmcsHostRspWriteSucceeded,r.VmcsHostRspMatchesPrepared);
        CHECK(r.Magic==APPEX_FRANKENPORT6_HOST_RSP_WRITE_AUDIT_MAGIC,"Magic");
        CHECK(r.IoctlAuditOnly==1,"AuditOnly");
        CHECK(r.SingleCpuOnly==1,"SingleCPU");
    }else if(m("--host-stack-prepare")){
        printf("=== --host-stack-prepare ===\n");
        CHECK(r.HostStackAllocated==1,"Alloc"); CHECK(r.HostStackValidated==1,"Valid");
        CHECK(r.StackAlignmentValid==1,"Align"); CHECK(r.CanariesValidBeforeFree==1,"Canary");
        CHECK(r.PreparedHostRspValid==1,"RspValid");
        CHECK(r.PreparedHostRspSource==APPEX_HOST_RSP_SOURCE_DEDICATED_STACK,"Source");
        CHECK(r.CallerStackRejected==1,"CallerRj"); CHECK(r.CallerRspUsedAsHostRsp==0,"CallerNotUsed");
    }else if(m("--vmxon-vmptrld")){
        printf("=== --vmxon-vmptrld ===\n");
        CHECK(r.VmxonAttempted==1,"ONattempt"); CHECK(r.VmxonSucceeded==1,"ONok");
        CHECK(r.VmcsAllocated==1,"VMCSalloc"); CHECK(r.VmptrldAttempted==1,"PTattempt");
        CHECK(r.VmptrldSucceeded==1,"PTok");
    }else if(m("--vmcs-host-rsp-write")){
        printf("=== --vmcs-host-rsp-write ===\n");
        CHECK(r.VmcsHostRspWriteAttempted==1,"Wattempt");
        CHECK(r.VmcsHostRspWriteSucceeded==1,"Wok");
        CHECK(r.VmcsHostRspField==0x6C14,"Field");
        CHECK(r.VmcsHostRspWriteValue==r.PreparedHostRsp,"ValueMatch");
        CHECK(r.VmcsHostRspMatchesPrepared==1,"Match");
    }else if(m("--cleanup-vmxoff")){
        printf("=== --cleanup-vmxoff ===\n");
        CHECK(r.VmclearAttempted==1,"CLattempt"); CHECK(r.VmclearSucceeded==1,"CLok");
        CHECK(r.VmxoffAttempted==1,"OFFattempt"); CHECK(r.VmxoffSucceeded==1,"OFFok");
        CHECK(r.CleanupSucceeded==1,"Clean");
        CHECK(r.HostStackFreed==1,"Freed"); CHECK(r.HostStackPoisoned==1,"Poison");
    }else if(m("--no-vmlaunch")){
        printf("=== --no-vmlaunch ===\n");
        CHECK(r.VmlaunchAttempted==0,"LaunchAttempt=0"); CHECK(r.VmlaunchSucceeded==0,"LaunchOk=0");
        CHECK(r.NoVmlaunch==1,"NoLaunch");
    }else if(m("--no-vmresume")){
        printf("=== --no-vmresume ===\n");
        CHECK(r.VmresumeAttempted==0,"ResumeAttempt=0"); CHECK(r.VmresumeSucceeded==0,"ResumeOk=0");
        CHECK(r.NoVmresume==1,"NoResume");
    }else if(m("--no-guest-entry")){
        printf("=== --no-guest-entry ===\n");
        CHECK(r.GuestEntered==0,"Guest=0"); CHECK(r.GuestExitObserved==0,"Exit=0");
        CHECK(r.NoGuestEntry==1,"NoGuest");
    }else if(m("--no-asm-execution")){
        printf("=== --no-asm-execution ===\n");
        CHECK(r.AsmStubExecuted==0,"Asm=0");
        CHECK(r.NoAsmExecution==1,"NoAsm");
    }else if(m("--no-old-54-loop")){
        printf("=== --no-old-54-loop ===\n");
        CHECK(r.Old54LoopAbsent==1,"Old54Absent");
    }else{printf("Unknown: %s\n",mode);CloseHandle(h);return 1;}
    CloseHandle(h);
    if(g_fail==0)printf("[PASS]\n");else printf("[FAIL]\n");
    return g_fail;
}

int main(int a,char*v[]){return Run(a>1?v[1]:"--audit-ioctl");}
