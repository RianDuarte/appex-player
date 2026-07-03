// test_51n_ept_builder_audit.cpp - 5.1N EPT Builder
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static int g_pass=1;
static void check(const char*l,int c){if(!c){printf("  FAIL: %s\n",l);g_pass=0;}else{printf("  PASS: %s\n",l);}}

int main(){
    printf("=== 5.1N-EPT-BUILDER-REWRITE1: EPT Builder Audit ===\n\n");
    HANDLE d=CreateFileA("\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!d||d==INVALID_HANDLE_VALUE){printf("FAIL: open err=%d\n",GetLastError());return 1;}
    printf("[1/1] 5.1N EPT Builder Audit\n");
    APPEX_51N_EPT_BUILDER_AUDIT_RESULT r;
    memset(&r,0xFF,sizeof(r)); DWORD ret=0;
    BOOL ok=DeviceIoControl(d,IOCTL_APPEX_51N_EPT_BUILDER_AUDIT,NULL,0,&r,sizeof(r),&ret,NULL);
    if(!ok){printf("  FAIL: IOCTL err=%d\n",GetLastError());g_pass=0;}
    else{
        check("AuditOnly==1",r.AuditOnly==1);
        check("VmxonInstructionExecuted==0",r.VmxonInstructionExecuted==0);
        check("EptSupported==1",r.EptSupported==1);
        check("Ept2MbPagesSupported==1",r.Ept2MbPagesSupported==1);
        check("EptBuildAttempted==1",r.EptBuildAttempted==1);
        check("EptBuildSucceeded==1",r.EptBuildSucceeded==1);
        check("EptPml4Allocated==1",r.EptPml4Allocated==1);
        check("EptPdptAllocated==1",r.EptPdptAllocated==1);
        check("EptPdAllocated==1",r.EptPdAllocated==1);
        check("EptpValid==1",r.EptpValid==1);
        check("EptpMemoryType==6",r.EptpMemoryType==6);
        check("EptpPageWalkLength==4",r.EptpPageWalkLength==4);
        check("LargePagesUsed==1",r.LargePagesUsed==1);
        check("LargePageCount>0",r.LargePageCount>0);
        check("FourKbPageCount==0",r.FourKbPageCount==0);
        check("LargePageAlignmentOk==1",r.LargePageAlignmentOk==1);
        check("AllEntriesReadable==1",r.AllEntriesReadable==1);
        check("AllEntriesWritable==1",r.AllEntriesWritable==1);
        check("AllEntriesExecutable==1",r.AllEntriesExecutable==1);
        check("EptOwnedByPerCpuState==1",r.EptOwnedByPerCpuState==1);
        check("OwnershipConflictFatal==0",r.OwnershipConflictFatal==0);
        check("EptCleanupSucceeded==1",r.EptCleanupSucceeded==1);
        check("TotalMappedBytes>0",r.TotalMappedBytes>0);
        printf("  GuestPhysicalLimit=%llu MB\n",r.GuestPhysicalLimitBytes/(1024*1024));
        printf("  LargePages=%llu\n",r.LargePageCount);
        printf("  EPTP=0x%llX\n",r.EptpValue);
        printf("  FailureMask=0x%llX WarningMask=0x%llX\n",r.FailureMask,r.WarningMask);
        check("FailureMask==0",r.FailureMask==0);
    }
    CloseHandle(d);
    printf("\n=== 5.1N-EPT-BUILDER-REWRITE1 %s ===\n",g_pass?"PASS":"FAIL");
    return g_pass?0:1;
}
