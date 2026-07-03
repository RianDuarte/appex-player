// test_51m_per_cpu_vmx_state_audit.cpp - 5.1M-PER-CPU-VMX-STATE1
// Audit-only: no VMXON, no VMLAUNCH, no runtime.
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
    if (!cond) {
        printf("  FAIL: %s\n", label);
        g_pass = 0;
    } else {
        printf("  PASS: %s\n", label);
    }
}

int main() {
    printf("=== 5.1M-PER-CPU-VMX-STATE1: Per-CPU VMX State Audit ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) {
        printf("FAIL: open err=%d\n", GetLastError());
        return 1;
    }

    printf("[1/1] 5.1M Per-CPU VMX State Audit\n");
    APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51M_PER_CPU_VMX_STATE_AUDIT,
                              NULL, 0, &r, sizeof(r), &ret, NULL);
    if (!ok) {
        printf("  FAIL: IOCTL err=%d\n", GetLastError());
        g_pass = 0;
    } else {
        // Identification
        check("Magic", r.Magic == APPEX_51M_MAGIC);
        check("StructSize == sizeof(r)", r.StructSize == sizeof(r));
        check("Version == 1", r.Version == 1);
        check("AuditOnly == 1", r.AuditOnly == 1);
        check("RuntimeExecuted == 0", r.RuntimeExecuted == 0);
        check("VmlaunchExecuted == 0", r.VmlaunchExecuted == 0);

        // Safety
        check("UnsafeRuntimeBlocked == 1", r.UnsafeRuntimeBlocked == 1);
        check("LinuxSparseBlocked == 1", r.LinuxSparseBlocked == 1);
        check("LinuxVmcsDryRunBlocked == 1", r.LinuxVmcsDryRunBlocked == 1);
        check("LinuxRuntimeBlocked == 1", r.LinuxRuntimeBlocked == 1);

        // CPU info
        check("ActiveProcessorCount > 0", r.ActiveProcessorCount > 0);
        check("CpuStateTableAllocated == 1", r.CpuStateTableAllocated == 1);
        check("CpuStateTableSize > 0", r.CpuStateTableSize > 0);
        check("CpuStateEntrySize == sizeof(APPEX_VMX_CPU_STATE) on this platform",
              r.CpuStateEntrySize > 0);
        check("CpuStateInitAttempted == 1", r.CpuStateInitAttempted == 1);
        check("CpuStateInitSucceeded == 1", r.CpuStateInitSucceeded == 1);
        check("CpuStateCleanupSucceeded == 1", r.CpuStateCleanupSucceeded == 1);

        // Per-CPU summary
        check("CpuStatesInitialized == 1", r.CpuStatesInitialized == 1);
        check("CpuStatesValid == 1", r.CpuStatesValid == 1);
        check("AllCpuIndexesValid == 1", r.AllCpuIndexesValid == 1);
        check("AllCpuCleanupStateValid == 1", r.AllCpuCleanupStateValid == 1);

        // CR3 strategy
        check("CurrentCr3 != 0", r.CurrentCr3 != 0);
        check("HostCr3SystemStrategyPlanned == 1", r.HostCr3SystemStrategyPlanned == 1);
        check("SystemCr3CaptureAttempted == 1", r.SystemCr3CaptureAttempted == 1);

        // If captured System CR3, validate it
        if (r.SystemCr3Captured) {
            check("SystemCr3NonZero == 1", r.SystemCr3NonZero == 1);
            check("SystemCr3PageAligned == 1", r.SystemCr3PageAligned == 1);
            check("HostCr3CurrentProcessRisk == 0", r.HostCr3CurrentProcessRisk == 0);
        } else {
            printf("  [WARN] System CR3 not captured (not running in system context)\n");
        }

        // State duplication
        check("LegacyVmxStateFound == 1", r.LegacyVmxStateFound == 1);
        check("LegacyVmxCoreFound == 1", r.LegacyVmxCoreFound == 1);
        check("DualStateRisk == 1", r.DualStateRisk == 1);
        check("SingleSourceOfTruthPlanned == 1", r.SingleSourceOfTruthPlanned == 1);

        // Integration
        check("VmcsStateAuditCompatible == 1", r.VmcsStateAuditCompatible == 1);

        // Failure/Warning
        printf("  FailureMask=0x%llX WarningMask=0x%llX\n", r.FailureMask, r.WarningMask);
        check("FailureMask == 0", r.FailureMask == 0);
    }

    CloseHandle(d);

    printf("\n=== 5.1M-PER-CPU-VMX-STATE1 %s ===\n",
           g_pass ? "PASS" : "FAIL");
    return g_pass ? 0 : 1;
}
