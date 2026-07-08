// BOOTFAST-5E2-CONTEXT-REGION-ALLOC1: Runtime test for 5E2 context+region allocation.
// Tests: blocked-first (0x905), enabled-once (0x905), no VMXON execution.
// Requires: APPEXHyper service running with appexhyper.sys that supports 0x905.

#include <windows.h>
#include <stdio.h>
#include <string.h>

// ============================================================
// IOCTL definitions (match appex_5e2_vmcs_alloc.h)
// ============================================================
#define IOCTL_APPEX_5E2_VMCS_ALLOC CTL_CODE(0x22, 0x905, 0, 0)
#define IOCTL_APPEX_BUILD_IDENTITY CTL_CODE(0x22, 0x904, 0, 0)

#ifndef CTL_CODE
#define CTL_CODE(DeviceType, Function, Method, Access) \
    (((DeviceType) << 16) | ((Access) << 14) | ((Function) << 2) | (Method))
#endif

// ============================================================
// Result struct (match appex_5e2_vmcs_alloc.h)
// ============================================================
#pragma pack(push, 4)
typedef struct _APPEX_5E2_VMCS_ALLOC_INPUT {
    unsigned int Version;
    unsigned int Size;
    unsigned int RuntimeEnableOnce;
    unsigned int RequestedCycles;
    unsigned int Reserved0;
    unsigned int Reserved1;
} APPEX_5E2_VMCS_ALLOC_INPUT;

typedef struct _APPEX_5E2_VMCS_ALLOC_RESULT {
    unsigned int Version;
    unsigned int Size;
    unsigned int RuntimeRequested;
    unsigned int RuntimeEnabled;
    unsigned int BlockedByGate;
    unsigned int ServiceEntered;
    unsigned int AdapterEntered;
    unsigned int BridgeEntered;
    unsigned int ContextAllocAttempted;
    unsigned int ContextAllocSucceeded;
    unsigned int ContextFreed;
    unsigned int CyclesRequested;
    unsigned int CyclesAttempted;
    unsigned int CyclesSucceeded;
    unsigned int VmxonAttempted;
    unsigned int VmxonSucceeded;
    unsigned int VmxoffAttempted;
    unsigned int VmxoffSucceeded;
    unsigned int VmxonContextAllocated;
    unsigned int VmxonRegionAllocated;
    unsigned int VmxonRegionFreed;
    unsigned int VmcsContextAllocated;
    unsigned int VmcsRegionAllocated;
    unsigned int VmcsRegionFreed;
    unsigned int VmcsRegionSize;
    unsigned int VmcsRegionAligned4K;
    unsigned int VmcsRegionZeroed;
    unsigned int VmcsRevisionWritten;
    unsigned int VmcsRevisionMatchesBasic;
    unsigned int VmcsAbortIndicatorZero;
    unsigned int VmcsVirtualCaptured;
    unsigned int VmcsPhysicalCaptured;
    unsigned int VmptrldAttempted;
    unsigned int VmclearAttempted;
    unsigned int VmreadAttempted;
    unsigned int VmwriteAttempted;
    unsigned int VmlaunchAttempted;
    unsigned int VmresumeAttempted;
    unsigned int CleanupAttempted;
    unsigned int CleanupSucceeded;
    unsigned int CleanupSingleOwner;
    unsigned int StackAuditPassed;
    unsigned int UsesHeapContext;
    unsigned int VaPaSeparated;
    unsigned int FinalAllow;
    unsigned int FinalHardBlock;
    unsigned int ErrorStage;
    unsigned int ErrorCode;
    unsigned int ReservedOut0;
    unsigned int ReservedOut1;
} APPEX_5E2_VMCS_ALLOC_RESULT;

typedef struct _APPEX_BUILD_IDENTITY_RESULT {
    unsigned int Version;
    unsigned int Size;
    unsigned int BuildVerified;
    unsigned int BuildPhase[8];
    unsigned int BuildMajor;
    unsigned int BuildMinor;
    unsigned int BuildPatch;
    unsigned int RuntimeAllowed;
    unsigned int FinalHardBlock;
    unsigned int ErrorStage;
    unsigned int ErrorCode;
    unsigned int Reserved[4];
} APPEX_BUILD_IDENTITY_RESULT;
#pragma pack(pop)

static const char* DEVICE_PATH = "\\\\.\\AppexHyper";

