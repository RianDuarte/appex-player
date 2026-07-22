#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "..\..\shared\appexhyper\appexhyper_contract.h"

static int g_passed = 0;
static int g_failed = 0;

#define TEST(name, expr) do { \
    if (!(expr)) { \
        printf("  FAIL [%s]\n", name); \
        g_failed++; \
    } else { \
        printf("  PASS [%s]\n", name); \
        g_passed++; \
    } \
} while(0)

static HANDLE g_hDevice = INVALID_HANDLE_VALUE;

static int SendIoctl(DWORD ioctlCode, LPVOID outBuf, DWORD outSize)
{
    DWORD bytesReturned = 0;
    BOOL ok = DeviceIoControl(g_hDevice, ioctlCode,
                              NULL, 0,
                              outBuf, outSize,
                              &bytesReturned, NULL);
    return ok ? (int)bytesReturned : -1;
}

int main()
{
    printf("================================================\n");
    printf("APPEXHyper VMLAUNCH HLT - Runtime\n");
    printf("BOOTFAST-VMLAUNCH-HLT1\n");
    printf("================================================\n\n");

    g_hDevice = CreateFileA("\\\\.\\APPEXHyper",
                            GENERIC_READ | GENERIC_WRITE,
                            0, NULL, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, NULL);
    if (g_hDevice == INVALID_HANDLE_VALUE) {
        printf("  FAIL [Open device]\n");
        return 1;
    }
    printf("Device opened: \\\\.\\APPEXHyper\n\n");

    // STEP 1: BUILD_IDENTITY (0x900)
    printf("[STEP 1] BUILD_IDENTITY (0x900)\n");
    {
        APPEXHYPER_BUILD_IDENTITY bi;
        ZeroMemory(&bi, sizeof(bi));
        int ret = SendIoctl(IOCTL_APPEXHYPER_BUILD_IDENTITY, &bi, sizeof(bi));
        TEST("0x900 succeeds", ret >= (int)sizeof(bi));
        TEST("RuntimeAllowed==0", bi.RuntimeAllowed == 0);
        TEST("FinalHardBlock==1", bi.FinalHardBlock == 1);
    }

    // STEP 2: PING (0x901)
    printf("\n[STEP 2] PING (0x901)\n");
    {
        APPEXHYPER_PING_RESULT pr;
        ZeroMemory(&pr, sizeof(pr));
        int ret = SendIoctl(IOCTL_APPEXHYPER_PING, &pr, sizeof(pr));
        TEST("0x901 succeeds", ret >= (int)sizeof(pr));
        TEST("PingOk==1", pr.PingOk == 1);
        TEST("RuntimeAllowed==0", pr.RuntimeAllowed == 0);
        TEST("FinalHardBlock==1", pr.FinalHardBlock == 1);
    }

    // STEP 3: GET_VERSION (0x902)
    printf("\n[STEP 3] GET_VERSION (0x902)\n");
    {
        APPEXHYPER_VERSION_RESULT vr;
        ZeroMemory(&vr, sizeof(vr));
        int ret = SendIoctl(IOCTL_APPEXHYPER_GET_VERSION, &vr, sizeof(vr));
        TEST("0x902 succeeds", ret >= (int)sizeof(vr));
        TEST("RuntimeAllowed==0", vr.RuntimeAllowed == 0);
        TEST("FinalHardBlock==1", vr.FinalHardBlock == 1);
    }

    // STEP 4: GET_STATUS (0x906)
    printf("\n[STEP 4] GET_STATUS (0x906)\n");
    {
        APPEXHYPER_STATUS_RESULT sr;
        ZeroMemory(&sr, sizeof(sr));
        int ret = SendIoctl(IOCTL_APPEXHYPER_GET_STATUS, &sr, sizeof(sr));
        TEST("0x906 succeeds", ret >= (int)sizeof(sr));
        TEST("DriverLoaded==1", sr.DriverLoaded == 1);
    }

    // STEP 5: GET_SAFETY_FLAGS (0x907)
    printf("\n[STEP 5] GET_SAFETY_FLAGS (0x907)\n");
    {
        APPEXHYPER_SAFETY_FLAGS_RESULT sf;
        ZeroMemory(&sf, sizeof(sf));
        int ret = SendIoctl(IOCTL_APPEXHYPER_GET_SAFETY_FLAGS, &sf, sizeof(sf));
        TEST("0x907 succeeds", ret >= (int)sizeof(sf));
        TEST("RuntimeAllowed==0", sf.RuntimeAllowed == 0);
        TEST("FinalHardBlock==1", sf.FinalHardBlock == 1);
        TEST("LegacyDriverCompiled==0", sf.LegacyDriverCompiled == 0);
        TEST("LegacyDriverLoaded==0", sf.LegacyDriverLoaded == 0);
    }

    // STEP 6: GET_ABI_SUMMARY (0x909)
    printf("\n[STEP 6] GET_ABI_SUMMARY (0x909)\n");
    {
        APPEXHYPER_ABI_SUMMARY abi;
        ZeroMemory(&abi, sizeof(abi));
        int ret = SendIoctl(IOCTL_APPEXHYPER_GET_ABI_SUMMARY, &abi, sizeof(abi));
        TEST("0x909 succeeds", ret >= (int)sizeof(abi));
        TEST("AbiVersion == 8", abi.AbiVersion == 8);
        TEST("VmcsWriteHltStateResultSize > 0", abi.VmcsWriteHltStateResultSize > 0);
        TEST("VmlaunchHltResultSize > 0", abi.VmlaunchHltResultSize > 0);
        TEST("VmlaunchHltResultSize == sizeof(result)",
             abi.VmlaunchHltResultSize == sizeof(APPEXHYPER_VMLAUNCH_HLT_RESULT));
        TEST("RuntimeAllowed==0", abi.RuntimeAllowed == 0);
        TEST("FinalHardBlock==1", abi.FinalHardBlock == 1);
    }

    // STEP 7: GET_VMX_CAPABILITY (0x90A)
    printf("\n[STEP 7] GET_VMX_CAPABILITY (0x90A)\n");
    {
        APPEXHYPER_VMX_CAPABILITY_RESULT vc;
        ZeroMemory(&vc, sizeof(vc));
        int ret = SendIoctl(IOCTL_APPEXHYPER_GET_VMX_CAPABILITY, &vc, sizeof(vc));
        TEST("0x90A succeeds", ret >= (int)sizeof(vc));
        TEST("VmxAllowedForNextPhase==1", vc.VmxAllowedForNextPhase == 1);
    }

    // STEP 8: GET_VMX_MSR_CAPS (0x90D)
    printf("\n[STEP 8] GET_VMX_MSR_CAPS (0x90D)\n");
    {
        APPEXHYPER_VMX_MSR_CAPS_RESULT mc;
        ZeroMemory(&mc, sizeof(mc));
        int ret = SendIoctl(IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS, &mc, sizeof(mc));
        TEST("0x90D succeeds", ret >= (int)sizeof(mc));
        TEST("PlannedControlsValid==1", mc.PlannedControlsValid == 1);
    }

    // STEP 9: VMLAUNCH_HLT_ONCE (0x910) — single call
    printf("\n[STEP 9] VMLAUNCH_HLT_ONCE (0x910)\n");
    {
        APPEXHYPER_VMLAUNCH_HLT_RESULT vlr;
        ZeroMemory(&vlr, sizeof(vlr));
        int ret = SendIoctl(IOCTL_APPEXHYPER_VMLAUNCH_HLT_ONCE, &vlr, sizeof(vlr));
        TEST("0x910 succeeds on first call", ret >= (int)sizeof(vlr));

        printf("  Size=%lu Version=%lu Magic=0x%08lX\n",
               vlr.Size, vlr.Version, vlr.Magic);
        printf("  VmxAllowedForNextPhase=%lu MsrCapsValid=%lu\n",
               vlr.VmxAllowedForNextPhase, vlr.MsrCapsValid);
        printf("  VmxonSucceeded=%lu VmcsClearSucceeded=%lu VmcsLoadSucceeded=%lu\n",
               vlr.VmxonSucceeded, vlr.VmcsClearSucceeded, vlr.VmcsLoadSucceeded);
        printf("  GuestPageAllocated=%lu GuestHltWritten=%lu\n",
               vlr.GuestPageAllocated, vlr.GuestHltWritten);
        printf("  ControlsWritten=%lu HostStateWritten=%lu GuestStateWritten=%lu\n",
               vlr.ControlsWritten, vlr.HostStateWritten, vlr.GuestStateWritten);
        printf("  VmwriteAttempted=%lu VmwriteSucceeded=%lu VmwriteFailed=%lu\n",
               vlr.VmwriteAttempted, vlr.VmwriteSucceededCount, vlr.VmwriteFailedCount);
        printf("  VmwriteFailedField=0x%08lX VmwriteFailedStatus=0x%02X VmwriteFailedValue=0x%llX\n",
               vlr.VmwriteFailedField, vlr.VmwriteFailedStatus, vlr.VmwriteFailedValue);
        printf("  VmreadAttempted=%lu VmreadSucceeded=%lu VmreadFailed=%lu\n",
               vlr.VmreadAttempted, vlr.VmreadSucceededCount, vlr.VmreadFailedCount);
        printf("  VmlaunchAttempted=%lu VmlaunchSucceeded=%lu\n",
               vlr.VmlaunchAttempted, vlr.VmlaunchSucceeded);
        printf("  VmexitOccurred=%lu VmexitReason=0x%08lX VmexitReasonBasic=%lu\n",
               vlr.VmexitOccurred, vlr.VmexitReason, vlr.VmexitReasonBasic);
        printf("  VmexitReasonValid=%lu VmexitReasonExpectedHlt=%lu\n",
               vlr.VmexitReasonValid, vlr.VmexitReasonExpectedHlt);
        printf("  VmInstructionErrorReadable=%lu VmInstructionError=%lu\n",
               vlr.VmInstructionErrorReadable, vlr.VmInstructionError);
        printf("  HltExitingRequested=%lu HltExitingEnabled=%lu PrimaryFinal=0x%08lX\n",
               vlr.HltExitingRequested, vlr.HltExitingEnabled, vlr.PrimaryProcessorControlsFinal);
        printf("  GuestRipAfterExit=0x%llx GuestRspAfterExit=0x%llx GuestRflagsAfterExit=0x%llx\n",
               vlr.GuestRipAfterExit, vlr.GuestRspAfterExit, vlr.GuestRflagsAfterExit);
        printf("  VmxoffSucceeded=%lu Cr4Restored=%lu\n",
               vlr.VmxoffSucceeded, vlr.Cr4Restored);
        printf("  GuestPageFreed=%lu VmxonRegionFreed=%lu VmcsRegionFreed=%lu\n",
               vlr.GuestPageFreed, vlr.VmxonRegionFreed, vlr.VmcsRegionFreed);
        printf("  ErrorStage=%lu NtStatus=%lu\n",
               vlr.ErrorStage, vlr.NtStatus);
        printf("  GuestPhys=0x%llx GuestVirt=0x%llx\n",
               vlr.GuestPhysicalAddress, vlr.GuestVirtualAddress);
        printf("  GuestRip=0x%llx GuestRsp=0x%llx\n",
               vlr.GuestRip, vlr.GuestRsp);
        printf("  HostRip=0x%llx HostRsp=0x%llx\n",
               vlr.HostRip, vlr.HostRsp);

        // Forensic readback
        printf("\n--- Forensic Readback ---\n");
        printf("  PinBasedReadback=0x%08lX\n", vlr.PinBasedReadback);
        printf("  ExitControlsReadback=0x%08lX\n", vlr.ExitControlsReadback);
        printf("  EntryControlsReadback=0x%08lX\n", vlr.EntryControlsReadback);
        printf("  SecondaryProcessorReadback=0x%08lX\n", vlr.SecondaryProcessorReadback);
        printf("  ExceptionBitmapReadback=0x%08lX\n", vlr.ExceptionBitmapReadback);
        printf("  CR3TargetCountReadback=%lu\n", vlr.CR3TargetCountReadback);
        printf("  GuestLinkPointerReadback=0x%016llX\n", vlr.GuestLinkPointerReadback);
        printf("  EntryIntrInfoReadback=0x%08lX\n", vlr.EntryIntrInfoReadback);
        printf("  PinBasedAdjusted=0x%08lX\n", vlr.PinBasedAdjusted);
        printf("  ExitControlsAdjusted=0x%08lX\n", vlr.ExitControlsAdjusted);
        printf("  EntryControlsAdjusted=0x%08lX\n", vlr.EntryControlsAdjusted);
        printf("  TertiarySupported=%lu RawLow=0x%08lX RawHigh=0x%08lX Adjusted=0x%08lX Readback=0x%08lX\n",
               vlr.TertiarySupported, vlr.TertiaryRawLow, vlr.TertiaryRawHigh,
               vlr.TertiaryAdjusted, vlr.TertiaryReadback);
        printf("--- End Forensic ---\n");

        TEST("Size correct", vlr.Size == sizeof(vlr));
        TEST("Magic correct", vlr.Magic == APPEXHYPER_CONTRACT_MAGIC);
        TEST("RuntimeAllowed==0", vlr.RuntimeAllowed == 0);
        TEST("FinalHardBlock==1", vlr.FinalHardBlock == 1);
        TEST("VmxAllowedForNextPhase==1", vlr.VmxAllowedForNextPhase == 1);
        TEST("MsrCapsValid==1", vlr.MsrCapsValid == 1);
        TEST("VmxonRegionAllocated==1", vlr.VmxonRegionAllocated == 1);
        TEST("VmxonRevisionWritten==1", vlr.VmxonRevisionWritten == 1);
        TEST("VmxonAttempted==1", vlr.VmxonAttempted == 1);
        TEST("VmxonSucceeded==1", vlr.VmxonSucceeded == 1);
        TEST("VmcsRegionAllocated==1", vlr.VmcsRegionAllocated == 1);
        TEST("VmcsRevisionWritten==1", vlr.VmcsRevisionWritten == 1);
        TEST("VmcsClearAttempted==1", vlr.VmcsClearAttempted == 1);
        TEST("VmcsClearSucceeded==1", vlr.VmcsClearSucceeded == 1);
        TEST("VmcsLoadAttempted==1", vlr.VmcsLoadAttempted == 1);
        TEST("VmcsLoadSucceeded==1", vlr.VmcsLoadSucceeded == 1);
        TEST("GuestPageAllocated==1", vlr.GuestPageAllocated == 1);
        TEST("GuestHltWritten==1", vlr.GuestHltWritten == 1);
        TEST("ControlsWritten==1", vlr.ControlsWritten == 1);
        TEST("HostStateWritten==1", vlr.HostStateWritten == 1);
        TEST("GuestStateWritten==1", vlr.GuestStateWritten == 1);
        TEST("VmwriteAttempted > 0", vlr.VmwriteAttempted > 0);
        TEST("VmwriteFailedCount==0", vlr.VmwriteFailedCount == 0);
        TEST("VmreadAttempted > 0", vlr.VmreadAttempted > 0);

        TEST("VmlaunchAttempted==1", vlr.VmlaunchAttempted == 1);
        TEST("VmlaunchSucceeded==1", vlr.VmlaunchSucceeded == 1);
        TEST("VmexitOccurred==1", vlr.VmexitOccurred == 1);
        TEST("VmexitReasonValid==1", vlr.VmexitReasonValid == 1);
        TEST("VmexitReasonExpectedHlt==1", vlr.VmexitReasonExpectedHlt == 1);
        TEST("VmexitReasonBasic==12", vlr.VmexitReasonBasic == 12);

        TEST("VmxoffAttempted==1", vlr.VmxoffAttempted == 1);
        TEST("VmxoffSucceeded==1", vlr.VmxoffSucceeded == 1);
        TEST("Cr4VmxeSetAttempted==1", vlr.Cr4VmxeSetAttempted == 1);
        TEST("Cr4VmxeSetSucceeded==1", vlr.Cr4VmxeSetSucceeded == 1);
        TEST("Cr4Restored==1", vlr.Cr4Restored == 1);
        TEST("GuestPageFreed==1", vlr.GuestPageFreed == 1);
        TEST("VmxonRegionFreed==1", vlr.VmxonRegionFreed == 1);
        TEST("VmcsRegionFreed==1", vlr.VmcsRegionFreed == 1);
        TEST("VmxEnabledFinal==0", vlr.VmxEnabledFinal == 0);
        TEST("VmcsAllocatedFinal==0", vlr.VmcsAllocatedFinal == 0);
        TEST("VmcsLoadedFinal==0", vlr.VmcsLoadedFinal == 0);
        TEST("VmlaunchAllowedFinal==0", vlr.VmlaunchAllowedFinal == 0);
        TEST("AndroidBootAllowed==0", vlr.AndroidBootAllowed == 0);
        TEST("ErrorStage==NONE", vlr.ErrorStage == APPEXHYPER_VMLAUNCH_STAGE_NONE);
        TEST("NtStatus==0", vlr.NtStatus == 0);
        TEST("GuestPhysicalAddress > 0", vlr.GuestPhysicalAddress > 0);
        TEST("GuestVirtualAddress > 0", vlr.GuestVirtualAddress > 0);
        TEST("GuestRip == GuestPhysicalAddress", vlr.GuestRip == vlr.GuestPhysicalAddress);
        TEST("HostRip > 0", vlr.HostRip > 0);
        TEST("HostRsp > 0", vlr.HostRsp > 0);
        TEST("GuestRipAfterExitReadable==1", vlr.GuestRipAfterExitReadable == 1);
        TEST("GuestRspAfterExitReadable==1", vlr.GuestRspAfterExitReadable == 1);
        TEST("GuestRflagsAfterExitReadable==1", vlr.GuestRflagsAfterExitReadable == 1);
    }

    printf("\n[STEP 10] Second 0x910 call must fail (once-guard)\n");
    {
        APPEXHYPER_VMLAUNCH_HLT_RESULT vlr2;
        ZeroMemory(&vlr2, sizeof(vlr2));
        BOOL ok = DeviceIoControl(g_hDevice, IOCTL_APPEXHYPER_VMLAUNCH_HLT_ONCE,
                                  NULL, 0, &vlr2, sizeof(vlr2),
                                  NULL, NULL);
        TEST("Second 0x910 fails", ok == FALSE);
    }

    printf("\n[STEP 11] GET_STATUS (0x906) — confirm state unchanged after op\n");
    {
        APPEXHYPER_STATUS_RESULT sr2;
        ZeroMemory(&sr2, sizeof(sr2));
        int ret = SendIoctl(IOCTL_APPEXHYPER_GET_STATUS, &sr2, sizeof(sr2));
        TEST("0x906 succeeds", ret >= (int)sizeof(sr2));
        TEST("VmxEnabled==0", sr2.VmxEnabled == 0);
        TEST("VmcsAllocated==0", sr2.VmcsAllocated == 0);
        TEST("RuntimeAllowed==0", sr2.RuntimeAllowed == 0);
        TEST("FinalHardBlock==1", sr2.FinalHardBlock == 1);
    }

    CloseHandle(g_hDevice);

    printf("\n================================================\n");
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, g_passed + g_failed,
           g_failed, g_passed + g_failed);
    printf("================================================\n\n");

    if (g_failed == 0) {
        printf("OK: All runtime VMLAUNCH HLT checks PASS.\n");
    } else {
        printf("FAIL: Some runtime VMLAUNCH HLT checks FAILED.\n");
    }

    return g_failed > 0 ? 1 : 0;
}
