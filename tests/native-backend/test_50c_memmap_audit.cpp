// test_50c_memmap_audit.cpp - 5.0C-MEMMAP1: Guest Physical Memory Map Audit
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static const char* regionTypeStr(UINT64 t) {
    switch (t) {
        case APPEX_50C_REGION_UNUSED: return "UNUSED";
        case APPEX_50C_REGION_RAM_LOW: return "RAM_LOW";
        case APPEX_50C_REGION_KERNEL_TEXT: return "KERNEL_TEXT";
        case APPEX_50C_REGION_KERNEL_HANDLER: return "KERNEL_HANDLER";
        case APPEX_50C_REGION_KERNEL_DATA: return "KERNEL_DATA";
        case APPEX_50C_REGION_KERNEL_BSS: return "KERNEL_BSS";
        case APPEX_50C_REGION_KERNEL_STATUS: return "KERNEL_STATUS";
        case APPEX_50C_REGION_KERNEL_STACK: return "KERNEL_STACK";
        case APPEX_50C_REGION_GDT: return "GDT";
        case APPEX_50C_REGION_IDT: return "IDT";
        case APPEX_50C_REGION_PAGE_TABLES: return "PAGE_TABLES";
        case APPEX_50C_REGION_ACPI_RSDP: return "ACPI_RSDP";
        case APPEX_50C_REGION_ACPI_RSDT: return "ACPI_RSDT";
        case APPEX_50C_REGION_ACPI_MADT: return "ACPI_MADT";
        case APPEX_50C_REGION_LAPIC_MMIO: return "LAPIC_MMIO";
        case APPEX_50C_REGION_IOAPIC_MMIO: return "IOAPIC_MMIO";
        case APPEX_50C_REGION_BIOS_AREA: return "BIOS_AREA";
        default: return "?";
    }
}

