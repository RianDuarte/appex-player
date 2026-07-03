// test_51m_fix1_system_cr3.cpp - 5.1M-FIX1 System CR3 Capture
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#include "../../driver/appexhyper/inc/appexhyper.h"

static int g_pass = 1;
static int g_warn = 0;

static void check(const char* label, int cond) {
    if (!cond) {
        printf("  FAIL: %s\n", label);
        g_pass = 0;
    } else {
        printf("  PASS: %s\n", label);
    }
}

int main() {
    printf("=== 5.1M-FIX1: System CR3 Capture ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) {
        printf("FAIL: open err=%d\n", GetLastError());
        return 1;
    }

    printf("[1/1] 5.1M-FIX1 System CR3 Capture\n");
    APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51M_PER_CPU_VMX_STATE_AUDIT,
                              NULL, 0, &r, sizeof(r), &ret, NULL);
    if (!ok) {
        printf("  FAIL: IOCTL err=%d\n", GetLastError());
        g_pass = 0;
    } else {
        // Core audit fields
        check("AuditOnly == 1", r.AuditOnly == 1);
        check("RuntimeExecuted == 0", r.RuntimeExecuted == 0);
        check("VmlaunchExecuted == 0", r.VmlaunchExecuted == 0);

        // System CR3 capture via attach
        check("SystemCr3CaptureAttempted == 1", r.SystemCr3CaptureAttempted == 1);
        check("SystemCr3CaptureMethod == ATTACH (1)", r.SystemCr3CaptureMethod == APPEX_51M_CR3_METHOD_ATTACH);

        // The test runs at PASSIVE_LEVEL from user IOCTL, so IRQL should be correct
        check("SystemCr3CaptureIrql == PASSIVE_LEVEL (0)", r.SystemCr3CaptureIrql == 0);

        // Attach/detach should succeed
        check("SystemCr3AttachAttempted == 1", r.SystemCr3AttachAttempted == 1);
        check("SystemCr3AttachSucceeded == 1", r.SystemCr3AttachSucceeded == 1);
        check("SystemCr3DetachSucceeded == 1", r.SystemCr3DetachSucceeded == 1);
        check("SystemCr3CaptureExceptionCode == 0", r.SystemCr3CaptureExceptionCode == 0);

        // System CR3 validated
        check("SystemCr3Captured == 1", r.SystemCr3Captured == 1);
        check("SystemCr3NonZero == 1", r.SystemCr3NonZero == 1);
        check("SystemCr3PageAligned == 1", r.SystemCr3PageAligned == 1);

        // Risk resolved
        check("HostCr3RiskResolved == 1", r.HostCr3RiskResolved == 1);
        check("HostCr3CurrentProcessRisk == 0", r.HostCr3CurrentProcessRisk == 0);
        check("HostCr3FutureSource == SYSTEM_CR3 (1)", r.HostCr3FutureSource == 1);

        // CR3 warnings should be gone
        check("WARN_HOST_CR3_CURRENT_PROCESS not in WarningMask",
              (r.WarningMask & APPEX_51M_WARN_HOST_CR3_CURRENT_PROCESS) == 0);
        check("WARN_SYSTEM_CR3_NOT_IMPLEMENTED not in WarningMask",
              (r.WarningMask & APPEX_51M_WARN_SYSTEM_CR3_NOT_IMPLEMENTED) == 0);

        // Dual state and integration warnings may remain
        if (r.WarningMask & APPEX_51M_WARN_DUAL_STATE_RISK) {
            printf("  [WARN] Dual state risk remains (known, postergado)\n");
        }
        if (r.WarningMask & APPEX_51M_WARN_PERCPU_NOT_INTEGRATED_YET) {
            printf("  [WARN] Per-CPU not integrated yet (known, planejado)\n");
        }

        // Host CR3 Future Source
        check("HostCr3RiskResolved == 1", r.HostCr3RiskResolved == 1);

        // FailureMask must be 0
        printf("  FailureMask=0x%llX WarningMask=0x%llX\n", r.FailureMask, r.WarningMask);
        check("FailureMask == 0", r.FailureMask == 0);

        // Single source migration plan
        check("SingleSourceTarget == APPEX_VMX_CPU_STATE (1)", r.SingleSourceTarget == 1);
        check("MigrationPlanCreated == 1", r.MigrationPlanCreated == 1);
        check("PerCpuStateIntegrationStage == AUDIT_ONLY (0)",
              r.PerCpuStateIntegrationStage == APPEX_51M_INTEGRATION_STAGE_AUDIT_ONLY);
    }

    CloseHandle(d);

    printf("\n=== 5.1M-FIX1-SYSTEM-CR3-CAPTURE %s ===\n",
           g_pass ? "PASS" : "FAIL");
    return g_pass ? 0 : 1;
}
