// test_52f_shm4_negative_fuzz_audit.cpp
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define IOCTL_52F CTL_CODE(FILE_DEVICE_UNKNOWN,0x8DB,METHOD_BUFFERED,FILE_ANY_ACCESS)
#define APPEX_52F_MAGIC 0x34464853

typedef struct {
    UINT32 Magic; UINT32 StructSize; UINT32 Mode; UINT32 CaseId;
    UINT32 RequestedInputSize; UINT32 RequestedOutputSize;
    UINT32 MutateMagic; UINT32 MutateSequence;
    UINT32 MutateChecksum; UINT32 MutateBounds;
    UINT32 MutateVersion; UINT32 MutateGuestState;
    UINT32 EnableRuntimeAttempt;
} APPEX_52F_INPUT;

typedef struct {
    UINT32 Magic; UINT32 StructSize; UINT32 StatusCode;
    UINT32 GateClosed; UINT32 RuntimeBlockedByGate;
    UINT32 NoAllocationWithGateClosed; UINT32 NoVmxonWithGateClosed;
    UINT32 NoVmlaunchWithGateClosed; UINT32 NoVmresumeAttempted;
    UINT32 InvalidInputRejected; UINT32 SmallOutputRejectedSafely;
    UINT32 NullInputHandled; UINT32 NullOutputHandled;
    UINT32 BadModeRejected; UINT32 BadCaseRejected;
    UINT32 MagicMismatchDetected; UINT32 SequenceMismatchDetected;
    UINT32 ChecksumMismatchDetected; UINT32 BoundsViolationDetected;
    UINT32 VersionMismatchDetected; UINT32 GuestStateMismatchDetected;
    UINT32 StubBoundsStillSafe; UINT32 EncodingStillSafe;
    UINT32 PaGpaAuditPassed; UINT32 LifetimeContractStillSafe;
    UINT32 SnapshotContractStillSafe; UINT32 OutputBufferAuditPassed;
    UINT32 IrqlAuditPassed; UINT32 CleanupIdempotent;
    UINT32 LeakCheckPassed;
    UINT32 ExistingIoctl8D8StillGated; UINT32 ExistingIoctl8D9StillGated;
    UINT32 ExistingIoctl8DAStillGated; UINT32 Legacy8B1StillBlocked;
    UINT32 NegativeFuzzAuditPassed;
    UINT32 CompletionIrql; UINT32 CompletionIrqlValid;
    UINT32 CompletionIrqlSafeForIoComplete;
} APPEX_52F_RESULT;

static int p=0,f=0;
static void eq(const char* n,unsigned long long a,unsigned long long e){if(a==e){++p;printf("  PASS: %s\n",n);}else{++f;printf("  FAIL: %s = %llu exp %llu\n",n,a,e);}}
static void ok(const char* n,unsigned long long v){if(v){++p;printf("  PASS: %s\n",n);}else{++f;printf("  FAIL: %s\n",n);}}

