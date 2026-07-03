// test_51m_fix2_vmx_regions.cpp - 5.1M-FIX2 VMXON/VMCS regions per-CPU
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
    printf("=== 5.1M-FIX2: VMXON/VMCS Regions Per-CPU ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,0,
                           NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (!d || d==INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n",GetLastError()); return 1; }

    printf("[1/1] 5.1M-FIX2 VMX Regions\n");
    APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT r;
    memset(&r,0xFF,sizeof(r));
    DWORD ret=0;
    BOOL ok=DeviceIoControl(d,IOCTL_APPEX_51M_PER_CPU_VMX_STATE_AUDIT,NULL,0,&r,sizeof(r),&ret,NULL);
    if (!ok) { printf("  FAIL: IOCTL err=%d\n",GetLastError()); g_pass=0; }
    else {
        check("AuditOnly==1", r.AuditOnly==1);
        check("RuntimeExecuted==0", r.RuntimeExecuted==0);
        check("VmlaunchExecuted==0", r.VmlaunchExecuted==0);
        check("ActiveProcessorCount>0", r.ActiveProcessorCount>0);
        check("CpuStateTableAllocated==1", r.CpuStateTableAllocated==1);
        // VMX regions allocated per-CPU
        check("PerCpuVmxRegionsPlanned==1", r.PerCpuVmxRegionsPlanned==1);
        check("PerCpuVmxRegionsAllocated==1", r.PerCpuVmxRegionsAllocated==1);
        check("PerCpuVmxRegionsInitialized==1", r.PerCpuVmxRegionsInitialized==1);
        check("PerCpuVmxRegionsCleanupSucceeded==1", r.PerCpuVmxRegionsCleanupSucceeded==1);
        // Each region valid
        check("AllCpuVmxonRegionsValid==1", r.AllCpuVmxonRegionsValid==1);
        check("AllCpuVmcsRegionsValid==1", r.AllCpuVmcsRegionsValid==1);
        check("AllCpuVmxRevisionIdsWritten==1", r.AllCpuVmxRevisionIdsWritten==1);
        // No VMX instructions executed
        check("VmxonInstructionExecuted==0", r.VmxonInstructionExecuted==0);
        check("VmptrldInstructionExecuted==0", r.VmptrldInstructionExecuted==0);
        check("VmclearInstructionExecuted==0", r.VmclearInstructionExecuted==0);
        // System CR3 still captured
        check("SystemCr3Captured==1", r.SystemCr3Captured==1);
        check("HostCr3RiskResolved==1", r.HostCr3RiskResolved==1);
        // Legacy ownership
        check("LegacyOwnsVmxonRegions==1", r.LegacyOwnsVmxonRegions==1);
        check("LegacyOwnsVmcsRegions==1", r.LegacyOwnsVmcsRegions==1);
        check("PerCpuOwnsVmxonRegions==1", r.PerCpuOwnsVmxonRegions==1);
        check("PerCpuOwnsVmcsRegions==1", r.PerCpuOwnsVmcsRegions==1);
        check("NoOwnershipConflict", r.OwnershipConflictDetected==0);
        check("LegacyStillRequiredForBaseline==1", r.LegacyStillRequiredForBaseline==1);
        // Integration stage
        check("PerCpuVmxAllocIntegrationStage==1 (ALLOCS_PLANNED)",
              r.PerCpuVmxAllocIntegrationStage==APPEX_51M_INTEGRATION_STAGE_ALLOCS_PLANNED);
        // Warnings: only dual state + percpu
        printf("  FailureMask=0x%llX WarningMask=0x%llX\n", r.FailureMask, r.WarningMask);
        check("FailureMask==0", r.FailureMask==0);
    }
    CloseHandle(d);
    printf("\n=== 5.1M-FIX2-VMX-REGIONS %s ===\n", g_pass?"PASS":"FAIL");
    return g_pass?0:1;
}
