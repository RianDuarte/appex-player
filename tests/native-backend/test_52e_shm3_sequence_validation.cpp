// test_52e_shm3_sequence_validation.cpp
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>
#define APPEX_DEVICE L"\\\\.\\AppexHyper"
#define IOCTL_APPEX_52E_SHM3_SEQUENCE_VALIDATION CTL_CODE(FILE_DEVICE_UNKNOWN,0x8DA,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_52E_MAGIC 0x33454853
#define APPEX_52E_STATUS_BLOCKED 0
#define APPEX_52E_STATUS_PASS 1
#define APPEX_52E_SHM_MAGIC_EXPECTED 0x415050455853484DULL
#define APPEX_52E_VALUE0 0x1010101020202020ULL
#define APPEX_52E_VALUE1 0x3030303040404040ULL
#define APPEX_52E_VALUE2 0x5050505060606060ULL
#define APPEX_52E_VALUE3 0x7070707080808080ULL

typedef struct _APPEX_52E_INPUT {
    UINT32 Magic; UINT32 StructSize; UINT32 EnableShm3SingleShot; UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only; UINT32 RequireSharedMemory; UINT32 RequireHostReadback; UINT32 RequireNoVmresume;
    UINT32 RequireNoQemu; UINT32 RequireNoLinux; UINT32 RequireNoAndroid; UINT32 RequireNoAllCpu;
    UINT32 RequireLeakCheck; UINT32 RequireNoDoubleCleanup;
} APPEX_52E_INPUT;

typedef struct {
    UINT32 Magic,StructSize,StatusCode,CpuCount,TargetCpu,TargetCpuCount,BlockedByGate,InvalidInput;
    UINT32 QemuBlockedConfirmed,AndroidNotAttempted,LinuxNotAttempted,AllCpuNotAttempted;
    UINT32 SharedMemoryAllocated,SharedMemoryNonPaged,SharedMemoryPhysicalValid,SharedMemoryMappedForGuest;
    UINT32 SharedMemoryZeroedBeforeLaunch,SharedMemoryOwnedByContext,SharedMemoryFreedByContext;
    UINT32 SharedMemoryPaBelow4G,SharedMemoryIdentityMapped,SharedMemoryNotReadAfterFree;
    UINT32 GuestStubPatchedForShm,GuestMagicWritePlanned,GuestMagicWriteValidated;
    UINT32 SeqStartValidated,SeqStep1Validated,SeqStep2Validated,SeqFinalValidated;
    UINT32 Value0Validated,Value1Validated,Value2Validated,Value3Validated;
    UINT32 ChecksumValidated,SeqProgressionValidated,MultiWriteOrderingValidated,Shm3SeqValidated;
    UINT32 HostReadbackValidated,ActiveSet,ActiveAlreadySetBlocked,ActiveCleared;
    UINT32 GlobalLaunchGuardUsed,GlobalLaunchGuardCleared,CleanupStarted,CleanupFinished;
    UINT32 DoubleCleanupPrevented,LeakCheckPassed,NoPageableMemoryUsed,RuntimeBlockedDueToFixMode;
    UINT32 VmxonSucceededCount,VmclearSucceededCount,VmptrldSucceededCount,VmcsSetupSucceededCount;
    UINT32 VmlaunchAttemptedCount,VmlaunchSucceededCount,GuestEnteredCount,VmexitObservedCount;
    UINT32 HltExitObservedCount,UnexpectedExitObservedCount,VmresumeAttemptedCount;
    UINT32 CompletionIrql,CompletionIrqlValid,CompletionIrqlSafeForIoComplete;
    UINT32 VmxoffSucceededCount,Cr4RestoredCount,CleanupSucceededCount;
    UINT64 SharedMemoryVa,SharedMemoryPa,SharedMemorySize;
    UINT64 ExpectedMagic,ObservedMagic,ObservedVersion,ObservedGuestState;
    UINT64 SequenceStart,SequenceStep1,SequenceStep2,SequenceFinal;
    UINT64 Value0,Value1,Value2,Value3;
    UINT64 ExpectedChecksum,ObservedChecksum;
    UINT64 SequenceStarted,SequenceCompleted,StubPhase,StubCompleted;
    UINT64 ExitReason,ExitQualification,GuestRipOnExit,GuestRspOnExit,GuestRflagsOnExit,VmxInstructionError;
    UINT64 FailureMask,CleanupFailureMask;
} APPEX_52E_RESULT;

