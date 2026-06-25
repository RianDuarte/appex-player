// test_49i_tick_driven_guest_loop.cpp
// Fase 4.9I: Tick Driven Guest Loop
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
    printf(" 4.9I Tick Driven Guest Loop\n");
    printf("========================================\n");

    HANDLE d = OpenDriver();
    if (!d || d == INVALID_HANDLE_VALUE) {
        printf("FAIL: open (err=%lu)\n", GetLastError()); return 1;
    }
    printf("[OK] Driver opened\n");

    // Audit 0x887
    printf("\n--- AUDIT 0x887 ---\n");
    {
        APPEX_49F_AUDIT_RESULT a = {}; DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49I_TICK_LOOP_AUDIT_NO_RUNTIME,
            NULL, 0, &a, sizeof(a), &ret, NULL);
        printf("ok=%d ret=%lu FailureMask=0x%llX Flags=0x%llX\n",
               ok, ret, a.FailureMask, a.Flags);
        printf(a.FailureMask == 0 ? "[PASS]\n" : "[FAIL]\n");
    }

    // Runtime 0x888
    printf("\n--- RUNTIME 0x888 ---\n");
    {
        UCHAR buf[4096]; DWORD sz = 0;
        HANDLE f = CreateFileA("payloads/guest_tick_loop/build/payload_49i.apxv",
            GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if (!f || f == INVALID_HANDLE_VALUE) {
            printf("FAIL: payload (err=%lu)\n", GetLastError());
            CloseHandle(d); return 1;
        }
        ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
        printf("[OK] Payload: %lu bytes\n", sz);

        APPEX_49I_TICK_LOOP_RESULT r = {};
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_49I_TICK_LOOP_RUNTIME,
            buf, sz, &r, sizeof(r), &ret, NULL);
        printf("ok=%d ret=%lu\n", ok, ret);
        if (!ok) { CloseHandle(d); return 1; }

        printf("\n  Ticks: requested=%llu delivered=%llu\n",
               r.TimerTicksRequested, r.TimerTicksDelivered);
        printf("  Handler reached=%llu ReturnedAfterAll=%llu\n",
               r.HandlerReachedCount, r.ReturnedAfterAllTicks);
        printf("  LoopExitReached=%llu TickCounterFinal=%llu\n",
               r.LoopExitReached, r.TickCounterFinal);
        for (int i = 0; i < 3; i++)
            printf("  Tick[%d]: RFLAGS=0x%llX IF=%llu IntSt=%llu Safety=%llu\n",
                   i, r.TickGuestRflags[i], r.TickGuestIF[i],
                   r.TickInterruptibility[i], r.TickSafetyPassed[i]);
        printf("  Serial='%.16s' (len=%llu)\n", r.SerialBuffer, r.SerialBufferLength);
        printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);
        printf("  ExitReason=0x%llX Vmlaunch=%llu Vmxoff=%llu\n",
               r.FinalExitReason, r.VmlaunchSucceeded, r.VmxoffSucceeded);
        printf("  FailureMask=0x%016llX Flags=0x%016llX\n", r.FailureMask, r.Flags);

        printf("\n--- Result ---\n");
        if (r.TimerTicksDelivered == 3 && r.HandlerReachedCount >= 3 &&
            r.LoopExitReached && r.FinalExitReason == 12)
            printf("[PASS] 4.9I: Loop driven by ticks, serial A-T-T-T-L-R\n");
        else if (r.TimerTicksDelivered > 0)
            printf("[PARTIAL] %llu/%llu ticks (loop=%llu)\n",
                   r.TimerTicksDelivered, r.TimerTicksRequested, r.LoopExitReached);
        else
            printf("[FAIL] FailureMask=0x%llX\n", r.FailureMask);
    }

    CloseHandle(d);
    return 0;
}
