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

static bool ReadFileBytes(const char* path, UCHAR* buf, DWORD bufSize, DWORD* outSize) {
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        std::printf("  FAIL: Cannot open file '%s' (err=%lu)\n", path, GetLastError());
        return false;
    }
    BOOL ok = ReadFile(f, buf, bufSize, outSize, NULL);
    CloseHandle(f);
    if (!ok) {
        std::printf("  FAIL: ReadFile error %lu\n", GetLastError());
        return false;
    }
    return true;
}

static bool CallIoctl(HANDLE d, DWORD code, void* in, DWORD inLen,
                      void* out, DWORD outLen, const char* label) {
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, code, in, inLen, out, outLen, &ret, NULL);
    std::printf("  %-50s ok=%s err=%lu bytes=%lu/%lu\n", label,
                ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), ret, outLen);
    return ok && ret == outLen;
}

int main() {
    std::printf("==========================================================\n");
    std::printf(" APPEX 4.8U Buildable Guest Payload Toolchain Test\n");
    std::printf(" Using IOCTL: 0x862 / IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER\n");
    std::printf(" Payload: payloads/guest_flat/build/payload_48u.apxg\n");
    std::printf(" Expected serial: UCMH\n");
    std::printf("==========================================================\n\n");

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;

    // Sanity
    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};
    pass = CallIoctl(d, IOCTL_APPEX_GET_VERSION, NULL, 0, &ver, sizeof(ver), "GET_VERSION") && pass;
    pass = CallIoctl(d, IOCTL_APPEX_GET_CAPABILITIES, NULL, 0, &caps, sizeof(caps), "GET_CAPABILITIES") && pass;

    // vCPU before
    APPEX_VCPU_QUERY_STATE vcpu = {};
    CallIoctl(d, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH, NULL, 0, &vcpu, sizeof(vcpu), "QUERY_VCPU_STATE_BEFORE");

    // Step 1: Load .apxg
    UCHAR apxgBuf[512];
    DWORD apxgSize = 0;
    if (!ReadFileBytes("payloads/guest_flat/build/payload_48u.apxg", apxgBuf, sizeof(apxgBuf), &apxgSize)) {
        std::printf("FAIL: Cannot read payload .apxg\n");
        CloseHandle(d);
        return 1;
    }
    std::printf("  Loaded .apxg: %lu bytes\n", apxgSize);

    // Parse header to validate
    PAPPEX_GUEST_PAYLOAD_HEADER hdr = (PAPPEX_GUEST_PAYLOAD_HEADER)apxgBuf;
    std::printf("  Header Magic:     0x%08X (expected 0x%08X)\n", hdr->Magic, APPEX_48T_HEADER_MAGIC);
    std::printf("  Header Version:   %u\n", hdr->Version);
    std::printf("  HeaderSize:       %u\n", hdr->HeaderSize);
    std::printf("  PayloadSize:      %u\n", hdr->PayloadSize);
    std::printf("  TotalSize:        %u\n", hdr->TotalSize);
    std::printf("  Checksum32:       %u\n", hdr->Checksum32);

    // Step 2: Run 0x862 runtime
    APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT r = {};
    bool ok = CallIoctl(d, IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER,
                        apxgBuf, apxgSize, &r, sizeof(r), "48U_GUEST_PAYLOAD_TOOLCHAIN");
    pass = ok && pass;

    std::printf("\n--- Runtime Results ---\n");
    std::printf("  HeaderValid=%-2llu PayloadLoaded=%-2llu PayloadSize=%llu\n",
                r.HeaderValid, r.PayloadLoaded, r.PayloadSize);
    std::printf("  ChecksumMatches=%-2llu\n", r.ChecksumMatches);
    std::printf("  VmlaunchExecuted=%-2llu VmlaunchSucceeded=%-2llu\n",
                r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%-2llu VmresumeCount=%-2llu MaxVmresumeLimit=%-2llu\n",
                r.ExitCount, r.VmresumeCount, r.MaxVmresumeLimit);

    char serial[17] = {};
    memcpy(serial, r.SerialBuffer, min(r.SerialBufferLength, 16));
    std::printf("  SerialBuffer='%s' (len=%llu)\n", serial, r.SerialBufferLength);

    std::printf("  CpuidExitSeen=%-2llu CpuidLeaf0Seen=%-2llu\n",
                r.CpuidExitSeen, r.CpuidLeaf0Seen);
    std::printf("  RdmsrExitSeen=%-2llu RdmsrIndex=0x%llX RdmsrValue=0x%llX\n",
                r.RdmsrExitSeen, r.RdmsrIndex, r.RdmsrValue);
    std::printf("  WrmsrExitSeen=%-2llu WrmsrIndex=0x%llX WrmsrValue=0x%llX\n",
                r.WrmsrExitSeen, r.WrmsrIndex, r.WrmsrValue);
    std::printf("  PageFaultSeen=%-2llu PageFaultInjected=%-2llu PfLinearAddress=0x%llX\n",
                r.PageFaultSeen, r.PageFaultInjected, r.PfLinearAddress);
    std::printf("  PfHandlerReached=%-2llu HandlerMagicRax=0x%llX MagicMatches=%-2llu\n",
                r.PfHandlerReached, r.HandlerMagicRax, r.MagicMatches);
    std::printf("  FinalExitReason=0x%llX (basic=%llu) FinalGuestRip=0x%llX\n",
                r.FinalExitReason, r.FinalExitReasonBasic, r.FinalGuestRip);
    std::printf("  VmEntryIntrInfo=0x%llX VmEntryExceptionErrorCode=0x%llX\n",
                r.VmEntryIntrInfo, r.VmEntryExceptionErrorCode);
    std::printf("  VmxoffSucceeded=%-2llu\n", r.VmxoffSucceeded);
    std::printf("  Cr4Original=0x%llX Cr4Restored=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    // Step 3: Validate
    std::printf("\n--- Validations ---\n");

    bool v1 = (r.HeaderValid == 1);
    std::printf("  HeaderValid=1:               %s\n", v1 ? "PASS" : "FAIL"); pass = v1 && pass;

    bool v2 = (r.PayloadLoaded == 1);
    std::printf("  PayloadLoaded=1:             %s\n", v2 ? "PASS" : "FAIL"); pass = v2 && pass;

    bool v3 = (r.PayloadSize > 0);
    std::printf("  PayloadSize=%llu > 0:         %s\n", r.PayloadSize, v3 ? "PASS" : "FAIL"); pass = v3 && pass;

    bool v4 = (r.ChecksumMatches == 1);
    std::printf("  ChecksumMatches=1:           %s\n", v4 ? "PASS" : "FAIL"); pass = v4 && pass;

    char expectedSerial[] = "UCMH";
    bool v5 = (r.SerialBufferLength == 4 && memcmp(r.SerialBuffer, expectedSerial, 4) == 0);
    std::printf("  SerialBuffer='%s'='UCMH':    %s\n", serial, v5 ? "PASS" : "FAIL"); pass = v5 && pass;

    // FIX2: dynamic serial validation
    char expectedFromResult[17] = {};
    memcpy(expectedFromResult, r.ExpectedSerial, min(r.ExpectedSerialLength, 16));
    expectedFromResult[16] = '\0';
    bool v5b = (r.ExpectedSerialLength == 4 && memcmp(r.ExpectedSerial, "UCMH", 4) == 0);
    std::printf("  ExpectedSerial='%s'='UCMH':  %s\n", expectedFromResult, v5b ? "PASS" : "FAIL"); pass = v5b && pass;

    bool v5c = (r.SerialMatches == 1);
    std::printf("  SerialMatches=1:             %s\n", v5c ? "PASS" : "FAIL"); pass = v5c && pass;

    bool v6 = (r.CpuidExitSeen == 1 && r.CpuidLeaf0Seen == 1);
    std::printf("  CPUID leaf 0 seen:           %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;

    bool v7 = (r.RdmsrExitSeen == 1 && r.RdmsrIndex == 0xC0000080);
    std::printf("  RDMSR IA32_EFER seen:        %s\n", v7 ? "PASS" : "FAIL"); pass = v7 && pass;

    bool v8 = (r.WrmsrExitSeen == 1 && r.WrmsrIndex == 0xC0000080);
    std::printf("  WRMSR IA32_EFER seen:        %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;

    bool v9 = (r.PageFaultSeen == 1);
    std::printf("  PageFaultSeen=1:             %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;

    bool v10 = (r.PageFaultInjected == 1);
    std::printf("  PageFaultInjected=1:         %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;

    bool v11 = (r.PfHandlerReached == 1);
    std::printf("  PfHandlerReached=1:          %s\n", v11 ? "PASS" : "FAIL"); pass = v11 && pass;

    bool v12 = (r.MagicMatches == 1 && r.HandlerMagicRax == 0x1122AA55CC33DD44);
    std::printf("  MagicMatches=1 (0x%llX):     %s\n", r.HandlerMagicRax, v12 ? "PASS" : "FAIL"); pass = v12 && pass;

    bool v13 = (r.FinalExitReason == 0xC);
    std::printf("  FinalExitReason=HLT (0xC):   %s\n", v13 ? "PASS" : "FAIL"); pass = v13 && pass;

    bool v14 = (r.FailureMask == 0);
    std::printf("  FailureMask=0:               %s\n", v14 ? "PASS" : "FAIL"); pass = v14 && pass;

    bool v15 = (r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1);
    std::printf("  VMLAUNCH succeeded:          %s\n", v15 ? "PASS" : "FAIL"); pass = v15 && pass;

    bool v16 = (r.VmxoffSucceeded == 1);
    std::printf("  VMXOFF succeeded:            %s\n", v16 ? "PASS" : "FAIL"); pass = v16 && pass;

    // vCPU after
    APPEX_VCPU_QUERY_STATE vcpuAfter = {};
    CallIoctl(d, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH, NULL, 0, &vcpuAfter, sizeof(vcpuAfter), "QUERY_VCPU_STATE_AFTER");
    bool v17 = (vcpuAfter.AnyVmxOn == 0 && vcpuAfter.AnyLaunched == 0);
    std::printf("  APPEXHyper STOPPED:          %s\n", v17 ? "PASS" : "FAIL"); pass = v17 && pass;

    // Buffer audit (should tolerate tiny/zero buffers without crashing)
    {
        BYTE tiny[1] = {};
        DeviceIoControl(d, IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER, NULL, 0, tiny, 1, NULL, NULL);
        DeviceIoControl(d, IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER, NULL, 0, NULL, 0, NULL, NULL);
        std::printf("  Buffer audit (tiny/zero):    INFO\n");
    }

    CloseHandle(d);
    std::printf("\n=== 4.8U GUEST PAYLOAD TOOLCHAIN %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
