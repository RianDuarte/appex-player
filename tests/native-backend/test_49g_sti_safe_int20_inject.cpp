// test_49g_sti_safe_int20_inject.cpp
// Fase 4.9G: STI-Enabled Safe VM Entry INT20 Injection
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

int main() {
    printf("\n========================================\n");
    printf(" 4.9G STI Safe VM Entry INT20 Injection\n");
    printf("========================================\n");

    HANDLE d = OpenDriver();
    if (!d || d == INVALID_HANDLE_VALUE) {
        printf("FAIL: Cannot open \\\\.\\AppexHyper (err=%lu)\n", GetLastError());
        return 1;
    }
    printf("[OK] Driver opened\n");

    // ---- Audit 0x883 ----
    printf("\n--- AUDIT 0x883 ---\n");
    {
        APPEX_49F_AUDIT_RESULT audit = {};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49G_STI_INT20_AUDIT_NO_RUNTIME,
            NULL, 0, &audit, sizeof(audit), &ret, NULL);
        printf("ok=%d ret=%lu FailureMask=0x%llX Flags=0x%llX\n",
               ok, ret, audit.FailureMask, audit.Flags);
        if (audit.FailureMask == 0) printf("[PASS] Audit 0x883\n");
        else printf("[FAIL]\n");
    }

    // ---- Runtime 0x884 ----
    printf("\n--- RUNTIME 0x884 ---\n");
    {
        UCHAR buf[4096]; DWORD sz = 0;
        HANDLE f = CreateFileA("payloads/guest_sti_int20/build/payload_49g.apxv",
            GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (!f || f == INVALID_HANDLE_VALUE) {
            printf("FAIL: payload_49g.apxv not found (err=%lu)\n", GetLastError());
            CloseHandle(d); return 1;
        }
        ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
        printf("[OK] Payload: %lu bytes\n", sz);

        APPEX_49F_SAFE_INT20_RESULT r = {};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49G_STI_SAFE_INT20_INJECT,
            buf, sz, &r, sizeof(r), &ret, NULL);
        printf("ok=%d err=%lu ret=%lu\n", ok, ok ? 0 : GetLastError(), ret);
        if (!ok) { CloseHandle(d); return 1; }

        printf("  GuestRflagsAtCpuid      = 0x%016llX\n", r.GuestRflagsAtCpuid);
        printf("  GuestIF                 = %llu\n", r.GuestIF);
        printf("  GuestInterruptibility   = %llu\n", r.GuestInterruptibilityAtCpuid);
        printf("  GuestActivityState      = %llu\n", r.GuestActivityStateAtCpuid);
        printf("  InjectSkipReason        = %llu\n", r.InjectSkipReason);
        printf("  SafetyChecksPassed      = %llu\n", r.SafetyChecksPassed);
        printf("  InjectionPrepared       = %llu\n", r.InjectionPrepared);
        printf("  VmEntryIntrInfo         = 0x%016llX\n", r.VmEntryIntrInfo);
        printf("  TimerHandlerReached     = %llu\n", r.TimerHandlerReached);
        printf("  ReturnedAfterInterrupt  = %llu\n", r.ReturnedAfterInterrupt);
        printf("  Serial                  = '%.16s' (len=%llu)\n", r.SerialBuffer, r.SerialBufferLength);
        printf("  FinalExitReason         = 0x%llX\n", r.FinalExitReason);
        printf("  VmlaunchSucceeded       = %llu\n", r.VmlaunchSucceeded);
        printf("  VmxoffSucceeded         = %llu\n", r.VmxoffSucceeded);
        printf("  FailureMask             = 0x%016llX\n", r.FailureMask);
        printf("  Flags                   = 0x%016llX\n", r.Flags);

        printf("\n--- Result ---\n");
        if (r.SafetyChecksPassed && r.ReturnedAfterInterrupt && r.FinalExitReason == 12)
            printf("[PASS] 4.9G: STI enabled, injection succeeded, ATR confirmed\n");
        else if (!r.SafetyChecksPassed)
            printf("[INFO] Injection blocked (skip_reason=%llu) - controlled safe fail\n", r.InjectSkipReason);
        else
            printf("[FAIL] FailureMask=0x%llX\n", r.FailureMask);
    }

    CloseHandle(d);
    return 0;
}
