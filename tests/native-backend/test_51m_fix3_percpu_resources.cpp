// test_51m_fix3_percpu_resources.cpp - 5.1M-FIX3 Per-CPU host stack/MSR bitmap/EPT
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#include "../../driver/appexhyper/inc/appexhyper.h"

static int g_pass = 1;
static void check(const char* label, int cond) {
    if (!cond) { printf("  FAIL: %s\n", label); g_pass = 0; }
    else { printf("  PASS: %s\n", label); }
}

int main() {
    printf("=== 5.1M-FIX3: Per-CPU Resources (HostStack/MSR/EPT) ===\n\n");
    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (!d||d==INVALID_HANDLE_VALUE){printf("FAIL: open err=%d\n",GetLastError());return 1;}

    printf("[1/1] 5.1M-FIX3 Per-CPU Resources\n");
    APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT r;
    memset(&r,0xFF,sizeof(r)); DWORD ret=0;
    BOOL ok=DeviceIoControl(d,IOCTL_APPEX_51M_PER_CPU_VMX_STATE_AUDIT,NULL,0,&r,sizeof(r),&ret,NULL);
    if (!ok) { printf("  FAIL: IOCTL err=%d\n",GetLastError()); g_pass=0; }
    else {
        check("AuditOnly==1", r.AuditOnly==1);
        check("RuntimeExecuted==0", r.RuntimeExecuted==0);
        check("VmlaunchExecuted==0", r.VmlaunchExecuted==0);
        check("VmxonInstructionExecuted==0", r.VmxonInstructionExecuted==0);
        check("ActiveProcessorCount>0", r.ActiveProcessorCount>0);
        // VMXON/VMCS from FIX2
        check("AllCpuVmxonRegionsValid==1", r.AllCpuVmxonRegionsValid==1);
        check("AllCpuVmcsRegionsValid==1", r.AllCpuVmcsRegionsValid==1);
        // Host stack
        check("PerCpuHostStacksAllocated==1", r.PerCpuHostStacksAllocated==1);
        check("AllCpuHostStacksValid==1", r.AllCpuHostStacksValid==1);
        check("AllCpuHostStackCanariesOk==1", r.AllCpuHostStackCanariesOk==1);
        check("PerCpuHostStacksCleanupSucceeded==1", r.PerCpuHostStacksCleanupSucceeded==1);
        // MSR bitmap
        check("PerCpuMsrBitmapsAllocated==1", r.PerCpuMsrBitmapsAllocated==1);
        check("AllCpuMsrBitmapsValid==1", r.AllCpuMsrBitmapsValid==1);
        check("AllCpuMsrBitmapsInitialized==1", r.AllCpuMsrBitmapsInitialized==1);
        check("PerCpuMsrBitmapsCleanupSucceeded==1", r.PerCpuMsrBitmapsCleanupSucceeded==1);
        // EPT pointer
        check("PerCpuEptPointersPlanned==1", r.PerCpuEptPointersPlanned==1);
        check("PerCpuEptPml4Allocated==1", r.PerCpuEptPml4Allocated==1);
        check("AllCpuEptPml4Valid==1", r.AllCpuEptPml4Valid==1);
        check("PerCpuEptCleanupSucceeded==1", r.PerCpuEptCleanupSucceeded==1);
        // Ownership
        check("AnyOwnershipConflict==0", r.AnyOwnershipConflict==0);
        check("OwnershipConflictFatal==0", r.OwnershipConflictFatal==0);
        // Integration
        printf("  PerCpuStateIntegrationStage=%llu\n", r.PerCpuStateIntegrationStage);
        check("PerCpuStateIntegrationStage>=2 (ALLOCS_INTEGRATED+)",
              r.PerCpuStateIntegrationStage>=APPEX_51M_INTEGRATION_STAGE_ALLOCS_INTEGRATED);
        // System CR3 still captured
        check("SystemCr3Captured==1", r.SystemCr3Captured==1);
        check("HostCr3RiskResolved==1", r.HostCr3RiskResolved==1);
        printf("  FailureMask=0x%llX WarningMask=0x%llX\n", r.FailureMask, r.WarningMask);
        check("FailureMask==0", r.FailureMask==0);
    }
    CloseHandle(d);
    printf("\n=== 5.1M-FIX3-PERCPU-RESOURCES %s ===\n", g_pass?"PASS":"FAIL");
    return g_pass?0:1;
}