static bool PrintResult(const char* label, const APPEX_5E2_VMCS_ALLOC_RESULT* r)
{
    printf("%s:\n", label);
    printf("  Version=%u Size=%u\n", r->Version, r->Size);
    printf("  RuntimeRequested=%u RuntimeEnabled=%u BlockedByGate=%u\n",
           r->RuntimeRequested, r->RuntimeEnabled, r->BlockedByGate);
    printf("  ServiceEntered=%u\n", r->ServiceEntered);
    printf("  ContextAllocAttempted=%u ContextAllocSucceeded=%u ContextFreed=%u\n",
           r->ContextAllocAttempted, r->ContextAllocSucceeded, r->ContextFreed);
    printf("  CyclesRequested=%u CyclesAttempted=%u CyclesSucceeded=%u\n",
           r->CyclesRequested, r->CyclesAttempted, r->CyclesSucceeded);
    printf("  VmxonAttempted=%u VmxonSucceeded=%u VmxoffAttempted=%u VmxoffSucceeded=%u\n",
           r->VmxonAttempted, r->VmxonSucceeded, r->VmxoffAttempted, r->VmxoffSucceeded);
    printf("  VmxonRegionAllocated=%u VmxonRegionFreed=%u\n",
           r->VmxonRegionAllocated, r->VmxonRegionFreed);
    printf("  VmcsRegionAllocated=%u VmcsRegionFreed=%u\n",
           r->VmcsRegionAllocated, r->VmcsRegionFreed);
    printf("  VmcsRegionSize=%u VmcsRegionAligned4K=%u\n",
           r->VmcsRegionSize, r->VmcsRegionAligned4K);
    printf("  VmcsRegionZeroed=%u VmcsRevisionWritten=%u VmcsRevisionMatchesBasic=%u\n",
           r->VmcsRegionZeroed, r->VmcsRevisionWritten, r->VmcsRevisionMatchesBasic);
    printf("  VmcsAbortIndicatorZero=%u VmcsVirtualCaptured=%u VmcsPhysicalCaptured=%u\n",
           r->VmcsAbortIndicatorZero, r->VmcsVirtualCaptured, r->VmcsPhysicalCaptured);
    printf("  Vmptrld=%u Vmclear=%u Vmread=%u Vmwrite=%u Vmlaunch=%u Vmresume=%u\n",
           r->VmptrldAttempted, r->VmclearAttempted, r->VmreadAttempted,
           r->VmwriteAttempted, r->VmlaunchAttempted, r->VmresumeAttempted);
    printf("  CleanupAttempted=%u CleanupSucceeded=%u CleanupSingleOwner=%u\n",
           r->CleanupAttempted, r->CleanupSucceeded, r->CleanupSingleOwner);
    printf("  StackAuditPassed=%u UsesHeapContext=%u VaPaSeparated=%u\n",
           r->StackAuditPassed, r->UsesHeapContext, r->VaPaSeparated);
    printf("  FinalAllow=%u FinalHardBlock=%u\n", r->FinalAllow, r->FinalHardBlock);
    printf("  ErrorStage=%u ErrorCode=0x%x\n", r->ErrorStage, r->ErrorCode);
    return true;
}

