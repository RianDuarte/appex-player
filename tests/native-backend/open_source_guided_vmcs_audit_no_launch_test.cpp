#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

typedef LONG NTSTATUS;

#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver()
{
    return CreateFileA("\\\\.\\AppexHyper",
                       GENERIC_READ | GENERIC_WRITE,
                       0,
                       NULL,
                       OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL,
                       NULL);
}

static bool CallIoctl(HANDLE driver,
                      DWORD ioctl,
                      void* output,
                      DWORD outputLen,
                      const char* label)
{
    DWORD returned = 0;
    BOOL ok = DeviceIoControl(driver,
                              ioctl,
                              NULL,
                              0,
                              output,
                              outputLen,
                              &returned,
                              NULL);
    DWORD err = ok ? 0 : GetLastError();
    std::printf("%-58s ok=%s err=%lu bytes=%lu outLen=%lu\n",
                label,
                ok ? "TRUE" : "FALSE",
                err,
                ok ? returned : 0,
                outputLen);
    return ok && returned == outputLen;
}

static void PrintSegment(const char* name, const APPEX_48C_VMCS_SEGMENT& seg)
{
    std::printf("  %-5s sel=0x%llX base=0x%llX limit=0x%llX ar=0x%llX\n",
                name,
                seg.Selector,
                seg.Base,
                seg.Limit,
                seg.AccessRights);
}

