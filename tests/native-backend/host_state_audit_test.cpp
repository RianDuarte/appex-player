#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;
#ifndef STATUS_SUCCESS
#define STATUS_SUCCESS ((NTSTATUS)0L)
#endif

#include "../../driver/appexhyper/inc/appexhyper.h"

static const char* PassFail(bool ok) {
    return ok ? "PASS" : "FAIL";
}

static void PrintHex64(const char* name, UINT64 value) {
    std::printf("  %-28s = 0x%016llX\n", name, value);
}

static void PrintCheck(const char* name, bool ok) {
    std::printf("  [%-4s] %s\n", PassFail(ok), name);
}

int main() {
    std::printf("============================================\n");
    std::printf(" APPEX HOST_STATE_AUDIT_NO_LAUNCH\n");
    std::printf(" one IOCTL, no VMLAUNCH, no VMRESUME\n");
    std::printf("============================================\n\n");

    HANDLE hDriver = CreateFileW(L"\\\\.\\AppexHyper",
        GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hDriver == INVALID_HANDLE_VALUE) {
        std::printf("ERROR: Cannot open driver (GetLastError=%lu)\n", GetLastError());
        return 1;
    }

    APPEX_HOST_STATE_AUDIT audit = {};
    DWORD bytesRet = 0;
    BOOL ok = DeviceIoControl(hDriver,
        IOCTL_APPEX_HOST_STATE_AUDIT_NO_LAUNCH,
        nullptr, 0,
        &audit, sizeof(audit),
        &bytesRet,
        nullptr);

    DWORD lastError = ok ? 0 : GetLastError();
    CloseHandle(hDriver);

    std::printf("IOCTL returned       : %s\n", ok ? "TRUE" : "FALSE");
    std::printf("GetLastError         : %lu\n", lastError);
    std::printf("Bytes returned       : %lu\n", bytesRet);
    std::printf("DriverStatus         : 0x%08lX (%ld)\n", audit.DriverStatus, audit.DriverStatus);
    std::printf("VmInstructionError   : %u\n", audit.VmInstructionError);
    std::printf("TargetProcessor      : %u\n", audit.TargetProcessor);
    std::printf("DidVmxOn             : %u\n", audit.DidVmxOn);
    std::printf("DidVmcsLoad          : %u\n", audit.DidVmcsLoad);
    std::printf("DidSetupControls     : %u\n", audit.DidSetupControls);
    std::printf("DidCleanupVmxOff     : %u\n", audit.DidCleanupVmxOff);
    PrintHex64("ValidationMask", audit.ValidationMask);
    PrintHex64("FailureMask", audit.FailureMask);

    std::printf("\nControls:\n");
    PrintHex64("PinBased", audit.PinBasedCtls);
    PrintHex64("CpuBased", audit.CpuBasedCtls);
    PrintHex64("CpuBased2", audit.CpuBasedCtls2);
    PrintHex64("ExitCtls", audit.ExitCtls);
    PrintHex64("EntryCtls", audit.EntryCtls);

    std::printf("\nRaw CPU values:\n");
    PrintHex64("IA32_FS_BASE", audit.CpuIa32FsBase);
    PrintHex64("IA32_GS_BASE", audit.CpuIa32GsBase);
    PrintHex64("IA32_KERNEL_GS_BASE", audit.CpuIa32KernelGsBase);
    PrintHex64("IA32_EFER", audit.CpuIa32Efer);
    PrintHex64("CR0", audit.CpuCr0);
    PrintHex64("CR3", audit.CpuCr3);
    PrintHex64("CR4", audit.CpuCr4);
    std::printf("  TR selector                  = 0x%04X\n", audit.CpuTrSelector);
    std::printf("  GDTR base/limit              = 0x%016llX / 0x%04X\n",
        audit.CpuGdtr.Base, audit.CpuGdtr.Limit);
    std::printf("  IDTR base/limit              = 0x%016llX / 0x%04X\n",
        audit.CpuIdtr.Base, audit.CpuIdtr.Limit);
    PrintHex64("TSS desc offset", audit.TssDescriptorOffset);
    PrintHex64("TSS desc low", audit.TssDescriptorLow);
    PrintHex64("TSS desc high", audit.TssDescriptorHigh);
    PrintHex64("TR base calculated", audit.HostTrBaseWritten);
    std::printf("  TR limit                     = 0x%08X\n", audit.TssDescriptorLimit);
    std::printf("  TR access rights             = 0x%08X\n", audit.TssDescriptorAccessRights);

    std::printf("\nHost VMCS written/readback:\n");
    PrintHex64("HOST_CR0 written", audit.HostCr0Written);
    PrintHex64("HOST_CR0 readback", audit.HostCr0Readback);
    PrintHex64("HOST_CR3 written", audit.HostCr3Written);
    PrintHex64("HOST_CR3 readback", audit.HostCr3Readback);
    PrintHex64("HOST_CR4 written", audit.HostCr4Written);
    PrintHex64("HOST_CR4 readback", audit.HostCr4Readback);
    PrintHex64("HOST_FS_BASE written", audit.HostFsBaseWritten);
    PrintHex64("HOST_FS_BASE readback", audit.HostFsBaseReadback);
    PrintHex64("HOST_GS_BASE written", audit.HostGsBaseWritten);
    PrintHex64("HOST_GS_BASE readback", audit.HostGsBaseReadback);
    PrintHex64("HOST_TR_BASE written", audit.HostTrBaseWritten);
    PrintHex64("HOST_TR_BASE readback", audit.HostTrBaseReadback);
    PrintHex64("HOST_GDTR_BASE written", audit.HostGdtrBaseWritten);
    PrintHex64("HOST_GDTR_BASE readback", audit.HostGdtrBaseReadback);
    PrintHex64("HOST_IDTR_BASE written", audit.HostIdtrBaseWritten);
    PrintHex64("HOST_IDTR_BASE readback", audit.HostIdtrBaseReadback);
    PrintHex64("HOST_IA32_EFER written", audit.HostIa32EferWritten);
    PrintHex64("HOST_IA32_EFER readback", audit.HostIa32EferReadback);
    PrintHex64("HOST_RSP written", audit.HostRspWritten);
    PrintHex64("HOST_RSP readback", audit.HostRspReadback);
    PrintHex64("HOST_RIP written", audit.HostRipWritten);
    PrintHex64("HOST_RIP readback", audit.HostRipReadback);

    std::printf("\nSelectors written/readback:\n");
    std::printf("  CS 0x%04X -> 0x%04X\n", audit.HostCsSelectorWritten, audit.HostCsSelectorReadback);
    std::printf("  SS 0x%04X -> 0x%04X\n", audit.HostSsSelectorWritten, audit.HostSsSelectorReadback);
    std::printf("  DS 0x%04X -> 0x%04X\n", audit.HostDsSelectorWritten, audit.HostDsSelectorReadback);
    std::printf("  ES 0x%04X -> 0x%04X\n", audit.HostEsSelectorWritten, audit.HostEsSelectorReadback);
    std::printf("  FS 0x%04X -> 0x%04X\n", audit.HostFsSelectorWritten, audit.HostFsSelectorReadback);
    std::printf("  GS 0x%04X -> 0x%04X\n", audit.HostGsSelectorWritten, audit.HostGsSelectorReadback);
    std::printf("  TR 0x%04X -> 0x%04X\n", audit.HostTrSelectorWritten, audit.HostTrSelectorReadback);

    std::printf("\nValidation:\n");
    PrintCheck("Controls PinBased present", audit.DidSetupControls != 0);
    PrintCheck("Controls CpuBased present", audit.DidSetupControls != 0);
    PrintCheck("Controls CpuBased2 present", audit.DidSetupControls != 0);
    PrintCheck("Controls ExitCtls present", audit.DidSetupControls != 0);
    PrintCheck("Controls EntryCtls present", audit.DidSetupControls != 0);
    PrintCheck("HOST_CR0 == current CR0", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_CR0) != 0);
    PrintCheck("HOST_CR3 == current CR3", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_CR3) != 0);
    PrintCheck("HOST_CR4 == current CR4", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_CR4) != 0);
    PrintCheck("HOST_FS_BASE == IA32_FS_BASE", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_FS_BASE) != 0);
    PrintCheck("HOST_GS_BASE == IA32_GS_BASE non-zero", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_GS_BASE) != 0);
    PrintCheck("HOST_TR_BASE valid", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_TR_BASE) != 0);
    PrintCheck("HOST_GDTR_BASE == SGDT", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_GDTR_BASE) != 0);
    PrintCheck("HOST_IDTR_BASE == SIDT", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_IDTR_BASE) != 0);
    PrintCheck("HOST_IA32_EFER valid", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_EFER) != 0);
    PrintCheck("HOST_RSP/HOST_RIP valid", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_RSP_RIP) != 0);
    PrintCheck("HOST selectors coherent", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_HOST_SELECTORS) != 0);
    PrintCheck("NO_LAUNCH marker", (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_NO_LAUNCH) != 0);

    bool pass = ok &&
        audit.DriverStatus == STATUS_SUCCESS &&
        audit.FailureMask == 0 &&
        (audit.ValidationMask & APPEX_HOST_AUDIT_VALID_NO_LAUNCH) != 0;

    std::printf("\nAUDIT RESULT: %s\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 2;
}
