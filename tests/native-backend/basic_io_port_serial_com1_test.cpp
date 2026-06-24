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
    DWORD ioctl = IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8N Basic I/O Port Serial COM1 Test\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1\n", functionCode);
    std::printf(" GuestCodeBytes: 66 BA F8 03 B0 41 EE F4\n");
    std::printf(" Guest: mov dx, 0x3F8 -> mov al, 'A' -> out dx, al -> hlt\n");
    std::printf(" I/O instruction should VMEXIT with reason 0x1E\n");
    std::printf(" Max VMLAUNCH=1 Max VMRESUME=1\n");
    std::printf("============================================================\n\n");

    if (functionCode != 0x851) {
        std::printf("FAIL: unexpected IOCTL encoding 0x%lX (expected 0x851)\n", functionCode);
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

    APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48N_BASIC_IO_PORT_SERIAL_COM1");
    pass = ok && pass;

    std::printf("\n--- Results ---\n");
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);
    std::printf("  FirstExitReason=0x%llX Basic=%llu Qual=0x%llX\n",
                r.FirstExitReason, r.FirstExitReasonBasic, r.FirstExitQualification);
    std::printf("  IO: port=0x%llX size=%llu dir=%llu string=%llu rep=%llu opEnc=%llu\n",
                r.IoPort, r.IoSize, r.IoDirection, r.IoStringInstruction, r.IoRepPrefixed, r.IoOperandEncoding);
    std::printf("  SerialByte=0x%02llX ('%c') bufLen=%llu firstByte=0x%02llX\n",
                r.SerialByte, (char)r.SerialByte, r.SerialBufferLength, r.SerialBufferFirstByte);
    std::printf("  RIP before=0x%llX instLen=%llu target=0x%llX readback=0x%llX match=%llu\n",
                r.GuestRipBeforeAdvance, r.FirstExitInstructionLength,
                r.GuestRipTarget, r.GuestRipReadback, r.GuestRipReadbackMatchesTarget);
    std::printf("  VmresumeExecuted=%llu VmresumeSucceeded=%llu\n",
                r.VmresumeExecuted, r.VmresumeSucceeded);
    std::printf("  SecondExitReason=0x%llX Basic=%llu FinalGuestRip=0x%llX\n",
                r.SecondExitReason, r.SecondExitReasonBasic, r.FinalGuestRip);
    std::printf("  VmErrLaunch=%llu VmErrResume=%llu\n",
                r.VmInstructionErrorAfterLaunch, r.VmInstructionErrorAfterResume);
    std::printf("  VmxoffExecuted=%llu VmxoffSucceeded=%llu\n", r.VmxoffExecuted, r.VmxoffSucceeded);
    std::printf("  Cr4Original=0x%llX Cr4Restored=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    std::printf("\n--- Validations ---\n");

    if (r.FirstExitReasonBasic == 12 && r.IoPort == 0 && r.SerialByte == 0) {
        std::printf("  NOTA: I/O exiting nao disponivel nesta CPU.\n");
        std::printf("  CPU_BASED_UNCOND_IO_EXITING (bit 24) nao suportado.\n");
        std::printf("  Runtime 4.8N nao pode ser completado nesta maquina.\n");
        bool b1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
        std::printf("  VMLAUNCH succeeded: %s\n", b1 ? "PASS" : "FAIL"); pass = b1 && pass;
        std::printf("  I/O exiting unsupported: %s\n", "FAIL");
        pass = false;
    } else {
        bool v1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
        std::printf("  VMLAUNCH succeeded: %s\n", v1 ? "PASS" : "FAIL"); pass = v1 && pass;
        bool v2 = r.FirstExitReasonBasic == 0x1E;
        std::printf("  First exit I/O instruction: %s\n", v2 ? "PASS" : "FAIL"); pass = v2 && pass;
        bool v3 = r.IoPort == 0x3F8;
        std::printf("  IO port=0x3F8: %s\n", v3 ? "PASS" : "FAIL"); pass = v3 && pass;
        bool v4 = (r.IoDirection == 0 || r.IoDirection == 1);
        std::printf("  IO direction (0=OUT/1=IN actual=%llu): %s\n", r.IoDirection, v4 ? "PASS" : "FAIL"); pass = v4 && pass;
        bool v5 = r.IoSize == 1;
        std::printf("  IO size=1 byte: %s\n", v5 ? "PASS" : "FAIL"); pass = v5 && pass;
        bool v6 = r.SerialByte == 0x41;
        std::printf("  Serial byte=0x41 ('A'): %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;
        bool v7 = r.SerialBufferLength == 1 && r.SerialBufferFirstByte == 0x41;
        std::printf("  Serial buffer length=1 first=0x41: %s\n", v7 ? "PASS" : "FAIL"); pass = v7 && pass;
        bool v8 = r.GuestRipReadbackMatchesTarget == 1;
        std::printf("  RIP advanced correctly: %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;
        bool v9 = r.VmresumeCount == 1 && r.VmresumeSucceeded == 1;
        std::printf("  VMRESUME x1 succeeded: %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;
        bool v10 = r.SecondExitReasonBasic == 12;
        std::printf("  Final exit HLT: %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;
        bool v11 = r.VmInstructionErrorAfterLaunch == 0 && r.VmInstructionErrorAfterResume == 0;
        std::printf("  VmInstructionError=0: %s\n", v11 ? "PASS" : "FAIL"); pass = v11 && pass;
        bool v12 = r.VmxoffSucceeded == 1 && r.Cr4Restored == r.Cr4Original;
        std::printf("  VMXOFF succeeded and CR4 restored: %s\n", v12 ? "PASS" : "FAIL"); pass = v12 && pass;
        bool vOpEnc = r.IoOperandEncoding == 0;
        std::printf("  IO operand encoding DX (0=DX actual=%llu): %s\n", r.IoOperandEncoding, vOpEnc ? "PASS" : "FAIL"); pass = vOpEnc && pass;
        bool vRep = r.IoRepPrefixed == 0;
        std::printf("  IO REP prefixed=0: %s\n", vRep ? "PASS" : "FAIL"); pass = vRep && pass;
        bool vStr = r.IoStringInstruction == 0;
        std::printf("  IO string=0: %s\n", vStr ? "PASS" : "FAIL"); pass = vStr && pass;
        bool v13 = r.FailureMask == 0;
        std::printf("  FailureMask=0: %s\n", v13 ? "PASS" : "FAIL"); pass = v13 && pass;
    }

    CloseHandle(d);
    std::printf("\n=== 4.8N BASIC I/O PORT SERIAL COM1 %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
