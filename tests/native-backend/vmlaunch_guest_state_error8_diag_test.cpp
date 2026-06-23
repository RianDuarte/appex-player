#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>
#include <cstring>

typedef LONG NTSTATUS;
#include "../../driver/appexhyper/inc/appexhyper.h"

static HANDLE OpenDriver()
{
    HANDLE h = CreateFileA("\\\\.\\AppexHyper", GENERIC_READ|GENERIC_WRITE,
                           0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    return h;
}

static bool CallIoctl(HANDLE d, DWORD c, void* in, DWORD il, void* out, DWORD ol, const char* lbl)
{
    DWORD ret = 0;
    BOOL ok = DeviceIoControl(d, c, in, il, out, ol, &ret, NULL);
    DWORD err = ok ? 0 : GetLastError();
    std::printf("%-56s ok=%s err=%lu bytes=%lu/%lu\n", lbl, ok?"TRUE":"FALSE", err, ret, ol);
    return ok && ret == ol;
}

static void Print64(const char* label, UINT64 w, UINT64 r)
{
    const char* match = (w == r) ? " OK" : " MISMATCH";
    std::printf("  %-24s write=0x%016llX  read=0x%016llX%s\n", label, w, r, match);
}

int main()
{
    std::printf("============================================================\n");
    std::printf(" APPEX 4.8A Guest State Diagnostic (No-Launch)\n");
    std::printf(" Sets up IDENTICAL VMCS to 4.8A, then reads all fields back\n");
    std::printf("============================================================\n\n");

    HANDLE d = OpenDriver();
    if (d == INVALID_HANDLE_VALUE) {
        std::printf("FAIL: Cannot open driver (err=%lu)\n", GetLastError());
        return 1;
    }

    bool pass = true;

    // Pre-checks
    APPEX_DRIVER_VERSION ver = {};
    APPEX_CPU_CAPABILITIES caps = {};
    pass = CallIoctl(d, IOCTL_APPEX_GET_VERSION, NULL,0, &ver,sizeof(ver), "GET_VERSION") && pass;
    pass = CallIoctl(d, IOCTL_APPEX_GET_CAPABILITIES, NULL,0, &caps,sizeof(caps), "GET_CAPABILITIES") && pass;

    // vCPU state before
    APPEX_VCPU_QUERY_STATE vcpu = {};
    CallIoctl(d, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH, NULL,0, &vcpu,sizeof(vcpu), "QUERY_VCPU_STATE");
    std::printf("  Before: AnyVmxOn=%u AnyLaunched=%u\n", vcpu.AnyVmxOn, vcpu.AnyLaunched);

    // Run the audit
    APPEX_48A_GUEST_STATE_AUDIT a = {};
    bool ok = CallIoctl(d, IOCTL_APPEX_QUERY_48A_GUEST_STATE_PRELAUNCH_AUDIT_NO_LAUNCH,
                        NULL,0, &a,sizeof(a), "48A_GUEST_STATE_AUDIT");
    pass = ok && pass;

    if (!ok) {
        std::printf("\nFAIL: Audit IOCTL failed\n");
        CloseHandle(d);
        return 1;
    }

    std::printf("\n--- Controls ---\n");
    std::printf("  PinCtls=0x%llX\n", a.pinCtls);
    std::printf("  ProcCtls=0x%llX (bit5=CPUID_exit=%d, bit6=activate_secondary=%d)\n",
                a.procCtls, (int)((a.procCtls >> 5) & 1), (int)((a.procCtls >> 6) & 1));
    std::printf("  ProcCtls2=0x%llX\n", a.procCtls2);
    std::printf("  ExitCtls=0x%llX (bit9=host64=%d)\n", a.exitCtls, (int)((a.exitCtls >> 9) & 1));
    std::printf("  EntryCtls=0x%llX (bit2=load_debug=%d bit9=IA-32e=%d bit14=load_PAT=%d bit15=load_EFER=%d)\n",
                a.entryCtls,
                (int)((a.entryCtls >> 2) & 1),
                (int)((a.entryCtls >> 9) & 1),
                (int)((a.entryCtls >> 14) & 1),
                (int)((a.entryCtls >> 15) & 1));
    Print64("EntryCtls raw", a.VmEntryControlsWrite, a.VmEntryControlsRead);
    std::printf("  Entry flags: load_debug=%llu IA-32e=%llu load_PAT=%llu load_EFER=%llu deps_valid=%llu\n",
                a.EntryLoadDebugControls, a.EntryIa32eModeGuest,
                a.EntryLoadIa32Pat, a.EntryLoadIa32Efer,
                a.EntryControlsDependenciesValid);
    std::printf("  ExceptBitmap=0x%llX\n", a.exceptionBitmap);
    std::printf("  LinkPtr=0x%llX\n", a.linkPtr);
    std::printf("  EPT_enabled=%llu  EPTP=0x%llX\n", a.eptEnabled, a.eptp);

    std::printf("\n--- Host State (summary) ---\n");
    std::printf("  CR0=0x%llX CR3=0x%llX CR4=0x%llX EFER=0x%llX\n",
                a.hostCr0, a.hostCr3, a.hostCr4, a.hostEfer);
    std::printf("  CS=%04X SS=%04X TR=%04X RIP=0x%llX RSP=0x%llX\n",
                a.hostCsSel, a.hostSsSel, a.hostTrSel, a.hostRip, a.hostRsp);

    std::printf("\n--- Guest CRs / Debug State / EFER / PAT / RIP / RSP / RFLAGS ---\n");
    Print64("CR0", a.w_Cr0, a.r_Cr0);
    Print64("CR3", a.w_Cr3, a.r_Cr3);
    Print64("CR4", a.w_Cr4, a.r_Cr4);
    Print64("EFER", a.w_Efer, a.r_Efer);
    Print64("DR7", a.GuestDr7Write, a.GuestDr7Read);
    Print64("DEBUGCTL", a.GuestIa32DebugctlWrite, a.GuestIa32DebugctlRead);
    Print64("PAT", a.GuestIa32PatWrite, a.GuestIa32PatRead);
    Print64("EFER explicit", a.GuestIa32EferWrite, a.GuestIa32EferRead);
    std::printf("  Valid flags: DR7=%llu DEBUGCTL=%llu PAT=%llu EFER=%llu EntryDeps=%llu\n",
                a.GuestDr7Valid, a.GuestDebugctlValid, a.GuestPatValid,
                a.GuestEferValid, a.EntryControlsDependenciesValid);
    Print64("RIP", a.w_Rip, a.r_Rip);
    Print64("RSP", a.w_Rsp, a.r_Rsp);
    Print64("RFLAGS", a.w_Rflags, a.r_Rflags);
    Print64("Activity", a.w_Activity, a.r_Activity);
    Print64("IntState", a.w_IntState, a.r_IntState);
    Print64("PendingDbg", a.w_PendingDbg, a.r_PendingDbg);

    std::printf("\n--- Guest CS ---\n");
    Print64("Selector", a.w_CsSel, a.r_CsSel);
    Print64("Base", a.w_CsBase, a.r_CsBase);
    Print64("Limit", a.w_CsLimit, a.r_CsLimit);
    Print64("AccessRights", a.w_CsAr, a.r_CsAr);

    std::printf("\n--- Guest SS ---\n");
    Print64("Selector", a.w_SsSel, a.r_SsSel);
    Print64("Base", a.w_SsBase, a.r_SsBase);
    Print64("Limit", a.w_SsLimit, a.r_SsLimit);
    Print64("AccessRights", a.w_SsAr, a.r_SsAr);

    std::printf("\n--- Guest DS ---\n");
    Print64("Selector", a.w_DsSel, a.r_DsSel);
    Print64("Base", a.w_DsBase, a.r_DsBase);
    Print64("Limit", a.w_DsLimit, a.r_DsLimit);
    Print64("AccessRights", a.w_DsAr, a.r_DsAr);

    std::printf("\n--- Guest ES ---\n");
    Print64("Selector", a.w_EsSel, a.r_EsSel);
    Print64("Base", a.w_EsBase, a.r_EsBase);
    Print64("Limit", a.w_EsLimit, a.r_EsLimit);
    Print64("AccessRights", a.w_EsAr, a.r_EsAr);

    std::printf("\n--- Guest FS ---\n");
    Print64("Selector", a.w_FsSel, a.r_FsSel);
    Print64("Base", a.w_FsBase, a.r_FsBase);
    Print64("Limit", a.w_FsLimit, a.r_FsLimit);
    Print64("AccessRights", a.w_FsAr, a.r_FsAr);

    std::printf("\n--- Guest GS ---\n");
    Print64("Selector", a.w_GsSel, a.r_GsSel);
    Print64("Base", a.w_GsBase, a.r_GsBase);
    Print64("Limit", a.w_GsLimit, a.r_GsLimit);
    Print64("AccessRights", a.w_GsAr, a.r_GsAr);

    std::printf("\n--- Guest TR ---\n");
    Print64("Selector", a.w_TrSel, a.r_TrSel);
    Print64("Base", a.w_TrBase, a.r_TrBase);
    Print64("Limit", a.w_TrLimit, a.r_TrLimit);
    Print64("AccessRights", a.w_TrAr, a.r_TrAr);

    std::printf("\n--- Guest LDTR ---\n");
    Print64("Selector", a.w_LdtrSel, a.r_LdtrSel);
    Print64("Base", a.w_LdtrBase, a.r_LdtrBase);
    Print64("Limit", a.w_LdtrLimit, a.r_LdtrLimit);
    Print64("AccessRights", a.w_LdtrAr, a.r_LdtrAr);

    std::printf("\n--- Descriptor Tables ---\n");
    Print64("GDTR Base", a.w_GdtrBase, a.r_GdtrBase);
    Print64("GDTR Limit", a.w_GdtrLimit, a.r_GdtrLimit);
    Print64("IDTR Base", a.w_IdtrBase, a.r_IdtrBase);
    Print64("IDTR Limit", a.w_IdtrLimit, a.r_IdtrLimit);

    std::printf("\n--- SYSENTER ---\n");
    Print64("CS", a.w_SysenterCs, a.r_SysenterCs);
    Print64("ESP", a.w_SysenterEsp, a.r_SysenterEsp);
    Print64("EIP", a.w_SysenterEip, a.r_SysenterEip);

    std::printf("\n--- Diagnostics ---\n");
    std::printf("  TargetCpu=%llu\n", a.targetCpu);
    std::printf("  VmInstructionError=%llu\n", a.vmInstructionError);
    std::printf("  FailureMask=0x%llX\n", a.failureMask);
    std::printf("  NoLaunchExecuted=%llu\n", a.noLaunchExecuted);
    std::printf("  GuestCodePa=0x%llX\n", a.guestCodePa);
    std::printf("  GuestCodeBytes=0x%llX\n", a.guestCodeBytes);

    // Check for mismatches
    bool anyMismatch = false;
    #define CHECK(f) if (a.w_##f != a.r_##f) { std::printf("  MISMATCH: "#f"\n"); anyMismatch = true; }
    CHECK(Cr0); CHECK(Cr3); CHECK(Cr4); CHECK(Efer);
    CHECK(Rip); CHECK(Rsp); CHECK(Rflags);
    CHECK(CsSel); CHECK(CsBase); CHECK(CsLimit); CHECK(CsAr);
    CHECK(SsSel); CHECK(SsBase); CHECK(SsLimit); CHECK(SsAr);
    CHECK(DsSel); CHECK(DsBase); CHECK(DsLimit); CHECK(DsAr);
    CHECK(EsSel); CHECK(EsBase); CHECK(EsLimit); CHECK(EsAr);
    CHECK(FsSel); CHECK(FsBase); CHECK(FsLimit); CHECK(FsAr);
    CHECK(GsSel); CHECK(GsBase); CHECK(GsLimit); CHECK(GsAr);
    CHECK(TrSel); CHECK(TrBase); CHECK(TrLimit); CHECK(TrAr);
    CHECK(LdtrSel); CHECK(LdtrBase); CHECK(LdtrLimit); CHECK(LdtrAr);
    CHECK(GdtrBase); CHECK(GdtrLimit); CHECK(IdtrBase); CHECK(IdtrLimit);
    CHECK(SysenterCs); CHECK(SysenterEsp); CHECK(SysenterEip);
    CHECK(Activity); CHECK(IntState); CHECK(PendingDbg);
    #undef CHECK
    if (a.GuestDr7Write != a.GuestDr7Read) { std::printf("  MISMATCH: GuestDr7\n"); anyMismatch = true; }
    if (a.GuestIa32DebugctlWrite != a.GuestIa32DebugctlRead) { std::printf("  MISMATCH: GuestIa32Debugctl\n"); anyMismatch = true; }
    if (a.GuestIa32PatWrite != a.GuestIa32PatRead) { std::printf("  MISMATCH: GuestIa32Pat\n"); anyMismatch = true; }
    if (a.GuestIa32EferWrite != a.GuestIa32EferRead) { std::printf("  MISMATCH: GuestIa32Efer\n"); anyMismatch = true; }
    if (a.VmEntryControlsWrite != a.VmEntryControlsRead) { std::printf("  MISMATCH: VmEntryControls\n"); anyMismatch = true; }

    if (a.GuestDr7Write != 0x400 || a.GuestDr7Read != 0x400) {
        std::printf("  FAIL: GuestDr7 expected write/read 0x400\n");
        pass = false;
    }
    if (a.GuestDr7Valid != 1 || a.GuestDebugctlValid != 1 ||
        a.GuestPatValid != 1 || a.GuestEferValid != 1 ||
        a.EntryControlsDependenciesValid != 1) {
        std::printf("  FAIL: guest debug/PAT/EFER/entry dependency validation failed\n");
        pass = false;
    }
    if (a.r_CsAr != 0xA09B || a.r_LdtrAr != 0x10000) {
        std::printf("  FAIL: CS/LDTR expected CS_AR=0xA09B LDTR_AR=0x10000\n");
        pass = false;
    }

    std::printf("\n  Audit summary: %s\n", anyMismatch ? "SOME FIELDS MISMATCH" : "ALL WRITE/READ MATCH");
    pass = (a.vmInstructionError == 0 && a.failureMask == 0 && !anyMismatch) && pass;

    // vCPU state after
    CallIoctl(d, IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH, NULL,0, &vcpu,sizeof(vcpu), "QUERY_VCPU_STATE_AFTER");
    std::printf("  After: AnyVmxOn=%u AnyLaunched=%u\n", vcpu.AnyVmxOn, vcpu.AnyLaunched);
    pass = (vcpu.AnyVmxOn == 0 && vcpu.AnyLaunched == 0) && pass;

    CloseHandle(d);
    std::printf("\n=== 48A GUEST STATE AUDIT %s ===\n", pass ? "PASS" : "FAIL");
    return pass ? 0 : 7;
}
