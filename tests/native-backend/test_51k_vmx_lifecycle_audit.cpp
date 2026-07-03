// test_51k_vmx_lifecycle_audit.cpp - 5.1K-VMX-LIFECYCLE-REFACTOR1
// Audit-only: no VMLAUNCH, no runtime, no Linux paths.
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
    printf("=== 5.1K-VMX-LIFECYCLE-REFACTOR1: VMX Lifecycle Audit ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) {
        printf("FAIL: open err=%d\n", GetLastError());
        return 1;
    }

    printf("[1/1] 5.1K VMX Lifecycle Audit\n");
    APPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51K_VMX_LIFECYCLE_AUDIT,
                              NULL, 0, &r, sizeof(r), &ret, NULL);
    if (!ok) {
        printf("  FAIL: IOCTL err=%d\n", GetLastError());
        g_pass = 0;
    } else {
        check("Magic", r.Magic == APPEX_51K_MAGIC);
        check("StructSize == sizeof(r)", r.StructSize == sizeof(r));
        check("Version == 1", r.Version == 1);
        check("AuditOnly == 1", r.AuditOnly == 1);
        check("RuntimeExecuted == 0", r.RuntimeExecuted == 0);
        check("VmlaunchExecuted == 0", r.VmlaunchExecuted == 0);

        // Safety switches
        check("UnsafeRuntimeBlocked == 1", r.UnsafeRuntimeBlocked == 1);
        check("LinuxSparseBlocked == 1", r.LinuxSparseBlocked == 1);
        check("LinuxVmcsDryRunBlocked == 1", r.LinuxVmcsDryRunBlocked == 1);
        check("LinuxRuntimeBlocked == 1", r.LinuxRuntimeBlocked == 1);

        // CR0/CR4 fixed bits
        check("Cr0Fixed0 != 0", r.Cr0Fixed0 != 0);
        check("Cr0Fixed1 != 0", r.Cr0Fixed1 != 0);
        check("Cr4Fixed0 != 0", r.Cr4Fixed0 != 0);
        check("Cr4Fixed1 != 0", r.Cr4Fixed1 != 0);
        check("HostCr0Raw != 0", r.HostCr0Raw != 0);
        check("HostCr4Raw != 0", r.HostCr4Raw != 0);
        check("HostCr0Adjusted != 0", r.HostCr0Adjusted != 0);
        check("HostCr4Adjusted != 0", r.HostCr4Adjusted != 0);
        check("HostCr0FixedBitsOk == 1", r.HostCr0FixedBitsOk == 1);
        check("HostCr4FixedBitsOk == 1", r.HostCr4FixedBitsOk == 1);
        check("GuestCr0FixedBitsOk == 1", r.GuestCr0FixedBitsOk == 1);
        check("GuestCr4FixedBitsOk == 1", r.GuestCr4FixedBitsOk == 1);

        // MSR capabilities
        check("VmxBasic != 0", r.VmxBasic != 0);
        check("EptSupported == 1", r.EptSupported == 1);
        check("InveptSupported == 1", r.InveptSupported == 1);
        check("MsrBitmapsSupported == 1", r.MsrBitmapsSupported == 1);
        check("SecondaryControlsSupported == 1", r.SecondaryControlsSupported == 1);

        // Lifecycle
        check("VmxLifecycleAuditPassed == 1", r.VmxLifecycleAuditPassed == 1);
        check("VmxonLifecycleValid == 1", r.VmxonLifecycleValid == 1);
        check("VmcsLifecycleValid == 1", r.VmcsLifecycleValid == 1);
        check("CleanupOrderValid == 1", r.CleanupOrderValid == 1);
        check("CleanupIdempotent == 1", r.CleanupIdempotent == 1);
        check("WillNotClearVmxeManually == 1", r.WillNotClearVmxeManually == 1);

        // INVEPT
        check("InveptSupported == 1", r.InveptSupported == 1);
        check("InveptAllContextSupported == 1", r.InveptAllContextSupported == 1);
        check("InveptAuditPassed == 1", r.InveptAuditPassed == 1);
        check("InveptExecutedInThisPhase == 0", r.InveptExecutedInThisPhase == 0);

        // MSR bitmap
        check("MsrBitmapAuditPassed == 1", r.MsrBitmapAuditPassed == 1);
        check("MsrBitmapAllocated == 1", r.MsrBitmapAllocated == 1);
        check("MsrBitmapSize == 4096", r.MsrBitmapSize == 4096);
        check("MsrBitmapPa != 0", r.MsrBitmapPa != 0);
        check("MsrBitmapFreed == 1", r.MsrBitmapFreed == 1);

        // Failure mask
        check("FailureMask == 0", r.FailureMask == 0);

        // Baseline
        check("StableBaselinePhase == 0x50E", r.StableBaselinePhase == 0x50E);

        printf("\n  5.1K audit: %s\n", r.VmxLifecycleAuditPassed ? "PASS" : "FAIL");
    }

    CloseHandle(d);

    printf("\n=== 5.1K-VMX-LIFECYCLE-REFACTOR1 %s ===\n",
           g_pass ? "PASS" : "FAIL");
    return g_pass ? 0 : 1;
}
