#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstdint>

typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver() {
    return CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE,
                       0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

static bool CallIoctl(HANDLE d, DWORD code, void* out, DWORD outLen, const char* label) {
    DWORD bytes = 0;
    SetLastError(0);
    BOOL ok = DeviceIoControl(d, code, NULL, 0, out, outLen, &bytes, NULL);
    DWORD err = GetLastError();
    std::printf("%-48s ok=%s err=%lu bytes=%lu/%lu\n",
                label, ok ? "TRUE" : "FALSE", err, bytes, outLen);
    return ok && bytes == outLen;
}

static unsigned long long HashFileFnv64(const char* path) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) return 0;

    unsigned long long hash = 1469598103934665603ULL;
    unsigned char buffer[4096];
    for (;;) {
        size_t got = fread(buffer, 1, sizeof(buffer), f);
        for (size_t i = 0; i < got; ++i) {
            hash ^= buffer[i];
            hash *= 1099511628211ULL;
        }
        if (got < sizeof(buffer)) break;
    }
    fclose(f);
    return hash;
}

static void WriteLastRuntimeState(const APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT& r, bool ioctlOk) {
    CreateDirectoryA("C:\\APPEXTest", NULL);
    CreateDirectoryA("C:\\APPEXTest\\logs", NULL);

    FILE* f = nullptr;
    if (fopen_s(&f, "C:\\APPEXTest\\logs\\last_runtime_state.json", "wb") != 0 || !f) {
        return;
    }

    SYSTEMTIME st = {};
    GetSystemTime(&st);
    unsigned long long driverHash = HashFileFnv64("C:\\APPEXTest\\appexhyper.sys");
    bool blocked = (r.FailureMask & APPEX_48R_FAIL_AUTOFORENSICS_BLOCKED) != 0;
    bool passed = ioctlOk && !blocked && r.FailureMask == 0 &&
                  (r.Flags & APPEX_48R_FLAG_FINAL_PASS) != 0;

    std::fprintf(f,
        "{\n"
        "  \"IOCTL\": \"0x857\",\n"
        "  \"phase\": \"4.8R\",\n"
        "  \"runtimeName\": \"Minimal Guest Kernel Harness With Serial And Exceptions\",\n"
        "  \"driverHashFnv64\": \"0x%016llX\",\n"
        "  \"exits\": %llu,\n"
        "  \"vmresumeCount\": %llu,\n"
        "  \"failureMask\": \"0x%llX\",\n"
        "  \"flags\": \"0x%llX\",\n"
        "  \"statusFinal\": \"%s\",\n"
        "  \"timestamp\": \"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ\",\n"
        "  \"runtimePassed\": %s,\n"
        "  \"runtimeBlocked\": %s,\n"
        "  \"nextRuntimeBlocked\": %s\n"
        "}\n",
        driverHash,
        r.ExitCount,
        r.VmresumeCount,
        r.FailureMask,
        r.Flags,
        blocked ? "BLOCKED" : (passed ? "PASS" : "FAIL"),
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
        passed ? "true" : "false",
        blocked ? "true" : "false",
        blocked ? "true" : "false");

    fclose(f);
}

