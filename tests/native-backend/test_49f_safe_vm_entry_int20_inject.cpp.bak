// test_49f_safe_vm_entry_int20_inject.cpp
// Fase 4.9F: Safe VM Entry INT20 Injection With Proven Handler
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
    PrintHeader("4.9F Safe VM Entry INT20 Injection");

    HANDLE d = OpenDriver();
    if (!d || d == INVALID_HANDLE_VALUE) {
        printf("FAIL: Cannot open \\\\.\\AppexHyper (err=%lu)\n", GetLastError());
        return 1;
    }
    printf("[OK] Driver opened\n");

    // ---- Audit 0x881 ----
    PrintHeader("AUDIT 0x881: No-Runtime Validation");
    {
        APPEX_49F_AUDIT_RESULT audit = {};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_AUDIT_NO_RUNTIME,
            NULL, 0, &audit, sizeof(audit), &ret, NULL);
        printf("DeviceIoControl: ok=%d err=%lu ret=%lu\n", ok, ok ? 0 : GetLastError(), ret);
        if (ok) {
            printf("  Size=%u Version=%u\n", audit.Size, audit.Version);
            printf("  Gates0x87D875873Blocked=%llu SelfInt20PassRecorded=%llu\n",
                   audit.Gates0x87D875873Blocked, audit.SelfInt20PassRecorded);
            printf("  StableAbi=%llu NoStructExpansion=%llu\n",
                   audit.StableResultAbi, audit.NoPublicStructExpansion);
            printf("  Payload49F=%llu HandlerSameAs49E=%llu\n",
                   audit.Payload49FAvailable, audit.TimerHandlerSameAs49E);
            printf("  NoRflagsForce=%llu SingleInjection=%llu\n",
                   audit.NoGuestRflagsForce, audit.SingleInjectionOnly);
            printf("  SafetyChecks=%llu NoErrorCode=%llu HeapDiag=%llu\n",
                   audit.SafetyChecksBeforeInjection, audit.NoErrorCodeForTimer, audit.DiagnosticsUseHeap);
            printf("  FailureMask=0x%016llX Flags=0x%016llX\n", audit.FailureMask, audit.Flags);
            if (audit.FailureMask == 0) printf("[PASS] Audit 0x881\n");
            else printf("[FAIL] Audit 0x881 (FailureMask=0x%llX)\n", audit.FailureMask);
        } else { printf("[FAIL] Audit IOCTL failed\n"); }
    }

    // ---- Runtime 0x882 ----
    PrintHeader("RUNTIME 0x882: Safe VM Entry INT20 Injection");
    {
        UCHAR buf[4096]; DWORD sz = 0;
        HANDLE f = CreateFileA("payloads/guest_safe_int20/build/payload_49f.apxv",
            GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (!f || f == INVALID_HANDLE_VALUE) {
            printf("FAIL: Cannot open payload_49f.apxv (err=%lu)\n", GetLastError());
            printf("  Build: cd payloads/guest_safe_int20/tools && powershell -File build_payload.ps1\n");
            CloseHandle(d); return 1;
        }
        ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
        printf("[OK] Payload loaded: %lu bytes\n", sz);

        APPEX_49F_SAFE_INT20_RESULT r = {};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_INJECT,
            buf, sz, &r, sizeof(r), &ret, NULL);
        printf("DeviceIoControl: ok=%d err=%lu ret=%lu\n", ok, ok ? 0 : GetLastError(), ret);
        if (ok) {
            printf("\n--- Guest State at CPUID Exit ---\n");
            printf("  GuestRflagsAtCpuid = 0x%016llX\n", r.GuestRflagsAtCpuid);
            printf("  GuestIF            = %llu\n", r.GuestIF);
            printf("  GuestInterruptibility = %llu\n", r.GuestInterruptibilityAtCpuid);
            printf("  GuestActivityState    = %llu\n", r.GuestActivityStateAtCpuid);
            printf("  InjectSkipReason      = %llu (0=none,1=IF=0,2=blocked,3=not_active)\n", r.InjectSkipReason);

            printf("\n--- Injection Status ---\n");
            printf("  SafetyChecksPassed = %llu\n", r.SafetyChecksPassed);
            printf("  InjectionPrepared  = %llu\n", r.InjectionPrepared);
            printf("  VmEntryIntrInfo    = 0x%016llX\n", r.VmEntryIntrInfo);
            printf("  VmInstructionError = %llu\n", r.VmInstructionError);

            printf("\n--- Guest Execution ---\n");
            printf("  HeaderValid=%llu SectionTableValid=%llu\n", r.HeaderValid, r.SectionTableValid);
            printf("  TextLoaded=%llu TimerHandlerLoaded=%llu\n", r.TextLoaded, r.TimerHandlerLoaded);
            printf("  TimerHandlerReached=%llu ReturnedAfterInterrupt=%llu\n",
                   r.TimerHandlerReached, r.ReturnedAfterInterrupt);
            printf("  Serial='%.16s' (len=%llu)\n", r.SerialBuffer, r.SerialBufferLength);
            printf("  FinalExitReason=0x%llX FinalGuestRip=0x%016llX\n", r.FinalExitReason, r.FinalGuestRip);
            printf("  VmlaunchSucceeded=%llu VmxoffSucceeded=%llu\n", r.VmlaunchSucceeded, r.VmxoffSucceeded);
            printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);
            printf("  FailureMask=0x%016llX Flags=0x%016llX\n", r.FailureMask, r.Flags);

            printf("\n--- Validation ---\n");
            BOOL pass = TRUE;
            if (r.SafetyChecksPassed)
                printf("[OK] SafetyChecksPassed=1\n");
            else {
                printf("[INFO] SafetyChecksPassed=0 (reason=%llu)\n", r.InjectSkipReason);
                if (r.GuestIF == 0)
                    printf("       IF=0 - guest has interrupts masked. Next phase: add STI before CPUID.\n");
                if (r.GuestInterruptibilityAtCpuid != 0)
                    printf("       InterruptibilityBlocked - guest blocking state active.\n");
            }
            if (r.TimerHandlerReached)
                printf("[OK] TimerHandlerReached=1\n");
            else {
                if (r.SafetyChecksPassed)
                    printf("[MISS] TimerHandlerReached=0\n");
                else
                    printf("[SKIP] Timer not injected (safety check failed)\n");
                pass = FALSE;
            }
            if (r.ReturnedAfterInterrupt)
                printf("[OK] ReturnedAfterInterrupt=1\n");
            else {
                if (r.SafetyChecksPassed)
                    printf("[MISS] ReturnedAfterInterrupt=0\n");
                pass = FALSE;
            }
            if (r.FinalExitReason == 12)
                printf("[OK] FinalExitReason=HLT (12)\n");
            else
                { printf("[WARN] FinalExitReason=0x%llX\n", r.FinalExitReason); pass = FALSE; }
            if (r.VmxoffSucceeded)
                printf("[OK] VmxoffSucceeded=1\n");
            else
                { printf("[FAIL] VmxoffSucceeded=0\n"); pass = FALSE; }

            if (pass && r.SafetyChecksPassed && r.ReturnedAfterInterrupt)
                printf("\n[PASS] 4.9F Safe VM Entry INT20 Injection SUCCESS\n");
            else if (!r.SafetyChecksPassed)
                printf("\n[INFO] 4.9F Injection BLOCKED by safety checks (controlled fail, no crash)\n");
            else
                printf("\n[FAIL] 4.9F (FailureMask=0x%llX)\n", r.FailureMask);
        } else {
            printf("[FAIL] Runtime IOCTL failed (err=%lu)\n", GetLastError());
        }
    }

    CloseHandle(d);
    return 0;
}