int main() {
    printf("\n=== 5.0C-MEMMAP1: Explicit Guest Physical Memory Map Audit ===\n");

    HANDLE d = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (!d || d == INVALID_HANDLE_VALUE) { printf("FAIL: open err=%d\n", GetLastError()); return 1; }

    APPEX_50C_MEMMAP_AUDIT_RESULT r = {0};
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, IOCTL_APPEX_50C_MEMMAP_AUDIT, NULL, 0, &r, sizeof(r), &ret, NULL);
    printf("IOCTL ok=%d err=%d ret=%u\n", ok, GetLastError(), ret);

    printf("\n=== 5.0C MEMMAP AUDIT RESULT ===\n");
    printf("StructMagic=0x%016llX\n", r.StructMagic);
    printf("StructSize=%llu\n", r.StructSize);
    printf("Version=%llu\n", r.Version);
    printf("RegionCount=%llu MaxRegions=%llu\n", r.RegionCount, r.MaxRegions);
    printf("FailureMask=0x%016llX\n", r.FailureMask);
    printf("ValidationPassed=%llu\n", r.ValidationPassed);
    printf("OverlapDetected=%llu\n", r.OverlapDetected);
    printf("AlignmentFailure=%llu\n", r.AlignmentFailure);
    printf("ZeroSizeFailure=%llu\n", r.ZeroSizeFailure);
    printf("OutOfRangeFailure=%llu\n", r.OutOfRangeFailure);
    printf("DuplicateRegionFailure=%llu\n", r.DuplicateRegionFailure);
    printf("RamMmioConflict=%llu\n", r.RamMmioConflict);
    printf("KernelRegionOk=%llu\n", r.KernelRegionOk);
    printf("StackRegionOk=%llu\n", r.StackRegionOk);
    printf("PageTablesRegionOk=%llu\n", r.PageTablesRegionOk);
    printf("AcpiRegionsOk=%llu\n", r.AcpiRegionsOk);
    printf("LapicMmioRegionOk=%llu\n", r.LapicMmioRegionOk);
    printf("IoapicMmioRegionOk=%llu\n", r.IoapicMmioRegionOk);
    printf("RuntimeExecuted=%llu\n", r.RuntimeExecuted);
    printf("VmlaunchExecuted=%llu\n", r.VmlaunchExecuted);
    printf("UnsafeRuntimeBlocked=%llu\n", r.UnsafeRuntimeBlocked);
    printf("ExitTraceMax=%llu\n", r.ExitTraceMax);
    printf("CanaryPreOk=%llu\n", r.CanaryPreOk);
    printf("CanaryPostOk=%llu\n", r.CanaryPostOk);
    printf("DriverBuildMarker=0x%016llX\n", r.DriverBuildMarker);

    printf("\n--- GPA Region Table ---\n");
    printf("%-3s %-20s %-10s %-8s %-8s\n", "#", "Type", "Base", "Size", "Flags");
    for (UINT32 i = 0; i < r.RegionCount && i < APPEX_50C_MAX_REGIONS; i++) {
        printf("[%2u] %-20s 0x%06llX %-8llu 0x%08llX\n",
            (UINT64)i,
            regionTypeStr(r.Regions[i].Type),
            r.Regions[i].BaseGpa,
            r.Regions[i].Size,
            r.Regions[i].Flags);
    }

    // Validation
    printf("\n=== VALIDATION ===\n");
    int pass = 1;

    if (r.StructMagic != APPEX_50C_MEMMAP_MAGIC) { printf("FAIL: StructMagic mismatch\n"); pass = 0; }
    if (r.StructSize != sizeof(r)) { printf("FAIL: StructSize mismatch (%llu vs %llu)\n", r.StructSize, (UINT64)sizeof(r)); pass = 0; }
    if (r.Version != APPEX_50C_MEMMAP_VERSION) { printf("FAIL: Version mismatch\n"); pass = 0; }
    if (!r.ValidationPassed) { printf("FAIL: ValidationPassed=0\n"); pass = 0; }
    if (r.FailureMask != 0) { printf("FAIL: FailureMask=0x%016llX\n", r.FailureMask); pass = 0; }
    if (r.RegionCount == 0) { printf("FAIL: RegionCount=0\n"); pass = 0; }
    if (r.RegionCount > r.MaxRegions) { printf("FAIL: RegionCount > MaxRegions\n"); pass = 0; }
    if (r.OverlapDetected) { printf("FAIL: OverlapDetected=1\n"); pass = 0; }
    if (r.AlignmentFailure) { printf("FAIL: AlignmentFailure=1\n"); pass = 0; }
    if (r.ZeroSizeFailure) { printf("FAIL: ZeroSizeFailure=1\n"); pass = 0; }
    if (r.OutOfRangeFailure) { printf("FAIL: OutOfRangeFailure=1\n"); pass = 0; }
    if (r.DuplicateRegionFailure) { printf("FAIL: DuplicateRegionFailure=1\n"); pass = 0; }
    if (r.RamMmioConflict) { printf("FAIL: RamMmioConflict=1\n"); pass = 0; }
    if (!r.KernelRegionOk) { printf("FAIL: KernelRegionOk=0\n"); pass = 0; }
    if (!r.StackRegionOk) { printf("FAIL: StackRegionOk=0\n"); pass = 0; }
    if (!r.PageTablesRegionOk) { printf("FAIL: PageTablesRegionOk=0\n"); pass = 0; }
    if (!r.AcpiRegionsOk) { printf("FAIL: AcpiRegionsOk=0\n"); pass = 0; }
    if (!r.LapicMmioRegionOk) { printf("FAIL: LapicMmioRegionOk=0\n"); pass = 0; }
    if (!r.IoapicMmioRegionOk) { printf("FAIL: IoapicMmioRegionOk=0\n"); pass = 0; }
    if (r.RuntimeExecuted) { printf("FAIL: RuntimeExecuted=%llu (should be 0)\n", r.RuntimeExecuted); pass = 0; }
    if (r.VmlaunchExecuted) { printf("FAIL: VmlaunchExecuted=%llu (should be 0)\n", r.VmlaunchExecuted); pass = 0; }
    if (!r.UnsafeRuntimeBlocked) { printf("FAIL: UnsafeRuntimeBlocked=0\n"); pass = 0; }
    if (r.ExitTraceMax != 32) { printf("FAIL: ExitTraceMax=%llu (should be 32)\n", r.ExitTraceMax); pass = 0; }
    if (!r.CanaryPreOk) { printf("FAIL: CanaryPreOk=0\n"); pass = 0; }
    if (!r.CanaryPostOk) { printf("FAIL: CanaryPostOk=0\n"); pass = 0; }

    if (pass) printf("\n>>> 5.0C-MEMMAP1 PASS <<<\n");
    else printf("\n>>> 5.0C-MEMMAP1 FAIL <<<\n");

    CloseHandle(d);
    return pass ? 0 : 1;
}
