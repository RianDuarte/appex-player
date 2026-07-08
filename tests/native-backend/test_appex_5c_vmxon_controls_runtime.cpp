#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <windows.h>
#include "../../driver/appexhyper/inc/appex_5c_vmxon_controls.h"

static const char* g_DevicePath = "\\\\.\\AppexHyper";

static HANDLE OpenDevice() {
    HANDLE h = CreateFileA(g_DevicePath, GENERIC_READ|GENERIC_WRITE,0,NULL,OPEN_EXISTING,0,NULL);
    if (h == INVALID_HANDLE_VALUE) printf("ERROR: Cannot open device (code=%lu)\n", GetLastError());
    return h;
}

static void PrintResult(const char* lbl, const APPEX_5C_VMXON_CONTROLS_RESULT* r) {
    printf("%s: en=%u blk=%u cyc=%u/%u/%u vmxon=%u/%u vmxoff=%u/%u "
           "vml=%u vmr=%u vmptr=%u vmclr=%u vmrd=%u vmwr=%u vmcsa=%u vmcs=%u "
           "cpuid=%u vmxBit=%u hypBit=%u "
           "fcR=%u fcL=%u fcVmx=%u "
           "vbR=%u rev=%04x memT=%u memV=%u "
           "pinR=%u procR=%u exitR=%u entryR=%u miscR=%u "
           "cr0R=%u cr4R=%u vmcsER=%u proc2R=%u eptR=%u "
           "tPin=%u tProc=%u tExit=%u tEntry=%u vmfR=%u "
           "tAvail=%u eptS=%u vpidS=%u ugS=%u "
           "pinC=%08x procC=%08x proc2C=%08x exitC=%08x entryC=%08x "
           "mask=%u candV=%u cln=%u/%u fin=%u/%u err=%u/%u\n",
        lbl,
        r->RuntimeEnabled, r->BlockedByGate,
        r->CyclesRequested, r->CyclesAttempted, r->CyclesSucceeded,
        r->VmxonAttempted, r->VmxonSucceeded, r->VmxoffAttempted, r->VmxoffSucceeded,
        r->VmlaunchAttempted, r->VmresumeAttempted, r->VmptrldAttempted,
        r->VmclearAttempted, r->VmreadAttempted, r->VmwriteAttempted,
        r->VmcsAllocated, r->VmcsConfigured,
        r->CpuidChecked, r->VmxCpuidBitPresent, r->HypervisorBitUnexpected,
        r->FeatureControlRead, r->FeatureControlLocked, r->FeatureControlVmxOutsideSmx,
        r->VmxBasicRead, r->VmxBasicRevisionId, r->VmxBasicMemoryType, r->VmxBasicMemoryTypeValid,
        r->PinbasedRead, r->ProcbasedRead, r->ExitCtlsRead, r->EntryCtlsRead, r->MiscRead,
        r->Cr0FixedRead, r->Cr4FixedRead, r->VmcsEnumRead,
        r->Procbased2Read, r->EptVpidCapRead,
        r->TruePinbasedRead, r->TrueProcbasedRead, r->TrueExitCtlsRead, r->TrueEntryCtlsRead, r->VmfuncRead,
        r->TrueControlsAvailable, r->EptSupported, r->VpidSupported, r->UnrestrictedGuestSupported,
        r->PinbasedCandidate, r->ProcbasedCandidate, r->Procbased2Candidate,
        r->ExitControlsCandidate, r->EntryControlsCandidate,
        r->AllowedMaskApplied, r->CandidateValidationSucceeded,
        r->CleanupAttempted, r->CleanupSucceeded,
        r->FinalAllow, r->FinalHardBlock, r->ErrorStage, r->ErrorCode);
}

static bool CheckBlocked(const APPEX_5C_VMXON_CONTROLS_RESULT* r) {
    return r->VmxonAttempted==0 && r->VmxonSucceeded==0 &&
           r->VmxoffAttempted==0 && r->VmxoffSucceeded==0 &&
           r->VmlaunchAttempted==0 && r->VmresumeAttempted==0 &&
           r->VmptrldAttempted==0 && r->VmclearAttempted==0 &&
           r->VmreadAttempted==0 && r->VmwriteAttempted==0 &&
           r->VmcsAllocated==0 && r->VmcsConfigured==0 &&
           r->FinalAllow==0 && r->FinalHardBlock==1;
}

static bool CheckEnabled(const APPEX_5C_VMXON_CONTROLS_RESULT* r) {
    bool ok = true;
    ok = ok && (r->CyclesAttempted==1) && (r->CyclesSucceeded==1);
    ok = ok && (r->VmxonAttempted==1) && (r->VmxonSucceeded==1);
    ok = ok && (r->VmxoffAttempted==1) && (r->VmxoffSucceeded==1);
    ok = ok && (r->VmlaunchAttempted==0) && (r->VmresumeAttempted==0);
    ok = ok && (r->VmptrldAttempted==0) && (r->VmclearAttempted==0);
    ok = ok && (r->VmreadAttempted==0) && (r->VmwriteAttempted==0);
    ok = ok && (r->VmcsAllocated==0) && (r->VmcsConfigured==0);
    ok = ok && (r->CpuidChecked==1) && (r->VmxCpuidBitPresent==1) && (r->HypervisorBitUnexpected==0);
    ok = ok && (r->FeatureControlRead==1) && (r->FeatureControlLocked==1) && (r->FeatureControlVmxOutsideSmx==1);
    ok = ok && (r->VmxBasicRead==1) && (r->VmxBasicRevisionId!=0) && (r->VmxBasicMemoryTypeValid==1);
    ok = ok && (r->PinbasedRead==1) && (r->ProcbasedRead==1) && (r->ExitCtlsRead==1) && (r->EntryCtlsRead==1);
    ok = ok && (r->MiscRead==1) && (r->Cr0FixedRead==1) && (r->Cr4FixedRead==1) && (r->VmcsEnumRead==1);
    ok = ok && (r->AllowedMaskApplied==1) && (r->CandidateValidationSucceeded==1);
    ok = ok && (r->CleanupAttempted==1) && (r->CleanupSucceeded==1);
    ok = ok && (r->FinalAllow==0) && (r->FinalHardBlock==1) && (r->ErrorStage==0);
    return ok;
}

static bool Run(const char* mode, unsigned int enableOnce) {
    HANDLE h = OpenDevice();
    if (h == INVALID_HANDLE_VALUE) return false;
    APPEX_5C_VMXON_CONTROLS_INPUT inp; memset(&inp,0,sizeof(inp));
    inp.Version=1; inp.Size=sizeof(inp); inp.RuntimeEnableOnce=enableOnce; inp.RequestedCycles=1;
    APPEX_5C_VMXON_CONTROLS_RESULT res; memset(&res,0,sizeof(res));
    DWORD br=0;
    BOOL ok = DeviceIoControl(h, IOCTL_APPEX_5C_VMXON_CONTROLS, &inp, sizeof(inp), &res, sizeof(res), &br, NULL);
    CloseHandle(h);
    if (!ok) { printf("%s: DeviceIoControl FAILED (code=%lu)\n", mode, GetLastError()); return false; }
    bool pass = (enableOnce==0) ? CheckBlocked(&res) : CheckEnabled(&res);
    PrintResult(mode, &res);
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
