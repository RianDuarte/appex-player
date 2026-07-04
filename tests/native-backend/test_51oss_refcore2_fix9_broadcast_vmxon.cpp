// test_51oss_refcore2_fix9_broadcast_vmxon.cpp
// 5.1OSS-REFCORE2-FIX9: First real per-CPU VMXON/VMXOFF broadcast smoke
// Uses the exact driver struct for correct field offsets

#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <winioctl.h>

#define APPEX_DEVICE L"\\\\.\\AppexHyper"

#define IOCTL_APPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8CB, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define APPEX_51OSS_REFCORE2_FIX9_MAGIC  0x39525346ULL
#define APPEX_51OSS_FIX9_INPUT_MAGIC     0x3958494EULL

// Copy of driver struct for correct alignment
typedef struct _APPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON_RESULT {
    UINT32 Magic; UINT32 StructSize; UINT32 Version; UINT32 AuditOnly;
    UINT64 RuntimeExecuted; UINT64 BroadcastVmxonRequested; UINT64 BroadcastVmxonExecuted;
    UINT64 FailureMask; UINT64 WarningMask;
    UINT64 HardBlockActive; UINT64 AllowPreflightActive; UINT64 AllowVmxonRealActive;
    UINT64 BroadcastGateActive; UINT64 InputEnableReceived; UINT64 AcknowledgeRiskReceived;
    UINT64 RequireAllCpusReceived; UINT64 RequireImmediateVmxoffReceived;
    UINT64 ActiveProcessorCount; UINT64 ExpectedCpuMask; UINT64 DpcBroadcastExecuted;
    UINT64 DpcCallbackEnteredCount; UINT64 DpcCallbackCompletedCount;
    UINT64 CpuEnteredMask; UINT64 CpuCompletedMask; UINT64 CpuSkippedMask;
    UINT64 CpuFailureMask; UINT64 SameCpuVmxonVmxoffMask;
    UINT64 FeatureControlLocked; UINT64 FeatureControlVmxOutsideSmxEnabled;
    UINT64 FeatureControlAllowsVmxOutsideSmx;
    UINT64 Cr0FixedOkMask; UINT64 Cr4FixedOkMask; UINT64 PreflightPassedMask;
    UINT64 VmxBasic; UINT64 VmxRevisionId;
    UINT64 VmxonRegionAllocatedMask; UINT64 VmxonRegionPreparedMask;
    UINT64 VmxonRegionValidatedMask; UINT64 VmxonRegionFreedMask;
    UINT64 VmxonRegionRawFreeOkMask; UINT64 VmxonRegionLeakDetected;
    UINT64 VmxonRegionDoubleFreeDetected;
    UINT64 Cr4VmxeSetAttemptedMask; UINT64 Cr4VmxeSetSucceededMask;
    UINT64 Cr4RestoreAttemptedMask; UINT64 Cr4RestoreSucceededMask;
    UINT64 Cr4FinalMatchesOriginalMask; UINT64 Cr4MismatchMask; UINT64 Cr4ExceptionMask;
    UINT64 VmxonAttemptedMask; UINT64 VmxonSucceededMask; UINT64 VmxonFailedMask;
    UINT64 VmxonInstructionErrorMask; UINT64 VmxonActiveAfterVmxonMask;
    UINT64 VmxoffAttemptedMask; UINT64 VmxoffSucceededMask; UINT64 VmxoffFailedMask;
    UINT64 VmxoffInstructionErrorMask; UINT64 VmxonActiveAfterVmxoffMask;
    UINT64 VmxonActiveFinalMask;
    UINT64 VmwriteExecuted; UINT64 VmptrldExecuted; UINT64 VmclearExecuted;
    UINT64 VmlaunchExecuted; UINT64 VmresumeExecuted; UINT64 InveptExecuted;
    UINT64 CleanupStartedMask; UINT64 CleanupCompletedMask; UINT64 CleanupAfterFailureMask;
    UINT64 CleanupPassedMask; UINT64 AllCpusCleanFinal; UINT64 AllCpusVmxoffSucceeded;
    UINT64 AllCpusCr4Restored; UINT64 AllRegionsFreed;
    UINT32 LastStep; UINT32 LastFailureStep; UINT32 FirstFailingCpu;
    UINT32 ExceptionCaughtMask; UINT32 ExceptionCode; UINT32 Padding;
    UINT64 Ioctl8b1Blocked; UINT64 LinuxRuntimeBlocked; UINT64 SparsePreflightBlocked;
    UINT64 VmcsDryRunBlocked; UINT64 AdvancedCustomCoreBlocked;
} RESULT;

static int g_pass=0,g_fail=0;
static void chk(const char* n,UINT64 a,UINT64 e){if(a==e){g_pass++;printf("  PASS: %s=%llu\n",n,a);}else{g_fail++;printf("  FAIL: %s=%llu(exp%llu)\n",n,a,e);}}
static void chk_nz(const char* n,UINT64 a){if(a){g_pass++;printf("  PASS: %s=%llu\n",n,a);}else{g_fail++;printf("  FAIL: %s=0\n",n);}}

