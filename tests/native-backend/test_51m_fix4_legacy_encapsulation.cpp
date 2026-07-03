// test_51m_fix4_legacy_encapsulation.cpp - 5.1M-FIX4 Legacy Encapsulation
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static int g_pass=1;
static void check(const char*l,int c){if(!c){printf("  FAIL: %s\n",l);g_pass=0;}else{printf("  PASS: %s\n",l);}}

int main(){
    printf("=== 5.1M-FIX4: Legacy VmxState/VmxCore Encapsulation ===\n\n");
    HANDLE d=CreateFileA("\\\\.\\AppexHyper",GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!d||d==INVALID_HANDLE_VALUE){printf("FAIL: open err=%d\n",GetLastError());return 1;}
    printf("[1/1] 5.1M-FIX4\n");
    APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT r;
    memset(&r,0xFF,sizeof(r)); DWORD ret=0;
    BOOL ok=DeviceIoControl(d,IOCTL_APPEX_51M_PER_CPU_VMX_STATE_AUDIT,NULL,0,&r,sizeof(r),&ret,NULL);
    if(!ok){printf("  FAIL: IOCTL err=%d\n",GetLastError());g_pass=0;}
    else {
        check("AuditOnly==1",r.AuditOnly==1);
        check("VmxonInstructionExecuted==0",r.VmxonInstructionExecuted==0);
        // Legacy mapping
        check("LegacyReferencesMapped==1",r.LegacyReferencesMapped==1);
        check("LegacyReferencesClassified==1",r.LegacyReferencesClassified==1);
        check("LegacyRequiredForBaseline==1",r.LegacyRequiredForBaseline==1);
        check("LegacyEncapsulationPlanned==1",r.LegacyEncapsulationPlanned==1);
        check("LegacyAllocationsBlockedForNewPhases==1",r.LegacyAllocationsBlockedForNewPhases==1);
        check("NewPhasesUsePerCpuState==1",r.NewPhasesUsePerCpuState==1);
        // Accessors
        check("CpuStateAccessorsImplemented==1",r.CpuStateAccessorsImplemented==1);
        check("CpuStateAccessorValidationPassed==1",r.CpuStateAccessorValidationPassed==1);
        check("InvalidCpuIndexRejected==1",r.InvalidCpuIndexRejected==1);
        check("CurrentCpuIndexResolved==1",r.CurrentCpuIndexResolved==1);
        check("AccessorNullSafetyPassed==1",r.AccessorNullSafetyPassed==1);
        // Existing FIX states
        check("SystemCr3Captured==1",r.SystemCr3Captured==1);
        check("AllCpuVmxonRegionsValid==1",r.AllCpuVmxonRegionsValid==1);
        check("AllCpuVmcsRegionsValid==1",r.AllCpuVmcsRegionsValid==1);
        check("AllCpuHostStacksValid==1",r.AllCpuHostStacksValid==1);
        check("AllCpuMsrBitmapsValid==1",r.AllCpuMsrBitmapsValid==1);
        check("AllCpuEptPml4Valid==1",r.AllCpuEptPml4Valid==1);
        // Integration stage
        printf("  PerCpuStateIntegrationStage=%llu (3=LEGACY_REMOVED)\n",r.PerCpuStateIntegrationStage);
        check("PerCpuStateIntegrationStage==3",r.PerCpuStateIntegrationStage==APPEX_51M_INTEGRATION_STAGE_LEGACY_REMOVED);
        printf("  FailureMask=0x%llX WarningMask=0x%llX\n",r.FailureMask,r.WarningMask);
        check("FailureMask==0",r.FailureMask==0);
    }
    CloseHandle(d);
    printf("\n=== 5.1M-FIX4-LEGACY-ENCAPSULATION %s ===\n",g_pass?"PASS":"FAIL");
    return g_pass?0:1;
}
