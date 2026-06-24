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

static bool CallIoctl(HANDLE d, DWORD code, void* out, DWORD outLen, const char* label) {
    DWORD bytes = 0;
    BOOL ok = DeviceIoControl(d, code, NULL, 0, out, outLen, &bytes, NULL);
    std::printf("%-48s ok=%s err=%lu bytes=%lu/%lu\n",
                label, ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), bytes, outLen);
    return ok && bytes == outLen;
}

int main() {
    DWORD ioctl = IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8O Basic COM1 UART IN OUT Test\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT\n", functionCode);
    std::printf(" GuestCodeBytes: 66 BA F8 03 B0 41 EE 66 BA FD 03 EC F4\n");
    std::printf(" Guest: mov dx, 0x3F8 -> mov al, 'A' -> out dx, al -> mov dx, 0x3FD -> in al, dx -> hlt\n");
    std::printf(" I/O instruction should VMEXIT with reason 0x1E\n");
    std::printf(" Max VMLAUNCH=1 Max VMRESUME=2\n");
    std::printf("============================================================\n\n");

    if (functionCode != 0x853) {
        std::printf("FAIL: unexpected IOCTL encoding 0x%lX (expected 0x853)\n", functionCode);
        return 2;
    }

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver err=%lu\n", GetLastError());
        return 1;
    }

    bool pass = true;
    APPEX_DRIVER_VERSION ver = {};
    pass = CallIoctl(d, IOCTL_APPEX_GET_VERSION, &ver, sizeof(ver), "GET_VERSION") && pass;

    APPEX_48O_BASIC_COM1_UART_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48O_BASIC_COM1_UART_IN_OUT");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu IoExitCount=%llu\n", r.ExitCount, r.VmresumeCount, r.IoExitCount);
    for (UINT64 i = 0; i < r.ExitCount && i < 4; i++) {
        std::printf("  Exit[%llu]: reason=0x%llX qual=0x%llX\n", i, r.ExitReason[i], r.ExitQualification[i]);
        std::printf("    IO: port=0x%llX dir=%llu size=%llu string=%llu rep=%llu opEnc=%llu\n",
                    r.IoPort[i], r.IoDirection[i], r.IoSizeBytes[i],
                    r.IoStringInstruction[i], r.IoRepPrefixed[i], r.IoOperandEncoding[i]);
        std::printf("    RIP: before=0x%llX len=%llu target=0x%llX readback=0x%llX match=%llu\n",
                    r.RipBefore[i], r.InstructionLength[i],
                    r.RipTarget[i], r.RipReadback[i], r.RipReadbackMatchesTarget[i]);
    }
    std::printf("  OutSerialByte=0x%02llX ('%c') bufLen=%llu firstByte=0x%02llX\n",
                r.OutSerialByte, (char)r.OutSerialByte, r.SerialBufferLength, r.SerialBufferFirstByte);
    std::printf("  InPort=0x%llX InReturnedValue=0x%02llX GuestAlAfterIn=0x%02llX\n",
                r.InPort, r.InReturnedValue, r.GuestAlAfterIn);
    std::printf("  StubBasedOnKnownGood48N=%llu\n", r.StubBasedOnKnownGood48N);
    std::printf("  GuestRaxBeforeIn=0x%llX GuestRaxAfterInWrite=0x%llX\n",
                r.GuestRaxBeforeIn, r.GuestRaxAfterInWrite);
    std::printf("  HostContextRestoredMarker=0x%llX CleanupPathId=0x%llX VmresumeFailPathUsed=%llu\n",
                r.HostContextRestoredMarker, r.CleanupPathId, r.VmresumeFailPathUsed);
    std::printf("  FinalExitReason=0x%llX FinalGuestRip=0x%llX\n", r.FinalExitReason, r.FinalGuestRip);
    std::printf("  VmErrLaunch=%llu VmErrResume=%llu\n",
                r.VmInstructionErrorAfterLaunch, r.VmInstructionErrorAfterResume);
    std::printf("  VmxoffExecuted=%llu VmxoffSucceeded=%llu\n", r.VmxoffExecuted, r.VmxoffSucceeded);
    std::printf("  Cr4Original=0x%llX Cr4Restored=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    std::printf("\n--- Validations ---\n");

    if (r.ExitCount == 1 && (r.ExitReason[0] & 0xFFFF) == 12 && r.IoPort[0] == 0 && r.OutSerialByte == 0) {
        std::printf("  NOTA: I/O exiting nao disponivel nesta CPU.\n");
        std::printf("  CPU_BASED_UNCOND_IO_EXITING (bit 24) nao suportado.\n");
        std::printf("  Runtime 4.8O nao pode ser completado nesta maquina.\n");
        bool b1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
        std::printf("  VMLAUNCH succeeded: %s\n", b1 ? "PASS" : "FAIL"); pass = b1 && pass;
        std::printf("  I/O exiting unsupported: %s\n", "FAIL");
        pass = false;
    } else {
        bool v1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
        std::printf("  VMLAUNCH succeeded: %s\n", v1 ? "PASS" : "FAIL"); pass = v1 && pass;
        bool v2 = (r.ExitReason[0] & 0xFFFF) == 0x1E;
        std::printf("  First exit I/O instruction: %s\n", v2 ? "PASS" : "FAIL"); pass = v2 && pass;
        bool v3 = r.IoPort[0] == 0x3F8;
        std::printf("  IO[0] port=0x3F8: %s\n", v3 ? "PASS" : "FAIL"); pass = v3 && pass;
        bool v4 = r.IoDirection[0] == 0;
        std::printf("  IO[0] direction=0 (OUT): %s\n", v4 ? "PASS" : "FAIL"); pass = v4 && pass;
        bool v5 = r.IoSizeBytes[0] == 1;
        std::printf("  IO[0] size=1 byte: %s\n", v5 ? "PASS" : "FAIL"); pass = v5 && pass;
        bool v6 = r.OutSerialByte == 0x41;
        std::printf("  OUT serial byte=0x41 ('A'): %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;
        bool v7 = r.SerialBufferLength == 1 && r.SerialBufferFirstByte == 0x41;
        std::printf("  Serial buffer length=1 first=0x41: %s\n", v7 ? "PASS" : "FAIL"); pass = v7 && pass;
        bool v8 = (r.ExitReason[1] & 0xFFFF) == 0x1E;
        std::printf("  Second exit I/O instruction: %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;
        bool v9 = r.IoPort[1] == 0x3FD;
        std::printf("  IO[1] port=0x3FD: %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;
        bool v10 = r.IoDirection[1] == 1;
        std::printf("  IO[1] direction=1 (IN): %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;
        bool v11 = r.InReturnedValue == 0x60;
        std::printf("  IN returned value=0x60 (LSR TEMT|THRE): %s\n", v11 ? "PASS" : "FAIL"); pass = v11 && pass;
        bool v12 = r.RipReadbackMatchesTarget[0] == 1 && r.RipReadbackMatchesTarget[1] == 1;
        std::printf("  RIP advanced correctly for both exits: %s\n", v12 ? "PASS" : "FAIL"); pass = v12 && pass;
        bool v13 = r.VmresumeCount == 2;
        std::printf("  VMRESUME count=2: %s\n", v13 ? "PASS" : "FAIL"); pass = v13 && pass;
        bool v14 = (r.FinalExitReason & 0xFFFF) == 12;
        std::printf("  Final exit HLT: %s\n", v14 ? "PASS" : "FAIL"); pass = v14 && pass;
        bool v15 = r.VmInstructionErrorAfterLaunch == 0 && r.VmInstructionErrorAfterResume == 0;
        std::printf("  VmInstructionError=0: %s\n", v15 ? "PASS" : "FAIL"); pass = v15 && pass;
        bool v16 = r.VmxoffSucceeded == 1 && r.Cr4Restored == r.Cr4Original;
        std::printf("  VMXOFF succeeded and CR4 restored: %s\n", v16 ? "PASS" : "FAIL"); pass = v16 && pass;
        bool v17 = r.FailureMask == 0;
        std::printf("  FailureMask=0: %s\n", v17 ? "PASS" : "FAIL"); pass = v17 && pass;
        bool v18 = r.IoExitCount == 2;
        std::printf("  IoExitCount=2: %s\n", v18 ? "PASS" : "FAIL"); pass = v18 && pass;
        bool v19 = r.ExitCount == 3;
        std::printf("  ExitCount=3: %s\n", v19 ? "PASS" : "FAIL"); pass = v19 && pass;
        bool v20 = r.StubBasedOnKnownGood48N == 1;
        std::printf("  Stub based on known-good 4.8N: %s\n", v20 ? "PASS" : "FAIL"); pass = v20 && pass;
        bool v21 = ((r.GuestRaxAfterInWrite & 0xFFULL) == 0x60) &&
                   ((r.GuestRaxAfterInWrite & ~0xFFULL) == (r.GuestRaxBeforeIn & ~0xFFULL));
        std::printf("  IN writes guest AL only: %s\n", v21 ? "PASS" : "FAIL"); pass = v21 && pass;
        bool v22 = r.HostContextRestoredMarker == 0x480F1A0ULL && r.VmresumeFailPathUsed == 0;
        std::printf("  Cleanup marker and no VMRESUME fail path: %s\n", v22 ? "PASS" : "FAIL"); pass = v22 && pass;
        bool v23 = (r.Flags & APPEX_48O_FLAG_FINAL_PASS) != 0;
        std::printf("  FLAG_FINAL_PASS set: %s\n", v23 ? "PASS" : "FAIL"); pass = v23 && pass;
    }

    CloseHandle(d);
    std::printf("\n=== 4.8O BASIC COM1 UART IN OUT %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
