// test_50b_safe_runtime.cpp - 5.0B-SAFE-RUNTIME1
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static void dumpHex(const UCHAR* buf, UINT32 len) {
    for (UINT32 i = 0; i < len && i < 20; i++) printf("%02X ", buf[i]);
}

int main() {
    printf("\n=== 5.0B-SAFE-RUNTIME1: Controlled EOI Runtime With Canary Guard ===\n");
    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    // Step 1: Load kernel payload
    UCHAR buf[4096]; DWORD sz = 0;
    HANDLE f = CreateFileA("C:\\Users\\Rian\\Desktop\\appex player\\kernel\\firstboot\\build\\firstboot_kernel.apxv",
                           GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!f || f == INVALID_HANDLE_VALUE) { printf("FAIL: open kernel payload err=%d\n", GetLastError()); CloseHandle(d); return 1; }
    ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);

    // Step 2: Safe Runtime 0x8B2
    printf("\n--- SAFE RUNTIME 0x8B2 ---\n");
    {
        APPEX_50B_SAFE_RUNTIME_RESULT r = {0};
        DWORD ret = 0;
        printf("InputSize=%u OutputSize=%u\n", sz, (UINT32)sizeof(r));
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_50B_SAFE_RUNTIME, buf, sz, &r, sizeof(r), &ret, NULL);
        printf("ok=%d err=%d ret=%u\n", ok, GetLastError(), ret);

        printf("\n=== SAFE RUNTIME RESULT ===\n");
        printf("StructMagic=0x%016llX\n", r.StructMagic);
        printf("StructSize=%llu\n", r.StructSize);
        printf("RuntimeKind=%llu SafeRuntime=%llu SafeAbort=%llu\n", r.RuntimeKind, r.SafeRuntime, r.SafeAbort);
        printf("RuntimeBlocked=%llu UnsafeRuntimeEnabled=%llu\n", r.RuntimeBlocked, r.UnsafeRuntimeEnabled);
        printf("ExitTraceMax=%llu ExitTraceUsed=%llu\n", r.ExitTraceMax, r.ExitTraceUsed);
        printf("ExitTraceOverflowCount=%llu ExitTraceTruncated=%llu\n", r.ExitTraceOverflowCount, r.ExitTraceTruncated);
        printf("CanaryPreOkBefore=%llu CanaryPostOkBefore=%llu\n", r.CanaryPreOkBefore, r.CanaryPostOkBefore);
        printf("CanaryPreOkAfter=%llu CanaryPostOkAfter=%llu\n", r.CanaryPreOkAfter, r.CanaryPostOkAfter);

        printf("\nHeaderValid=%llu SectionTableValid=%llu\n", r.HeaderValid, r.SectionTableValid);
        printf("TextLoaded=%llu TimerHandlerLoaded=%llu\n", r.TextLoaded, r.TimerHandlerLoaded);
        printf("VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
        printf("ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);
        printf("SerialBufferLength=%llu Serial=", r.SerialBufferLength);
        for (UINT32 i = 0; i < r.SerialBufferLength && i < 16; i++) {
            UCHAR c = r.SerialBuffer[i];
            printf("%c", c >= 32 && c < 127 ? c : '?');
        }
        printf("\n");

        printf("\n--- 50B FIELDS ---\n");
        printf("KernelLoaded=%llu\n", r.KernelLoaded);
        printf("KernelEntryReached=%llu\n", r.KernelEntryReached);
        printf("KernelDoneReached=%llu\n", r.KernelDoneReached);
        printf("FirstCom1OutputByte=0x%02X '%c'\n", (UINT32)r.FirstCom1OutputByte, r.FirstCom1OutputByte >= 32 ? (char)r.FirstCom1OutputByte : '?');
        printf("GuestRipInitial=0x%04llX\n", r.GuestRipInitial);
        printf("LapicMmioMappedInGuestPt=%llu\n", r.LapicMmioMappedInGuestPt);
        printf("GuestUsedLapicEoi=%llu LapicEoiWriteCount=%llu\n", r.GuestUsedLapicEoi, r.LapicEoiWriteCount);
        printf("LastLapicEoiRip=0x%04llX LastLapicEoiValue=0x%08llX\n", r.LastLapicEoiRip, r.LastLapicEoiValue);
        printf("CountSet=%llu CountDec=%llu\n", r.CountSet, r.CountDec);
        printf("LapicTimerGeneratedCount=%llu VirtualIrqInjectedCount=%llu\n", r.LapicTimerGeneratedCount, r.VirtualIrqInjectedCount);
        printf("TickCounterFinal=%llu HitM=%llu\n", r.TickCounterFinal, r.HitM);
        printf("ExceptionExitCount=%llu LastExceptionVector=%llu\n", r.ExceptionExitCount, r.LastExceptionVector);
        printf("LastExceptionRip=0x%04llX LastExceptionErrorCode=0x%08llX\n", r.LastExceptionRip, r.LastExceptionErrorCode);

        printf("CleanSerialLength=%llu\n", r.CleanSerialLength);
        printf("CleanSerial='");
        for (UINT32 i = 0; i < r.CleanSerialLength && i < 127; i++) {
            UCHAR c = r.CleanSerial[i];
            printf("%c", c >= 32 && c < 127 ? c : '?');
        }
        printf("'\n");
        printf("CleanSerialHex='%s'\n", r.CleanSerialHex);
        printf("Raw clean serial bytes: "); dumpHex(r.CleanSerial, (UINT32)r.CleanSerialLength); printf("\n");

        printf("FinalExitReason=0x%04llX FinalExitBasicReason=0x%04llX\n", r.FinalExitReason, r.FinalExitBasicReason);
        printf("VmlaunchSucceededFinal=%llu VmxoffSucceededFinal=%llu\n", r.VmlaunchSucceededFinal, r.VmxoffSucceededFinal);
        printf("FailureMask=0x%016llX Flags=0x%016llX\n", r.FailureMask, r.Flags);

        // 5.0D-CRASH4: VMCS Build diagnostics
        printf("\n--- VMCS Build Diagnostics ---\n");
        printf("VmcsBuildCalled=%llu VmcsBuildReturned=%llu VmcsBuildStatus=0x%08llX\n",
            r.VmcsBuildCalled, r.VmcsBuildReturned, r.VmcsBuildStatus);
        printf("VmcsBuildFailureMask=0x%016llX\n", r.VmcsBuildFailureMask);
        printf("VmcsBuildStep=%llu VmcsBuildSubstep=%llu VmcsBuildLine=%llu\n",
            r.VmcsBuildStep, r.VmcsBuildSubstep, r.VmcsBuildLine);
        printf("VmcsBuildVmwriteField=0x%04llX VmcsBuildInstrError=0x%llX\n",
            r.VmcsBuildVmwriteField, r.VmcsBuildInstrError);
        printf("VmcsBuildUnexpectedFailure=%llu\n", r.VmcsBuildUnexpectedFailure);

        // Validation
        printf("\n=== VALIDATION ===\n");
        int pass = 1;
        if (r.StructMagic != APPEX_50B_SAFE_RUNTIME_MAGIC) { printf("FAIL: StructMagic mismatch\n"); pass = 0; }
        if (r.SafeRuntime != 1) { printf("FAIL: SafeRuntime != 1\n"); pass = 0; }
        if (r.SafeAbort != 0) { printf("FAIL: SafeAbort != 0 (%llu)\n", r.SafeAbort); pass = 0; }
        if (r.ExitTraceMax != 32) { printf("FAIL: ExitTraceMax != 32\n"); pass = 0; }
        if (r.ExitTraceUsed >= 32) { printf("FAIL: ExitTraceUsed >= 32\n"); pass = 0; }
        if (r.ExitTraceOverflowCount != 0) { printf("FAIL: ExitTraceOverflowCount != 0\n"); pass = 0; }
        if (r.ExitTraceTruncated != 0) { printf("FAIL: ExitTraceTruncated != 0\n"); pass = 0; }
        if (!r.CanaryPreOkBefore) { printf("FAIL: CanaryPreOkBefore=0\n"); pass = 0; }
        if (!r.CanaryPostOkBefore) { printf("FAIL: CanaryPostOkBefore=0\n"); pass = 0; }
        if (!r.CanaryPreOkAfter) { printf("FAIL: CanaryPreOkAfter=0\n"); pass = 0; }
        if (!r.CanaryPostOkAfter) { printf("FAIL: CanaryPostOkAfter=0\n"); pass = 0; }
        if (!r.KernelLoaded) { printf("FAIL: KernelLoaded=0\n"); pass = 0; }
        if (!r.KernelEntryReached) { printf("FAIL: KernelEntryReached=0\n"); pass = 0; }
        if (!r.KernelDoneReached) { printf("FAIL: KernelDoneReached=0\n"); pass = 0; }
        if (r.FirstCom1OutputByte != 'K') { printf("FAIL: FirstCom1OutputByte!=K\n"); pass = 0; }
        char expectedSerial[] = "KTTTTTDR";
        if (r.CleanSerialLength != 8) { printf("FAIL: CleanSerialLength=%llu\n", r.CleanSerialLength); pass = 0; }
        else {
            int serialOk = 1;
            for (UINT32 i = 0; i < 8; i++) if ((char)r.CleanSerial[i] != expectedSerial[i]) serialOk = 0;
            if (!serialOk) { printf("FAIL: CleanSerial mismatch\n"); pass = 0; }
            else printf("CleanSerial='%s' OK\n", expectedSerial);
        }
        if (!r.LapicMmioMappedInGuestPt) { printf("FAIL: LapicMmioMappedInGuestPt=0\n"); pass = 0; }
        if (!r.GuestUsedLapicEoi) { printf("FAIL: GuestUsedLapicEoi=0\n"); pass = 0; }
        if (r.LapicEoiWriteCount != 5) { printf("FAIL: LapicEoiWriteCount!=5\n"); pass = 0; }
        if (r.ExceptionExitCount != 0) { printf("FAIL: ExceptionExitCount!=0\n"); pass = 0; }
        if (r.LastExceptionVector != 0) { printf("FAIL: LastExceptionVector!=0\n"); pass = 0; }
        if (r.CountSet != 1) { printf("FAIL: CountSet!=1\n"); pass = 0; }
        if (r.CountDec != 5) { printf("FAIL: CountDec!=5\n"); pass = 0; }
        if (r.LapicTimerGeneratedCount != 5) { printf("FAIL: LapicTimerGeneratedCount!=5\n"); pass = 0; }
        if (r.VirtualIrqInjectedCount != 5) { printf("FAIL: VirtualIrqInjectedCount!=5\n"); pass = 0; }
        if (r.TickCounterFinal != 5) { printf("FAIL: TickCounterFinal!=5\n"); pass = 0; }
        if (r.HitM != 5) { printf("FAIL: HitM!=5\n"); pass = 0; }
        if (r.FinalExitBasicReason != 0x0C && r.FinalExitBasicReason != 12) {
            printf("FAIL: FinalExitBasicReason != 0x0C (0x%04llX)\n", r.FinalExitBasicReason); pass = 0;
        }
        if (!r.VmlaunchSucceededFinal) { printf("FAIL: VmlaunchSucceededFinal=0\n"); pass = 0; }
        if (!r.VmxoffSucceededFinal) { printf("FAIL: VmxoffSucceededFinal=0\n"); pass = 0; }

        if (pass) printf("\n>>> 5.0B-SAFE-RUNTIME1 PASS <<<\n");
        else printf("\n>>> 5.0B-SAFE-RUNTIME1 FAIL <<<\n");
    }

    CloseHandle(d);
    printf("\nAPPEXHyper STOPPED\n");
    return 0;
}
