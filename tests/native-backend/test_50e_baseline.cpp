// test_50e_baseline.cpp - 5.0E-BASELINE1: Stable baseline validation
// Runs: 5.0D audit -> 5.0D runtime -> 5.0C audit -> 5.0B runtime
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#include "../../driver/appexhyper/inc/appexhyper.h"

static int g_pass = 1;

static void check(const char* label, int cond, const char* fmt = "", ...) {
    if (!cond) {
        printf("  FAIL: %s\n", label);
        g_pass = 0;
    }
}

int main() {
    printf("=== 5.0E-BASELINE1: Stable Baseline Validation ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    // ===== 1. 5.0D AUDIT =====
    printf("[1/4] 5.0D --audit\n");
    APPEX_50D_ACPI_CONSUME_RESULT r50dA;  // audit result (separate from runtime result)
    memset(&r50dA, 0xFF, sizeof(r50dA));
    DWORD ret = 0;
    UCHAR dummy[sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)] = {0};
    ((PAPPEX_GUEST_PAYLOAD_HEADER_V3)dummy)->Magic = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_50D_ACPI_CONSUME_RUNTIME,
                              dummy, sizeof(dummy), &r50dA, sizeof(r50dA), &ret, NULL);
    if (!ok && GetLastError() != 0) { printf("  FAIL: IOCTL err=%d\n", GetLastError()); g_pass = 0; }
    check("StructMagic", r50dA.StructMagic == APPEX_50D_ACPI_CONSUME_MAGIC);
    check("StructSize", r50dA.StructSize == sizeof(r50dA));
    check("Version", r50dA.Version == APPEX_50D_ACPI_CONSUME_VERSION);
    check("VmlaunchSucceeded==0", r50dA.VmlaunchSucceeded == 0);
    check("RuntimeExecuted==0", r50dA.RuntimeExecuted == 0);
    check("RuntimeBlocked==1", r50dA.RuntimeBlocked == 1);
    check("AcpiEptMapped", r50dA.AcpiEptMapped);
    check("AcpiBackingPopulated", r50dA.AcpiBackingPopulated);
    check("RsdpSignatureOk", r50dA.RsdpSignatureOk);
    check("RsdtSignatureOk", r50dA.RsdtSignatureOk);
    check("MadtSignatureOk", r50dA.MadtSignatureOk);
    check("Kernel50dPayloadBuilt", r50dA.Kernel50dPayloadBuilt);
    check("StableBaseline==1", r50dA.StableBaseline == 1);
    check("StableBaselinePhase", r50dA.StableBaselinePhase == APPEX_CURRENT_STABLE_PHASE);
    check("BaselineRollbackAvailable", r50dA.BaselineRollbackAvailable == 1);
    check("CanaryPreOkBefore", r50dA.CanaryPreOkBefore);
    check("CanaryPostOkBefore", r50dA.CanaryPostOkBefore);
    int auditPass = (r50dA.StructMagic == APPEX_50D_ACPI_CONSUME_MAGIC &&
                     r50dA.VmlaunchSucceeded == 0 && r50dA.AcpiEptMapped);
    printf("  5.0D audit: %s\n", auditPass ? "PASS" : "FAIL");

    // ===== 2. 5.0D RUNTIME =====
    printf("\n[2/4] 5.0D runtime\n");
    UCHAR buf[4096]; DWORD sz = 0;
    HANDLE f = CreateFileA("C:\\Users\\Rian\\Desktop\\appex player\\kernel\\firstboot\\build\\firstboot_kernel_50d.apxv",
                           GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!f || f == INVALID_HANDLE_VALUE) { printf("  FAIL: open 5.0D payload err=%d\n", GetLastError()); g_pass = 0; CloseHandle(d); return 1; }
    ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
    printf("  Payload: %u bytes\n", sz);

    APPEX_50D_ACPI_CONSUME_RESULT r50dR;  // runtime result (separate from audit result)
    memset(&r50dR, 0, sizeof(r50dR));
    ret = 0;
    ok = DeviceIoControl(d, IOCTL_APPEX_50D_ACPI_CONSUME_RUNTIME, buf, sz, &r50dR, sizeof(r50dR), &ret, NULL);
    if (!ok && GetLastError() != 0) { printf("  FAIL: IOCTL err=%d\n", GetLastError()); g_pass = 0; }

    // Kernel
    check("KernelLoaded", r50dR.KernelLoaded);
    check("KernelEntryReached", r50dR.KernelEntryReached);
    check("KernelDoneReached", r50dR.KernelDoneReached);
    check("FirstCom1OutputByte=='K'", r50dR.FirstCom1OutputByte == 'K');

    // Runtime tracking
    check("SafeRuntime", r50dR.SafeRuntime);
    check("SafeAbort==0", r50dR.SafeAbort == 0);
    check("FailureMask==0", r50dR.FailureMask == 0);
    check("RuntimeExecuted==1", r50dR.RuntimeExecuted == 1);
    check("RuntimeBlocked==0", r50dR.RuntimeBlocked == 0);

    // CleanSerial
    const char expectedSerial[] = "KACPITTTTTDR";
    int serialMatch = (r50dR.CleanSerialLength == strlen(expectedSerial));
    if (serialMatch) {
        for (UINT32 _i = 0; _i < strlen(expectedSerial); _i++)
            if ((char)r50dR.CleanSerial[_i] != expectedSerial[_i]) { serialMatch = 0; break; }
    }
    check("CleanSerialMatch", serialMatch);
    check("CleanSerialMatchesExpected==1", r50dR.CleanSerialMatchesExpected == 1);
    if (serialMatch) printf("  CleanSerial='%s' OK\n", expectedSerial);

    // Error marker check
    for (UINT32 _si = 0; _si < r50dR.CleanSerialLength; _si++) {
        UCHAR _c = r50dR.CleanSerial[_si];
        if (_c == 'a' || _c == 'c' || _c == 'p' || _c == 'i' ||
            _c == 'f' || _c == 'g' || _c == 'd') {
            printf("  FAIL: error marker '%c' in serial\n", (char)_c); g_pass = 0;
        }
    }

    // ACPI
    check("RsdpFound", r50dR.RsdpFound);
    check("RsdpSignatureOk", r50dR.RsdpSignatureOk);
    check("RsdpChecksumOk", r50dR.RsdpChecksumOk);
    check("RsdtFound", r50dR.RsdtFound);
    check("RsdtSignatureOk", r50dR.RsdtSignatureOk);
    check("RsdtChecksumOk", r50dR.RsdtChecksumOk);
    check("RsdtFirstEntry==0xF0200", r50dR.RsdtFirstEntry == 0xF0200);
    check("MadtFound", r50dR.MadtFound);
    check("MadtSignatureOk", r50dR.MadtSignatureOk);
    check("MadtChecksumOk", r50dR.MadtChecksumOk);
    check("MadtLapicBase==0xFEE00000", r50dR.MadtLapicBase == 0xFEE00000);
    check("MadtLapicBaseOk", r50dR.MadtLapicBaseOk);
    check("MadtCpuLapicFound", r50dR.MadtCpuLapicFound);
    check("MadtCpuLapicEnabled", r50dR.MadtCpuLapicEnabled);
    check("MadtIoapicFound", r50dR.MadtIoapicFound);
    check("MadtIoapicBase==0xFEC00000", r50dR.MadtIoapicBase == 0xFEC00000);
    check("MadtIoapicBaseOk", r50dR.MadtIoapicBaseOk);

    // Timer
    check("LapicMmioMappedInGuestPt", r50dR.LapicMmioMappedInGuestPt);
    check("GuestUsedLapicEoi", r50dR.GuestUsedLapicEoi);
    check("LapicEoiWriteCount==5", r50dR.LapicEoiWriteCount == 5);
    check("CountDec==5", r50dR.CountDec == 5);
    check("HitM==5", r50dR.HitM == 5);

    // Exceptions
    check("ExceptionExitCount==0", r50dR.ExceptionExitCount == 0);
    check("PfHandlerHit==0", r50dR.PfHandlerHit == 0);
    check("GpHandlerHit==0", r50dR.GpHandlerHit == 0);
    check("DfHandlerHit==0", r50dR.DfHandlerHit == 0);

    // VMX
    check("VmlaunchSucceeded", r50dR.VmlaunchSucceeded);
    check("VmxoffSucceeded", r50dR.VmxoffSucceeded);
    check("FinalExitBasicReason==0x0C", r50dR.FinalExitBasicReason == 0x0C);

    // Hardening
    check("ExitTraceMax==32", r50dR.ExitTraceMax == 32);
    check("ExitTraceUsed<32", r50dR.ExitTraceUsed < 32);
    check("ExitTraceOverflowCount==0", r50dR.ExitTraceOverflowCount == 0);
    check("ExitTraceTruncated==0", r50dR.ExitTraceTruncated == 0);
    check("CanaryPreOkBefore", r50dR.CanaryPreOkBefore);
    check("CanaryPostOkBefore", r50dR.CanaryPostOkBefore);
    check("CanaryPreOkAfter", r50dR.CanaryPreOkAfter);
    check("CanaryPostOkAfter", r50dR.CanaryPostOkAfter);
    check("UnsafeRuntimeBlocked", r50dR.UnsafeRuntimeBlocked);

    // Baseline markers
    check("StableBaseline==1", r50dR.StableBaseline == 1);
    check("StableBaselinePhase==0x50D", r50dR.StableBaselinePhase == APPEX_CURRENT_STABLE_PHASE);
    check("BaselineRollbackAvailable==1", r50dR.BaselineRollbackAvailable == 1);

    int runtime50dPass = (r50dR.VmlaunchSucceeded && !r50dR.SafeAbort && r50dR.FailureMask == 0);
    printf("  5.0D runtime: %s\n", runtime50dPass ? "PASS" : "FAIL");
    if (!runtime50dPass) {
        printf("  FAILURE: DO NOT RERUN UNTIL FORENSICS. SafeAbort=%llu FailureMask=0x%016llX\n",
               r50dR.SafeAbort, r50dR.FailureMask);
        printf("  CleanSerial='");
        for (UINT32 _i = 0; _i < r50dR.CleanSerialLength; _i++)
            printf("%c", r50dR.CleanSerial[_i] >= 32 ? (char)r50dR.CleanSerial[_i] : '?');
        printf("' ExitTraceUsed=%llu\n", r50dR.ExitTraceUsed);
        // 5.1G-FIX4: VMCS diagnostics
        printf("  VmcsBuildUnexpectedFailure=%llu\n", r50dR.VmcsBuildUnexpectedFailure);
        printf("  VmInstructionErrorAfterLaunch=%llu\n", r50dR.VmInstructionErrorAfterLaunch);
        printf("  VmcsBuildExceptionCode=0x%llX\n", r50dR.VmcsBuildExceptionCode);
        printf("  VmxonSucceeded=%llu\n", r50dR.VmxonSucceeded);
        printf("  VmcsBuildStep=%llu\n", r50dR.VmcsBuildStep);
        printf("  VmcsBuildInstrError=%llu\n", r50dR.VmcsBuildInstrError);
        CloseHandle(d);
        printf("\nAPPEXHyper STOPPED\n");
        return 1;
    }

    // ===== 3. 5.0C AUDIT =====
    printf("\n[3/4] 5.0C audit\n");
    APPEX_50C_MEMMAP_AUDIT_RESULT r50c;
    memset(&r50c, 0xFF, sizeof(r50c));
    ret = 0;
    ok = DeviceIoControl(d, IOCTL_APPEX_50C_MEMMAP_AUDIT, NULL, 0, &r50c, sizeof(r50c), &ret, NULL);
    if (!ok && GetLastError() != 0) { printf("  FAIL: IOCTL err=%d\n", GetLastError()); g_pass = 0; }
    check("ValidationPassed", r50c.ValidationPassed);
    check("FailureMask==0", r50c.FailureMask == 0);
    check("VmlaunchExecuted==0", r50c.VmlaunchExecuted == 0);
    printf("  5.0C audit: %s\n", r50c.ValidationPassed ? "PASS" : "FAIL");

    // ===== 4. 5.0B RUNTIME =====
    printf("\n[4/4] 5.0B runtime\n");
    sz = 0;
    f = CreateFileA("C:\\Users\\Rian\\Desktop\\appex player\\kernel\\firstboot\\build\\firstboot_kernel.apxv",
                    GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!f || f == INVALID_HANDLE_VALUE) { printf("  FAIL: open 5.0B payload err=%d\n", GetLastError()); g_pass = 0; CloseHandle(d); return 1; }
    ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);
    printf("  Payload: %u bytes\n", sz);

    APPEX_50B_SAFE_RUNTIME_RESULT r50b;
    memset(&r50b, 0, sizeof(r50b));
    ret = 0;
    ok = DeviceIoControl(d, IOCTL_APPEX_50B_SAFE_RUNTIME, buf, sz, &r50b, sizeof(r50b), &ret, NULL);
    if (!ok && GetLastError() != 0) { printf("  FAIL: IOCTL err=%d\n", GetLastError()); g_pass = 0; }

    check("SafeRuntime", r50b.SafeRuntime);
    check("SafeAbort==0", r50b.SafeAbort == 0);
    check("FailureMask==0", r50b.FailureMask == 0);
    check("VmlaunchSucceeded", r50b.VmlaunchSucceededFinal);
    check("VmxoffSucceeded", r50b.VmxoffSucceededFinal);

    printf("  [DEBUG] 5.0B result: SafeRuntime=%llu SafeAbort=%llu FailureMask=0x%llx\n",
        r50b.SafeRuntime, r50b.SafeAbort, r50b.FailureMask);
    printf("  [DEBUG] CleanSerialLength=%llu CleanSerial='", r50b.CleanSerialLength);
    for (UINT32 _di = 0; _di < r50b.CleanSerialLength && _di < 16; _di++)
        printf("%c", r50b.CleanSerial[_di] >= 32 ? (char)r50b.CleanSerial[_di] : '?');
    printf("'\n");
    printf("  [DEBUG] Vmlaunch=%llu Vmxoff=%llu LapicEoiWC=%llu ExitTraceUsed=%llu\n",
        r50b.VmlaunchSucceededFinal, r50b.VmxoffSucceededFinal,
        r50b.LapicEoiWriteCount, r50b.ExitTraceUsed);
    int serialMatch5b = (r50b.CleanSerialLength == 8);
    if (serialMatch5b) {
        const char exp5b[] = "KTTTTTDR";
        for (UINT32 _i = 0; _i < 8; _i++)
            if ((char)r50b.CleanSerial[_i] != exp5b[_i]) { serialMatch5b = 0; break; }
    }
    check("CleanSerial==KTTTTTDR", serialMatch5b);
    check("LapicEoiWriteCount==5", r50b.LapicEoiWriteCount == 5);
    check("ExitTraceUsed<32", r50b.ExitTraceUsed < 32);
    check("ExitTraceOverflowCount==0", r50b.ExitTraceOverflowCount == 0);

    printf("  5.0B runtime: %s\n", (serialMatch5b && !r50b.SafeAbort && r50b.FailureMask == 0) ? "PASS" : "FAIL");

    // ===== SUMMARY =====
    printf("\n=== 5.0E-BASELINE1 SUMMARY ===\n");
    printf("5.0D audit:  %s\n", auditPass ? "PASS" : "FAIL");
    printf("5.0D runtime: %s\n", runtime50dPass ? "PASS" : "FAIL");
    printf("5.0C audit:  %s\n", r50c.ValidationPassed ? "PASS" : "FAIL");
    printf("5.0B runtime: %s\n", (serialMatch5b && !r50b.SafeAbort && r50b.FailureMask == 0) ? "PASS" : "FAIL");
    printf("Stable: 5.0D (0x8B4)  Rollback: 5.0B (0x8B2)  0x8B1: BLOCKED\n");
    printf("Expected serial: KACPITTTTTDR\n");

    CloseHandle(d);
    printf("\nAPPEXHyper STOPPED\n");

    if (g_pass) printf("\n>>> 5.0E-BASELINE1 PASS <<<\n");
    else printf("\n>>> 5.0E-BASELINE1 FAIL <<<\n");
    return g_pass ? 0 : 1;
}
