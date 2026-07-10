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

int main() {
    printf("================================================\n");
    printf("APPEXHyper VMCS Write HLT State - Runtime\n");
    printf("BOOTFAST-VMCS-CLEAN-WRITE-CONTROLS-HOST-GUEST-HLT1\n");
    printf("================================================\n\n");

    HANDLE hDevice = CreateFileW(
        APPEXHYPER_USER_PATH_W,
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL
    );
    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("ERROR: Cannot open device (err=%lu)\n", GetLastError());
        return 1;
    }
    printf("Device opened: \\\\.\\APPEXHyper\n\n");

    // Step 1: 0x900 BUILD_IDENTITY
    printf("[STEP 1] BUILD_IDENTITY (0x900)\n");
    {
        APPEXHYPER_BUILD_IDENTITY bi;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_BUILD_IDENTITY,
            NULL, 0, &bi, sizeof(bi), &returned, NULL
        );
        TEST("0x900 succeeds", ok != 0);
        if (ok) {
            TEST("RuntimeAllowed==0", bi.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", bi.FinalHardBlock == 1);
        }
    }

    // Step 2: 0x901 PING
    printf("\n[STEP 2] PING (0x901)\n");
    {
        APPEXHYPER_PING_RESULT pr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_PING,
            NULL, 0, &pr, sizeof(pr), &returned, NULL
        );
        TEST("0x901 succeeds", ok != 0);
        if (ok) {
            TEST("RuntimeAllowed==0", pr.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", pr.FinalHardBlock == 1);
        }
    }

    // Step 3: 0x902 GET_VERSION
    printf("\n[STEP 3] GET_VERSION (0x902)\n");
    {
        APPEXHYPER_VERSION_RESULT vr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_VERSION,
            NULL, 0, &vr, sizeof(vr), &returned, NULL
        );
        TEST("0x902 succeeds", ok != 0);
        if (ok) {
            TEST("RuntimeAllowed==0", vr.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", vr.FinalHardBlock == 1);
        }
    }

    // Step 4: 0x906 GET_STATUS
    printf("\n[STEP 4] GET_STATUS (0x906)\n");
    {
        APPEXHYPER_STATUS_RESULT sr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_STATUS,
            NULL, 0, &sr, sizeof(sr), &returned, NULL
        );
        TEST("0x906 succeeds", ok != 0);
        if (ok) {
            TEST("RuntimeAllowed==0", sr.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", sr.FinalHardBlock == 1);
            TEST("DriverLoaded==1", sr.DriverLoaded == 1);
        }
    }

    // Step 5: 0x907 GET_SAFETY_FLAGS
    printf("\n[STEP 5] GET_SAFETY_FLAGS (0x907)\n");
    {
        APPEXHYPER_SAFETY_FLAGS_RESULT sf;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_SAFETY_FLAGS,
            NULL, 0, &sf, sizeof(sf), &returned, NULL
        );
        TEST("0x907 succeeds", ok != 0);
        if (ok) {
            TEST("RuntimeAllowed==0", sf.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", sf.FinalHardBlock == 1);
            TEST("LegacyDriverCompiled==0", sf.LegacyDriverCompiled == 0);
            TEST("LegacyDriverLoaded==0", sf.LegacyDriverLoaded == 0);
        }
    }

    // Step 6: 0x909 GET_ABI_SUMMARY (check ABI v6, new struct size)
    printf("\n[STEP 6] GET_ABI_SUMMARY (0x909)\n");
    {
        APPEXHYPER_ABI_SUMMARY abi;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_ABI_SUMMARY,
            NULL, 0, &abi, sizeof(abi), &returned, NULL
        );
        TEST("0x909 succeeds", ok != 0);
        if (ok) {
            TEST("AbiVersion == 7", abi.AbiVersion == 7);
            TEST("VmcsWriteHltStateResultSize > 0", abi.VmcsWriteHltStateResultSize > 0);
            TEST("VmcsWriteHltStateResultSize == sizeof(result)",
                 abi.VmcsWriteHltStateResultSize == sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT));
            TEST("RuntimeAllowed==0", abi.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", abi.FinalHardBlock == 1);
        }
    }

    // Step 7: 0x90F VMCS_WRITE_HLT_STATE_ONCE (exactly one call)
    printf("\n[STEP 7] VMCS_WRITE_HLT_STATE_ONCE (0x90F)\n");
    APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT wr;
    DWORD wrReturned = 0;
    BOOL wrOk = FALSE;
    {
        RtlZeroMemory(&wr, sizeof(wr));
        wrOk = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_VMCS_WRITE_HLT_STATE_ONCE,
            NULL, 0, &wr, sizeof(wr), &wrReturned, NULL
        );
        TEST("0x90F succeeds on first call", wrOk != 0);
    }

    if (!wrOk) {
        printf("  ERROR: 0x90F first call failed (err=%lu)\n", GetLastError());
        g_failed++;
    } else {
        printf("  Size=%lu Version=%lu Magic=0x%08X\n",
               wr.Size, wr.Version, wr.Magic);
        printf("  VmxAllowedForNextPhase=%lu MsrCapsValid=%lu\n",
               wr.VmxAllowedForNextPhase, wr.MsrCapsValid);
        printf("  VmxonSucceeded=%lu VmcsClearSucceeded=%lu VmcsLoadSucceeded=%lu\n",
               wr.VmxonSucceeded, wr.VmcsClearSucceeded, wr.VmcsLoadSucceeded);
        printf("  GuestPageAllocated=%lu GuestHltWritten=%lu\n",
               wr.GuestPageAllocated, wr.GuestHltWritten);
        printf("  ControlsWritten=%lu HostStateWritten=%lu GuestStateWritten=%lu\n",
               wr.ControlsWritten, wr.HostStateWritten, wr.GuestStateWritten);
        printf("  VmwriteAttempted=%lu VmwriteSucceeded=%lu VmwriteFailed=%lu\n",
               wr.VmwriteAttempted, wr.VmwriteSucceededCount, wr.VmwriteFailedCount);
        printf("  VmreadAttempted=%lu VmreadSucceeded=%lu VmreadFailed=%lu\n",
               wr.VmreadAttempted, wr.VmreadSucceededCount, wr.VmreadFailedCount);
        printf("  VmxoffSucceeded=%lu Cr4Restored=%lu\n",
               wr.VmxoffSucceeded, wr.Cr4Restored);
        printf("  GuestPageFreed=%lu VmxonRegionFreed=%lu VmcsRegionFreed=%lu\n",
               wr.GuestPageFreed, wr.VmxonRegionFreed, wr.VmcsRegionFreed);
        printf("  VmwriteFailedField=0x%08lX VmwriteFailedStatus=0x%02X VmwriteFailedValue=0x%llX\n",
               wr.VmwriteFailedField, wr.VmwriteFailedStatus, wr.VmwriteFailedValue);
        printf("  ErrorStage=%lu NtStatus=%lu\n",
               wr.ErrorStage, wr.NtStatus);
        printf("  GuestPhys=0x%llx GuestVirt=0x%llx\n",
               wr.GuestPhysicalAddress, wr.GuestVirtualAddress);
        printf("  GuestRip=0x%llx GuestRsp=0x%llx\n",
               wr.GuestRip, wr.GuestRsp);
        printf("  HostRip=0x%llx HostRsp=0x%llx\n",
               wr.HostRip, wr.HostRsp);

        TEST("Size correct", wr.Size == sizeof(APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT));
        TEST("Magic correct", wr.Magic == APPEXHYPER_CONTRACT_MAGIC);
        TEST("RuntimeAllowed==0", wr.RuntimeAllowed == 0);
        TEST("FinalHardBlock==1", wr.FinalHardBlock == 1);
        TEST("VmxAllowedForNextPhase==1", wr.VmxAllowedForNextPhase == 1);
        TEST("MsrCapsValid==1", wr.MsrCapsValid == 1);
        TEST("VmxonRegionAllocated==1", wr.VmxonRegionAllocated == 1);
        TEST("VmxonRevisionWritten==1", wr.VmxonRevisionWritten == 1);
        TEST("VmxonAttempted==1", wr.VmxonAttempted == 1);
        TEST("VmxonSucceeded==1", wr.VmxonSucceeded == 1);
        TEST("VmcsRegionAllocated==1", wr.VmcsRegionAllocated == 1);
        TEST("VmcsRevisionWritten==1", wr.VmcsRevisionWritten == 1);
        TEST("VmcsClearAttempted==1", wr.VmcsClearAttempted == 1);
        TEST("VmcsClearSucceeded==1", wr.VmcsClearSucceeded == 1);
        TEST("VmcsLoadAttempted==1", wr.VmcsLoadAttempted == 1);
        TEST("VmcsLoadSucceeded==1", wr.VmcsLoadSucceeded == 1);
        TEST("GuestPageAllocated==1", wr.GuestPageAllocated == 1);
        TEST("ControlsWritten==1", wr.ControlsWritten == 1);
        TEST("VmwriteAttempted > 0", wr.VmwriteAttempted > 0);
        TEST("VmwriteFailedCount <= VmwriteAttempted",
             wr.VmwriteFailedCount <= wr.VmwriteAttempted);
        TEST("VmreadAttempted > 0", wr.VmreadAttempted > 0);
        TEST("VmxoffAttempted==1", wr.VmxoffAttempted == 1);
        TEST("VmxoffSucceeded==1", wr.VmxoffSucceeded == 1);
        TEST("Cr4VmxeSetAttempted==1", wr.Cr4VmxeSetAttempted == 1);
        TEST("Cr4VmxeSetSucceeded==1", wr.Cr4VmxeSetSucceeded == 1);
        TEST("Cr4Restored==1", wr.Cr4Restored == 1);
        TEST("GuestPageFreed==1", wr.GuestPageFreed == 1);
        TEST("VmxonRegionFreed==1", wr.VmxonRegionFreed == 1);
        TEST("VmcsRegionFreed==1", wr.VmcsRegionFreed == 1);
        TEST("VmxEnabledFinal==0", wr.VmxEnabledFinal == 0);
        TEST("VmcsAllocatedFinal==0", wr.VmcsAllocatedFinal == 0);
        TEST("VmcsLoadedFinal==0", wr.VmcsLoadedFinal == 0);
        TEST("VmlaunchAllowed==0", wr.VmlaunchAllowed == 0);
        TEST("AndroidBootAllowed==0", wr.AndroidBootAllowed == 0);
        TEST("ErrorStage==NONE", wr.ErrorStage == APPEXHYPER_VMCS_WRITE_STAGE_NONE);
        TEST("NtStatus==0", wr.NtStatus == 0);
        TEST("GuestPhysicalAddress > 0", wr.GuestPhysicalAddress > 0);
        TEST("GuestVirtualAddress > 0", wr.GuestVirtualAddress > 0);
        TEST("GuestRip == GuestPhysicalAddress", wr.GuestRip == wr.GuestPhysicalAddress);
        TEST("HostRip > 0", wr.HostRip > 0);
        TEST("HostRsp > 0", wr.HostRsp > 0);
    }

    // Step 8: Confirm state still safe after VMCS write HLT op
    printf("\n[STEP 8] GET_STATUS (0x906) — confirm state unchanged after op\n");
    {
        APPEXHYPER_STATUS_RESULT sr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_STATUS,
            NULL, 0, &sr, sizeof(sr), &returned, NULL
        );
        TEST("0x906 succeeds", ok != 0);
        if (ok) {
            TEST("VmxEnabled==0", sr.VmxEnabled == 0);
            TEST("VmcsAllocated==0", sr.VmcsAllocated == 0);
            TEST("RuntimeAllowed==0", sr.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", sr.FinalHardBlock == 1);
        }
    }

    CloseHandle(hDevice);
    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All runtime VMCS write HLT state checks PASS.\n");
    return 0;
}
