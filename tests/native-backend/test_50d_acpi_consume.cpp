// test_50d_acpi_consume.cpp - 5.0D-ACPI-CONSUME1: Real Kernel ACPI Table Discovery
// 5.0D-CRASH1: Post-BSOD mode. Use --audit for blocked-runtime validation only.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#define NT_SUCCESS(Status) ((NTSTATUS)(Status) >= 0)
#include "../../driver/appexhyper/inc/appexhyper.h"

int main(int argc, char* argv[]) {
    int auditOnly = 0;
    for (int a = 1; a < argc; a++) {
        if (strcmp(argv[a], "--audit") == 0) auditOnly = 1;
    }

    printf("\n=== 5.0D-ACPI-CONSUME1 ===\n");
    if (auditOnly) printf("Mode: AUDIT-ONLY (runtime blocked, no VMLAUNCH)\n");
    else printf("Mode: FULL RUNTIME (may trigger BSOD if enabled)\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    if (auditOnly) {
        // --- AUDIT-ONLY MODE ---
        // Do not load kernel payload. Just validate structs and blocked state.
        APPEX_50D_ACPI_CONSUME_RESULT r;
        memset(&r, 0xFF, sizeof(r));
        DWORD ret = 0;

        // Send minimal input (just header) or empty to trigger audit-only path
        UCHAR dummyInput[sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)];
        memset(dummyInput, 0, sizeof(dummyInput));
        // Fill minimal valid header
        PAPPEX_GUEST_PAYLOAD_HEADER_V3 hdr = (PAPPEX_GUEST_PAYLOAD_HEADER_V3)dummyInput;
        hdr->Magic = 0; // Will fail header validation but that's OK - audit runs before payload load

        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_50D_ACPI_CONSUME_RUNTIME, dummyInput, sizeof(dummyInput), &r, sizeof(r), &ret, NULL);
        printf("ok=%d err=%d ret=%u\n", ok, GetLastError(), ret);

        printf("\n=== 5.0D AUDIT (BLOCKED) RESULT ===\n");
        printf("StructMagic=0x%016llX\n", r.StructMagic);
        printf("StructSize=%llu\n", r.StructSize);
        printf("Version=%llu\n", r.Version);
        printf("SafeRuntime=%llu SafeAbort=%llu\n", r.SafeRuntime, r.SafeAbort);
        printf("FailureMask=0x%016llX\n", r.FailureMask);
        printf("KernelLoaded=%llu KernelEntryReached=%llu KernelDoneReached=%llu\n",
            r.KernelLoaded, r.KernelEntryReached, r.KernelDoneReached);
        printf("VmlaunchSucceeded=%llu VmxoffSucceeded=%llu\n", r.VmlaunchSucceeded, r.VmxoffSucceeded);
        printf("UnsafeRuntimeBlocked=%llu\n", r.UnsafeRuntimeBlocked);
        printf("AcpiEptLayoutOk=%llu AcpiGuestPtOk=%llu\n", r.AcpiEptLayoutOk, r.AcpiGuestPtOk);
        printf("AcpiEptMapped=%llu AcpiGuestPtMapped=%llu\n", r.AcpiEptMapped, r.AcpiGuestPtMapped);
        printf("AcpiEptBaseGpa=0x%04llX AcpiEptSize=%llu\n", r.AcpiEptBaseGpa, r.AcpiEptSize);
        printf("AcpiGuestPtBaseVa=0x%04llX AcpiGuestPtBaseGpa=0x%04llX\n", r.AcpiGuestPtBaseVa, r.AcpiGuestPtBaseGpa);
        printf("AcpiGuestPtPresent=%llu Writable=%llu Nx=%llu\n", r.AcpiGuestPtPresent, r.AcpiGuestPtWritable, r.AcpiGuestPtNx);
        printf("RsdpMapped=%llu RsdtMapped=%llu MadtMapped=%llu\n",
            r.RsdpMappedReadable, r.RsdtMappedReadable, r.MadtMappedReadable);
        printf("DispatchRefactored=%llu\n", r.DispatchRefactored);
        // 5.0D-FIX2: ACPI backing population audit
        printf("\n--- ACPI Backing Population ---\n");
        printf("AcpiBackingPopulated=%llu AcpiPopulateStatus=0x%08llX\n", r.AcpiBackingPopulated, r.AcpiPopulateStatus);
        printf("RsdpPresent=%llu RsdpSignatureOk=%llu RsdpChecksumOk=%llu RsdpGpa=0x%04llX RsdpRsdtAddress=0x%04llX\n",
            r.RsdpPresent, r.RsdpSignatureOk, r.RsdpChecksumOk, r.RsdpGpa, r.RsdpRsdtAddress);
        printf("RsdtPresent=%llu RsdtSignatureOk=%llu RsdtChecksumOk=%llu RsdtGpa=0x%04llX EntryCount=%llu FirstEntry=0x%04llX\n",
            r.RsdtPresent, r.RsdtSignatureOk, r.RsdtChecksumOk, r.RsdtGpa, r.RsdtEntryCount, r.RsdtFirstEntry);
        printf("MadtPresent=%llu MadtSignatureOk=%llu MadtChecksumOk=%llu MadtGpa=0x%04llX MadtLength=%llu\n",
            r.MadtPresent, r.MadtSignatureOk, r.MadtChecksumOk, r.MadtGpa, r.MadtLength);
        printf("MadtLapicBase=0x%08llX LapicBaseOk=%llu CpuLapicFound=%llu CpuLapicEnabled=%llu "
            "IoapicFound=%llu IoapicBase=0x%08llX IoapicBaseOk=%llu\n",
            r.MadtLapicBase, r.MadtLapicBaseOk, r.MadtCpuLapicFound, r.MadtCpuLapicEnabled,
            r.MadtIoapicFound, r.MadtIoapicBase, r.MadtIoapicBaseOk);
        // 5.0D-FIX3: kernel readiness audit
        printf("\n--- Kernel Readiness (5.0D-FIX3) ---\n");
        printf("Kernel50dPayloadBuilt=%llu\n", r.Kernel50dPayloadBuilt);
        printf("Kernel50dExpectedSerial='");
        for (UINT32 _i = 0; _i < r.Kernel50dExpectedSerialLength && _i < 32; _i++)
            printf("%c", r.Kernel50dExpectedSerial[_i]);
        printf("' Length=%llu\n", r.Kernel50dExpectedSerialLength);
        printf("Kernel50dExceptionHandlersReady=%llu (PF=%llu GP=%llu DF=%llu)\n",
            r.Kernel50dExceptionHandlersReady, r.Kernel50dPfHandlerReady,
            r.Kernel50dGpHandlerReady, r.Kernel50dDfHandlerReady);
        printf("GuestStackMapped=%llu Base=0x%04llX Top=0x%04llX\n",
            r.GuestStackMapped, r.GuestStackBase, r.GuestStackTop);
        printf("GuestInitialRsp=0x%04llX RspMapped=%llu\n",
            r.GuestInitialRsp, r.GuestInitialRspMapped);
        printf("AcpiReadPathPrepared=%llu AcpiFailureMarkersDefined=%llu RuntimeStillBlocked=%llu\n",
            r.AcpiReadPathPrepared, r.AcpiFailureMarkersDefined, r.RuntimeStillBlocked);
        printf("CanaryPreOkBefore=%llu CanaryPostOkBefore=%llu\n", r.CanaryPreOkBefore, r.CanaryPostOkBefore);
        printf("CanaryPreOkAfter=%llu CanaryPostOkAfter=%llu\n", r.CanaryPreOkAfter, r.CanaryPostOkAfter);
        printf("ExitTraceMax=%llu ExitTraceUsed=%llu\n", r.ExitTraceMax, r.ExitTraceUsed);
        printf("ExitTraceOverflowCount=%llu ExitTraceTruncated=%llu\n", r.ExitTraceOverflowCount, r.ExitTraceTruncated);

        printf("\n=== AUDIT VALIDATION ===\n");
        int pass = 1;
        if (r.StructMagic != APPEX_50D_ACPI_CONSUME_MAGIC) { printf("FAIL: StructMagic mismatch\n"); pass = 0; }
        if (r.StructSize != sizeof(r)) { printf("FAIL: StructSize mismatch (driver=%llu, test=%zu)\n", r.StructSize, sizeof(r)); pass = 0; }
        if (r.Version != APPEX_50D_ACPI_CONSUME_VERSION) { printf("FAIL: Version mismatch\n"); pass = 0; }
        if (r.VmlaunchSucceeded != 0) { printf("FAIL: VmlaunchSucceeded=%llu (expected 0)\n", r.VmlaunchSucceeded); pass = 0; }
        if (r.VmxoffSucceeded != 0) { printf("FAIL: VmxoffSucceeded=%llu (expected 0)\n", r.VmxoffSucceeded); pass = 0; }
        if (!r.UnsafeRuntimeBlocked) { printf("FAIL: UnsafeRuntimeBlocked=0 (should be 1)\n"); pass = 0; }
        if (!r.CanaryPreOkBefore) { printf("FAIL: CanaryPreOkBefore=0\n"); pass = 0; }
        if (!r.CanaryPostOkBefore) { printf("FAIL: CanaryPostOkBefore=0\n"); pass = 0; }
        if (r.ExitTraceMax != 32) { printf("FAIL: ExitTraceMax=%llu (expected 32)\n", r.ExitTraceMax); pass = 0; }
        if (!r.CanaryPreOkAfter || !r.CanaryPostOkAfter) { printf("FAIL: Canary post-corrupted\n"); pass = 0; }

        // 5.0D-FIX1: ACPI mapping validation
        if (!r.AcpiEptLayoutOk) { printf("FAIL: AcpiEptLayoutOk=0\n"); pass = 0; }
        if (!r.AcpiGuestPtOk) { printf("FAIL: AcpiGuestPtOk=0\n"); pass = 0; }
        if (!r.AcpiEptMapped) { printf("FAIL: AcpiEptMapped=0\n"); pass = 0; }
        if (!r.AcpiGuestPtMapped) { printf("FAIL: AcpiGuestPtMapped=0\n"); pass = 0; }
        if (r.AcpiEptBaseGpa != APPEX_50D_ACPI_GPA) { printf("FAIL: AcpiEptBaseGpa=0x%04llX\n", r.AcpiEptBaseGpa); pass = 0; }
        if (r.AcpiEptSize < 0x1000) { printf("FAIL: AcpiEptSize=%llu < 0x1000\n", r.AcpiEptSize); pass = 0; }
        if (r.AcpiGuestPtBaseVa != APPEX_50D_ACPI_GPA) { printf("FAIL: AcpiGuestPtBaseVa mismatch\n"); pass = 0; }
        if (r.AcpiGuestPtBaseGpa != APPEX_50D_ACPI_GPA) { printf("FAIL: AcpiGuestPtBaseGpa mismatch\n"); pass = 0; }
        if (!r.AcpiGuestPtPresent) { printf("FAIL: AcpiGuestPtPresent=0\n"); pass = 0; }
        if (!r.RsdpMappedReadable) { printf("FAIL: RsdpMappedReadable=0\n"); pass = 0; }
        if (!r.RsdtMappedReadable) { printf("FAIL: RsdtMappedReadable=0\n"); pass = 0; }
        if (!r.MadtMappedReadable) { printf("FAIL: MadtMappedReadable=0\n"); pass = 0; }
        if (!r.DispatchRefactored) { printf("FAIL: DispatchRefactored=0\n"); pass = 0; }

        // 5.0D-FIX2: ACPI backing population validation
        if (!r.AcpiBackingPopulated) { printf("FAIL: AcpiBackingPopulated=0\n"); pass = 0; }
        if (!NT_SUCCESS((NTSTATUS)r.AcpiPopulateStatus)) { printf("FAIL: AcpiPopulateStatus=0x%08llX\n", r.AcpiPopulateStatus); pass = 0; }
        if (!r.RsdpPresent) { printf("FAIL: RsdpPresent=0\n"); pass = 0; }
        if (!r.RsdpSignatureOk) { printf("FAIL: RsdpSignatureOk=0\n"); pass = 0; }
        if (!r.RsdpChecksumOk) { printf("FAIL: RsdpChecksumOk=0\n"); pass = 0; }
        if (r.RsdpGpa != APPEX_50D_ACPI_GPA) { printf("FAIL: RsdpGpa=0x%04llX\n", r.RsdpGpa); pass = 0; }
        if (r.RsdpRsdtAddress != APPEX_50D_ACPI_GPA + 0x100) { printf("FAIL: RsdpRsdtAddress=0x%04llX\n", r.RsdpRsdtAddress); pass = 0; }
        if (!r.RsdtPresent) { printf("FAIL: RsdtPresent=0\n"); pass = 0; }
        if (!r.RsdtSignatureOk) { printf("FAIL: RsdtSignatureOk=0\n"); pass = 0; }
        if (!r.RsdtChecksumOk) { printf("FAIL: RsdtChecksumOk=0\n"); pass = 0; }
        if (r.RsdtGpa != APPEX_50D_ACPI_GPA + 0x100) { printf("FAIL: RsdtGpa=0x%04llX\n", r.RsdtGpa); pass = 0; }
        if (r.RsdtEntryCount < 1) { printf("FAIL: RsdtEntryCount=%llu\n", r.RsdtEntryCount); pass = 0; }
        if (r.RsdtFirstEntry != APPEX_50D_ACPI_GPA + 0x200) { printf("FAIL: RsdtFirstEntry=0x%04llX\n", r.RsdtFirstEntry); pass = 0; }
        if (!r.MadtPresent) { printf("FAIL: MadtPresent=0\n"); pass = 0; }
        if (!r.MadtSignatureOk) { printf("FAIL: MadtSignatureOk=0\n"); pass = 0; }
        if (!r.MadtChecksumOk) { printf("FAIL: MadtChecksumOk=0\n"); pass = 0; }
        if (r.MadtGpa != APPEX_50D_ACPI_GPA + 0x200) { printf("FAIL: MadtGpa=0x%04llX\n", r.MadtGpa); pass = 0; }
        if (r.MadtLapicBase != 0xFEE00000) { printf("FAIL: MadtLapicBase=0x%08llX\n", r.MadtLapicBase); pass = 0; }
        if (!r.MadtLapicBaseOk) { printf("FAIL: MadtLapicBaseOk=0\n"); pass = 0; }
        if (!r.MadtCpuLapicFound) { printf("FAIL: MadtCpuLapicFound=0\n"); pass = 0; }
        if (!r.MadtCpuLapicEnabled) { printf("FAIL: MadtCpuLapicEnabled=0\n"); pass = 0; }
        if (!r.MadtIoapicFound) { printf("FAIL: MadtIoapicFound=0\n"); pass = 0; }
        if (r.MadtIoapicBase != 0xFEC00000) { printf("FAIL: MadtIoapicBase=0x%08llX\n", r.MadtIoapicBase); pass = 0; }
        if (!r.MadtIoapicBaseOk) { printf("FAIL: MadtIoapicBaseOk=0\n"); pass = 0; }

        // 5.0D-FIX3: kernel readiness validation
        if (!r.Kernel50dPayloadBuilt) { printf("FAIL: Kernel50dPayloadBuilt=0\n"); pass = 0; }
        {
            const char expectedSerial50d[] = "KACPITTTTTDR";
            int serialOk = 1;
            if (r.Kernel50dExpectedSerialLength != (sizeof(expectedSerial50d)-1)) { serialOk = 0; }
            else for (UINT32 _i = 0; _i < sizeof(expectedSerial50d)-1 && _i < 32; _i++)
                if ((char)r.Kernel50dExpectedSerial[_i] != expectedSerial50d[_i]) { serialOk = 0; break; }
            if (!serialOk) { printf("FAIL: Kernel50dExpectedSerial mismatch\n"); pass = 0; }
        }
        if (!r.Kernel50dExceptionHandlersReady) { printf("FAIL: Kernel50dExceptionHandlersReady=0\n"); pass = 0; }
        if (!r.Kernel50dPfHandlerReady) { printf("FAIL: Kernel50dPfHandlerReady=0\n"); pass = 0; }
        if (!r.Kernel50dGpHandlerReady) { printf("FAIL: Kernel50dGpHandlerReady=0\n"); pass = 0; }
        if (!r.Kernel50dDfHandlerReady) { printf("FAIL: Kernel50dDfHandlerReady=0\n"); pass = 0; }
        if (!r.GuestStackMapped) { printf("FAIL: GuestStackMapped=0\n"); pass = 0; }
        if (r.GuestInitialRsp != 0x5FF8) { printf("FAIL: GuestInitialRsp=0x%04llX (expected 0x5FF8)\n", r.GuestInitialRsp); pass = 0; }
        if (!r.GuestInitialRspMapped) { printf("FAIL: GuestInitialRspMapped=0\n"); pass = 0; }
        if (!r.AcpiReadPathPrepared) { printf("FAIL: AcpiReadPathPrepared=0\n"); pass = 0; }
        if (!r.AcpiFailureMarkersDefined) { printf("FAIL: AcpiFailureMarkersDefined=0\n"); pass = 0; }
        if (!r.RuntimeStillBlocked) { printf("FAIL: RuntimeStillBlocked=0\n"); pass = 0; }

        if (pass) printf("\n>>> 5.0D-FIX3 AUDIT PASS (Kernel ready, ACPI populated, RuntimeBlocked=1, VmlaunchExecuted=0) <<<\n");
        else printf("\n>>> 5.0D-FIX3 AUDIT FAIL <<<\n");

        CloseHandle(d);
        return pass ? 0 : 1;
    }

    // --- FULL RUNTIME MODE (BLOCKED BY KILL SWITCH) ---
    printf("\n!!! WARNING: Full runtime 0x8B4 is BLOCKED after BSOD !!!\n");
    printf("!!! Set g_50dEnableRuntime=1 to enable (NOT recommended) !!!\n");

    // Load 5.0D kernel payload
    UCHAR buf[4096]; DWORD sz = 0;
    HANDLE f = CreateFileA("C:\\Users\\Rian\\Desktop\\appex player\\kernel\\firstboot\\build\\firstboot_kernel_50d.apxv",
                           GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!f || f == INVALID_HANDLE_VALUE) { printf("FAIL: open 5.0D kernel payload err=%d\n", GetLastError()); CloseHandle(d); return 1; }
    ReadFile(f, buf, sizeof(buf), &sz, NULL); CloseHandle(f);

    printf("Payload size=%u\n", sz);

    printf("\n--- ACPI CONSUME RUNTIME 0x8B4 ---\n");
    APPEX_50D_ACPI_CONSUME_RESULT r = {0};
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_50D_ACPI_CONSUME_RUNTIME, buf, sz, &r, sizeof(r), &ret, NULL);
    printf("ok=%d err=%d ret=%u\n", ok, GetLastError(), ret);

    printf("\n=== 5.0D ACPI CONSUME RESULT ===\n");
    printf("StructMagic=0x%016llX\n", r.StructMagic);
    printf("StructSize=%llu\n", r.StructSize);
    printf("Version=%llu\n", r.Version);
    printf("SafeRuntime=%llu SafeAbort=%llu\n", r.SafeRuntime, r.SafeAbort);
    printf("FailureMask=0x%016llX\n", r.FailureMask);

    printf("\nKernelLoaded=%llu KernelEntryReached=%llu KernelDoneReached=%llu\n",
        r.KernelLoaded, r.KernelEntryReached, r.KernelDoneReached);
    printf("FirstCom1OutputByte=0x%02X '%c'\n", (UINT32)r.FirstCom1OutputByte,
        r.FirstCom1OutputByte >= 32 ? (char)r.FirstCom1OutputByte : '?');
    printf("CleanSerialLength=%llu\n", r.CleanSerialLength);
    printf("CleanSerial='");
    for (UINT32 i = 0; i < r.CleanSerialLength && i < APPEX_50D_ACPI_CONSUME_MAX_SERIAL; i++) {
        UCHAR c = r.CleanSerial[i];
        printf("%c", c >= 32 && c < 127 ? c : '?');
    }
    printf("'\n");
    printf("CleanSerialHex='");
    for (UINT32 i = 0; i < r.CleanSerialHexLength && i < APPEX_50D_ACPI_CONSUME_MAX_SERIAL; i++) {
        printf("%02X ", r.CleanSerial[i]);
    }
    printf("'\n");

    printf("\n--- ACPI Discovery ---\n");
    printf("RsdpFound=%llu RsdpSignatureOk=%llu RsdpGpa=0x%04llX\n", r.RsdpFound, r.RsdpSignatureOk, r.RsdpGpa);
    printf("RsdtFound=%llu RsdtSignatureOk=%llu RsdtGpa=0x%04llX\n", r.RsdtFound, r.RsdtSignatureOk, r.RsdtGpa);
    printf("MadtFound=%llu MadtSignatureOk=%llu MadtGpa=0x%04llX\n", r.MadtFound, r.MadtSignatureOk, r.MadtGpa);
    printf("MadtLapicBase=0x%08llX MadtLapicBaseOk=%llu\n", r.MadtLapicBase, r.MadtLapicBaseOk);
    printf("MadtCpuLapicFound=%llu MadtCpuLapicEnabled=%llu\n", r.MadtCpuLapicFound, r.MadtCpuLapicEnabled);
    printf("MadtIoapicFound=%llu MadtIoapicBase=0x%08llX MadtIoapicBaseOk=%llu\n",
        r.MadtIoapicFound, r.MadtIoapicBase, r.MadtIoapicBaseOk);

        printf("\n--- ACPI Layout Audit (5.0D-FIX1) ---\n");
        printf("AcpiEptLayoutOk=%llu AcpiGuestPtOk=%llu\n", r.AcpiEptLayoutOk, r.AcpiGuestPtOk);
        printf("AcpiEptMapped=%llu AcpiGuestPtMapped=%llu\n", r.AcpiEptMapped, r.AcpiGuestPtMapped);
        printf("AcpiEptBaseGpa=0x%04llX AcpiEptSize=%llu\n", r.AcpiEptBaseGpa, r.AcpiEptSize);
        printf("AcpiGuestPtBaseVa=0x%04llX AcpiGuestPtBaseGpa=0x%04llX\n", r.AcpiGuestPtBaseVa, r.AcpiGuestPtBaseGpa);
        printf("AcpiGuestPtPresent=%llu AcpiGuestPtWritable=%llu AcpiGuestPtNx=%llu\n",
            r.AcpiGuestPtPresent, r.AcpiGuestPtWritable, r.AcpiGuestPtNx);
        printf("RsdpMappedReadable=%llu RsdtMappedReadable=%llu MadtMappedReadable=%llu\n",
            r.RsdpMappedReadable, r.RsdtMappedReadable, r.MadtMappedReadable);
        printf("DispatchRefactored=%llu\n", r.DispatchRefactored);

    printf("\n--- Timer ---\n");
    printf("LapicMmioMappedInGuestPt=%llu\n", r.LapicMmioMappedInGuestPt);
    printf("GuestUsedLapicEoi=%llu LapicEoiWriteCount=%llu\n", r.GuestUsedLapicEoi, r.LapicEoiWriteCount);
    printf("CountSet=%llu CountDec=%llu\n", r.CountSet, r.CountDec);
    printf("LapicTimerGeneratedCount=%llu VirtualIrqInjectedCount=%llu\n",
        r.LapicTimerGeneratedCount, r.VirtualIrqInjectedCount);
    printf("TickCounterFinal=%llu HitM=%llu\n", r.TickCounterFinal, r.HitM);

    printf("\n--- Exceptions / Exit ---\n");
    printf("ExceptionExitCount=%llu LastExceptionVector=%llu\n", r.ExceptionExitCount, r.LastExceptionVector);
    printf("FinalExitReasonRaw=0x%04llX FinalExitBasicReason=0x%04llX\n", r.FinalExitReasonRaw, r.FinalExitBasicReason);
    printf("VmlaunchSucceeded=%llu VmxoffSucceeded=%llu\n", r.VmlaunchSucceeded, r.VmxoffSucceeded);

    printf("\n--- Hardening ---\n");
    printf("ExitTraceMax=%llu ExitTraceUsed=%llu\n", r.ExitTraceMax, r.ExitTraceUsed);
    printf("ExitTraceOverflowCount=%llu ExitTraceTruncated=%llu\n", r.ExitTraceOverflowCount, r.ExitTraceTruncated);
    printf("CanaryPreOkBefore=%llu CanaryPostOkBefore=%llu\n", r.CanaryPreOkBefore, r.CanaryPostOkBefore);
    printf("CanaryPreOkAfter=%llu CanaryPostOkAfter=%llu\n", r.CanaryPreOkAfter, r.CanaryPostOkAfter);
    printf("UnsafeRuntimeBlocked=%llu\n", r.UnsafeRuntimeBlocked);

    // Validation
    printf("\n=== VALIDATION ===\n");
    int pass = 1;

    if (r.StructMagic != APPEX_50D_ACPI_CONSUME_MAGIC) { printf("FAIL: StructMagic mismatch\n"); pass = 0; }
    if (r.StructSize != sizeof(r)) { printf("FAIL: StructSize mismatch\n"); pass = 0; }
    if (r.Version != APPEX_50D_ACPI_CONSUME_VERSION) { printf("FAIL: Version mismatch\n"); pass = 0; }
    if (!r.SafeRuntime) { printf("FAIL: SafeRuntime=0\n"); pass = 0; }
    if (r.SafeAbort) { printf("FAIL: SafeAbort=%llu\n", r.SafeAbort); pass = 0; }
    if (r.FailureMask != 0) { printf("FAIL: FailureMask=0x%016llX\n", r.FailureMask); pass = 0; }
    if (!r.KernelLoaded) { printf("FAIL: KernelLoaded=0\n"); pass = 0; }
    if (!r.KernelEntryReached) { printf("FAIL: KernelEntryReached=0\n"); pass = 0; }
    if (!r.KernelDoneReached) { printf("FAIL: KernelDoneReached=0\n"); pass = 0; }
    if (r.FirstCom1OutputByte != 'K') { printf("FAIL: FirstCom1OutputByte!=K\n"); pass = 0; }

    // CleanSerial validation
    const char expectedSerial[] = "KACPITTTTTDR";
    int serialMatch = 1;
    if (r.CleanSerialLength != strlen(expectedSerial)) {
        printf("FAIL: CleanSerialLength=%llu (expected %zu)\n", r.CleanSerialLength, strlen(expectedSerial));
        pass = 0; serialMatch = 0;
    } else {
        for (UINT32 i = 0; i < strlen(expectedSerial); i++) {
            if ((char)r.CleanSerial[i] != expectedSerial[i]) { serialMatch = 0; break; }
        }
        if (!serialMatch) { printf("FAIL: CleanSerial mismatch (expected '%s')\n", expectedSerial); pass = 0; }
        else printf("CleanSerial='%s' OK\n", expectedSerial);
    }

    // ACPI
    if (!r.RsdpFound) { printf("FAIL: RsdpFound=0\n"); pass = 0; }
    if (!r.RsdpSignatureOk) { printf("FAIL: RsdpSignatureOk=0\n"); pass = 0; }
    if (r.RsdpGpa != 0x000F0000) { printf("FAIL: RsdpGpa=0x%04llX (expected 0xF0000)\n", r.RsdpGpa); pass = 0; }
    if (!r.RsdtFound) { printf("FAIL: RsdtFound=0\n"); pass = 0; }
    if (!r.RsdtSignatureOk) { printf("FAIL: RsdtSignatureOk=0\n"); pass = 0; }
    if (r.RsdtGpa != 0x000F0100) { printf("FAIL: RsdtGpa=0x%04llX (expected 0xF0100)\n", r.RsdtGpa); pass = 0; }
    if (!r.MadtFound) { printf("FAIL: MadtFound=0\n"); pass = 0; }
    if (!r.MadtSignatureOk) { printf("FAIL: MadtSignatureOk=0\n"); pass = 0; }
    if (r.MadtGpa != 0x000F0200) { printf("FAIL: MadtGpa=0x%04llX (expected 0xF0200)\n", r.MadtGpa); pass = 0; }
    if (r.MadtLapicBase != 0xFEE00000) { printf("FAIL: MadtLapicBase=0x%08llX (expected 0xFEE00000)\n", r.MadtLapicBase); pass = 0; }
    if (!r.MadtLapicBaseOk) { printf("FAIL: MadtLapicBaseOk=0\n"); pass = 0; }
    if (!r.MadtCpuLapicFound) { printf("FAIL: MadtCpuLapicFound=0\n"); pass = 0; }
    if (!r.MadtCpuLapicEnabled) { printf("FAIL: MadtCpuLapicEnabled=0\n"); pass = 0; }
    if (!r.MadtIoapicFound) { printf("FAIL: MadtIoapicFound=0\n"); pass = 0; }
    if (r.MadtIoapicBase != 0xFEC00000) { printf("FAIL: MadtIoapicBase=0x%08llX (expected 0xFEC00000)\n", r.MadtIoapicBase); pass = 0; }
    if (!r.MadtIoapicBaseOk) { printf("FAIL: MadtIoapicBaseOk=0\n"); pass = 0; }

    // Timer
    if (!r.LapicMmioMappedInGuestPt) { printf("FAIL: LapicMmioMappedInGuestPt=0\n"); pass = 0; }
    if (!r.GuestUsedLapicEoi) { printf("FAIL: GuestUsedLapicEoi=0\n"); pass = 0; }
    if (r.LapicEoiWriteCount != 5) { printf("FAIL: LapicEoiWriteCount=%llu (expected 5)\n", r.LapicEoiWriteCount); pass = 0; }
    if (r.CountDec != 5) { printf("FAIL: CountDec=%llu (expected 5)\n", r.CountDec); pass = 0; }
    if (r.HitM != 5) { printf("FAIL: HitM=%llu (expected 5)\n", r.HitM); pass = 0; }

    // Exceptions
    if (r.ExceptionExitCount != 0) { printf("FAIL: ExceptionExitCount=%llu\n", r.ExceptionExitCount); pass = 0; }
    if (r.FinalExitBasicReason != 0x0C) { printf("FAIL: FinalExitBasicReason != 0x0C (0x%04llX)\n", r.FinalExitBasicReason); pass = 0; }

    // VMX
    if (!r.VmlaunchSucceeded) { printf("FAIL: VmlaunchSucceeded=0\n"); pass = 0; }
    if (!r.VmxoffSucceeded) { printf("FAIL: VmxoffSucceeded=0\n"); pass = 0; }

    // Hardening
    if (r.ExitTraceMax != 32) { printf("FAIL: ExitTraceMax=%llu (expected 32)\n", r.ExitTraceMax); pass = 0; }
    if (r.ExitTraceUsed >= 32) { printf("FAIL: ExitTraceUsed=%llu (>=32)\n", r.ExitTraceUsed); pass = 0; }
    if (r.ExitTraceOverflowCount != 0) { printf("FAIL: ExitTraceOverflowCount=%llu\n", r.ExitTraceOverflowCount); pass = 0; }
    if (r.ExitTraceTruncated != 0) { printf("FAIL: ExitTraceTruncated=%llu\n", r.ExitTraceTruncated); pass = 0; }
    if (!r.CanaryPreOkBefore || !r.CanaryPostOkBefore) { printf("FAIL: Canary before\n"); pass = 0; }
    if (!r.CanaryPreOkAfter || !r.CanaryPostOkAfter) { printf("FAIL: Canary after\n"); pass = 0; }
    if (!r.UnsafeRuntimeBlocked) { printf("FAIL: UnsafeRuntimeBlocked=0\n"); pass = 0; }

    if (pass) printf("\n>>> 5.0D-ACPI-CONSUME1 PASS <<<\n");
    else printf("\n>>> 5.0D-ACPI-CONSUME1 FAIL <<<\n");

    CloseHandle(d);
    printf("\nAPPEXHyper STOPPED\n");
    return pass ? 0 : 1;
}