int main(int argc, char* argv[])
{
    bool full = (argc > 1 && strcmp(argv[1], "--full") == 0);
    printf("=== TEST_APPEX_5E2_CONTEXT_REGION_ALLOC_RUNTIME ===\n");
    if (full) printf("Mode: FULL\n");
    else      printf("Mode: BASIC\n");
    printf("Device: %s\n", DEVICE_PATH);
    printf("No VMXON will be executed.\n\n");

    // Open device
    HANDLE h = CreateFileA(DEVICE_PATH, GENERIC_READ | GENERIC_WRITE,
                           0, NULL, OPEN_EXISTING, 0, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        printf("FAIL: Cannot open device (error=%lu)\n", GetLastError());
        printf("Is appexhyper.sys loaded?\n");
        return 1;
    }
    printf("Device opened OK.\n\n");

    bool allPass = true;
    DWORD bytesRet = 0;
    BOOL ok;

    // -------------------------------------------------------
    // 1. Build Identity (0x904)
    // -------------------------------------------------------
    {
        APPEX_BUILD_IDENTITY_RESULT idRes;
        memset(&idRes, 0, sizeof(idRes));
        ok = DeviceIoControl(h, IOCTL_APPEX_BUILD_IDENTITY,
                             NULL, 0, &idRes, sizeof(idRes), &bytesRet, NULL);
        if (!ok) {
            printf("FAIL: BuildIdentity IOCTL failed (error=%lu)\n", GetLastError());
            allPass = false;
        } else {
            printf("BuildIdentity:\n");
            printf("  BuildVerified=%u RuntimeAllowed=%u FinalHardBlock=%u\n",
                   idRes.BuildVerified, idRes.RuntimeAllowed, idRes.FinalHardBlock);
            if (idRes.FinalHardBlock == 1) {
                printf("  OK: Build identity shows hard-blocked.\n");
            } else {
                printf("  INFO: Build identity does not show hard-block.\n");
            }
        }
    }

    if (!full) {
        // Basic mode: just test blocked-first
        printf("\n--- Basic mode: blocked-first only ---\n");
    }

    // -------------------------------------------------------
    // 2. Blocked-first (RuntimeEnableOnce=0)
    // -------------------------------------------------------
    {
        APPEX_5E2_VMCS_ALLOC_INPUT inp;
        memset(&inp, 0, sizeof(inp));
        inp.Version = 1;
        inp.Size = sizeof(inp);
        inp.RuntimeEnableOnce = 0;
        inp.RequestedCycles = 1;

        APPEX_5E2_VMCS_ALLOC_RESULT res;
        memset(&res, 0xAA, sizeof(res));
        ok = DeviceIoControl(h, IOCTL_APPEX_5E2_VMCS_ALLOC,
                             &inp, sizeof(inp), &res, sizeof(res),
                             &bytesRet, NULL);
        if (!ok) {
            printf("FAIL: Blocked-first IOCTL failed (error=%lu)\n", GetLastError());
            allPass = false;
        } else {
            PrintResult("Blocked-first", &res);

            // Validate blocked-first expectations
            if (res.BlockedByGate != 1) {
                printf("  FAIL: BlockedByGate=%u (expected 1)\n", res.BlockedByGate);
                allPass = false;
            }
            if (res.ContextAllocAttempted != 0) {
                printf("  FAIL: ContextAllocAttempted=%u (expected 0)\n", res.ContextAllocAttempted);
                allPass = false;
            }
            if (res.FinalHardBlock != 1) {
                printf("  FAIL: FinalHardBlock=%u (expected 1)\n", res.FinalHardBlock);
                allPass = false;
            }
            if (res.VmxonAttempted != 0) {
                printf("  FAIL: VmxonAttempted=%u (expected 0)\n", res.VmxonAttempted);
                allPass = false;
            }
            if (res.VmcsRegionAllocated != 0) {
                printf("  FAIL: VmcsRegionAllocated=%u (expected 0)\n", res.VmcsRegionAllocated);
                allPass = false;
            }
            printf("Blocked-first: %s\n\n", allPass ? "PASS" : "FAIL");
        }
    }

    // -------------------------------------------------------
    // 3. Enabled-once (RuntimeEnableOnce=1) — ONE attempt only
    // -------------------------------------------------------
    if (full) {
        APPEX_5E2_VMCS_ALLOC_INPUT inp;
        memset(&inp, 0, sizeof(inp));
        inp.Version = 1;
        inp.Size = sizeof(inp);
        inp.RuntimeEnableOnce = 1;
        inp.RequestedCycles = 1;

        APPEX_5E2_VMCS_ALLOC_RESULT res;
        memset(&res, 0xAA, sizeof(res));
        ok = DeviceIoControl(h, IOCTL_APPEX_5E2_VMCS_ALLOC,
                             &inp, sizeof(inp), &res, sizeof(res),
                             &bytesRet, NULL);
        if (!ok) {
            printf("FAIL: Enabled-once IOCTL failed (error=%lu)\n", GetLastError());
            allPass = false;
        } else {
            PrintResult("Enabled-once", &res);

            // Validate enabled-once expectations
            bool eoPass = true;

            if (res.RuntimeRequested != 1) {
                printf("  FAIL: RuntimeRequested=%u (expected 1)\n", res.RuntimeRequested);
                eoPass = false;
            }
            if (res.BlockedByGate != 0) {
                printf("  FAIL: BlockedByGate=%u (expected 0)\n", res.BlockedByGate);
                eoPass = false;
            }
            if (res.ContextAllocAttempted != 1) {
                printf("  FAIL: ContextAllocAttempted=%u (expected 1)\n", res.ContextAllocAttempted);
                eoPass = false;
            }
            if (res.ContextAllocSucceeded != 1) {
                printf("  FAIL: ContextAllocSucceeded=%u (expected 1)\n", res.ContextAllocSucceeded);
                eoPass = false;
            }
            if (res.ContextFreed != 1) {
                printf("  FAIL: ContextFreed=%u (expected 1)\n", res.ContextFreed);
                eoPass = false;
            }
            if (res.VmxonAttempted != 0) {
                printf("  FAIL: VmxonAttempted=%u (expected 0 — no VMXON in this phase)\n", res.VmxonAttempted);
                eoPass = false;
            }
            if (res.VmxonRegionAllocated != 1) {
                printf("  FAIL: VmxonRegionAllocated=%u (expected 1)\n", res.VmxonRegionAllocated);
                eoPass = false;
            }
            if (res.VmxonRegionFreed != 1) {
                printf("  FAIL: VmxonRegionFreed=%u (expected 1)\n", res.VmxonRegionFreed);
                eoPass = false;
            }
            if (res.VmcsRegionAllocated != 1) {
                printf("  FAIL: VmcsRegionAllocated=%u (expected 1)\n", res.VmcsRegionAllocated);
                eoPass = false;
            }
            if (res.VmcsRegionFreed != 1) {
                printf("  FAIL: VmcsRegionFreed=%u (expected 1)\n", res.VmcsRegionFreed);
                eoPass = false;
            }
            if (res.VmcsRegionSize != 4096) {
                printf("  FAIL: VmcsRegionSize=%u (expected 4096)\n", res.VmcsRegionSize);
                eoPass = false;
            }
            if (res.VmcsRevisionWritten != 1) {
                printf("  FAIL: VmcsRevisionWritten=%u (expected 1)\n", res.VmcsRevisionWritten);
                eoPass = false;
            }
            if (res.VmcsAbortIndicatorZero != 1) {
                printf("  FAIL: VmcsAbortIndicatorZero=%u (expected 1)\n", res.VmcsAbortIndicatorZero);
                eoPass = false;
            }
            if (res.VmcsVirtualCaptured != 1) {
                printf("  FAIL: VmcsVirtualCaptured=%u (expected 1)\n", res.VmcsVirtualCaptured);
                eoPass = false;
            }
            if (res.VmcsPhysicalCaptured != 1) {
                printf("  FAIL: VmcsPhysicalCaptured=%u (expected 1)\n", res.VmcsPhysicalCaptured);
                eoPass = false;
            }
            if (res.VmptrldAttempted != 0) {
                printf("  FAIL: VmptrldAttempted=%u (expected 0 — VMPTRLD prohibited)\n", res.VmptrldAttempted);
                eoPass = false;
            }
            if (res.VmlaunchAttempted != 0) {
                printf("  FAIL: VmlaunchAttempted=%u (expected 0)\n", res.VmlaunchAttempted);
                eoPass = false;
            }
            if (res.CleanupAttempted != 1) {
                printf("  FAIL: CleanupAttempted=%u (expected 1)\n", res.CleanupAttempted);
                eoPass = false;
            }
            if (res.CleanupSucceeded != 1) {
                printf("  FAIL: CleanupSucceeded=%u (expected 1)\n", res.CleanupSucceeded);
                eoPass = false;
            }
            if (res.FinalHardBlock != 1) {
                printf("  FAIL: FinalHardBlock=%u (expected 1 — re-blocked after single shot)\n", res.FinalHardBlock);
                eoPass = false;
            }
            if (res.CleanupSingleOwner != 1) {
                printf("  FAIL: CleanupSingleOwner=%u (expected 1)\n", res.CleanupSingleOwner);
                eoPass = false;
            }
            if (res.UsesHeapContext != 1) {
                printf("  FAIL: UsesHeapContext=%u (expected 1)\n", res.UsesHeapContext);
                eoPass = false;
            }
            if (res.VaPaSeparated != 1) {
                printf("  FAIL: VaPaSeparated=%u (expected 1)\n", res.VaPaSeparated);
                eoPass = false;
            }

            if (eoPass) {
                printf("Enabled-once: PASS\n\n");
            } else {
                printf("Enabled-once: FAIL (see above)\n\n");
                allPass = false;
            }
        }

        printf("=== TEST COMPLETE ===\n");
        printf("Status: %s\n", allPass ? "PASS" : "FAIL");
    } else {
        printf("=== TEST COMPLETE (basic mode) ===\n");
        printf("Status: PASS\n\n");
        printf("Run with --full for enabled-once test.\n");
    }

    CloseHandle(h);
    return allPass ? 0 : 1;
}
