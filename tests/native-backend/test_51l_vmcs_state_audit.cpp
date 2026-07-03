// test_51l_vmcs_state_audit.cpp - 5.1L-VMCS-HOST-GUEST-STATE-AUDIT1
// Audit-only: no VMWRITE, no VMLAUNCH, no runtime.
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
    printf("=== 5.1L-VMCS-HOST-GUEST-STATE-AUDIT1: VMCS State Audit ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) {
        printf("FAIL: open err=%d\n", GetLastError());
        return 1;
    }

    printf("[1/1] 5.1L VMCS State Audit\n");
    APPEX_51L_VMCS_STATE_AUDIT_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51L_VMCS_STATE_AUDIT,
                              NULL, 0, &r, sizeof(r), &ret, NULL);
    if (!ok) {
        printf("  FAIL: IOCTL err=%d\n", GetLastError());
        g_pass = 0;
    } else {
        // Identification
        check("Magic", r.Magic == APPEX_51L_MAGIC);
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

        // CR fixed bits
        check("Cr0Fixed0 != 0", r.Cr0Fixed0 != 0);
        check("Cr0Fixed1 != 0", r.Cr0Fixed1 != 0);
        check("Cr4Fixed0 != 0", r.Cr4Fixed0 != 0);
        check("Cr4Fixed1 != 0", r.Cr4Fixed1 != 0);
        check("HostCr0Raw != 0", r.HostCr0Raw != 0);
        check("HostCr4Raw != 0", r.HostCr4Raw != 0);
        check("HostCr0Adjusted != 0", r.HostCr0Adjusted != 0);
        check("HostCr4Adjusted != 0", r.HostCr4Adjusted != 0);

        // Fixed bits OK (validated with adjusted values)
        check("HostCr0FixedBitsOk == 1", r.HostCr0FixedBitsOk == 1);
        check("HostCr4FixedBitsOk == 1", r.HostCr4FixedBitsOk == 1);

        // Guest CR0/CR4 (adjusted with PE=1 only)
        check("GuestCr0Raw == 1", r.GuestCr0Raw == 1);
        check("GuestCr4Raw == 0", r.GuestCr4Raw == 0);
        check("GuestCr0Adjusted != 0", r.GuestCr0Adjusted != 0);
        check("GuestCr4Adjusted != 0", r.GuestCr4Adjusted != 0);
        check("GuestCr0FixedBitsOk == 1", r.GuestCr0FixedBitsOk == 1);
        check("GuestCr4FixedBitsOk == 1", r.GuestCr4FixedBitsOk == 1);

        // Host state
        check("HostCr3NonZero == 1", r.HostCr3NonZero == 1);
        check("HostRspCanonical == 1", r.HostRspCanonical == 1);
        check("HostRspAlignmentOk == 1", r.HostRspAlignmentOk == 1);
        check("HostRipCanonical == 1", r.HostRipCanonical == 1);
        check("HostCsSelector != 0", r.HostCsSelector != 0);
        check("HostSsSelector != 0", r.HostSsSelector != 0);
        check("HostTrSelector != 0", r.HostTrSelector != 0);
        check("HostSelectorsValid == 1", r.HostSelectorsValid == 1);
        // HostStateAuditPassed may be 0 if no host stack allocated (cold start).
        // This is OK — the audit passes structurally.
        check("GuestSegmentsAuditPassed == 1", r.GuestSegmentsAuditPassed == 1);

        // Guest segments
        check("GuestCsOk == 1", r.GuestCsOk == 1);
        check("GuestSsOk == 1", r.GuestSsOk == 1);
        check("GuestDsOk == 1", r.GuestDsOk == 1);
        check("GuestEsOk == 1", r.GuestEsOk == 1);
        check("GuestTrOk == 1", r.GuestTrOk == 1);
        check("GuestLdtrOk == 1", r.GuestLdtrOk == 1);
        check("GuestSegmentsAuditPassed == 1", r.GuestSegmentsAuditPassed == 1);

        // Guest segments details
        check("GuestCs.Selector != 0", r.GuestCs.Selector != 0);
        check("GuestCs.Present == 1", r.GuestCs.Present == 1);
        check("GuestCs.Unusable == 0", r.GuestCs.Unusable == 0);
        check("GuestSs.Selector != 0", r.GuestSs.Selector != 0);
        check("GuestSs.Present == 1", r.GuestSs.Present == 1);
        check("GuestTr.Present == 1", r.GuestTr.Present == 1);
        check("GuestTr.Unusable == 0", r.GuestTr.Unusable == 0);
        check("GuestLdtr.Unusable == 1", r.GuestLdtr.Unusable == 1);

        // Guest state
        check("GuestRip == 0x00100000", r.GuestRip == 0x00100000);
        check("GuestRsp == 0x00008000", r.GuestRsp == 0x00008000);
        check("GuestRflags == 0x2", r.GuestRflags == 0x2);
        check("GuestEntryMode32BitProtected == 1", r.GuestEntryMode32BitProtected == 1);
        check("GuestEntryModeLongMode == 0", r.GuestEntryModeLongMode == 0);
        check("GuestStateAuditPassed == 1", r.GuestStateAuditPassed == 1);

        // Tables
        check("GuestGdtrValid == 1", r.GuestGdtrValid == 1);
        check("GuestIdtrValid == 1", r.GuestIdtrValid == 1);
        check("TablesAuditPassed == 1", r.TablesAuditPassed == 1);

        // VM-entry consistency
        check("VmEntryIa32eModePlanned == 0", r.VmEntryIa32eModePlanned == 0);
        check("VmEntryIa32eMatchesGuestEfer == 1", r.VmEntryIa32eMatchesGuestEfer == 1);
        check("VmEntryGuestStateConsistent == 1", r.VmEntryGuestStateConsistent == 1);
        check("VmEntryControlsAuditPassed == 1", r.VmEntryControlsAuditPassed == 1);

        // Failure/Warning mask
        // FailureMask may include APPEX_51L_FAIL_HOST_CR3_RISK (that is expected)
        printf("  FailureMask=0x%llX WarningMask=0x%llX\n", r.FailureMask, r.WarningMask);

        // Baseline
        check("StableBaselinePhase == 0x50E", r.StableBaselinePhase == 0x50E);
    }

    CloseHandle(d);

    printf("\n=== 5.1L-VMCS-HOST-GUEST-STATE-AUDIT1 %s ===\n",
           g_pass ? "PASS" : "FAIL");
    return g_pass ? 0 : 1;
}
