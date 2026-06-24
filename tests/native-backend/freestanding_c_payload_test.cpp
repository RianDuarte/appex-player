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

int main() {
    std::printf("==========================================================\n");
    std::printf(" APPEX 4.8X Freestanding C Guest Payload Test\n");
    std::printf(" IOCTL: 0x867 (reusing sectioned data payload loader)\n");
    std::printf(" Payload: payloads/guest_c/build/payload_48x.apxv\n");
    std::printf(" Serial: XCPMH  Data byte: 'C'\n");
    std::printf("==========================================================\n\n");

    HANDLE d = OpenDriver();
    if (!d) { std::printf("FAIL: cannot open driver\n"); return 1; }
    bool pass = true;

    UCHAR apxv[2048]; DWORD sz;
    HANDLE f = CreateFileA("payloads/guest_c/build/payload_48x.apxv", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!f) { std::printf("FAIL: cannot read payload\n"); CloseHandle(d); return 1; }
    ReadFile(f, apxv, sizeof(apxv), &sz, NULL); CloseHandle(f);
    std::printf("  Loaded .apxv: %lu bytes\n", sz);

    APPEX_48V_SECTIONED_PAYLOAD_RESULT r = {}; DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_48W_SECTIONED_DATA_PAYLOAD, apxv, sz, &r, sizeof(r), &ret, NULL);
    pass = ok && ret == sizeof(r) && pass;
    std::printf("  48W_SECTIONED_DATA_PAYLOAD      ok=%s err=%lu bytes=%lu/%zu\n", ok?"TRUE":"FALSE", ok?0:GetLastError(), ret, sizeof(r));

    std::printf("\n--- Runtime Results ---\n");
    std::printf("  HeaderValid=%llu SectionTableValid=%llu SectionCount=%llu\n", r.HeaderValid, r.SectionTableValid, r.SectionCount);
    std::printf("  TextLoaded=%llu HandlerLoaded=%llu DataLoaded=%llu\n", r.TextLoaded, r.HandlerLoaded, r.DataLoaded);
    std::printf("  DataByteRead=0x%02llX ('%c')\n", r.DataByteRead, (char)r.DataByteRead);
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu\n", r.ExitCount, r.VmresumeCount);

    char serial[17]={}; memcpy(serial, r.SerialBuffer, min(r.SerialBufferLength,16));
    char expSerial[17]={}; memcpy(expSerial, r.ExpectedSerial, min(r.ExpectedSerialLength,16));
    std::printf("  SerialBuffer='%s' ExpectedSerial='%s' SerialMatches=%llu\n", serial, expSerial, r.SerialMatches);
    std::printf("  CpuidExitSeen=%llu RdmsrExitSeen=%llu WrmsrExitSeen=%llu\n", r.CpuidExitSeen, r.RdmsrExitSeen, r.WrmsrExitSeen);
    std::printf("  PageFaultSeen=%llu PageFaultInjected=%llu HandlerReached=%llu\n", r.PageFaultSeen, r.PageFaultInjected, r.PfHandlerReached);
    std::printf("  MagicMatches=%llu FinalExitReason=0x%llX\n", r.MagicMatches, r.FinalExitReason);
    std::printf("  VmxoffSucceeded=%llu FailureMask=0x%llX Flags=0x%llX\n", r.VmxoffSucceeded, r.FailureMask, r.Flags);

    std::printf("\n--- Validations ---\n");
    auto chk = [&](bool c, const char* d) { std::printf("  %-45s %s\n", d, c?"PASS":"FAIL"); pass=c&&pass; };

    chk(r.HeaderValid==1, "HeaderValid=1");
    chk(r.SectionTableValid==1, "SectionTableValid=1");
    chk(r.TextLoaded==1, "TextLoaded=1");
    chk(r.HandlerLoaded==1, "HandlerLoaded=1");
    chk(r.DataLoaded==1, "DataLoaded=1");
    chk(r.DataByteRead=='C', "DataByteRead='C'");
    chk(r.SerialBufferLength==5&&memcmp(r.SerialBuffer,"XCPMH",5)==0, "SerialBuffer=XCPMH");
    chk(r.ExpectedSerialLength==5&&memcmp(r.ExpectedSerial,"XCPMH",5)==0, "ExpectedSerial=XCPMH");
    chk(r.SerialMatches==1, "SerialMatches=1");
    chk(r.CpuidExitSeen==1&&r.CpuidLeaf0Seen==1, "CPUID leaf 0 seen");
    chk(r.RdmsrExitSeen==1&&r.RdmsrIndex==0xC0000080, "RDMSR IA32_EFER");
    chk(r.WrmsrExitSeen==1&&r.WrmsrIndex==0xC0000080, "WRMSR IA32_EFER");
    chk(r.PageFaultSeen==1, "PageFaultSeen=1");
    chk(r.PageFaultInjected==1, "PageFaultInjected=1");
    chk(r.PfLinearAddress==0x7000, "PfLinearAddress=0x7000");
    chk(r.PfHandlerReached==1, "PfHandlerReached=1");
    chk(r.MagicMatches==1&&r.HandlerMagicRax==0x1122AA55CC33DD44, "MagicMatches=1");
    chk(r.FinalExitReason==0xC, "FinalExitReason=HLT");
    chk(r.FailureMask==0, "FailureMask=0");
    chk(r.VmlaunchExecuted==1&&r.VmlaunchSucceeded==1, "VMLAUNCH succeeded");
    chk(r.VmxoffSucceeded==1, "VMXOFF succeeded");
    chk(r.Cr4Original==r.Cr4Restored, "CR4 restored");

    CloseHandle(d);
    std::printf("\n=== 4.8X FREESTANDING C PAYLOAD %s ===\n", pass?"PASS":"FAIL");
    return pass?0:7;
}
