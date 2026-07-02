// test_51c_bootparams_audit.cpp - 5.1C-BOOTPARAMS1
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

int main() {
    printf("=== 5.1C-BOOTPARAMS1: Linux boot_params / Zero Page Builder Audit ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    APPEX_51C_BOOTPARAMS_AUDIT_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51C_BOOTPARAMS_AUDIT, NULL, 0, &r, sizeof(r), &ret, NULL);
    if (!ok) { printf("FAIL: IOCTL err=%d\n", GetLastError()); CloseHandle(d); return 1; }

    printf("StructMagic=0x%016llX\n", r.StructMagic);
    printf("StructSize=%llu Version=%llu\n", r.StructSize, r.Version);
    printf("AuditOnly=%llu Runtime=%llu Vmlaunch=%llu FailureMask=0x%llX\n",
        r.AuditOnly, r.RuntimeExecuted, r.VmlaunchExecuted, r.FailureMask);

    printf("\n--- Baseline ---\n");
    printf("Phase=0x%03llX Runtime=0x%04llX Ok=%llu Rollback=0x%04llX Avail=%llu Unsafe=%llu\n",
        r.CurrentStablePhase, r.CurrentStableRuntime, r.StableBaselineOk,
        r.RollbackRuntime, r.RollbackAvailable, r.UnsafeRuntimeBlocked);

    printf("\n--- Memory Plan ---\n");
    printf("RAM min=%lluMiB rec=%lluMiB\n",
        r.GuestRamMinimumBytes / 1048576, r.GuestRamRecommendedBytes / 1048576);
    printf("BootParams=0x%08llX Cmdline=0x%08llX Kernel=0x%08llX\n",
        r.BootParamsGpa, r.CmdlineGpa, r.KernelLoadGpa);
    printf("Initrd=0x%08llX ACPI=0x%08llX LAPIC=0x%08llX IOAPIC=0x%08llX\n",
        r.InitrdLoadGpa, r.AcpiBaseGpa, r.LapicBaseGpa, r.IoapicBaseGpa);

    printf("\n--- boot_params / Zero Page ---\n");
    printf("Built=%llu Required=%llu Gpa=0x%08llX GpaOk=%llu Size=%llu ZeroCleared=%llu\n",
        r.BootParamsBuilt, r.BootParamsRequired, r.BootParamsGpa, r.BootParamsGpaOk,
        r.BootParamsSize, r.ZeroPageCleared);
    printf("SetupHdrBuilt=%llu Offset=0x%04llX BootFlag=0x%04llX BootFlagOk=%llu\n",
        r.SetupHeaderBuilt, r.SetupHeaderOffset, r.SetupHeaderBootFlag, r.SetupHeaderBootFlagOk);
    printf("Magic=0x%08llX MagicOk=%llu Version=0x%04llX VersionOk=%llu\n",
        r.SetupHeaderMagic, r.SetupHeaderMagicOk, r.SetupHeaderVersion, r.SetupHeaderVersionOk);
    printf("Loader=%llu LoadFlags=%llu Code32Start=0x%08llX Code32Ok=%llu\n",
        r.TypeOfLoader, r.LoadFlags, r.Code32Start, r.Code32StartOk);
    printf("CmdLinePtr=0x%08llX PtrOk=%llu MaxSize=%llu SizeOk=%llu\n",
        r.CmdLinePtr, r.CmdLinePtrOk, r.CmdlineSizeMax, r.CmdlineSizeOk);
    printf("RamdiskImage=0x%08llX Size=%llu Planned=%llu\n",
        r.RamdiskImage, r.RamdiskSize, r.RamdiskPlanned);
    printf("KernelAlign=%llu Relocatable=%llu InitSize=%lluMiB\n",
        r.KernelAlignment, r.RelocatableKernelSupported, r.InitSizePlanned / 1048576);

    printf("\n--- Cmdline ---\n");
    printf("Built=%llu GpaOk=%llu Length=%llu NullTerm=%llu\n",
        r.CmdlineBuilt, r.CmdlineGpaOk, r.CmdlineLength, r.CmdlineNullTerminated);
    printf("Contains: console=%llu earlyprintk=%llu panic=%llu\n",
        r.CmdlineContainsConsole, r.CmdlineContainsEarlyprintk, r.CmdlineContainsPanic);
    printf("Preview='%s'\n", r.CmdlinePreview);

    printf("\n--- E820 ---\n");
    printf("Built=%llu Required=%llu EntryCount=%llu CountOk=%llu\n",
        r.E820Built, r.E820Required, r.E820EntryCount, r.E820EntryCountOk);
    printf("RamFound=%llu ResvLow=%llu ACPI=%llu MMIO=%llu Fits=%llu\n",
        r.E820RamEntryFound, r.E820ReservedLowFound, r.E820AcpiRegionFound,
        r.E820MmioExcluded, r.E820TableFits);
    printf("RAM: 0x%08llX - 0x%08llX\n", r.E820RamStartGpa, r.E820RamEndGpa);
    printf("Reserved: 0x%08llX size=%llu  ACPI: 0x%08llX size=%llu\n",
        r.E820ReservedBaseGpa, r.E820ReservedSize,
        r.E820AcpiBaseGpa, r.E820AcpiSize);

    printf("\n--- Risk Flags ---\n");
    printf("DoNotBoot=%llu ReqBzImage=%llu ReqAlloc=%llu ReqVMCS=%llu ReqDevice=%llu\n",
        r.DoNotBootLinuxYet, r.RequiresBzImageParserNext, r.RequiresMemoryAllocator,
        r.RequiresLinuxVmcsProfile, r.RequiresDeviceModeling);

    // Validation
    printf("\n=== VALIDATION ===\n");
    int pass = 1;
    auto chk = [&](const char* label, int cond) { if (!cond) { printf("FAIL: %s\n", label); pass = 0; } };

    chk("StructMagic", r.StructMagic == APPEX_51C_BOOTPARAMS_AUDIT_MAGIC);
    chk("StructSize", r.StructSize == sizeof(r));
    chk("Version", r.Version == APPEX_51C_BOOTPARAMS_AUDIT_VERSION);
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

    chk("BootParamsBuilt==1", r.BootParamsBuilt == 1);
    chk("BootParamsGpa==0x90000", r.BootParamsGpa == 0x00090000);
    chk("BootParamsGpaOk==1", r.BootParamsGpaOk == 1);
    chk("ZeroPageCleared==1", r.ZeroPageCleared == 1);
    chk("SetupHeaderBuilt==1", r.SetupHeaderBuilt == 1);
    chk("SetupHeaderBootFlag==0xAA55", r.SetupHeaderBootFlag == 0xAA55);
    chk("SetupHeaderBootFlagOk==1", r.SetupHeaderBootFlagOk == 1);
    chk("SetupHeaderMagic==0x53726448", r.SetupHeaderMagic == 0x53726448);
    chk("SetupHeaderMagicOk==1", r.SetupHeaderMagicOk == 1);
    chk("SetupHeaderVersionOk==1", r.SetupHeaderVersionOk == 1);
    chk("Code32StartOk==1", r.Code32StartOk == 1);
    chk("CmdLinePtr==0x98000", r.CmdLinePtr == 0x00098000);
    chk("CmdLinePtrOk==1", r.CmdLinePtrOk == 1);
    chk("CmdlineBuilt==1", r.CmdlineBuilt == 1);
    chk("CmdlineNullTerminated==1", r.CmdlineNullTerminated == 1);
    chk("CmdlineContainsConsole==1", r.CmdlineContainsConsole == 1);
    chk("CmdlineContainsEarlyprintk==1", r.CmdlineContainsEarlyprintk == 1);
    chk("CmdlineContainsPanic==1", r.CmdlineContainsPanic == 1);
    chk("E820Built==1", r.E820Built == 1);
    chk("E820EntryCount>=2", r.E820EntryCount >= 2);
    chk("E820EntryCountOk==1", r.E820EntryCountOk == 1);
    chk("E820RamEntryFound==1", r.E820RamEntryFound == 1);
    chk("E820AcpiRegionFound==1", r.E820AcpiRegionFound == 1);
    chk("E820MmioExcluded==1", r.E820MmioExcluded == 1);
    chk("E820TableFits==1", r.E820TableFits == 1);
    chk("DoNotBootLinuxYet==1", r.DoNotBootLinuxYet == 1);
    chk("RequiresBzImageParserNext==1", r.RequiresBzImageParserNext == 1);

    printf("\n");
    if (pass) printf(">>> 5.1C-BOOTPARAMS1 PASS <<<\n");
    else printf(">>> 5.1C-BOOTPARAMS1 FAIL <<<\n");

    CloseHandle(d);
    return pass ? 0 : 1;
}