int main() {
    DWORD ioctl = IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS;
    DWORD functionCode = (ioctl >> 2) & 0xFFF;

    std::printf("============================================================\n");
    std::printf(" APPEX 4.8R Minimal Guest Kernel Harness Test\n");
    std::printf(" Using IOCTL: 0x%03lX / IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS\n", functionCode);
    std::printf(" Expected serial: BPH\n");
    std::printf(" Expected flow: OUT B -> CPUID -> RDMSR -> WRMSR -> OUT P -> #PF inject -> OUT H -> HLT\n");
    std::printf(" Max VMLAUNCH=1 Max VMRESUME=8\n");
    std::printf("============================================================\n\n");

    if (functionCode != 0x857 || ((IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT >> 2) & 0xFFF) == 0x857) {
        std::printf("FAIL: unexpected IOCTL encoding 0x%lX (expected 0x857)\n", functionCode);
        return 2;
    }

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver err=%lu\n", GetLastError());
        return 1;
    }

    bool pass = true;
    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};
    pass = CallIoctl(d, IOCTL_APPEX_GET_VERSION, &ver, sizeof(ver), "GET_VERSION") && pass;
    pass = CallIoctl(d, IOCTL_APPEX_GET_CAPABILITIES, &caps, sizeof(caps), "GET_CAPABILITIES") && pass;

    APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT r = {};
    bool ok = CallIoctl(d, ioctl, &r, sizeof(r), "48R_MINIMAL_GUEST_KERNEL_HARNESS");
    pass = ok && pass;
    WriteLastRuntimeState(r, ok);

    char serial[17] = {};
    for (UINT64 i = 0; i < r.SerialBufferLength && i < 16; ++i) {
        serial[i] = static_cast<char>(r.SerialBuffer[i]);
    }

    std::printf("\n--- Results ---\n");
    std::printf("  VmlaunchExecuted=%llu VmlaunchSucceeded=%llu\n", r.VmlaunchExecuted, r.VmlaunchSucceeded);
    std::printf("  ExitCount=%llu VmresumeCount=%llu MaxVmresumeLimit=%llu\n",
                r.ExitCount, r.VmresumeCount, r.MaxVmresumeLimit);
    std::printf("  SerialBufferLength=%llu Serial=\"%s\"\n", r.SerialBufferLength, serial);
    std::printf("  CPUID seen=%llu leaf0=%llu\n", r.CpuidExitSeen, r.CpuidLeaf0Seen);
    std::printf("  RDMSR seen=%llu index=0x%llX value=0x%llX\n",
                r.RdmsrExitSeen, r.RdmsrIndex, r.RdmsrValue);
    std::printf("  WRMSR seen=%llu index=0x%llX value=0x%llX\n",
                r.WrmsrExitSeen, r.WrmsrIndex, r.WrmsrValue);
    std::printf("  PageFaultSeen=%llu PageFaultInjected=%llu PfLinearAddress=0x%llX\n",
                r.PageFaultSeen, r.PageFaultInjected, r.PfLinearAddress);
    std::printf("  VmExitIntrInfo=0x%llX VmExitIntrErrorCode=0x%llX\n",
                r.VmExitIntrInfo, r.VmExitIntrErrorCode);
    std::printf("  VmEntryIntrInfo=0x%llX VmEntryExceptionErrorCode=0x%llX\n",
                r.VmEntryIntrInfo, r.VmEntryExceptionErrorCode);
    std::printf("  PfHandlerReached=%llu HandlerMagicRax=0x%llX ExpectedMagicRax=0x%llX MagicMatches=%llu\n",
                r.PfHandlerReached, r.HandlerMagicRax, r.ExpectedMagicRax, r.MagicMatches);
    std::printf("  FinalExitReason=0x%llX Basic=0x%llX FinalGuestRip=0x%llX\n",
                r.FinalExitReason, r.FinalExitReasonBasic, r.FinalGuestRip);
    std::printf("  VmErrLaunch=%llu VmErrResume=%llu VmxoffSucceeded=%llu\n",
                r.VmInstructionErrorAfterLaunch, r.VmInstructionErrorAfterResume, r.VmxoffSucceeded);
    std::printf("  Cr4Original=0x%llX Cr4Restored=0x%llX\n", r.Cr4Original, r.Cr4Restored);
    std::printf("  FailureMask=0x%llX Flags=0x%llX\n", r.FailureMask, r.Flags);

    std::printf("\n--- Exit table ---\n");
    for (UINT64 i = 0; i < r.ExitCount && i < APPEX_48R_MAX_EXITS; ++i) {
        std::printf("  #%llu reason=0x%llX basic=0x%llX rip=0x%llX len=%llu qual=0x%llX\n",
                    i + 1, r.ExitReason[i], r.ExitReasonBasic[i], r.GuestRip[i],
                    r.ExitInstructionLength[i], r.ExitQualification[i]);
    }

    std::printf("\n--- Validations ---\n");
    bool v1 = r.VmlaunchExecuted == 1 && r.VmlaunchSucceeded == 1;
    std::printf("  VMLAUNCH succeeded: %s\n", v1 ? "PASS" : "FAIL"); pass = v1 && pass;
    bool v2 = r.ExitCount > 1 && r.ExitCount == 8;
    std::printf("  ExitCount=8: %s\n", v2 ? "PASS" : "FAIL"); pass = v2 && pass;
    bool v3 = r.SerialBufferLength == 3 && r.SerialBuffer[0] == 'B' &&
              r.SerialBuffer[1] == 'P' && r.SerialBuffer[2] == 'H';
    std::printf("  SerialBuffer contains BPH: %s\n", v3 ? "PASS" : "FAIL"); pass = v3 && pass;
    bool v4 = r.CpuidExitSeen == 1 && r.CpuidLeaf0Seen == 1;
    std::printf("  CPUID leaf 0 seen: %s\n", v4 ? "PASS" : "FAIL"); pass = v4 && pass;
    bool v5 = r.RdmsrExitSeen == 1 && r.RdmsrIndex == 0xC0000080ULL && r.RdmsrValue == 0xD01ULL;
    std::printf("  RDMSR IA32_EFER seen: %s\n", v5 ? "PASS" : "FAIL"); pass = v5 && pass;
    bool v6 = r.WrmsrExitSeen == 1 && r.WrmsrIndex == 0xC0000080ULL && r.WrmsrValue == 0xD01ULL;
    std::printf("  WRMSR IA32_EFER seen: %s\n", v6 ? "PASS" : "FAIL"); pass = v6 && pass;
    bool v7 = r.PageFaultSeen == 1 && r.PageFaultInjected == 1 && r.PfLinearAddress == 0x7000ULL;
    std::printf("  #PF seen/injected at 0x7000: %s\n", v7 ? "PASS" : "FAIL"); pass = v7 && pass;
    bool v8 = r.PfHandlerReached == 1 && r.MagicMatches == 1;
    std::printf("  Handler reached and magic matches: %s\n", v8 ? "PASS" : "FAIL"); pass = v8 && pass;
    bool v9 = r.FinalExitReasonBasic == 0xC;
    std::printf("  Final exit HLT: %s\n", v9 ? "PASS" : "FAIL"); pass = v9 && pass;
    bool v10 = r.VmresumeCount <= r.MaxVmresumeLimit && r.VmresumeCount == 7;
    std::printf("  VMRESUME count=7 within limit: %s\n", v10 ? "PASS" : "FAIL"); pass = v10 && pass;
    bool v11 = r.VmxoffSucceeded == 1 && r.Cr4Restored == r.Cr4Original;
    std::printf("  VMXOFF succeeded and CR4 restored: %s\n", v11 ? "PASS" : "FAIL"); pass = v11 && pass;
    bool v12 = r.FailureMask == 0;
    std::printf("  FailureMask=0: %s\n", v12 ? "PASS" : "FAIL"); pass = v12 && pass;
    bool v13 = (r.Flags & APPEX_48R_FLAG_FINAL_PASS) != 0;
    std::printf("  FLAG_FINAL_PASS set: %s\n", v13 ? "PASS" : "FAIL"); pass = v13 && pass;

    CloseHandle(d);
    std::printf("\n=== 4.8R MINIMAL GUEST KERNEL HARNESS %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
