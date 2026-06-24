#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver() {
    return CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

static bool ReadFileBytes(const char* path, UCHAR* buf, DWORD bufSize, DWORD* outSize) {
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    BOOL ok = ReadFile(f, buf, bufSize, outSize, NULL); CloseHandle(f);
    return ok;
}

int main() {
    std::printf("==========================================================\n");
    std::printf(" APPEX 4.8W Sectioned Data Payload Test\n");
    std::printf(" IOCTL: 0x867 / IOCTL_APPEX_48W_SECTIONED_DATA_PAYLOAD\n");
    std::printf(" Expected serial: WDCMH  Data byte: 'D'\n");
    std::printf("==========================================================\n\n");

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) { std::printf("FAIL: cannot open driver\n"); return 1; }
    bool pass = true;

    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};
    {
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_GET_VERSION, NULL, 0, &ver, sizeof(ver), &ret, NULL);
        std::printf("  GET_VERSION ok=%s ret=%lu\n", ok ? "TRUE" : "FALSE", ret); pass = ok && pass;
    }
    {
        DWORD ret = 0;
        BOOL ok = DeviceIoControl(d, IOCTL_APPEX_GET_CAPABILITIES, NULL, 0, &caps, sizeof(caps), &ret, NULL);
        std::printf("  GET_CAPABILITIES ok=%s ret=%lu\n", ok ? "TRUE" : "FALSE", ret); pass = ok && pass;
    }

    UCHAR apxvBuf[2048];
    DWORD apxvSize = 0;
    if (!ReadFileBytes("payloads/guest_sectioned/build/payload_48w.apxv", apxvBuf, sizeof(apxvBuf), &apxvSize)) {
        std::printf("FAIL: Cannot read payload .apxv\n"); CloseHandle(d); return 1;
    }
    std::printf("  Loaded .apxv: %lu bytes\n", apxvSize);

    APPEX_48V_SECTIONED_PAYLOAD_RESULT r = {};
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_48W_SECTIONED_DATA_PAYLOAD, apxvBuf, apxvSize, &r, sizeof(r), &ret, NULL);
    pass = ok && ret == sizeof(r) && pass;
    std::printf("  48W_SECTIONED_DATA_PAYLOAD                ok=%s err=%lu bytes=%lu/%zu\n",
                ok ? "TRUE" : "FALSE", ok ? 0 : GetLastError(), ret, sizeof(r));

    std::printf("\n--- Runtime Results ---\n");
    std::printf("  HeaderValid=%llu SectionTableValid=%llu SectionCount=%llu\n", r.HeaderValid, r.SectionTableValid, r.SectionCount);
    std::printf("  TextLoaded=%llu HandlerLoaded=%llu DataLoaded=%llu\n", r.TextLoaded, r.HandlerLoaded, r.DataLoaded);
    std::printf("  DataSectionGpa=0x%llX DataSectionSize=%llu DataSectionChecksum=%llu\n", r.DataSectionGpa, r.DataSectionSize, r.DataSectionChecksum);
    std::printf("  DataByteRead=0x%02llX ('%c') DataValidationPass=%llu\n", r.DataByteRead, (char)r.DataByteRead, r.DataValidationPass);
    std::printf("  EntryGpa=0x%llX HandlerGpa=0x%llX\n", r.EntryGpa, r.HandlerGpa);
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);

    char serial[17] = {}; memcpy(serial, r.SerialBuffer, min(r.SerialBufferLength, 16));
    char expSerial[17] = {}; memcpy(expSerial, r.ExpectedSerial, min(r.ExpectedSerialLength, 16));
    std::printf("  SerialBuffer='%s' ExpectedSerial='%s' SerialMatches=%llu\n", serial, expSerial, r.SerialMatches);
    std::printf("  CpuidExitSeen=%llu RdmsrExitSeen=%llu WrmsrExitSeen=%llu\n", r.CpuidExitSeen, r.RdmsrExitSeen, r.WrmsrExitSeen);
    std::printf("  PageFaultSeen=%llu PageFaultInjected=%llu PfLinearAddress=0x%llX\n", r.PageFaultSeen, r.PageFaultInjected, r.PfLinearAddress);
    std::printf("  PfHandlerReached=%llu MagicMatches=%llu\n", r.PfHandlerReached, r.MagicMatches);
    std::printf("  FinalExitReason=0x%llX VmxoffSucceeded=%llu\n", r.FinalExitReason, r.VmxoffSucceeded);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);
    std::printf("  DataByteRead=%c (char)\n", (char)r.DataByteRead);

    std::printf("\n--- Validations ---\n");
    auto chk = [&](bool cond, const char* desc) { std::printf("  %-45s %s\n", desc, cond ? "PASS" : "FAIL"); pass = cond && pass; };

    chk(r.HeaderValid == 1, "HeaderValid=1");
    chk(r.SectionTableValid == 1, "SectionTableValid=1");
    chk(r.SectionCount >= 3, "SectionCount >=3");
    chk(r.TextLoaded == 1, "TextLoaded=1");
    chk(r.HandlerLoaded == 1, "HandlerLoaded=1");
    chk(r.DataLoaded == 1, "DataLoaded=1");
    chk(r.DataSectionGpa == 0x0200, "DataSectionGpa=0x0200");
    chk(r.DataSectionSize > 0, "DataSectionSize >0");
    chk(r.DataValidationPass == 1, "DataValidationPass=1");
    chk(r.DataByteRead == 'D', "DataByteRead='D'");
    chk(r.SerialBufferLength == 5 && memcmp(r.SerialBuffer, "WDCMH", 5) == 0, "SerialBuffer=WDCMH");
    chk(r.ExpectedSerialLength == 5 && memcmp(r.ExpectedSerial, "WDCMH", 5) == 0, "ExpectedSerial=WDCMH");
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
    std::printf("\n=== 4.8W SECTIONED DATA PAYLOAD %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
