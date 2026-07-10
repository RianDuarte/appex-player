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
    printf("APPEXHyper VMCS Alloc/Load - Runtime Test\n");
    printf("BOOTFAST-VMCS-CLEAN-ALLOC1\n");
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

    // Step 6: 0x909 GET_ABI_SUMMARY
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
            TEST("AbiVersion == 5", abi.AbiVersion == 5);
            TEST("VmcsAllocLoadResultSize > 0", abi.VmcsAllocLoadResultSize > 0);
            TEST("VmcsAllocLoadResultSize == sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT)",
                 abi.VmcsAllocLoadResultSize == sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT));
            TEST("RuntimeAllowed==0", abi.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", abi.FinalHardBlock == 1);
        }
    }

    // Step 7: 0x90A GET_VMX_CAPABILITY
    printf("\n[STEP 7] GET_VMX_CAPABILITY (0x90A)\n");
    {
        APPEXHYPER_VMX_CAPABILITY_RESULT vc;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_VMX_CAPABILITY,
            NULL, 0, &vc, sizeof(vc), &returned, NULL
        );
        TEST("0x90A succeeds", ok != 0);
        if (ok) {
            TEST("RuntimeAllowed==0", vc.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", vc.FinalHardBlock == 1);
            TEST("VmxAllowedForNextPhase==1", vc.VmxAllowedForNextPhase == 1);
            printf("  VmxAllowedForNextPhase: %s\n",
                   vc.VmxAllowedForNextPhase ? "YES" : "NO");
        }
    }

    // Step 8: 0x90D GET_VMX_MSR_CAPS
    printf("\n[STEP 8] GET_VMX_MSR_CAPS (0x90D)\n");
    {
        APPEXHYPER_VMX_MSR_CAPS_RESULT mc;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS,
            NULL, 0, &mc, sizeof(mc), &returned, NULL
        );
        TEST("0x90D succeeds", ok != 0);
        if (ok) {
            TEST("RuntimeAllowed==0", mc.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", mc.FinalHardBlock == 1);
            TEST("PlannedControlsValid==1", mc.PlannedControlsValid == 1);
            printf("  PlannedControlsValid: %s\n",
                   mc.PlannedControlsValid ? "YES" : "NO");
        }
    }

    // Step 9: 0x90E VMCS_ALLOC_LOAD_ONCE (exactly one call)
    printf("\n[STEP 9] VMCS_ALLOC_LOAD_ONCE (0x90E) — first call\n");
    APPEXHYPER_VMCS_ALLOC_LOAD_RESULT vmcsResult;
    DWORD vmcsReturned = 0;
    BOOL vmcsOk = FALSE;
    {
        RtlZeroMemory(&vmcsResult, sizeof(vmcsResult));
        vmcsOk = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_VMCS_ALLOC_LOAD_ONCE,
            NULL, 0, &vmcsResult, sizeof(vmcsResult), &vmcsReturned, NULL
        );
        TEST("0x90E succeeds on first call", vmcsOk != 0);
    }

    if (!vmcsOk) {
        printf("  ERROR: 0x90E first call failed (err=%lu)\n", GetLastError());
        g_failed++;
    } else {
        printf("  Size=%lu Version=%lu Magic=0x%08X\n",
               vmcsResult.Size, vmcsResult.Version, vmcsResult.Magic);
        printf("  VmxAllowedForNextPhase=%lu MsrCapsValid=%lu\n",
               vmcsResult.VmxAllowedForNextPhase, vmcsResult.MsrCapsValid);
        printf("  VmxonRegionAllocated=%lu VmxonSucceeded=%lu\n",
               vmcsResult.VmxonRegionAllocated, vmcsResult.VmxonSucceeded);
        printf("  VmcsRegionAllocated=%lu VmcsClearSucceeded=%lu VmcsLoadSucceeded=%lu\n",
               vmcsResult.VmcsRegionAllocated, vmcsResult.VmcsClearSucceeded,
               vmcsResult.VmcsLoadSucceeded);
        printf("  VmxoffSucceeded=%lu Cr4Restored=%lu\n",
               vmcsResult.VmxoffSucceeded, vmcsResult.Cr4Restored);
        printf("  VmxonRegionFreed=%lu VmcsRegionFreed=%lu\n",
               vmcsResult.VmxonRegionFreed, vmcsResult.VmcsRegionFreed);
        printf("  ErrorStage=%lu NtStatus=%lu\n",
               vmcsResult.ErrorStage, vmcsResult.NtStatus);
        printf("  VmxonPhysAddr=0x%llx VmcsPhysAddr=0x%llx\n",
               vmcsResult.VmxonPhysicalAddress, vmcsResult.VmcsPhysicalAddress);
        printf("  Cr4Before=0x%llx Cr4AfterSet=0x%llx Cr4AfterRestore=0x%llx\n",
               vmcsResult.Cr4Before, vmcsResult.Cr4AfterSet,
               vmcsResult.Cr4AfterRestore);

        TEST("Size correct", vmcsResult.Size == sizeof(APPEXHYPER_VMCS_ALLOC_LOAD_RESULT));
        TEST("Magic correct", vmcsResult.Magic == APPEXHYPER_CONTRACT_MAGIC);
        TEST("RuntimeAllowed==0", vmcsResult.RuntimeAllowed == 0);
        TEST("FinalHardBlock==1", vmcsResult.FinalHardBlock == 1);
        TEST("VmxAllowedForNextPhase==1", vmcsResult.VmxAllowedForNextPhase == 1);
        TEST("MsrCapsValid==1", vmcsResult.MsrCapsValid == 1);
        TEST("VmxonRegionAllocated==1", vmcsResult.VmxonRegionAllocated == 1);
        TEST("VmxonRevisionWritten==1", vmcsResult.VmxonRevisionWritten == 1);
        TEST("VmxonAttempted==1", vmcsResult.VmxonAttempted == 1);
        TEST("VmxonSucceeded==1", vmcsResult.VmxonSucceeded == 1);
        TEST("VmcsRegionAllocated==1", vmcsResult.VmcsRegionAllocated == 1);
        TEST("VmcsRevisionWritten==1", vmcsResult.VmcsRevisionWritten == 1);
        TEST("VmcsClearAttempted==1", vmcsResult.VmcsClearAttempted == 1);
        TEST("VmcsClearSucceeded==1", vmcsResult.VmcsClearSucceeded == 1);
        TEST("VmcsLoadAttempted==1", vmcsResult.VmcsLoadAttempted == 1);
        TEST("VmcsLoadSucceeded==1", vmcsResult.VmcsLoadSucceeded == 1);
        TEST("VmxoffAttempted==1", vmcsResult.VmxoffAttempted == 1);
        TEST("VmxoffSucceeded==1", vmcsResult.VmxoffSucceeded == 1);
        TEST("Cr4VmxeSetAttempted==1", vmcsResult.Cr4VmxeSetAttempted == 1);
        TEST("Cr4VmxeSetSucceeded==1", vmcsResult.Cr4VmxeSetSucceeded == 1);
        TEST("Cr4Restored==1", vmcsResult.Cr4Restored == 1);
        TEST("VmxonRegionFreed==1", vmcsResult.VmxonRegionFreed == 1);
        TEST("VmcsRegionFreed==1", vmcsResult.VmcsRegionFreed == 1);
        TEST("VmxEnabledFinal==0", vmcsResult.VmxEnabledFinal == 0);
        TEST("VmcsAllocatedFinal==0", vmcsResult.VmcsAllocatedFinal == 0);
        TEST("VmcsLoadedFinal==0", vmcsResult.VmcsLoadedFinal == 0);
        TEST("VmlaunchAllowed==0", vmcsResult.VmlaunchAllowed == 0);
        TEST("AndroidBootAllowed==0", vmcsResult.AndroidBootAllowed == 0);
        TEST("ErrorStage==NONE", vmcsResult.ErrorStage == APPEXHYPER_VMCS_STAGE_NONE);
        TEST("NtStatus==0", vmcsResult.NtStatus == 0);

        printf("\n  VMX Revision ID: 0x%x (%lu)\n",
               vmcsResult.VmxRevisionId, vmcsResult.VmxRevisionId);
        printf("  VMX Region Size: %lu\n", vmcsResult.VmxRegionSize);
        printf("  VMX Memory Type: %lu\n", vmcsResult.VmxMemoryType);
    }

    // Step 10: Confirm state still safe after VMCS alloc/load
    printf("\n[STEP 10] GET_STATUS (0x906) — confirm state unchanged after VMCS op\n");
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
    printf("\nOK: All runtime VMCS alloc/load checks PASS.\n");
    return 0;
}
