// test_49e_self_int20_handler.cpp
// Fase 4.9E: Guest Self INT20 Handler Validation
// 
// Test flow:
//   1. Run audit 0x87F (no-runtime validation)
//   2. Run runtime 0x880 (single execution)
//   3. Print results: SerialBuffer, TimerHandlerReached, ReturnedAfterInterrupt,
//      FinalExitReason, ExitCount, VmresumeCount, FailureMask
//   4. Check for new minidump/BSOD events
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver() {
    return CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE,
                       0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

static void PrintHeader(const char* title) {
    printf("\n========================================\n");
    printf(" %s\n", title);
    printf("========================================\n");
}

int main() {
    PrintHeader("4.9E Self INT20 Handler Validation");

    HANDLE d = OpenDriver();
    if (!d || d == INVALID_HANDLE_VALUE) {
        printf("FAIL: Cannot open \\\\.\\AppexHyper (err=%lu)\n", GetLastError());
        return 1;
    }
    printf("[OK] Driver opened\n");

    // ---- Audit 0x87F ----
    PrintHeader("AUDIT 0x87F: No-Runtime Validation");
    {
        APPEX_49E_AUDIT_RESULT audit = {};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49E_SELF_INT20_AUDIT_NO_RUNTIME,
            NULL, 0, &audit, sizeof(audit), &ret, NULL);
        printf("DeviceIoControl: ok=%d err=%lu ret=%lu\n", ok, ok ? 0 : GetLastError(), ret);
        if (ok) {
            printf("  Size=%u Version=%u\n", audit.Size, audit.Version);
            printf("  Runtime=%llu Vmxon=%llu Vmlaunch=%llu Vmresume=%llu\n",
                   audit.Runtime, audit.Vmxon, audit.Vmlaunch, audit.Vmresume);
            printf("  Gates0x87D875873Blocked=%llu\n", audit.Gates0x87D875873Blocked);
            printf("  StableResultAbi=%llu NoPublicStructExpansion=%llu\n",
                   audit.StableResultAbi, audit.NoPublicStructExpansion);
            printf("  NoVmEntryInterruptInjection=%llu NoGuestRflagsForce=%llu\n",
                   audit.NoVmEntryInterruptInjection, audit.NoGuestRflagsForce);
            printf("  PayloadSelfInt20Available=%llu TimerVector=0x%llX\n",
                   audit.PayloadSelfInt20Available, audit.TimerVector);
            printf("  TimerHandlerPresent=%llu TimerHandlerUsesIretq=%llu\n",
                   audit.TimerHandlerPresent, audit.TimerHandlerUsesIretq);
            printf("  IdtVector20Present=%llu GdtSelector10Valid=%llu\n",
                   audit.IdtVector20Present, audit.GdtSelector10Valid);
            printf("  FailureMask=0x%016llX Flags=0x%016llX\n",
                   audit.FailureMask, audit.Flags);

            if (audit.FailureMask == 0)
                printf("[PASS] Audit 0x87F\n");
            else
                printf("[FAIL] Audit 0x87F (FailureMask=0x%llX)\n", audit.FailureMask);
        } else {
            printf("[FAIL] Audit IOCTL failed\n");
        }
    }

    // ---- Runtime 0x880 ----
    PrintHeader("RUNTIME 0x880: Self INT20 Handler Validation");
    {
        // Load payload
        UCHAR buf[4096]; DWORD sz = 0;
        HANDLE f = CreateFileA("payloads/guest_self_int20/build/payload_49e.apxv",
            GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (!f || f == INVALID_HANDLE_VALUE) {
            printf("FAIL: Cannot open payload_49e.apxv (err=%lu)\n", GetLastError());
            printf("  Build payload first: cd payloads/guest_self_int20/tools && powershell -File build_payload.ps1\n");
            CloseHandle(d);
            return 1;
        }
        ReadFile(f, buf, sizeof(buf), &sz, NULL);
        CloseHandle(f);
        printf("[OK] Payload loaded: %lu bytes\n", sz);

        APPEX_49E_SELF_INT20_RESULT r = {};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49E_SELF_INT20_HANDLER_VALIDATION,
            buf, sz, &r, sizeof(r), &ret, NULL);
        printf("DeviceIoControl: ok=%d err=%lu ret=%lu\n", ok, ok ? 0 : GetLastError(), ret);
        if (ok) {
            printf("  Size=%u Version=%u\n", r.Size, r.Version);
            printf("  HeaderValid=%llu SectionTableValid=%llu\n", r.HeaderValid, r.SectionTableValid);
            printf("  TextLoaded=%llu TimerHandlerLoaded=%llu\n", r.TextLoaded, r.TimerHandlerLoaded);
            printf("  TimerHandlerReached=%llu ReturnedAfterInterrupt=%llu SelfInt20Executed=%llu\n",
                   r.TimerHandlerReached, r.ReturnedAfterInterrupt, r.SelfInt20Executed);
            printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n",
                   r.VmlaunchExecuted, r.VmlaunchSucceeded);
            printf("  ExitCount=%llu VmresumeCount=%llu MaxVmresumeLimit=%llu\n",
                   r.ExitCount, r.VmresumeCount, r.MaxVmresumeLimit);
            printf("  Serial='%.16s' (len=%llu)\n", r.SerialBuffer, r.SerialBufferLength);
            printf("  FinalExitReason=0x%llX FinalGuestRip=0x%016llX\n",
                   r.FinalExitReason, r.FinalGuestRip);
            printf("  VmxoffSucceeded=%llu Cr4Original=0x%llX Cr4Restored=0x%llX\n",
                   r.VmxoffSucceeded, r.Cr4Original, r.Cr4Restored);
            printf("  FailureMask=0x%016llX Flags=0x%016llX\n", r.FailureMask, r.Flags);

            // Validate expected results
            printf("\n--- Validation ---\n");
            BOOL pass = TRUE;
            if (r.TimerHandlerReached)
                printf("[OK] TimerHandlerReached=1 (T found in serial)\n");
            else
                { printf("[MISS] TimerHandlerReached=0 (no T in serial)\n"); pass = FALSE; }
            if (r.ReturnedAfterInterrupt)
                printf("[OK] ReturnedAfterInterrupt=1 (R after T)\n");
            else
                { printf("[MISS] ReturnedAfterInterrupt=0 (no R after T)\n"); pass = FALSE; }
            if (r.SelfInt20Executed)
                printf("[OK] SelfInt20Executed=1\n");
            else
                { printf("[MISS] SelfInt20Executed=0\n"); pass = FALSE; }
            if (r.FinalExitReason == 12)
                printf("[OK] FinalExitReason=HLT (12)\n");
            else
                { printf("[WARN] FinalExitReason=0x%llX (expected 12=HLT)\n", r.FinalExitReason); pass = FALSE; }
            if (r.VmxoffSucceeded)
                printf("[OK] VmxoffSucceeded=1\n");
            else
                { printf("[FAIL] VmxoffSucceeded=0\n"); pass = FALSE; }

            if (pass && r.FailureMask == 0)
                printf("\n[PASS] 4.9E Self INT20 Handler Validation SUCCESS\n");
            else
                printf("\n[FAIL] 4.9E Self INT20 Handler Validation FAILED (FailureMask=0x%llX)\n", r.FailureMask);
        } else {
            printf("[FAIL] Runtime IOCTL failed (err=%lu)\n", GetLastError());
        }
    }

    CloseHandle(d);
    return 0;
}