static int pass=0,fail=0;
static void eq(const char* n,unsigned long long a,unsigned long long e){if(a==e){++pass;printf("  PASS: %s = 0x%llX\n",n,a);}else{++fail;printf("  FAIL: %s = 0x%llX exp 0x%llX\n",n,a,e);}}
static void ok(const char* n,bool v){if(v){++pass;printf("  PASS: %s\n",n);}else{++fail;printf("  FAIL: %s\n",n);}}

int main(int argc,char*argv[]){
    bool useValid=false,hasMode=false,enabled=false;
    for(int i=1;i<argc;++i){
        if(strcmp(argv[i],"--blocked")==0){hasMode=true;useValid=false;}
        else if(strcmp(argv[i],"--audit-only")==0){hasMode=true;useValid=true;}
        else if(strcmp(argv[i],"--safety-audit")==0){hasMode=true;useValid=true;}
        else if(strcmp(argv[i],"--enable-shm3-single-shot")==0||strcmp(argv[i],"--enabled")==0){hasMode=true;useValid=true;enabled=true;}
    }
    if(!hasMode){printf("usage: --blocked|--audit-only|--safety-audit|--enable-shm3-single-shot\n");return 2;}
    printf("=== 5.2E-SHM3 Sequence Validation ===\nMode: %s\n\n",enabled?"ENABLED":(useValid?"AUDIT":"BLOCKED"));
    HANDLE h=CreateFileW(APPEX_DEVICE,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE){printf("FAIL: open err=%lu\n",GetLastError());return 1;}
    APPEX_52E_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52E_MAGIC; in.StructSize=sizeof(in);
    in.EnableShm3SingleShot=1; in.AcknowledgeRisk=1; in.RequireCpu0Only=1; in.RequireSharedMemory=1;
    in.RequireHostReadback=1; in.RequireNoVmresume=1; in.RequireNoQemu=1; in.RequireNoLinux=1;
    in.RequireNoAndroid=1; in.RequireNoAllCpu=1; in.RequireLeakCheck=1; in.RequireNoDoubleCleanup=1;
    APPEX_52E_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
    BOOL okk=DeviceIoControl(h,IOCTL_APPEX_52E_SHM3_SEQUENCE_VALIDATION,useValid?&in:NULL,useValid?sizeof(in):0,&r,sizeof(r),&ret,NULL);
    CloseHandle(h);
    if(!okk){printf("FAIL: IOCTL err=%lu\n",GetLastError());return 1;}
    eq("Magic",r.Magic,APPEX_52E_MAGIC); eq("StructSize",r.StructSize,sizeof(r)); eq("Returned",ret,sizeof(r));

    if(enabled){
        eq("StatusCode",r.StatusCode,APPEX_52E_STATUS_PASS);
        eq("VmlaunchAttempted",r.VmlaunchAttemptedCount,1); eq("VmlaunchSucceeded",r.VmlaunchSucceededCount,1);
        eq("GuestEntered",r.GuestEnteredCount,1); eq("VmexitObserved",r.VmexitObservedCount,1);
        eq("HltExitObserved",r.HltExitObservedCount,1); ok("ExitReason HLT",(r.ExitReason&0xFFFF)==0xC);
        eq("VmresumeAttempted",r.VmresumeAttemptedCount,0);
        eq("SharedMemoryAllocated",r.SharedMemoryAllocated,1); eq("SharedMemoryZeroed",r.SharedMemoryZeroedBeforeLaunch,1);
        eq("ExpectedMagic",r.ExpectedMagic,APPEX_52E_SHM_MAGIC_EXPECTED);
        eq("ObservedMagic",r.ObservedMagic,APPEX_52E_SHM_MAGIC_EXPECTED);
        eq("ObservedVersion",r.ObservedVersion,1); eq("ObservedGuestState",r.ObservedGuestState,0x0052E52EULL);
        eq("SeqStart",r.SequenceStart,1); eq("SeqStep1",r.SequenceStep1,2); eq("SeqStep2",r.SequenceStep2,3); eq("SeqFinal",r.SequenceFinal,4);
        eq("Value0",r.Value0,APPEX_52E_VALUE0); eq("Value1",r.Value1,APPEX_52E_VALUE1);
        eq("Value2",r.Value2,APPEX_52E_VALUE2); eq("Value3",r.Value3,APPEX_52E_VALUE3);
        UINT64 ecs=APPEX_52E_SHM_MAGIC_EXPECTED^APPEX_52E_VALUE0^APPEX_52E_VALUE1^APPEX_52E_VALUE2^APPEX_52E_VALUE3^4ULL^0x0052E52EULL;
        eq("ExpectedChecksum",r.ExpectedChecksum,ecs); eq("ObservedChecksum",r.ObservedChecksum,ecs);
        ok("SeqStarted",r.SequenceStarted==1); ok("SeqCompleted",r.SequenceCompleted==1);
        ok("StubPhase",r.StubPhase==0x0052E); ok("StubCompleted",r.StubCompleted==1);
        eq("SeqStartValidated",r.SeqStartValidated,1); eq("SeqStep1Validated",r.SeqStep1Validated,1);
        eq("SeqStep2Validated",r.SeqStep2Validated,1); eq("SeqFinalValidated",r.SeqFinalValidated,1);
        eq("Value0Validated",r.Value0Validated,1); eq("Value1Validated",r.Value1Validated,1);
        eq("Value2Validated",r.Value2Validated,1); eq("Value3Validated",r.Value3Validated,1);
        eq("ChecksumValidated",r.ChecksumValidated,1); eq("SeqProgressionValidated",r.SeqProgressionValidated,1);
        eq("MultiWriteValidated",r.MultiWriteOrderingValidated,1); eq("Shm3SeqValidated",r.Shm3SeqValidated,1);
        eq("GuestMagicWriteValidated",r.GuestMagicWriteValidated,1); eq("HostReadbackValidated",r.HostReadbackValidated,1);
        eq("GuestStubPatched",r.GuestStubPatchedForShm,1); eq("ActiveSet",r.ActiveSet,1); eq("ActiveCleared",r.ActiveCleared,1);
        eq("GlobalGuardUsed",r.GlobalLaunchGuardUsed,1); eq("GlobalGuardCleared",r.GlobalLaunchGuardCleared,1);
        eq("SharedMemoryFreed",r.SharedMemoryFreedByContext,1); eq("SharedMemoryNotReadAfterFree",r.SharedMemoryNotReadAfterFree,1);
        eq("DoubleCleanup",r.DoubleCleanupPrevented,1); eq("LeakCheck",r.LeakCheckPassed,1);
        eq("VMXOFF",r.VmxoffSucceededCount,1); eq("CR4",r.Cr4RestoredCount,1); eq("Cleanup",r.CleanupSucceededCount,1);
        eq("FailureMask",r.FailureMask,0); eq("CleanupFailureMask",r.CleanupFailureMask,0);
        eq("IRQLValid",r.CompletionIrqlValid,1); ok("IRQLSafe",r.CompletionIrqlSafeForIoComplete==1);
    } else {
        eq("StatusCode",r.StatusCode,APPEX_52E_STATUS_BLOCKED);
        eq("VmlaunchAttempted",r.VmlaunchAttemptedCount,0); eq("VmresumeAttempted",r.VmresumeAttemptedCount,0); eq("GuestEntered",r.GuestEnteredCount,0);
        if(useValid){eq("BlockedByGate",r.BlockedByGate,1); eq("SharedMemoryAllocated",r.SharedMemoryAllocated,0);}
        else ok("Blocked",r.BlockedByGate||r.InvalidInput);
    }
    if(fail){printf("\n--- Detail ---\nStatus=%u VMLAUNCH=%u/%u Guest=%u HLT=%u\n",r.StatusCode,r.VmlaunchAttemptedCount,r.VmlaunchSucceededCount,r.GuestEnteredCount,r.HltExitObservedCount);}
    printf("\n=== SUM: Pass=%d Fail=%d ===\n",pass,fail); return fail?1:0;
}
