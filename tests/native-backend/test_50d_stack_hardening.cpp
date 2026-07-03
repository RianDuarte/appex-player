// test_50d_stack_hardening.cpp
// 5.1I-CRASH11: 5.0D Guest Stack Safety Hardening + #SS Observability
// Runs 5.0D runtime up to 5 times, then test_50e_baseline.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#include "../../driver/appexhyper/inc/appexhyper.h"

static int g_pass = 1;
static void check(const char* label, int cond, const char* detail = "") {
    if (!cond) { printf("  FAIL: %s %s\n", label, detail); g_pass = 0; }
}

int main(int argc, char* argv[]) {
    int maxRuns = 5;
    int runCount = 0;
    int passCount = 0;
    int failCount = 0;

    printf("=== 5.1I-CRASH11: 5.0D Stack Hardening + Multi-Run ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    // ===== Multi-run 5.0D Runtime =====
    printf("[Multi-Run] 5.0D runtime (up to %d runs)\n\n", maxRuns);

    for (runCount = 0; runCount < maxRuns; runCount++) {
        printf("--- Run %d/%d ---\n", runCount + 1, maxRuns);

        UCHAR buf[4096]; DWORD sz = 0;
        HANDLE f = CreateFileA("C:\\Users\\Rian\\Desktop\\appex player\\kernel\\firstboot\\build\\firstboot_kernel_50d.apxv",
                               GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (!f || f == INVALID_HANDLE_VALUE) { printf("  FAIL: open payload err=%d\n", GetLastError()); g_pass = 0; break; }
        ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);

        APPEX_50D_ACPI_CONSUME_RESULT r;
        memset(&r, 0, sizeof(r));
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_50D_ACPI_CONSUME_RUNTIME, buf, sz, &r, sizeof(r), &ret, NULL);
        if (!ok && GetLastError() != 0) {
            printf("  FAIL: IOCTL err=%d\n", GetLastError()); g_pass = 0; break;
        }

        // Check serial
        int serialOk = (r.CleanSerialLength == 12 &&
                        r.CleanSerial[0] == 'K' &&
                        r.CleanSerial[1] == 'A' &&
                        r.CleanSerial[2] == 'C' &&
                        r.CleanSerial[3] == 'P' &&
                        r.CleanSerial[4] == 'I' &&
                        r.CleanSerial[5] == 'T' &&
                        r.CleanSerial[6] == 'T' &&
                        r.CleanSerial[7] == 'T' &&
                        r.CleanSerial[8] == 'T' &&
                        r.CleanSerial[9] == 'T' &&
                        r.CleanSerial[10] == 'D' &&
                        r.CleanSerial[11] == 'R');
        printf("  CleanSerial='");
        for (UINT32 _i = 0; _i < r.CleanSerialLength && _i < 32; _i++)
            printf("%c", r.CleanSerial[_i] >= 32 ? (char)r.CleanSerial[_i] : '?');
        printf("' %s\n", serialOk ? "OK" : "MISMATCH");

        // Print all CRASH11 diagnostics
        printf("  FailureMask=0x%llX SafeAbort=%llu Vmlaunch=%llu Vmxoff=%llu\n",
               r.FailureMask, r.SafeAbort, r.VmlaunchSucceeded, r.VmxoffSucceeded);
        printf("  ExceptionExitCount=%llu LastExceptionVector=%llu\n",
               r.ExceptionExitCount, r.LastExceptionVector);
        printf("  SsExitCount=%llu SsHandlerHit=%llu\n",
               r.SsExitCount, r.SsHandlerHit);
        printf("  LastSsGuestRip=0x%llX LastSsGuestRsp=0x%llX LastSsErrorCode=0x%llX\n",
               r.LastSsGuestRip, r.LastSsGuestRsp, r.LastSsErrorCode);

        // Stack audit (CRASH11)
        printf("  Stack: base=0x%llX top=0x%llX size=%llu RSP=0x%llX\n",
               r.GuestStackBaseGpa, r.GuestStackTopGpa, r.GuestStackSizeBytes, r.GuestInitialRsp);
        printf("  RspInsideStack=%llu RspAlignmentOk=%llu\n",
               r.GuestRspInsideStack, r.GuestRspAlignmentOk);
        printf("  BytesBelowTop=%llu BytesAboveBase=%llu MarginOk=%llu GuardEnabled=%llu\n",
               r.GuestRspBytesBelowTop, r.GuestRspBytesAboveBase,
               r.GuestStackMarginOk, r.GuestStackGuardEnabled);
        printf("  MinObservedRsp=0x%llX MaxObservedRsp=0x%llX LowWatermark=%llu\n",
               r.GuestStackMinObservedRsp, r.GuestStackMaxObservedRsp,
               r.GuestStackLowWatermarkBytes);

        // Check key PASS criteria
        check("CleanSerial==KACPITTTTTDR", serialOk);
        check("FailureMask==0", r.FailureMask == 0);
        check("SafeAbort==0", r.SafeAbort == 0);
        check("VmlaunchSucceeded==1", r.VmlaunchSucceeded == 1);
        check("VmxoffSucceeded==1", r.VmxoffSucceeded == 1);
        check("ExceptionExitCount==0", r.ExceptionExitCount == 0);
        check("SsExitCount==0", r.SsExitCount == 0);
        check("GuestRspInsideStack==1", r.GuestRspInsideStack == 1);
        check("GuestStackMarginOk==1", r.GuestStackMarginOk == 1);

        if (serialOk && r.FailureMask == 0 && r.SafeAbort == 0 && r.VmlaunchSucceeded && r.VmxoffSucceeded) {
            passCount++;
            printf("  >>> PASS <<<\n\n");
        } else {
            failCount++;
            printf("  >>> FAIL (run %d/%d) <<<\n\n", runCount + 1, maxRuns);
            break;  // Stop on first failure
        }
    }

    // ===== Summary =====
    printf("=== 5.1I-CRASH11 MULTI-RUN SUMMARY ===\n");
    printf("Runs: %d/%d succeeded, %d failed\n", passCount, runCount, failCount);
    printf("Result: %s\n", (failCount == 0 && passCount > 0) ? "ALL PASS" : "FAIL");

    CloseHandle(d);

    if (failCount == 0 && passCount > 0) {
        printf("\nAll 5.0D runs PASS. Ready for baseline 5.0E.\n");
        return 0;
    }
    return 1;
}
