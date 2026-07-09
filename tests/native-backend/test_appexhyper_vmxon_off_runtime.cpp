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
    printf("APPEXHyper VMXON/OFF - Runtime Test\n");
    printf("BOOTFAST-VMX-CLEAN-VMXON-OFF1\n");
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

    // Step 1: Confirm capability
    printf("[STEP 1] GET_VMX_CAPABILITY (0x90A)\n");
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
            printf("  VmxAllowedForNextPhase: %s\n\n",
                   vc.VmxAllowedForNextPhase ? "YES" : "NO");
        }
    }

    // Step 2: BLOCKED_CHECK (0x90B)
    printf("[STEP 2] VMXON_OFF_BLOCKED_CHECK (0x90B)\n");
    {
        APPEXHYPER_VMXON_OFF_RESULT vr;
        DWORD returned = 0;
        RtlZeroMemory(&vr, sizeof(vr));
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_VMXON_OFF_BLOCKED_CHECK,
            NULL, 0, &vr, sizeof(vr), &returned, NULL
        );
        TEST("0x90B succeeds", ok != 0);
        if (ok) {
            TEST("BlockedByDefault==1", vr.BlockedByDefault == 1);
            TEST("VmxonAttempted==0", vr.VmxonAttempted == 0);
            TEST("VmxonSucceeded==0", vr.VmxonSucceeded == 0);
            TEST("VmxoffAttempted==0", vr.VmxoffAttempted == 0);
            TEST("VmxoffSucceeded==0", vr.VmxoffSucceeded == 0);
            TEST("RuntimeAllowed==0", vr.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", vr.FinalHardBlock == 1);
            TEST("VmxEnabledFinal==0", vr.VmxEnabledFinal == 0);
            TEST("VmcsAllocatedFinal==0", vr.VmcsAllocatedFinal == 0);
            TEST("VmlaunchAllowed==0", vr.VmlaunchAllowed == 0);
            TEST("AndroidBootAllowed==0", vr.AndroidBootAllowed == 0);
            TEST("ErrorStage==BLOCKED", vr.ErrorStage == APPEXHYPER_VMXON_STAGE_BLOCKED);
            printf("\n");
        }
    }

    // Step 3: ENABLED_ONCE (0x90C) — exactly once
    printf("[STEP 3] VMXON_OFF_ENABLED_ONCE (0x90C)\n");
    {
        APPEXHYPER_VMXON_OFF_RESULT vr;
        DWORD returned = 0;
        RtlZeroMemory(&vr, sizeof(vr));
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE,
            NULL, 0, &vr, sizeof(vr), &returned, NULL
        );
        TEST("0x90C succeeds", ok != 0);
        if (ok) {
            TEST("RequestedEnabledOnce==1", vr.RequestedEnabledOnce == 1);
            TEST("VmxonRegionAllocated==1", vr.VmxonRegionAllocated == 1);
            TEST("VmxonRevisionWritten==1", vr.VmxonRevisionWritten == 1);
            TEST("Cr4VmxeSetAttempted==1", vr.Cr4VmxeSetAttempted == 1);
            TEST("Cr4VmxeSetSucceeded==1", vr.Cr4VmxeSetSucceeded == 1);
            TEST("VmxonAttempted==1", vr.VmxonAttempted == 1);
            TEST("VmxonSucceeded==1", vr.VmxonSucceeded == 1);
            TEST("VmxoffAttempted==1", vr.VmxoffAttempted == 1);
            TEST("VmxoffSucceeded==1", vr.VmxoffSucceeded == 1);
            TEST("Cr4Restored==1", vr.Cr4Restored == 1);
            TEST("VmxonRegionFreed==1", vr.VmxonRegionFreed == 1);
            TEST("VmxEnabledFinal==0", vr.VmxEnabledFinal == 0);
            TEST("VmcsAllocatedFinal==0", vr.VmcsAllocatedFinal == 0);
            TEST("VmlaunchAllowed==0", vr.VmlaunchAllowed == 0);
            TEST("AndroidBootAllowed==0", vr.AndroidBootAllowed == 0);
            TEST("ErrorStage==NONE", vr.ErrorStage == APPEXHYPER_VMXON_STAGE_NONE);
            TEST("NtStatus==0", vr.NtStatus == 0);

            printf("\n  CR4 Before:      0x%llx\n", vr.Cr4Before);
            printf("  CR4 After Set:   0x%llx\n", vr.Cr4AfterSet);
            printf("  CR4 After Rest:  0x%llx\n", vr.Cr4AfterRestore);
            printf("  VMXON Phys Addr: 0x%llx\n", vr.VmxonPhysicalAddress);
            printf("  VMX Revision:    0x%x\n", vr.VmxRevisionId);
            printf("  VMX Region Size: %u\n", vr.VmxRegionSize);
        }
    }

    // Step 4: Confirm state still safe after VMXON/OFF
    printf("\n[STEP 4] GET_STATUS (0x906) — confirm state unchanged\n");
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

    printf("\n[STEP 5] GET_ABI_SUMMARY (0x909) — confirm ABI v3\n");
    {
        APPEXHYPER_ABI_SUMMARY abi;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_ABI_SUMMARY,
            NULL, 0, &abi, sizeof(abi), &returned, NULL
        );
        TEST("0x909 succeeds", ok != 0);
        if (ok) {
            TEST("AbiVersion == 3", abi.AbiVersion == 3);
            TEST("VmxonOffResultSize > 0", abi.VmxonOffResultSize > 0);
            TEST("VmxonOffResultSize == sizeof(APPEXHYPER_VMXON_OFF_RESULT)",
                 abi.VmxonOffResultSize == sizeof(APPEXHYPER_VMXON_OFF_RESULT));
            TEST("RuntimeAllowed==0", abi.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", abi.FinalHardBlock == 1);
        }
    }

    CloseHandle(hDevice);
    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All runtime VMXON/OFF checks PASS.\n");
    return 0;
}
