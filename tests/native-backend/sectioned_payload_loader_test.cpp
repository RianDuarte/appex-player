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

static bool CallIoctl(HANDLE d, DWORD code, void* in, DWORD inLen, void* out, DWORD outLen, const char* label) {
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, code, in, inLen, out, outLen, &ret, NULL);
    std::printf("  %-50s ok=%s err=%lu bytes=%lu/%lu\n", label,
                ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), ret, outLen);
    return ok && ret == outLen;
}

static bool ReadFileBytes(const char* path, UCHAR* buf, DWORD bufSize, DWORD* outSize) {
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    BOOL ok = ReadFile(f, buf, bufSize, outSize, NULL);
    CloseHandle(f);
    return ok;
}

int main() {
    std::printf("==========================================================\n");
    std::printf(" APPEX 4.8V Sectioned Guest Payload Test\n");
    std::printf(" IOCTL: 0x865 / IOCTL_APPEX_48V_SECTIONED_PAYLOAD_LOADER\n");
    std::printf(" Expected serial: VCMH\n");
    std::printf("==========================================================\n\n");

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) { std::printf("FAIL: cannot open driver\n"); return 1; }
    bool pass = true;

    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};
    pass = CallIoctl(d, IOCTL_APPEX_GET_VERSION, NULL, 0, &ver, sizeof(ver), "GET_VERSION") && pass;
    pass = CallIoctl(d, IOCTL_APPEX_GET_CAPABILITIES, NULL, 0, &caps, sizeof(caps), "GET_CAPABILITIES") && pass;

    UCHAR apxvBuf[2048];
    DWORD apxvSize = 0;
    if (!ReadFileBytes("payloads/guest_sectioned/build/payload_48v.apxv", apxvBuf, sizeof(apxvBuf), &apxvSize)) {
        std::printf("FAIL: Cannot read payload .apxv\n"); CloseHandle(d); return 1;
    }
    std::printf("  Loaded .apxv: %lu bytes\n", apxvSize);

    APPEX_48V_SECTIONED_PAYLOAD_RESULT r = {};
    bool ok = CallIoctl(d, IOCTL_APPEX_48V_SECTIONED_PAYLOAD_LOADER,
                        apxvBuf, apxvSize, &r, sizeof(r), "48V_SECTIONED_PAYLOAD_LOADER");
    pass = ok && pass;

    std::printf("\n--- Runtime Results ---\n");
    std::printf("  HeaderValid=%llu SectionTableValid=%llu SectionCount=%llu\n",
                r.HeaderValid, r.SectionTableValid, r.SectionCount);
    std::printf("  TextLoaded=%llu HandlerLoaded=%llu EntryGpa=0x%llX HandlerGpa=0x%llX\n",
                r.TextLoaded, r.HandlerLoaded, r.EntryGpa, r.HandlerGpa);
    std::printf("  ChecksumMatches=%llu\n", r.ChecksumMatches);
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);

    char serial[17] = {}; memcpy(serial, r.SerialBuffer, min(r.SerialBufferLength, 16));
    char expSerial[17] = {}; memcpy(expSerial, r.ExpectedSerial, min(r.ExpectedSerialLength, 16));
    std::printf("  SerialBuffer='%s' (len=%llu) ExpectedSerial='%s' SerialMatches=%llu\n",
                serial, r.SerialBufferLength, expSerial, r.SerialMatches);

    std::printf("  CpuidExitSeen=%llu CpuidLeaf0Seen=%llu\n", r.CpuidExitSeen, r.CpuidLeaf0Seen);
    std::printf("  RdmsrExitSeen=%llu RdmsrIndex=0x%llX RdmsrValue=0x%llX\n",
                r.RdmsrExitSeen, r.RdmsrIndex, r.RdmsrValue);
    std::printf("  WrmsrExitSeen=%llu WrmsrIndex=0x%llX WrmsrValue=0x%llX\n",
                r.WrmsrExitSeen, r.WrmsrIndex, r.WrmsrValue);
    std::printf("  PageFaultSeen=%llu PageFaultInjected=%llu PfLinearAddress=0x%llX\n",
                r.PageFaultSeen, r.PageFaultInjected, r.PfLinearAddress);
    std::printf("  PfHandlerReached=%llu HandlerMagicRax=0x%llX MagicMatches=%llu\n",
                r.PfHandlerReached, r.HandlerMagicRax, r.MagicMatches);
    std::printf("  FinalExitReason=0x%llX FinalGuestRip=0x%llX\n", r.FinalExitReason, r.FinalGuestRip);
    std::printf("  VmxoffSucceeded=%llu\n", r.VmxoffSucceeded);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    std::printf("\n--- Validations ---\n");
    auto chk = [&](bool cond, const char* desc) { std::printf("  %-40s %s\n", desc, cond ? "PASS" : "FAIL"); pass = cond && pass; };

    chk(r.HeaderValid == 1, "HeaderValid=1");
    chk(r.SectionTableValid == 1, "SectionTableValid=1");
    chk(r.SectionCount >= 2, "SectionCount >=2");
    chk(r.TextLoaded == 1, "TextLoaded=1");
    chk(r.HandlerLoaded == 1, "HandlerLoaded=1");
    chk(r.ChecksumMatches == 1, "ChecksumMatches=1");
    chk(r.SerialBufferLength == 4 && memcmp(r.SerialBuffer, "VCMH", 4) == 0, "SerialBuffer=VCMH");
    chk(r.ExpectedSerialLength == 4 && memcmp(r.ExpectedSerial, "VCMH", 4) == 0, "ExpectedSerial=VCMH");
    chk(r.SerialMatches == 1, "SerialMatches=1");
    chk(r.CpuidExitSeen == 1 && r.CpuidLeaf0Seen == 1, "CPUID leaf 0 seen");
    chk(r.RdmsrExitSeen == 1 && r.RdmsrIndex == 0xC0000080, "RDMSR IA32_EFER seen");
    chk(r.WrmsrExitSeen == 1 && r.WrmsrIndex == 0xC0000080, "WRMSR IA32_EFER seen");
    chk(r.PageFaultSeen == 1, "PageFaultSeen=1");
    chk(r.PageFaultInjected == 1, "PageFaultInjected=1");
    chk(r.PfLinearAddress == 0x7000, "PfLinearAddress=0x7000");
    chk(r.PfHandlerReached == 1, "PfHandlerReached=1");
    chk(r.MagicMatches == 1 && r.HandlerMagicRax == 0x1122AA55CC33DD44, "MagicMatches=1");
    chk(r.FinalExitReason == 0xC, "FinalExitReason=HLT");
    chk(r.FailureMask == 0, "FailureMask=0");
    chk(r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1, "VMLAUNCH succeeded");
    chk(r.VmxoffSucceeded == 1, "VMXOFF succeeded");
    chk(r.Cr4Original == r.Cr4Restored, "CR4 restored");

    CloseHandle(d);
    std::printf("\n=== 4.8V SECTIONED PAYLOAD %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
