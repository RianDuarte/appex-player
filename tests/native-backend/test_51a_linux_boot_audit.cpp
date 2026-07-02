// test_51a_linux_boot_audit.cpp - 5.1A-LINUX-BOOT-AUDIT1: Linux boot audit
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

int main() {
    printf("=== 5.1A-LINUX-BOOT-AUDIT1: Linux bzImage Boot Requirements Audit ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    APPEX_51A_LINUX_BOOT_AUDIT_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51A_LINUX_BOOT_AUDIT, NULL, 0, &r, sizeof(r), &ret, NULL);
    if (!ok) { printf("FAIL: IOCTL err=%d\n", GetLastError()); CloseHandle(d); return 1; }

    printf("StructMagic=0x%016llX\n", r.StructMagic);
    printf("StructSize=%llu\n", r.StructSize);
    printf("Version=%llu\n", r.Version);
    printf("AuditOnly=%llu RuntimeExecuted=%llu VmlaunchExecuted=%llu\n",
        r.AuditOnly, r.RuntimeExecuted, r.VmlaunchExecuted);
    printf("FailureMask=0x%016llX\n", r.FailureMask);

    printf("\n--- Baseline ---\n");
    printf("CurrentStablePhase=0x%03llX (%s)\n", r.CurrentStablePhase,
        r.CurrentStablePhase == 0x50D ? "5.0D" : "UNKNOWN");
    printf("CurrentStableRuntime=0x%04llX\n", r.CurrentStableRuntime);
    printf("CurrentStableSerial='");
    for (int i = 0; i < 32 && r.CurrentStableSerial[i] != 0; i++)
        printf("%c", r.CurrentStableSerial[i]);
    printf("'\n");
    printf("StableBaselineOk=%llu RollbackRuntime=0x%04llX RollbackAvailable=%llu\n",
        r.StableBaselineOk, r.RollbackRuntime, r.RollbackAvailable);
    printf("UnsafeRuntimeBlocked=%llu\n", r.UnsafeRuntimeBlocked);

    printf("\n--- Linux Boot Protocol Requirements ---\n");
    printf("BzImageLoader=%llu BootParams=%llu ZeroPage=%llu Cmdline=%llu\n",
        r.BzImageLoaderRequired, r.LinuxBootParamsRequired, r.ZeroPageRequired, r.CmdlineRequired);
    printf("Initrd(opt)=%llu E820=%llu SetupHdr=%llu RealMode=%llu\n",
        r.InitrdOptional, r.E820Required, r.SetupHeaderRequired, r.RealModeSetupRequired);
    printf("ProtectedModeEntry=%llu LongModeTransition=%llu\n",
        r.ProtectedModeEntryRequired, r.LongModeTransitionRequired);

    printf("\n--- Guest Memory Plan ---\n");
    printf("RamMin=%llu bytes (%llu MiB)  RamRec=%llu bytes (%llu MiB)\n",
        r.GuestRamMinimumBytes, r.GuestRamMinimumBytes / 1048576,
        r.GuestRamRecommendedBytes, r.GuestRamRecommendedBytes / 1048576);
    printf("KernelLoadGpa=0x%08llX  BootParamsGpa=0x%08llX\n",
        r.KernelLoadGpa, r.BootParamsGpa);
    printf("CmdlineGpa=0x%08llX  InitrdLoadGpa=0x%08llX\n",
        r.CmdlineGpa, r.InitrdLoadGpa);
    printf("E820TableGpa=0x%08llX  AcpiBaseGpa=0x%08llX\n",
        r.E820TableGpa, r.AcpiBaseGpa);
    printf("LapicBaseGpa=0x%08llX  IoapicBaseGpa=0x%08llX\n",
        r.LapicBaseGpa, r.IoapicBaseGpa);

    printf("\n--- Current APPEXHyper Support ---\n");
    printf("VMX=%llu EPT=%llu LongMode=%llu Serial=%llu HLT=%llu\n",
        r.VmxSupported, r.EptSupported, r.LongModeGuestSupported,
        r.SerialSupported, r.HltExitSupported);
    printf("LAPIC Timer=%llu EOI=%llu ACPI=%llu MADT=%llu\n",
        r.LapicTimerSupported, r.LapicEoiSupported,
        r.AcpiSyntheticSupported, r.MadtSupported);
    printf("IOAPIC MMIO=%llu PIT=%llu PIC=%llu\n",
        r.IoapicMmioSupported, r.PitSupported, r.PicSupported);

    printf("\n--- Missing Requirements ---\n");
    printf("GuestRAMExpansion=%llu bzImageParser=%llu BootParams=%llu E820=%llu\n",
        r.GuestRamExpansionNeeded, r.BzImageParserNeeded,
        r.BootParamsBuilderNeeded, r.E820BuilderNeeded);
    printf("Cmdline=%llu Initrd=%llu EarlyConsole=%llu\n",
        r.CmdlineBuilderNeeded, r.InitrdLoaderNeeded, r.EarlyConsolePlanNeeded);
    printf("LinuxExceptionHandling=%llu MSRCoverage=%llu CPUIDCoverage=%llu\n",
        r.LinuxExceptionHandlingNeeded, r.LinuxMsrCoverageNeeded,
        r.LinuxCpuidCoverageNeeded);
    printf("IOPortCoverage=%llu PCI=%llu Storage=%llu FB=%llu Virtio=%llu\n",
        r.LinuxIoPortCoverageNeeded, r.LinuxPciNeeded,
        r.LinuxStorageNeeded, r.LinuxFramebufferNeeded, r.LinuxVirtioNeeded);

    printf("\n--- Risk Flags ---\n");
    printf("DoNotBootLinuxYet=%llu  RequiresNextAudit=%llu  MemExpansion=%llu  DeviceModeling=%llu\n",
        r.DoNotBootLinuxYet, r.RequiresNextAuditPhase,
        r.RequiresMemoryExpansion, r.RequiresDeviceModeling);

    // Validation
    printf("\n=== VALIDATION ===\n");
    int pass = 1;
    auto chk = [&](const char* label, int cond) { if (!cond) { printf("FAIL: %s\n", label); pass = 0; } };

    chk("StructMagic", r.StructMagic == APPEX_51A_LINUX_BOOT_AUDIT_MAGIC);
    chk("StructSize", r.StructSize == sizeof(r));
    chk("Version", r.Version == APPEX_51A_LINUX_BOOT_AUDIT_VERSION);
    chk("AuditOnly==1", r.AuditOnly == 1);
    chk("RuntimeExecuted==0", r.RuntimeExecuted == 0);
    chk("VmlaunchExecuted==0", r.VmlaunchExecuted == 0);
    chk("FailureMask==0", r.FailureMask == 0);
    chk("StableBaselineOk==1", r.StableBaselineOk == 1);
    chk("CurrentStablePhase==0x50D", r.CurrentStablePhase == 0x50D);
    chk("CurrentStableRuntime==0x8B4", r.CurrentStableRuntime == 0x8B4);
    chk("RollbackRuntime==0x8B2", r.RollbackRuntime == 0x8B2);
    chk("RollbackAvailable==1", r.RollbackAvailable == 1);
    chk("UnsafeRuntimeBlocked==1", r.UnsafeRuntimeBlocked == 1);

    chk("VmxSupported==1", r.VmxSupported == 1);
    chk("EptSupported==1", r.EptSupported == 1);
    chk("LongModeGuestSupported==1", r.LongModeGuestSupported == 1);
    chk("SerialSupported==1", r.SerialSupported == 1);
    chk("HltExitSupported==1", r.HltExitSupported == 1);
    chk("LapicTimerSupported==1", r.LapicTimerSupported == 1);
    chk("LapicEoiSupported==1", r.LapicEoiSupported == 1);
    chk("AcpiSyntheticSupported==1", r.AcpiSyntheticSupported == 1);
    chk("MadtSupported==1", r.MadtSupported == 1);

    chk("DoNotBootLinuxYet==1", r.DoNotBootLinuxYet == 1);
    chk("RequiresNextAuditPhase==1", r.RequiresNextAuditPhase == 1);
    chk("GuestRamExpansionNeeded==1", r.GuestRamExpansionNeeded == 1);
    chk("BzImageParserNeeded==1", r.BzImageParserNeeded == 1);
    chk("BootParamsBuilderNeeded==1", r.BootParamsBuilderNeeded == 1);
    chk("E820BuilderNeeded==1", r.E820BuilderNeeded == 1);

    printf("\n");
    if (pass) printf(">>> 5.1A-LINUX-BOOT-AUDIT1 PASS <<<\n");
    else printf(">>> 5.1A-LINUX-BOOT-AUDIT1 FAIL <<<\n");

    CloseHandle(d);
    return pass ? 0 : 1;
}
