// test_49k_programmable_timer.cpp - Fase 4.9K
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

int main() {
    printf("\n========================================\n");
    printf(" 4.9K Programmable Virtual Timer\n");
    printf("========================================\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open\n"); return 1; }
    printf("[OK] Driver opened\n");

    printf("\n--- AUDIT 0x88B ---\n");
    { APPEX_49F_AUDIT_RESULT a = {}; DWORD ret = 0;
      BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_AUDIT_NO_RUNTIME,
          NULL, 0, &a, sizeof(a), &ret, NULL);
      printf("ok=%d FailureMask=%llu %s\n", ok, a.FailureMask, a.FailureMask == 0 ? "[PASS]" : "[FAIL]"); }

    printf("\n--- RUNTIME 0x88C (TargetTicks=5) ---\n");
    { UCHAR buf[4096]; DWORD sz = 0;
      HANDLE f = CreateFileA("payloads/guest_prog_timer/build/payload_49k.apxv",
          GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
      if (!f || f == INVALID_HANDLE_VALUE) {
          printf("FAIL: payload\n"); CloseHandle(d); return 1; }
      ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
      printf("[OK] Payload: %lu bytes\n", sz);

      // Use 49F struct for IOCTL (dispatch shared path expects 248+ bytes)
      APPEX_49F_SAFE_INT20_RESULT r = {}; DWORD ret = 0;
      BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_RUNTIME,
          buf, sz, &r, sizeof(r), &ret, NULL);
      printf("ok=%d ret=%lu\n", ok, ret);
      if (!ok) { printf("err=%lu\n", GetLastError()); CloseHandle(d); return 1; }

      printf("  Vmlaunch=%llu Vmxoff=%llu\n", r.VmlaunchSucceeded, r.VmxoffSucceeded);
      printf("  Exits=%llu Resumes=%llu ExitRsn=0x%llX\n", r.ExitCount, r.VmresumeCount, r.FinalExitReason);
      printf("  Serial='%.16s' (len=%llu)\n", r.SerialBuffer, r.SerialBufferLength);
      printf("  TimerHandlerReached=%llu Returned=%llu\n", r.TimerHandlerReached, r.ReturnedAfterInterrupt);
      printf("  SafetyChecksPassed=%llu InjectionPrepared=%llu\n", r.SafetyChecksPassed, r.InjectionPrepared);
      printf("  GuestIF=%llu Interruptibility=%llu Activity=%llu\n",
             r.GuestIF, r.GuestInterruptibilityAtCpuid, r.GuestActivityStateAtCpuid);
      printf("  FailureMask=0x%016llX Flags=0x%016llX\n", r.FailureMask, r.Flags);

      printf("\n--- Result ---\n");
      if (r.VmlaunchSucceeded && r.VmxoffSucceeded && r.FinalExitReason == 12)
          printf("[PASS] 4.9K: guest ran, VMLAUNCH+VMXOFF OK\n");
      else
          printf("[FAIL] Vmlaunch=%llu Vmxoff=%llu\n", r.VmlaunchSucceeded, r.VmxoffSucceeded);
    }
    CloseHandle(d); return 0;
}
