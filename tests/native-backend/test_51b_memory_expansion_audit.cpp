// test_51b_memory_expansion_audit.cpp - 5.1B-MEMORY-EXPANSION1
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

int main() {
    printf("=== 5.1B-MEMORY-EXPANSION1: Guest RAM Expansion Audit ===\n\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0,
                           NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    APPEX_51B_MEMORY_EXPANSION_RESULT r;
    memset(&r, 0xFF, sizeof(r));
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_51B_MEMORY_EXPANSION_AUDIT, NULL, 0, &r, sizeof(r), &ret, NULL);
    if (!ok) { printf("FAIL: IOCTL err=%d\n", GetLastError()); CloseHandle(d); return 1; }

    printf("StructMagic=0x%016llX\n", r.StructMagic);
    printf("StructSize=%llu\n", r.StructSize);
    printf("Version=%llu\n", r.Version);
    printf("AuditOnly=%llu RuntimeExecuted=%llu VmlaunchExecuted=%llu\n",
        r.AuditOnly, r.RuntimeExecuted, r.VmlaunchExecuted);
    printf("FailureMask=0x%016llX\n", r.FailureMask);

    printf("\n--- Baseline ---\n");
    printf("Phase=0x%03llX Runtime=0x%04llX Ok=%llu\n",
        r.CurrentStablePhase, r.CurrentStableRuntime, r.StableBaselineOk);
    printf("Rollback=0x%04llX Avail=%llu UnsafeBlk=%llu\n",
        r.RollbackRuntime, r.RollbackAvailable, r.UnsafeRuntimeBlocked);

    printf("\n--- RAM Plan ---\n");
    printf("Min=%llu bytes (%llu MiB)  Rec=%llu bytes (%llu MiB)\n",
        r.GuestRamMinimumBytes, r.GuestRamMinimumBytes / 1048576,
        r.GuestRamRecommendedBytes, r.GuestRamRecommendedBytes / 1048576);
    printf("AuditBytes=%llu Base=0x%08llX End=0x%08llX\n",
        r.GuestRamAuditBytes, r.GuestRamAuditBaseGpa, r.GuestRamAuditEndGpa);
    printf("Below4G=%llu Contiguous=%llu ExpansionNeeded=%llu\n",
        r.GuestRamBelow4g, r.GuestRamContiguousRequired, r.GuestRamExpansionNeeded);

    printf("\n--- EPT Plan ---\n");
    printf("EPT=%llu 2MiB=%llu Use2M=%llu Fallback4k=%llu\n",
        r.EptSupported, r.EptLargePages2mSupported,
        r.EptUse2mPagesPreferred, r.EptUse4kFallbackAvailable);
    printf("2MiB pages: 64MiB=%llu 256MiB=%llu\n",
        r.Ept2mPageCountFor64m, r.Ept2mPageCountFor256m);
    printf("4KiB pages: 64MiB=%llu 256MiB=%llu\n",
        r.Ept4kPageCountFor64m, r.Ept4kPageCountFor256m);
    printf("PML4=%llu PDPT=%llu PD(64MiB)=%llu PT(fallback)=%llu\n",
        r.EptPml4EntriesNeeded, r.EptPdptEntriesNeeded,
        r.EptPdEntriesNeededFor64m, r.EptPtEntriesNeededFor4kFallback);

    printf("\n--- Memory Regions ---\n");
    printf("LowRAM: 0x%08llX - 0x%08llX\n", r.LowMemoryStartGpa, r.LowMemoryEndGpa);
    printf("BootParams=0x%08llX  Cmdline=0x%08llX  ACPI=0x%08llX\n",
        r.BootParamsGpa, r.CmdlineGpa, r.AcpiBaseGpa);
    printf("Kernel=0x%08llX  Initrd=0x%08llX\n",
        r.KernelLoadGpa, r.InitrdLoadGpa);
    printf("LAPIC=0x%08llX  IOAPIC=0x%08llX\n",
        r.LapicBaseGpa, r.IoapicBaseGpa);

    printf("\n--- Layout Validation ---\n");
    printf("LayoutPassed=%llu BootParamsInRAM=%llu CmdlineInRAM=%llu\n",
        r.LayoutValidationPassed, r.BootParamsInsideRam, r.CmdlineInsideRam);
    printf("AcpiInRAM=%llu KernelInRAM=%llu InitrdInRAM(rec)=%llu\n",
        r.AcpiInsideRamOrReserved, r.KernelLoadInsideRam, r.InitrdInsideRamForRecommendedRam);
    printf("LAPICoutside=%llu IOAPICoutside=%llu NoOverlap=%llu\n",
        r.LapicOutsideRam, r.IoapicOutsideRam, r.NoReservedOverlap);

    printf("\n--- Allocation Dry-Run ---\n");
    printf("DryRun=%llu Attempted=%llu Succeeded=%llu Bytes=%llu Tag=%llu Freed=%llu\n",
        r.DryRunOnly, r.AllocationAttempted, r.AllocationSucceeded,
        r.AllocationBytes, r.AllocationTag, r.AllocationFreed);

    printf("\n--- Risk Flags ---\n");
    printf("DoNotBootLinux=%llu ReqBootParams=%llu ReqBzImage=%llu ReqE820=%llu ReqDevice=%llu\n",
        r.DoNotBootLinuxYet, r.RequiresBootParamsNext, r.RequiresBzImageParser,
        r.RequiresE820Builder, r.RequiresDeviceModeling);

    // Validation
    printf("\n=== VALIDATION ===\n");
    int pass = 1;
    auto chk = [&](const char* label, int cond) { if (!cond) { printf("FAIL: %s\n", label); pass = 0; } };

    chk("StructMagic", r.StructMagic == APPEX_51B_MEMORY_EXPANSION_MAGIC);
    chk("StructSize", r.StructSize == sizeof(r));
    chk("Version", r.Version == APPEX_51B_MEMORY_EXPANSION_VERSION);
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

    chk("GuestRamMinimumBytes==64MiB", r.GuestRamMinimumBytes == 67108864);
    chk("GuestRamRecommendedBytes>=256MiB", r.GuestRamRecommendedBytes >= 268435456);
    chk("GuestRamExpansionNeeded==1", r.GuestRamExpansionNeeded == 1);

    chk("EptSupported==1", r.EptSupported == 1);
    chk("Ept2mPageCountFor64m==32", r.Ept2mPageCountFor64m == 32);
    chk("Ept4kPageCountFor64m==16384", r.Ept4kPageCountFor64m == 16384);
    chk("EptUse4kFallbackAvailable==1", r.EptUse4kFallbackAvailable == 1);

    chk("LayoutValidationPassed==1", r.LayoutValidationPassed == 1);
    chk("BootParamsInsideRam==1", r.BootParamsInsideRam == 1);
    chk("CmdlineInsideRam==1", r.CmdlineInsideRam == 1);
    chk("KernelLoadInsideRam==1", r.KernelLoadInsideRam == 1);
    chk("InitrdInsideRamForRecommendedRam==1", r.InitrdInsideRamForRecommendedRam == 1);
    chk("LapicOutsideRam==1", r.LapicOutsideRam == 1);
    chk("IoapicOutsideRam==1", r.IoapicOutsideRam == 1);

    chk("DoNotBootLinuxYet==1", r.DoNotBootLinuxYet == 1);
    chk("RequiresBootParamsNext==1", r.RequiresBootParamsNext == 1);
    chk("RequiresBzImageParser==1", r.RequiresBzImageParser == 1);

    printf("\n");
    if (pass) printf(">>> 5.1B-MEMORY-EXPANSION1 PASS <<<\n");
    else printf(">>> 5.1B-MEMORY-EXPANSION1 FAIL <<<\n");

    CloseHandle(d);
    return pass ? 0 : 1;
}
