#include <cstdio>
#include <cstring>
#include <windows.h>
#include "../../driver/appexhyper/inc/appex_5e_vmcs_alloc.h"
#include "../../driver/appexhyper/inc/appex_build_identity.h"

// BOOTFAST-5E-BUILD-ID-PROVENANCE1: Required phase name for this build
#define EXPECTED_BUILD_PHASE "BOOTFAST-5E-BUILD-ID-PROVENANCE1"

static const char* g_DevicePath = "\\\\.\\AppexHyper";

static HANDLE OpenDevice() {
    HANDLE h = CreateFileA(g_DevicePath,GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    if (h == INVALID_HANDLE_VALUE) printf("ERROR: Cannot open device (code=%lu)\n", GetLastError());
    return h;
}

// BOOTFAST-5E-BUILD-ID-PROVENANCE1: Verify build identity before any runtime IOCTL.
// Returns false if identity check fails (runtime ABORTED).
static bool CheckBuildIdentity(HANDLE h)
{
    APPEX_BUILD_IDENTITY id;
    memset(&id, 0, sizeof(id));
    DWORD br = 0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_BUILD_IDENTITY,
                              NULL, 0, &id, sizeof(id), &br, NULL);
    if (!ok) {
        printf("BUILD_IDENTITY: DeviceIoControl FAILED (code=%lu)\n", GetLastError());
        return false;
    }

    printf("BUILD_IDENTITY: Phase=%s Ver=%u.%u.%u Runtime=%u Block=%u\n",
           id.PhaseName, id.BuildIdMajor, id.BuildIdMinor, id.BuildIdPatch,
           id.RuntimeAllowed, id.FinalHardBlock);

    if (strcmp(id.PhaseName, EXPECTED_BUILD_PHASE) != 0) {
        printf("BUILD_IDENTITY: Phase mismatch! Expected=%s Got=%s\n",
               EXPECTED_BUILD_PHASE, id.PhaseName);
        return false;
    }

    if (id.RuntimeAllowed != 0) {
        printf("BUILD_IDENTITY: RuntimeAllowed=%u (expected 0 before explicit enable)\n",
               id.RuntimeAllowed);
        return false;
    }

    if (id.FinalHardBlock != 1) {
        printf("BUILD_IDENTITY: FinalHardBlock=%u (expected 1)\n",
               id.FinalHardBlock);
        return false;
    }

    printf("BUILD_IDENTITY: PASS - identity verified\n");
    return true;
}

static void Print(const char* lbl, const APPEX_5E_VMCS_ALLOC_RESULT* r) {
    printf("%s: en=%u blk=%u cyc=%u/%u/%u vmxon=%u/%u vmxoff=%u/%u "
           "vmptr=%u vmclr=%u vmrd=%u vmwr=%u vml=%u vmr=%u "
           "vbR=%u rev=%04x aloc=%u/%u sz=%u aln=%u zero=%u "
           "revW=%u revM=%u abort=%u phys=%u free=%u/%u "
           "cln=%u/%u fin=%u/%u err=%u/%u\n",
        lbl, r->RuntimeEnabled, r->BlockedByGate,
        r->CyclesRequested, r->CyclesAttempted, r->CyclesSucceeded,
        r->VmxonAttempted, r->VmxonSucceeded, r->VmxoffAttempted, r->VmxoffSucceeded,
        r->VmptrldAttempted, r->VmclearAttempted, r->VmreadAttempted, r->VmwriteAttempted,
        r->VmlaunchAttempted, r->VmresumeAttempted,
        r->VmxBasicRead, r->VmxBasicRevisionId,
        r->VmcsAllocAttempted, r->VmcsAllocSucceeded,
        r->VmcsRegionSize, r->VmcsRegionAligned4K, r->VmcsRegionZeroed,
        r->VmcsRevisionWritten, r->VmcsRevisionMatchesBasic,
        r->VmcsAbortIndicatorZero, r->VmcsPhysicalCaptured,
        r->VmcsFreeAttempted, r->VmcsFreeSucceeded,
        r->CleanupAttempted, r->CleanupSucceeded,
        r->FinalAllow, r->FinalHardBlock, r->ErrorStage, r->ErrorCode);
}

