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

static ULONG AdjustFromPair(ULONG desired, ULONG allowed0, ULONG allowed1) {
    ULONG adj = desired;
    adj |= allowed0;
    adj &= allowed1;
    return adj;
}

int main() {
    printf("================================================\n");
    printf("APPEXHyper VMX MSR Caps - Runtime Test\n");
    printf("BOOTFAST-VMX-CLEAN-MSR-CAPS1\n");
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

    // Step 1: 0x90A — confirm capability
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
            TEST("VmxAllowedForNextPhase==1", vc.VmxAllowedForNextPhase == 1);
            printf("  TrueControlsSupported: %s\n", vc.VmxTrueControlsSupported ? "YES" : "NO");
            printf("  VmxAllowedForNextPhase: %s\n\n", vc.VmxAllowedForNextPhase ? "YES" : "NO");
        }
    }

    // Step 2: 0x90D — MSR caps
    printf("[STEP 2] GET_VMX_MSR_CAPS (0x90D)\n");
    {
        APPEXHYPER_VMX_MSR_CAPS_RESULT mc;
        DWORD returned = 0;
        RtlZeroMemory(&mc, sizeof(mc));
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS,
            NULL, 0, &mc, sizeof(mc), &returned, NULL
        );
        TEST("0x90D succeeds", ok != 0);
        if (ok) {
            TEST("Size correct", mc.Size == sizeof(mc));
            TEST("Magic correct", mc.Magic == APPEXHYPER_CONTRACT_MAGIC);
            TEST("RuntimeAllowed==0", mc.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", mc.FinalHardBlock == 1);
            TEST("VmxEnabled==0", mc.VmxEnabled == 0);
            TEST("VmcsAllocated==0", mc.VmcsAllocated == 0);
            TEST("VmlaunchAllowed==0", mc.VmlaunchAllowed == 0);
            TEST("AndroidBootAllowed==0", mc.AndroidBootAllowed == 0);
            TEST("VmxAllowedForNextPhase==1", mc.VmxAllowedForNextPhase == 1);
            TEST("VmxBasicTrueControlsSupported==1", mc.VmxBasicTrueControlsSupported == 1);
            TEST("PinBased.Readable==1", mc.PinBased.Readable == 1);
            TEST("PinBased.Msr==0x481", mc.PinBased.Msr == 0x481);
            TEST("PrimaryProcessorBased.Readable==1", mc.PrimaryProcessorBased.Readable == 1);
            TEST("ExitControls.Readable==1", mc.ExitControls.Readable == 1);
            TEST("EntryControls.Readable==1", mc.EntryControls.Readable == 1);
            TEST("TruePinBased.Readable==1", mc.TruePinBased.Readable == 1);
            TEST("TruePrimaryProcessorBased.Readable==1", mc.TruePrimaryProcessorBased.Readable == 1);
            TEST("TrueExitControls.Readable==1", mc.TrueExitControls.Readable == 1);
            TEST("TrueEntryControls.Readable==1", mc.TrueEntryControls.Readable == 1);
            TEST("Cr0Fixed0Readable==1", mc.Cr0Fixed0Readable == 1);
            TEST("Cr0Fixed1Readable==1", mc.Cr0Fixed1Readable == 1);
            TEST("Cr4Fixed0Readable==1", mc.Cr4Fixed0Readable == 1);
            TEST("Cr4Fixed1Readable==1", mc.Cr4Fixed1Readable == 1);
            TEST("ErrorStage==NONE", mc.ErrorStage == APPEXHYPER_MSR_CAPS_STAGE_NONE);
            TEST("PlannedControlsValid==1", mc.PlannedControlsValid == 1);

            // Validate planned controls against allowed0/allowed1
            PAPPEXHYPER_VMX_CONTROL_MSR_PAIR ref;
            ULONG adj;

            ref = mc.VmxBasicTrueControlsSupported ? &mc.TruePinBased : &mc.PinBased;
            adj = AdjustFromPair(mc.PlannedPinBasedControls, ref->Allowed0, ref->Allowed1);
            TEST("PlannedPinBased valid vs ref",
                 adj == mc.PlannedPinBasedControls);

            ref = mc.VmxBasicTrueControlsSupported ? &mc.TruePrimaryProcessorBased : &mc.PrimaryProcessorBased;
            adj = AdjustFromPair(mc.PlannedPrimaryProcessorControls, ref->Allowed0, ref->Allowed1);
            TEST("PlannedPrimaryControls valid vs ref",
                 adj == mc.PlannedPrimaryProcessorControls);

            ref = mc.VmxBasicTrueControlsSupported ? &mc.TrueExitControls : &mc.ExitControls;
            adj = AdjustFromPair(mc.PlannedExitControls, ref->Allowed0, ref->Allowed1);
            TEST("PlannedExitControls valid vs ref",
                 adj == mc.PlannedExitControls);

            ref = mc.VmxBasicTrueControlsSupported ? &mc.TrueEntryControls : &mc.EntryControls;
            adj = AdjustFromPair(mc.PlannedEntryControls, ref->Allowed0, ref->Allowed1);
            TEST("PlannedEntryControls valid vs ref",
                 adj == mc.PlannedEntryControls);

            printf("\n  ==== Control MSRs ====\n");
            printf("  PinBased:      raw=0x%llx allowed0=0x%08X allowed1=0x%08X\n",
                   mc.PinBased.Raw, mc.PinBased.Allowed0, mc.PinBased.Allowed1);
            printf("  PrimaryProc:   raw=0x%llx allowed0=0x%08X allowed1=0x%08X\n",
                   mc.PrimaryProcessorBased.Raw, mc.PrimaryProcessorBased.Allowed0, mc.PrimaryProcessorBased.Allowed1);
            printf("  ExitControls:  raw=0x%llx allowed0=0x%08X allowed1=0x%08X\n",
                   mc.ExitControls.Raw, mc.ExitControls.Allowed0, mc.ExitControls.Allowed1);
            printf("  EntryControls: raw=0x%llx allowed0=0x%08X allowed1=0x%08X\n",
                   mc.EntryControls.Raw, mc.EntryControls.Allowed0, mc.EntryControls.Allowed1);

            printf("\n  ==== True Control MSRs ====\n");
            printf("  TruePinBased:      raw=0x%llx allowed0=0x%08X allowed1=0x%08X\n",
                   mc.TruePinBased.Raw, mc.TruePinBased.Allowed0, mc.TruePinBased.Allowed1);
            printf("  TruePrimaryProc:   raw=0x%llx allowed0=0x%08X allowed1=0x%08X\n",
                   mc.TruePrimaryProcessorBased.Raw, mc.TruePrimaryProcessorBased.Allowed0, mc.TruePrimaryProcessorBased.Allowed1);
            printf("  TrueExitControls:  raw=0x%llx allowed0=0x%08X allowed1=0x%08X\n",
                   mc.TrueExitControls.Raw, mc.TrueExitControls.Allowed0, mc.TrueExitControls.Allowed1);
            printf("  TrueEntryControls: raw=0x%llx allowed0=0x%08X allowed1=0x%08X\n",
                   mc.TrueEntryControls.Raw, mc.TrueEntryControls.Allowed0, mc.TrueEntryControls.Allowed1);

            printf("\n  ==== Secondary / EPT / CR ====\n");
            printf("  SecondaryControlsAvailable: %s\n",
                   mc.SecondaryControlsAvailable ? "YES" : "NO");
            printf("  SecondaryProc: readable=%s raw=0x%llx\n",
                   mc.SecondaryProcessorBased.Readable ? "YES" : "NO",
                   mc.SecondaryProcessorBased.Raw);
            printf("  EptVpidCap: readable=%s raw=0x%llx\n",
                   mc.EptVpidCapReadable ? "YES" : "NO", mc.EptVpidCapRaw);
            printf("  CR0 fixed0: 0x%llx\n", mc.Cr0Fixed0Raw);
            printf("  CR0 fixed1: 0x%llx\n", mc.Cr0Fixed1Raw);
            printf("  CR4 fixed0: 0x%llx\n", mc.Cr4Fixed0Raw);
            printf("  CR4 fixed1: 0x%llx\n", mc.Cr4Fixed1Raw);

            printf("\n  ==== Planned Controls ====\n");
            printf("  PlannedPinBasedControls:       0x%08X\n", mc.PlannedPinBasedControls);
            printf("  PlannedPrimaryProcessorControls: 0x%08X\n", mc.PlannedPrimaryProcessorControls);
            printf("  PlannedSecondaryProcessorControls: 0x%08X\n", mc.PlannedSecondaryProcessorControls);
            printf("  PlannedExitControls:             0x%08X\n", mc.PlannedExitControls);
            printf("  PlannedEntryControls:            0x%08X\n", mc.PlannedEntryControls);
            printf("  PlannedControlsValid: %s\n",
                   mc.PlannedControlsValid ? "YES" : "NO");
        }
    }

    // Step 3: 0x909 — ABI v4
    printf("\n[STEP 3] GET_ABI_SUMMARY (0x909) — confirm ABI v4\n");
    {
        APPEXHYPER_ABI_SUMMARY abi;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_ABI_SUMMARY,
            NULL, 0, &abi, sizeof(abi), &returned, NULL
        );
        TEST("0x909 succeeds", ok != 0);
        if (ok) {
            TEST("AbiVersion == 4", abi.AbiVersion == 4);
            TEST("VmxMsrCapsResultSize > 0", abi.VmxMsrCapsResultSize > 0);
            TEST("VmxMsrCapsResultSize == sizeof(APPEXHYPER_VMX_MSR_CAPS_RESULT)",
                 abi.VmxMsrCapsResultSize == sizeof(APPEXHYPER_VMX_MSR_CAPS_RESULT));
            TEST("RuntimeAllowed==0", abi.RuntimeAllowed == 0);
            TEST("FinalHardBlock==1", abi.FinalHardBlock == 1);
        }
    }

    // Step 4: 0x906 — confirm state unchanged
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

    CloseHandle(hDevice);
    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All runtime MSR caps checks PASS.\n");
    return 0;
}