int main()
{
    std::printf("============================================================\n");
    std::printf(" APPEX 4.8C Open-Source Guided VMCS Audit No-Launch\n");
    std::printf(" This test must not execute VMLAUNCH, VMRESUME, or VMEXIT.\n");
    std::printf("============================================================\n\n");

    HANDLE driver = OpenDriver();
    if (driver == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;

    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};
    pass = CallIoctl(driver, IOCTL_APPEX_GET_VERSION,
                     &ver, sizeof(ver), "GET_VERSION") && pass;
    pass = CallIoctl(driver, IOCTL_APPEX_GET_CAPABILITIES,
                     &caps, sizeof(caps), "GET_CAPABILITIES") && pass;

    APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT audit = {};
    bool ok = CallIoctl(driver,
                        IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH,
                        &audit,
                        sizeof(audit),
                        "48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH");
    pass = ok && pass;

    std::printf("  Size=%lu Version=%lu TargetCpu=%llu\n",
                audit.Size, audit.Version, audit.TargetCpu);
    std::printf("  NoLaunch=%llu Runtime=%llu VMLAUNCH=%llu VMRESUME=%llu\n",
                audit.NoLaunchExecuted,
                audit.RuntimeExecuted,
                audit.VmlaunchExecuted,
                audit.VmresumeExecuted);
    std::printf("  VMXON Ex=%llu Ok=%llu VMCLEAR Ex=%llu Ok=%llu VMPTRLD Ex=%llu Ok=%llu\n",
                audit.VmxonExecuted,
                audit.VmxonSucceeded,
                audit.VmclearExecuted,
                audit.VmclearSucceeded,
                audit.VmptrldExecuted,
                audit.VmptrldSucceeded);
    std::printf("  Pin=0x%llX Cpu=0x%llX Cpu2=0x%llX Exit=0x%llX Entry=0x%llX\n",
                audit.PinBasedControls,
                audit.CpuBasedControls,
                audit.SecondaryControls,
                audit.ExitControls,
                audit.EntryControls);
    std::printf("  EptEncoding=0x%llX EPTP=0x%llX Readback=0x%llX EptEnabled=%llu ActivateSecondary=%llu\n",
                audit.EptPointerEncoding,
                audit.Eptp,
                audit.EptpReadback,
                audit.EptEnabledInControls,
                audit.ActivateSecondaryControls);
    std::printf("  CpuidExiting=%llu HltExiting=%llu EntryIA32e=%llu EntryLoadEfer=%llu ExitHost64=%llu ExitLoadEfer=%llu\n",
                audit.CpuidExiting,
                audit.HltExiting,
                audit.VmEntryIa32eMode,
                audit.VmEntryLoadEfer,
                audit.VmExitHost64,
                audit.VmExitLoadEfer);
    std::printf("  GuestCR0=0x%llX GuestCR3=0x%llX GuestCR4=0x%llX EFER=0x%llX RIP=0x%llX RSP=0x%llX\n",
                audit.GuestCr0,
                audit.GuestCr3,
                audit.GuestCr4,
                audit.GuestIa32Efer,
                audit.GuestRip,
                audit.GuestRsp);
    std::printf("  GuestCodeBytes=0x%llX GuestBackingPa=0x%llX GuestStackBackingPa=0x%llX\n",
                audit.GuestCodeBytes,
                audit.GuestBackingPa,
                audit.GuestStackBackingPa);
    std::printf("  Guest GPA plan: PML4=0x%llX PDPT=0x%llX PD=0x%llX PT=0x%llX\n",
                audit.GuestPml4Gpa,
                audit.GuestPdptGpa,
                audit.GuestPdGpa,
                audit.GuestPtGpa);
    PrintSegment("CS", audit.GuestCs);
    PrintSegment("SS", audit.GuestSs);
    PrintSegment("DS", audit.GuestDs);
    PrintSegment("ES", audit.GuestEs);
    PrintSegment("FS", audit.GuestFs);
    PrintSegment("GS", audit.GuestGs);
    PrintSegment("LDTR", audit.GuestLdtr);
    PrintSegment("TR", audit.GuestTr);
    std::printf("  Validation: OpenSource=%llu Segment=%llu Controls=%llu EptPlan=%llu EptEncoding=%llu Full=%llu\n",
                audit.OpenSourceGuidedValidationPass,
                audit.SegmentValidationPass,
                audit.ControlsValidationPass,
                audit.EptTranslationPlanValid,
                audit.EptPointerEncodingValid,
                audit.FullVmcsValidated);
    std::printf("  Vmxoff Ex=%llu Ok=%llu Cr4Orig=0x%llX Cr4Rest=0x%llX FailMask=0x%llX Flags=0x%llX\n",
                audit.VmxoffExecuted,
                audit.VmxoffSucceeded,
                audit.Cr4Original,
                audit.Cr4Restored,
                audit.FailureMask,
                audit.Flags);

    bool auditPass =
        audit.NoLaunchExecuted == 1 &&
        audit.RuntimeExecuted == 0 &&
        audit.VmlaunchExecuted == 0 &&
        audit.VmresumeExecuted == 0 &&
        audit.OpenSourceGuidedValidationPass == 1 &&
        audit.FailureMask == 0 &&
        audit.EptPointerEncoding == 0x201A &&
        audit.EptPointerEncodingValid == 1 &&
        audit.EptEnabledInControls == 1 &&
        audit.ActivateSecondaryControls == 1 &&
        audit.CpuidExiting == 1 &&
        audit.HltExiting == 1 &&
        audit.GuestCr3 == 0x1000 &&
        audit.GuestRip == 0 &&
        audit.GuestCodeBytes == 0xFEEBF4A20FULL &&
        audit.GuestDs.AccessRights == 0x10000 &&
        audit.GuestEs.AccessRights == 0x10000 &&
        audit.GuestFs.AccessRights == 0x10000 &&
        audit.GuestGs.AccessRights == 0x10000 &&
        audit.GuestLdtr.AccessRights == 0x10000 &&
        audit.GuestTr.Selector != 0 &&
        audit.GuestTr.Base != 0 &&
        audit.Cr4Restored == audit.Cr4Original;

    if (!auditPass) {
        std::printf("  FAIL: 4.8C audit criteria did not pass\n");
    }

    pass = auditPass && pass;
    CloseHandle(driver);

    std::printf("\n=== 4.8C OPEN-SOURCE GUIDED AUDIT %s ===\n",
                pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}