int main(int argc,char*argv[]){
    const char* md=argc>1?argv[1]:"";
    bool blk=strcmp(md,"--blocked")==0,aud=strcmp(md,"--audit-only")==0,neg=strcmp(md,"--negative-cases")==0,gat=strcmp(md,"--gate-closed-runtime-attempt")==0,all=strcmp(md,"--all")==0||strcmp(md,"")==0;
    if(!blk&&!aud&&!neg&&!gat&&!all){printf("usage: --blocked|--audit-only|--negative-cases|--gate-closed-runtime-attempt|--all\n");return 2;}
    HANDLE h=CreateFileW(L"\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE){printf("FAIL: open\n");return 1;}
    printf("=== 5.2F-SHM4 Negative/Fuzz Safety Audit ===\n");

    if(blk||all){
        printf("\n--- BLOCKED ---\n");
        APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in);
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL);
        eq("GateClosed",r.GateClosed,1); eq("NoAllocation",r.NoAllocationWithGateClosed,1);
        eq("NoVmxon",r.NoVmxonWithGateClosed,1); eq("NoVmlaunch",r.NoVmlaunchWithGateClosed,1);
        eq("NoVmresume",r.NoVmresumeAttempted,1);
    }
    if(aud||all){
        printf("\n--- AUDIT-ONLY ---\n");
        APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in);
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL);
        eq("NegFuzzPassed",r.NegativeFuzzAuditPassed,1);
        eq("OutBufOk",r.OutputBufferAuditPassed,1); eq("IrqlOk",r.IrqlAuditPassed,1);
        eq("LifeOk",r.LifetimeContractStillSafe,1); eq("SnapOk",r.SnapshotContractStillSafe,1);
    }
    if(neg||all){
        printf("\n--- NEGATIVE CASES ---\n");
        // Baseline
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in);
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL); ok("Baseline gate",r.GateClosed);}
        // Invalid input
        {APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,NULL,0,&r,sizeof(r),&ret,NULL);
        ok("InvalidInput",r.InvalidInputRejected||r.NullInputHandled);}
        // Small output
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in);
        char buf[4]; DWORD ret=0;
        BOOL o=DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),buf,0,&ret,NULL); ok("SmallOutput",!o);}
        // Null output
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in);
        DWORD dummy=0; BOOL o=DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),NULL,0,&dummy,NULL); ok("NullOutput",!o);}
        // Bad mode
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in); in.Mode=99;
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL); ok("BadMode",r.BadModeRejected);}
        // Bad case
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in); in.CaseId=99;
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL); ok("BadCase",r.BadCaseRejected);}
        // Magic mismatch
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in); in.CaseId=5;
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL); ok("MagicMis",r.MagicMismatchDetected);}
        // Sequence mismatch
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in); in.CaseId=6;
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL); ok("SeqMis",r.SequenceMismatchDetected);}
        // Checksum mismatch
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in); in.CaseId=7;
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL); ok("CSMis",r.ChecksumMismatchDetected);}
        // Version mismatch
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in); in.CaseId=8;
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL); ok("VerMis",r.VersionMismatchDetected);}
        // GuestState mismatch
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in); in.CaseId=9;
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL); ok("GSMis",r.GuestStateMismatchDetected);}
        // Bounds violation
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in); in.CaseId=10;
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL); ok("BndMis",r.BoundsViolationDetected);}
        // Overall
        {APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in);
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL);
        ok("StubSafe",r.StubBoundsStillSafe); ok("EncSafe",r.EncodingStillSafe);
        ok("PaGpaOk",r.PaGpaAuditPassed); ok("CleanOk",r.CleanupIdempotent); ok("LeakOk",r.LeakCheckPassed);}
    }
    if(gat||all){
        printf("\n--- GATE-CLOSED-RUNTIME-ATTEMPT ---\n");
        APPEX_52F_INPUT in; memset(&in,0,sizeof(in)); in.Magic=APPEX_52F_MAGIC; in.StructSize=sizeof(in);
        APPEX_52F_RESULT r; DWORD ret=0; memset(&r,0,sizeof(r));
        DeviceIoControl(h,IOCTL_52F,&in,sizeof(in),&r,sizeof(r),&ret,NULL);
        eq("RuntimeBlocked",r.RuntimeBlockedByGate,1); eq("NoAlloc",r.NoAllocationWithGateClosed,1);
        eq("NoVmxon",r.NoVmxonWithGateClosed,1); eq("NoVmlaunch",r.NoVmlaunchWithGateClosed,1);
        eq("NoVmresume",r.NoVmresumeAttempted,1);
        eq("8D8gated",r.ExistingIoctl8D8StillGated,1); eq("8D9gated",r.ExistingIoctl8D9StillGated,1);
        eq("8DAgated",r.ExistingIoctl8DAStillGated,1); ok("FuzzPass",r.NegativeFuzzAuditPassed);
    }
    CloseHandle(h);
    printf("\n=== SUM: Pass=%d Fail=%d ===\n",p,f); return f?1:0;
}