int main(int argc,char*argv[]){
    BOOL ena=0;
    for(int i=1;i<argc;i++)if(!strcmp(argv[i],"--enable-broadcast-vmxon-once"))ena=1;
    printf("=== FIX9 Broadcast VMXON ===\nMode: %s\n\n",ena?"ENABLED":"BLOCKED");

    HANDLE h=CreateFileW(APPEX_DEVICE,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE){printf("FAIL: open err=%lu\n",GetLastError());return 1;}

    struct {UINT64 M,S,E,A,R,I;} inp={0};
    if(ena){inp.M=APPEX_51OSS_FIX9_INPUT_MAGIC;inp.S=sizeof(inp);inp.E=1;inp.A=1;inp.R=1;inp.I=1;}

    RESULT r; memset(&r,0,sizeof(r));
    DWORD ret=0;
    BOOL ok=DeviceIoControl(h,IOCTL_APPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON,&inp,ena?sizeof(inp):0,&r,sizeof(r),&ret,NULL);
    if(!ok){printf("FAIL: IOCTL err=%lu sz=%lu\n",GetLastError(),sizeof(r));CloseHandle(h);return 1;}

    printf("--- ID ---\n");
    chk("Magic",r.Magic,APPEX_51OSS_REFCORE2_FIX9_MAGIC);
    chk("StructSz",r.StructSize,sizeof(r));
    chk("Ver",r.Version,1);

    if(!ena){
        chk("BroadcastVmxonExe",r.BroadcastVmxonExecuted,0);
        chk("VmxonAttempted",r.VmxonAttemptedMask,0);
        chk("VmxoffAttempted",r.VmxoffAttemptedMask,0);
        chk("FailMask",r.FailureMask,0);
        printf("\nBLOCKED: %d pass %d fail\n",g_pass,g_fail);
        CloseHandle(h);return g_fail?1:0;
    }

    // ENABLED - first real broadcast VMXON
    chk("BroadcastGate",r.BroadcastGateActive,1);
    chk("Exe",r.BroadcastVmxonExecuted,1);
    chk("AuditOnly",r.AuditOnly,0);
    chk("RuntimeExe",r.RuntimeExecuted,1);
    chk_nz("APC",r.ActiveProcessorCount);

    UINT64 nMasks = r.ActiveProcessorCount;
    UINT64 expMask = (nMasks>=64)?~0ULL:((1ULL<<nMasks)-1);

    chk("DpcBcastExe",r.DpcBroadcastExecuted,1);
    chk("Entered==APC",r.DpcCallbackEnteredCount,nMasks);
    chk("Completed==APC",r.DpcCallbackCompletedCount,nMasks);

    printf("\n--- VMXON/VMXOFF ---\n");
    chk("VAM==exp",r.VmxonAttemptedMask,expMask);
    chk("VSM==exp",r.VmxonSucceededMask,expMask);
    chk("VFM",r.VmxonFailedMask,0);
    chk("VOAM==exp",r.VmxoffAttemptedMask,expMask);
    chk("VOSM==exp",r.VmxoffSucceededMask,expMask);
    chk("VOFM",r.VmxoffFailedMask,0);
    chk("VAFM",r.VmxonActiveFinalMask,0);
    chk("SCVMM==exp",r.SameCpuVmxonVmxoffMask,expMask);

    printf("\n--- CR4 ---\n");
    chk("C4SAM==exp",r.Cr4VmxeSetAttemptedMask,expMask);
    chk("C4SSM==exp",r.Cr4VmxeSetSucceededMask,expMask);
    chk("C4FMM==exp",r.Cr4FinalMatchesOriginalMask,expMask);
    chk("C4MM",r.Cr4MismatchMask,0);
    chk("C4EM",r.Cr4ExceptionMask,0);

    printf("\n--- Region ---\n");
    chk("VRAM==exp",r.VmxonRegionAllocatedMask,expMask);
    chk("VRFM==exp",r.VmxonRegionFreedMask,expMask);
    chk("VRLD",r.VmxonRegionLeakDetected,0);
    chk("VRDD",r.VmxonRegionDoubleFreeDetected,0);

    printf("\n--- Cleanup ---\n");
    chk("ACCF",r.AllCpusCleanFinal,1);
    chk("ACVS",r.AllCpusVmxoffSucceeded,1);
    chk("ACCR",r.AllCpusCr4Restored,1);
    chk("ARF",r.AllRegionsFreed,1);
    chk("CPM==exp",r.CleanupPassedMask,expMask);

    printf("\n--- Forbidden ---\n");
    chk("VWE",r.VmwriteExecuted,0);
    chk("VPE",r.VmptrldExecuted,0);
    chk("VCE",r.VmclearExecuted,0);
    chk("VLE",r.VmlaunchExecuted,0);
    chk("VRE",r.VmresumeExecuted,0);
    chk("VIE",r.InveptExecuted,0);

    printf("\n--- Fail ---\n");
    chk("CFM",r.CpuFailureMask,0);
    chk("FM",r.FailureMask,0);

    printf("\n=== SUM: Pass=%d Fail=%d ===\n",g_pass,g_fail);
    CloseHandle(h);
    return g_fail?1:0;
}