static bool CheckBlocked(const APPEX_5E_VMCS_ALLOC_RESULT* r) {
    return r->VmxonAttempted==0 && r->VmxoffAttempted==0 &&
           r->VmptrldAttempted==0 && r->VmclearAttempted==0 &&
           r->VmreadAttempted==0 && r->VmwriteAttempted==0 &&
           r->VmlaunchAttempted==0 && r->VmresumeAttempted==0 &&
           r->VmcsAllocAttempted==0 && r->FinalAllow==0 && r->FinalHardBlock==1;
}

static bool CheckEnabled(const APPEX_5E_VMCS_ALLOC_RESULT* r) {
    bool ok = true;
    ok = ok && (r->CyclesAttempted==1) && (r->CyclesSucceeded==1);
    ok = ok && (r->VmxonAttempted==1) && (r->VmxonSucceeded==1);
    ok = ok && (r->VmxoffAttempted==1) && (r->VmxoffSucceeded==1);
    ok = ok && (r->VmptrldAttempted==0) && (r->VmclearAttempted==0);
    ok = ok && (r->VmreadAttempted==0) && (r->VmwriteAttempted==0);
    ok = ok && (r->VmlaunchAttempted==0) && (r->VmresumeAttempted==0);
    ok = ok && (r->VmxBasicRead==1) && (r->VmxBasicRevisionId!=0);
    ok = ok && (r->VmcsAllocAttempted==1) && (r->VmcsAllocSucceeded==1);
    ok = ok && (r->VmcsRegionSize==4096) && (r->VmcsRegionAligned4K==1) && (r->VmcsRegionZeroed==1);
    ok = ok && (r->VmcsRevisionWritten==1) && (r->VmcsRevisionMatchesBasic==1);
    ok = ok && (r->VmcsAbortIndicatorZero==1) && (r->VmcsPhysicalCaptured==1);
    ok = ok && (r->VmcsFreeAttempted==1) && (r->VmcsFreeSucceeded==1);
    ok = ok && (r->CleanupAttempted==1) && (r->CleanupSucceeded==1);
    ok = ok && (r->FinalAllow==0) && (r->FinalHardBlock==1) && (r->ErrorStage==0);
    return ok;
}

static bool Run(const char* mode, unsigned int en) {
    HANDLE h = OpenDevice();
    if (h == INVALID_HANDLE_VALUE) return false;

    // BOOTFAST-5E-BUILD-ID-PROVENANCE1: Verify identity BEFORE any runtime IOCTL.
    if (!CheckBuildIdentity(h)) {
        printf("ABORT: Build identity check failed - refusing to call IOCTL 0x903\n");
        CloseHandle(h);
        return false;
    }

    APPEX_5E_VMCS_ALLOC_INPUT inp; memset(&inp,0,sizeof(inp));
    inp.Version=1; inp.Size=sizeof(inp); inp.RuntimeEnableOnce=en; inp.RequestedCycles=1;
    APPEX_5E_VMCS_ALLOC_RESULT res; memset(&res,0,sizeof(res));
    DWORD br=0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_5E_VMCS_ALLOC, &inp,sizeof(inp), &res,sizeof(res), &br, NULL);
    CloseHandle(h);
    if (!ok) { printf("%s: DeviceIoControl FAILED (code=%lu)\n", mode, GetLastError()); return false; }
    bool pass = (en==0) ? CheckBlocked(&res) : CheckEnabled(&res);
    Print(mode, &res);
    printf("%s: %s\n", mode, pass?"PASS":"FAIL");
    return pass;
}

int main(int argc, char** argv) {
    const char* mode = (argc>=2) ? argv[1] : "--full";
    bool pass = false;
    if (strcmp(mode,"--blocked-first")==0) pass = Run("BLOCKED_FIRST",0);
    else if (strcmp(mode,"--enabled-once")==0) pass = Run("ENABLED_ONCE",1);
    else if (strcmp(mode,"--full")==0) pass = Run("BLOCKED_FIRST",0);
    else { printf("Usage: ... [--blocked-first|--enabled-once|--full]\n"); return 1; }
    printf("%s\n", pass?"PASS":"FAIL");
    return pass?0:1;
}
