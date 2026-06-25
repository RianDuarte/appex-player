// test_49j_hlt_tick_loop.cpp - Fase 4.9J HLT Tick Wake Loop
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver() {
    return CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE,
                       0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

int main() {
    printf("\n========================================\n");
    printf(" 4.9J HLT Tick Wake Loop\n");
    printf("========================================\n");

    HANDLE d = OpenDriver();
    if (!d || d == INVALID_HANDLE_VALUE) {
        printf("FAIL: open (err=%lu)\n", GetLastError()); return 1;
    }
    printf("[OK] Driver opened\n");

    printf("\n--- AUDIT 0x889 ---\n");
    { APPEX_49F_AUDIT_RESULT a = {}; DWORD ret = 0;
      BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49J_HLT_TICK_LOOP_AUDIT_NO_RUNTIME,
          NULL, 0, &a, sizeof(a), &ret, NULL);
      printf("ok=%d FailureMask=%llu Flags=0x%llX %s\n", ok, a.FailureMask, a.Flags,
             a.FailureMask == 0 ? "[PASS]" : "[FAIL]"); }

    printf("\n--- RUNTIME 0x88A ---\n");
    { UCHAR buf[4096]; DWORD sz = 0;
      HANDLE f = CreateFileA("payloads/guest_hlt_tick_loop/build/payload_49j.apxv",
          GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
      if (!f || f == INVALID_HANDLE_VALUE) {
          printf("FAIL: payload (err=%lu)\n", GetLastError()); CloseHandle(d); return 1; }
      ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
      printf("[OK] Payload: %lu bytes\n", sz);

      APPEX_49I_TICK_LOOP_RESULT r = {}; DWORD ret = 0;
      BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49J_HLT_TICK_LOOP_RUNTIME,
          buf, sz, &r, sizeof(r), &ret, NULL);
      printf("ok=%d ret=%lu\n", ok, ret);
      if (!ok) { CloseHandle(d); return 1; }

      printf("  Ticks: req=%llu del=%llu\n", r.TimerTicksRequested, r.TimerTicksDelivered);
      printf("  Handler=%llu Returned=%llu LoopExit=%llu\n",
             r.HandlerReachedCount, r.ReturnedAfterAllTicks, r.LoopExitReached);
      printf("  Serial='%.16s' (len=%llu)\n", r.SerialBuffer, r.SerialBufferLength);
      printf("  ExitCount=%llu Vmresume=%llu ExitRsn=0x%llX\n",
             r.ExitCount, r.VmresumeCount, r.FinalExitReason);
      printf("  Vmlaunch=%llu Vmxoff=%llu\n", r.VmlaunchSucceeded, r.VmxoffSucceeded);
      printf("  FailureMask=0x%016llX Flags=0x%016llX\n", r.FailureMask, r.Flags);

      printf("\n--- Result ---\n");
      if (r.TimerTicksDelivered == 3 && r.HandlerReachedCount >= 3 &&
          r.LoopExitReached && r.FinalExitReason == 12)
          printf("[PASS] 4.9J: HLT wake loop, serial A-T-T-T-L-R\n");
      else
          printf("[FAIL] ticks=%llu handler=%llu loop=%llu\n",
                 r.TimerTicksDelivered, r.HandlerReachedCount, r.LoopExitReached);
    }

    CloseHandle(d);
    return 0;
}
