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
    printf("APPEXHyper VMX Capability - Runtime Test\n");
    printf("BOOTFAST-VMX-CLEAN-CAPABILITY1\n");
    printf("================================================\n\n");

    // Open device
    HANDLE hDevice = CreateFileW(
        APPEXHYPER_USER_PATH_W,
        GENERIC_READ | GENERIC_WRITE,
        0, NULL, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, NULL
    );
    if (hDevice == INVALID_HANDLE_VALUE) {
        printf("ERROR: Cannot open device (err=%lu)\n", GetLastError());
        printf("  Is the APPEXHyper service running?\n");
        printf("  Run: sc.exe start APPEXHyper\n");
        return 1;
    }
    printf("Device opened: \\\\.\\APPEXHyper\n\n");

    printf("[SECTION 1] GET_VMX_CAPABILITY (0x90A)\n");
    {
        APPEXHYPER_VMX_CAPABILITY_RESULT vc;
        DWORD returned = 0;
        RtlZeroMemory(&vc, sizeof(vc));
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_VMX_CAPABILITY,
            NULL, 0, &vc, sizeof(vc), &returned, NULL
        );
        if (!ok) {
            printf("  IOCTL failed (err=%lu)\n", GetLastError());
            TEST("GET_VMX_CAPABILITY succeeds", 0);
        } else {
            TEST("GET_VMX_CAPABILITY succeeds", 1);
            TEST("Size == sizeof(result)", vc.Size == sizeof(vc));
            TEST("Version == APPEXHYPER_CONTRACT_VERSION", vc.Version == APPEXHYPER_CONTRACT_VERSION);
            TEST("Magic == APPEXHYPER_CONTRACT_MAGIC", vc.Magic == APPEXHYPER_CONTRACT_MAGIC);
            TEST("RuntimeAllowed == 0", vc.RuntimeAllowed == 0);
            TEST("FinalHardBlock == 1", vc.FinalHardBlock == 1);
            TEST("VmxEnabled == 0", vc.VmxEnabled == 0);
            TEST("VmcsAllocated == 0", vc.VmcsAllocated == 0);
            TEST("VmlaunchAllowed == 0", vc.VmlaunchAllowed == 0);
            TEST("AndroidBootAllowed == 0", vc.AndroidBootAllowed == 0);

            // CPUID results (read-only, no VMXON executed)
            printf("\n  CPUID VMX Supported: %s\n",
                   vc.CpuidVmxSupported ? "YES" : "NO");
            printf("  CPUID Hypervisor Present: %s\n",
                   vc.CpuidHypervisorPresent ? "YES" : "NO");
            TEST("CpuidVmxSupported is 0 or 1",
                 vc.CpuidVmxSupported == 0 || vc.CpuidVmxSupported == 1);
            TEST("CpuidHypervisorPresent is 0 or 1",
                 vc.CpuidHypervisorPresent == 0 || vc.CpuidHypervisorPresent == 1);

            // FeatureControl MSR results
            printf("\n  FeatureControl: readable=%s locked=%s outsideSMX=%s\n",
                   vc.FeatureControlMsrReadable ? "YES" : "NO",
                   vc.FeatureControlLocked ? "YES" : "NO",
                   vc.FeatureControlVmxOutsideSmx ? "YES" : "NO");
            TEST("FeatureControlMsrReadable is 0 or 1",
                 vc.FeatureControlMsrReadable == 0 || vc.FeatureControlMsrReadable == 1);

            // VMX_BASIC MSR results
            printf("\n  VMX_BASIC: readable=%s revision=0x%x regionSize=%u memType=%u trueCtrls=%s\n",
                   vc.VmxBasicMsrReadable ? "YES" : "NO",
                   vc.VmxRevisionId,
                   vc.VmxRegionSize,
                   vc.VmxMemoryType,
                   vc.VmxTrueControlsSupported ? "YES" : "NO");
            TEST("VmxBasicMsrReadable is 0 or 1",
                 vc.VmxBasicMsrReadable == 0 || vc.VmxBasicMsrReadable == 1);

            // VmxAllowedForNextPhase logic
            printf("\n  VmxAllowedForNextPhase: %s\n",
                   vc.VmxAllowedForNextPhase ? "YES" : "NO");
            if (vc.VmxAllowedForNextPhase == 1) {
                TEST("If allowed: CPUID VMX=1",
                     vc.CpuidVmxSupported == 1);
                TEST("If allowed: FeatureControl readable=1",
                     vc.FeatureControlMsrReadable == 1);
                TEST("If allowed: FeatureControl locked=1",
                     vc.FeatureControlLocked == 1);
                TEST("If allowed: FeatureControl outside SMX=1",
                     vc.FeatureControlVmxOutsideSmx == 1);
                TEST("If allowed: VMX_BASIC readable=1",
                     vc.VmxBasicMsrReadable == 1);
            }
        }
    }

    printf("\n[SECTION 2] GET_STATUS (0x906) — confirm VmxEnabled=0\n");
    {
        APPEXHYPER_STATUS_RESULT sr;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_STATUS,
            NULL, 0, &sr, sizeof(sr), &returned, NULL
        );
        if (!ok) {
            TEST("GET_STATUS succeeds", 0);
        } else {
            TEST("GET_STATUS succeeds", 1);
            TEST("VmxEnabled == 0", sr.VmxEnabled == 0);
            TEST("VmcsAllocated == 0", sr.VmcsAllocated == 0);
            TEST("RuntimeAllowed == 0", sr.RuntimeAllowed == 0);
            TEST("FinalHardBlock == 1", sr.FinalHardBlock == 1);
        }
    }

    printf("\n[SECTION 3] GET_SAFETY_FLAGS (0x907) — confirm AndroidBootAllowed=0\n");
    {
        APPEXHYPER_SAFETY_FLAGS_RESULT sf;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_SAFETY_FLAGS,
            NULL, 0, &sf, sizeof(sf), &returned, NULL
        );
        if (!ok) {
            TEST("GET_SAFETY_FLAGS succeeds", 0);
        } else {
            TEST("GET_SAFETY_FLAGS succeeds", 1);
            TEST("AndroidBootAllowed == 0", sf.AndroidBootAllowed == 0);
            TEST("VmxCodePresent == 0 (capability only, no VMX operation)",
                 sf.VmxCodePresent == 0);
            TEST("RuntimeAllowed == 0", sf.RuntimeAllowed == 0);
            TEST("FinalHardBlock == 1", sf.FinalHardBlock == 1);
        }
    }

    printf("\n[SECTION 4] ABI_SUMMARY (0x909) — VmxCapabilityResultSize present\n");
    {
        APPEXHYPER_ABI_SUMMARY abi;
        DWORD returned = 0;
        BOOL ok = DeviceIoControl(
            hDevice, IOCTL_APPEXHYPER_GET_ABI_SUMMARY,
            NULL, 0, &abi, sizeof(abi), &returned, NULL
        );
        if (!ok) {
            TEST("GET_ABI_SUMMARY succeeds", 0);
        } else {
            TEST("GET_ABI_SUMMARY succeeds", 1);
            TEST("AbiVersion == 2", abi.AbiVersion == 2);
            TEST("VmxCapabilityResultSize > 0",
                 abi.VmxCapabilityResultSize > 0);
            TEST("VmxCapabilityResultSize == sizeof(APPEXHYPER_VMX_CAPABILITY_RESULT)",
                 abi.VmxCapabilityResultSize == sizeof(APPEXHYPER_VMX_CAPABILITY_RESULT));
            TEST("RuntimeAllowed == 0", abi.RuntimeAllowed == 0);
            TEST("FinalHardBlock == 1", abi.FinalHardBlock == 1);
        }
    }

    CloseHandle(hDevice);
    printf("\n================================================\n");
    int total = g_passed + g_failed;
    printf("RESULTS: %d/%d passed, %d/%d failed\n",
           g_passed, total, g_failed, total);
    printf("================================================\n");

    if (g_failed > 0) return 1;
    printf("\nOK: All runtime VMX capability checks PASS.\n");
    return 0;
}
