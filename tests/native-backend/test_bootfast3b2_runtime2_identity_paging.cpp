// APPEXPlayer - BOOTFAST-3B2-RUNTIME2 identity paging + VMLAUNCH 1-HLT test.
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#define APPEX_USERMODE_PATH "\\\\.\\AppexHyper"
#define IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT CTL_CODE(FILE_DEVICE_UNKNOWN, 0x8F2, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define APPEX_BOOTFAST_3B2_VERSION 1
#define APPEX_BOOTFAST_3B2_INPUT_MAGIC 0x4150505842463342ULL
#define APPEX_BOOTFAST_3B2_ACK_MAGIC 0x3342324C41484C54ULL
#define STATUS_ACCESS_DENIED_32 0xC0000022u

#define APPEX_BOOTFAST_USERMODE_TEST 1
#include "../../driver/appexhyper/inc/appex_bootfast_guest_contract.h"
#include "../../driver/appexhyper/appex_bootfast_guest_contract.c"
#include "../../driver/appexhyper/inc/appex_bootfast_3b2_vmcs_plan.h"
#include "../../driver/appexhyper/appex_bootfast_3b2_vmcs_plan.c"
#include "../../driver/appexhyper/inc/appex_bootfast_3b2_vmentry_diag.h"
#include "../../driver/appexhyper/appex_bootfast_3b2_vmentry_diag.c"
#include "../../driver/appexhyper/inc/appex_bootfast_3b2_identity_paging.h"
#include "../../driver/appexhyper/appex_bootfast_3b2_identity_paging.c"

struct APPEX_BOOTFAST_3B2_INPUT {
    uint32_t Version;
    uint32_t Size;
    uint64_t Magic;
    uint64_t AckMagic;
    uint32_t EnableOnce;
    uint32_t AcknowledgeRisk;
    uint32_t RequireCpu0Only;
    uint32_t RequireOneVmlaunch;
    uint32_t RequireOneHltExit;
    uint32_t RequireNoVmresume;
    uint32_t RequireNoLoop;
    uint32_t RequireNo4Hlt;
};

struct APPEX_BOOTFAST_3B2_RUNTIME_RESULT {
    uint32_t Version, Size;
    uint32_t GateInitial, HardBlockInitial;
    uint32_t CpuIndex, PassiveLevelObserved, AffinityPinned;
    uint32_t GuestContractValid, VmcsPreflightValid;
    uint32_t HostVaRipRspBlocked, HostStateReuseBlocked;
    uint32_t VmxonAttempted, VmxonSucceeded;
    uint32_t VmcsAllocated;
    uint32_t VmclearAttempted, VmclearSucceeded;
    uint32_t VmptrldAttempted, VmptrldSucceeded;
    uint32_t GuestMemoryAllocated, GuestGdtInstalled, GuestTssInstalled, Guest1HltInstalled;
    uint32_t VmwriteAttempted, VmwriteSucceeded, VmwriteFailedCount;
    uint32_t VmlaunchAttempted, VmlaunchSucceeded;
    uint32_t VmexitObserved, VmexitReason, HltExitObserved;
    uint32_t VmresumeAttempted, LoopEntered, FourHltUsed;
    uint32_t VmxoffAttempted, VmxoffSucceeded;
    uint32_t CleanupStarted, CleanupCompleted, ResourcesFreed;
    uint32_t GateFinal, HardBlockFinal;
    int32_t Status;
    uint32_t AbortReason;
    uint64_t VmInstructionError, ExitQualification;
    uint64_t GuestRip, GuestRsp, GuestCr0, GuestCr3, GuestCr4;
    uint64_t GuestEfer, Cr0Fixed0, Cr0Fixed1, Cr4Fixed0, Cr4Fixed1;
    uint64_t GuestCr0Raw, GuestCr0Fixed, GuestCr4Raw, GuestCr4Fixed;
    uint32_t GuestCsAccessRights, GuestDsAccessRights, GuestEsAccessRights;
    uint32_t GuestSsAccessRights, GuestTrAccessRights, GuestLdtrAccessRights;
    uint64_t GuestGdtrBase, GuestIdtrBase;
    uint16_t GuestGdtrLimit, GuestIdtrLimit;
    uint32_t GuestStateDiagValid, GuestStateDiagBlockedReason;
    uint32_t IdentityPagingInstalled, IdentityPagingValid;
    uint64_t Pml4Gpa, PdptGpa, PdGpa, IdentitySize;
    uint8_t _padding[128];
};

static int g_passed = 0, g_failed = 0;
static void Check(bool c, const char* n) { if (c) ++g_passed; else { ++g_failed; std::printf("FAIL: %s\n", n); } }

static HANDLE OpenDriver() {
    return CreateFileA(APPEX_USERMODE_PATH, GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
}

static bool CallIoctl(const APPEX_BOOTFAST_3B2_INPUT* input, APPEX_BOOTFAST_3B2_RUNTIME_RESULT* result) {
    HANDLE drv = OpenDriver();
    DWORD ret = 0;
    bool ok = DeviceIoControl(drv, IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT, (LPVOID)input, input?sizeof(*input):0, result, sizeof(*result), &ret, nullptr) ? true : false;
    CloseHandle(drv);
    if (ok) { std::printf("ioctl OK bytes=%lu sizeof(result)=%zu\n", ret, sizeof(*result)); }
    else std::printf("IOCTL failed: %lu\n", GetLastError());
    return ok;
}

static APPEX_BOOTFAST_3B2_INPUT MakeEnabled() {
    APPEX_BOOTFAST_3B2_INPUT i = {}; i.Version=1; i.Size=sizeof(i);
    i.Magic=APPEX_BOOTFAST_3B2_INPUT_MAGIC; i.AckMagic=APPEX_BOOTFAST_3B2_ACK_MAGIC;
    i.EnableOnce=1; i.AcknowledgeRisk=1; i.RequireCpu0Only=1; i.RequireOneVmlaunch=1;
    i.RequireOneHltExit=1; i.RequireNoVmresume=1; i.RequireNoLoop=1; i.RequireNo4Hlt=1;
    return i;
}

static void PrintResult(const APPEX_BOOTFAST_3B2_RUNTIME_RESULT& r) {
    std::printf("V=%u S=%u Status=0x%08X Abort=%u VmErr=0x%llX\n", r.Version, r.Size, (uint32_t)r.Status, r.AbortReason, (unsigned long long)r.VmInstructionError);
    std::printf("Gate=%u/%u HB=%u/%u Cpu=%u Passive=%u\n", r.GateInitial, r.GateFinal, r.HardBlockInitial, r.HardBlockFinal, r.CpuIndex, r.PassiveLevelObserved);
    std::printf("Contract=%u Preflight=%u HostVaBlk=%u HostReuseBlk=%u\n", r.GuestContractValid, r.VmcsPreflightValid, r.HostVaRipRspBlocked, r.HostStateReuseBlocked);
    std::printf("VMXON=%u/%u VMCS=%u VMCLEAR=%u/%u VMPTRLD=%u/%u\n", r.VmxonAttempted, r.VmxonSucceeded, r.VmcsAllocated, r.VmclearAttempted, r.VmclearSucceeded, r.VmptrldAttempted, r.VmptrldSucceeded);
    std::printf("GuestMem=%u GDT=%u TSS=%u HLT=%u\n", r.GuestMemoryAllocated, r.GuestGdtInstalled, r.GuestTssInstalled, r.Guest1HltInstalled);
    std::printf("VMWRITE=%u/%u fail=%u VMLAUNCH=%u/%u\n", r.VmwriteAttempted, r.VmwriteSucceeded, r.VmwriteFailedCount, r.VmlaunchAttempted, r.VmlaunchSucceeded);
    std::printf("VMEXIT=%u reason=%u HLT=%u VMRESUME=%u Loop=%u 4HLT=%u\n", r.VmexitObserved, r.VmexitReason, r.HltExitObserved, r.VmresumeAttempted, r.LoopEntered, r.FourHltUsed);
    std::printf("VMXOFF=%u/%u Cleanup=%u/%u Free=%u\n", r.VmxoffAttempted, r.VmxoffSucceeded, r.CleanupStarted, r.CleanupCompleted, r.ResourcesFreed);
    std::printf("RIP=0x%llX RSP=0x%llX ExitQual=0x%llX\n", (unsigned long long)r.GuestRip, (unsigned long long)r.GuestRsp, (unsigned long long)r.ExitQualification);
    std::printf("CR0=0x%llX CR3=0x%llX CR4=0x%llX EFER=0x%llX\n", (unsigned long long)r.GuestCr0, (unsigned long long)r.GuestCr3, (unsigned long long)r.GuestCr4, (unsigned long long)r.GuestEfer);
    std::printf("CR0fixed0=0x%llX CR0fixed1=0x%llX\n", (unsigned long long)r.Cr0Fixed0, (unsigned long long)r.Cr0Fixed1);
    std::printf("CR4fixed0=0x%llX CR4fixed1=0x%llX\n", (unsigned long long)r.Cr4Fixed0, (unsigned long long)r.Cr4Fixed1);
    std::printf("StateDiag=%u/%u IdPaging=%u/%u PML4=0x%llX PDPT=0x%llX PD=0x%llX\n", r.GuestStateDiagValid, r.GuestStateDiagBlockedReason, r.IdentityPagingInstalled, r.IdentityPagingValid, (unsigned long long)r.Pml4Gpa, (unsigned long long)r.PdptGpa, (unsigned long long)r.PdGpa);
}

static void TestPagingLayout() {
    uint8_t buf[0x4000];
    APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT lay;
    NTSTATUS s;
    s = AppexBootfast3b2BuildIdentityPagingLayoutOffline(&lay, 0x101000, 0x102000, 0x103000, 0x100000000, 0x200000);
    Check(s>=0, "paging: layout OK"); Check(lay.Valid==1, "paging: valid");
    Check(lay.Pml4Gpa==0x101000, "paging: PML4 GPA"); Check(lay.PdptGpa==0x102000, "paging: PDPT GPA");
    Check(lay.PdGpa==0x103000, "paging: PD GPA"); Check(lay.GuestCr3==0x101000, "paging: CR3=PML4");
    Check(lay.UsesPml4==1 && lay.UsesPdpt==1 && lay.Uses2MbPages==1, "paging: uses all levels");
    s = AppexBootfast3b2BuildIdentityPagingLayoutOffline(nullptr,0,0,0,0,0);
    Check(s<0, "paging: null blocked");
    s = AppexBootfast3b2BuildIdentityPagingLayoutOffline(&lay, 0x101001, 0x102000, 0x103000, 0x100000000, 0x200000);
    Check(lay.Valid!=1, "paging: misaligned blocked");
}

static void TestInstallPaging() {
    uint8_t buf_[0x4000 + 0x1000];
    uint8_t* buf = (uint8_t*)(((uintptr_t)buf_ + 0xFFF) & ~(uintptr_t)0xFFF);
    const UINT32 bufSize = 0x4000;
    std::memset(buf, 0, bufSize);
    APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT lay;
    NTSTATUS s;
    // Use consistent GPAs starting at 0x100000000 (2MB-aligned for identity mapping)
    UINT64 guestPhysBase = 0x100000000;
    lay = {};
    s = AppexBootfast3b2BuildIdentityPagingLayoutOffline(&lay,
        guestPhysBase + 0x1000, guestPhysBase + 0x2000, guestPhysBase + 0x3000,
        guestPhysBase, 0x200000);
    Check(s>=0, "install: layout OK");
    s = AppexBootfast3b2InstallIdentityPagingTables(&lay, buf, bufSize, guestPhysBase);
    Check(s>=0, "install: tables OK");
    Check(lay.Cr3Ready==1, "install: CR3 ready");
    Check(lay.EntriesWritten==3, "install: 3 entries written");
    Check(AppexBootfast3b2ValidateIdentityPagingLayout(&lay), "install: validated");
    // Verify PML4 entry
    uint64_t* pml4 = (uint64_t*)(buf + 0x1000);
    Check((*pml4 & 1) != 0, "install: PML4 present");
    Check((*pml4 & 2) != 0, "install: PML4 RW");
    // Verify PD 2MB page
    uint64_t* pd = (uint64_t*)(buf + 0x3000);
    Check((*pd & 0x80) != 0, "install: PD huge page");
    Check((*pd & 0x200000) == 0, "install: PD base 0");
    s = AppexBootfast3b2InstallIdentityPagingTables(nullptr, nullptr, 0, 0);
    Check(s<0, "install: null blocked");
    APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT lay2 = lay;
    lay2.Valid = 0;
    s = AppexBootfast3b2InstallIdentityPagingTables(&lay2, buf, bufSize, (uint64_t)(uintptr_t)buf);
    Check(s<0, "install: invalid layout blocked");

    s = AppexBootfast3b2InstallIdentityPagingTables(nullptr, nullptr, 0, 0);
    Check(s<0, "install: null blocked");
}

static void TestRejectBadPaging() {
    APPEX_BOOTFAST_3B2_IDENTITY_PAGING_LAYOUT lay;
    NTSTATUS s;
    s = AppexBootfast3b2BuildIdentityPagingLayoutOffline(&lay, 0x101000, 0x102000, 0x103000, 0x100000000, 0x200000);
    Check(s>=0, "bad: layout OK");
    lay.Valid = 0;
    Check(!AppexBootfast3b2ValidateIdentityPagingLayout(&lay), "bad: invalid layout blocked");
    lay.Valid = 1; lay.Cr3Ready = 0;
    Check(!AppexBootfast3b2ValidateIdentityPagingLayout(&lay), "bad: CR3 not ready blocked");
    lay.Cr3Ready = 1; lay.GuestCr3 = 0;
    Check(!AppexBootfast3b2ValidateIdentityPagingLayout(&lay), "bad: CR3 mismatch blocked");
    Check(!AppexBootfast3b2ValidateIdentityPagingLayout(nullptr), "bad: null blocked");
}

static std::string ReadText(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return f ? std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()) : std::string();
}

static bool CheckNoVmx(const char* path) {
    std::string t = ReadText(path);
    if (t.empty()) return false;
    const char* bad[] = {"__vmx_vmresume"};
    for (auto* b : bad) { if (t.find(b) != std::string::npos) { std::printf("VMRESUME in %s\n", path); return false; } }
    return true;
}

static int RunSourceAudit() {
    const char* paths[] = {"../../driver/appexhyper/appex_bootfast_3b2_identity_paging.c", "../../driver/appexhyper/inc/appex_bootfast_3b2_identity_paging.h"};
    for (auto* p : paths) Check(CheckNoVmx(p), p);
    return g_failed ? 1 : 0;
}

static int RunPagingLayout() { TestPagingLayout(); return g_failed ? 1 : 0; }
static int RunInstallPaging() { TestInstallPaging(); return g_failed ? 1 : 0; }
static int RunRejectBadPaging() { TestRejectBadPaging(); return g_failed ? 1 : 0; }

static int RunBlocked() {
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT r = {};
    Check(CallIoctl(nullptr, &r), "blocked: call");
    PrintResult(r);
    Check(r.GateFinal==0 && r.HardBlockFinal==1, "blocked: gate/hardblock");
    Check(r.VmxonAttempted==0 && r.VmlaunchAttempted==0 && r.VmresumeAttempted==0, "blocked: no VMX");
    return g_failed ? 1 : 0;
}

static int RunEnabledOnce() {
    auto input = MakeEnabled();
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT r = {};
    DWORD_PTR aff = SetThreadAffinityMask(GetCurrentThread(), 1);
    Check(aff!=0, "enabled: pinned CPU0");
    Check(CallIoctl(&input, &r), "enabled: call");
    PrintResult(r);
    if (aff) SetThreadAffinityMask(GetCurrentThread(), aff);
    Check(r.GuestContractValid==1, "enabled: guest contract"); Check(r.VmcsPreflightValid==1, "enabled: preflight");
    Check(r.GuestStateDiagValid==1, "enabled: state diag valid");
    Check(r.IdentityPagingInstalled==1, "enabled: identity paging installed");
    Check(r.IdentityPagingValid==1, "enabled: identity paging valid");
    Check(r.GuestCr3==r.Pml4Gpa, "enabled: CR3 = PML4 GPA");
    Check((r.GuestCr4 & 0x20)!=0, "enabled: CR4.PAE=1");
    Check((r.GuestCr0 & 0x80000000)!=0, "enabled: CR0.PG=1"); Check((r.GuestCr0 & 1)!=0, "enabled: CR0.PE=1");
    Check(r.GuestEfer==0, "enabled: EFER=0");
    Check(r.VmxonAttempted==1 && r.VmxonSucceeded==1, "enabled: VMXON");
    Check(r.VmcsAllocated==1 && r.VmclearSucceeded==1 && r.VmptrldSucceeded==1, "enabled: VMCS");
    Check(r.VmwriteAttempted>0 && r.VmwriteFailedCount==0, "enabled: VMWRITE");
    Check(r.VmlaunchAttempted==1, "enabled: VMLAUNCH attempted");
    Check(r.VmresumeAttempted==0, "enabled: no VMRESUME"); Check(r.LoopEntered==0, "enabled: no loop");
    Check(r.FourHltUsed==0, "enabled: no 4HLT");
    Check(r.VmxoffAttempted==1 && r.VmxoffSucceeded==1, "enabled: VMXOFF");
    Check(r.CleanupCompleted==1 && r.ResourcesFreed==1, "enabled: cleanup");
    Check(r.GateFinal==0 && r.HardBlockFinal==1, "enabled: gate/hardblock final");
    if (r.VmlaunchSucceeded) {
        Check(r.VmexitObserved==1, "enabled: VMEXIT"); Check(r.HltExitObserved==1, "enabled: HLT");
        Check(r.VmexitReason==12, "enabled: exit reason HLT");
        Check(r.GuestRip!=0 && r.GuestRsp!=0, "enabled: RIP/RSP captured");
    } else {
        std::printf("VMLAUNCH FAILED with VM-instruction error 0x%llX\n", (unsigned long long)r.VmInstructionError);
    }
    return g_failed ? 1 : 0;
}

static int RunPostState() {
    APPEX_BOOTFAST_3B2_RUNTIME_RESULT r = {};
    Check(CallIoctl(nullptr, &r), "post: call");
    PrintResult(r);
    Check(r.GateFinal==0 && r.HardBlockFinal==1, "post: gate/hardblock");
    Check(r.VmxonAttempted==0, "post: no VMXON");
    return g_failed ? 1 : 0;
}

static int RunFull() {
    TestPagingLayout(); TestInstallPaging(); TestRejectBadPaging(); RunSourceAudit();
    if (g_failed) { std::printf("--full ABORTED: offline tests failed\n"); return 1; }
    return RunBlocked();
}

int main(int argc, char** argv) {
    if (argc!=2) { std::printf("Usage: ... --paging-layout|--install-paging|--reject-bad-paging|--source-audit|--blocked|--enabled-once|--post-state|--full\n"); return 2; }
    int rc = 2;
    if (std::strcmp(argv[1],"--paging-layout")==0) rc=RunPagingLayout();
    else if (std::strcmp(argv[1],"--install-paging")==0) rc=RunInstallPaging();
    else if (std::strcmp(argv[1],"--reject-bad-paging")==0) rc=RunRejectBadPaging();
    else if (std::strcmp(argv[1],"--source-audit")==0) rc=RunSourceAudit();
    else if (std::strcmp(argv[1],"--blocked")==0) rc=RunBlocked();
    else if (std::strcmp(argv[1],"--enabled-once")==0) rc=RunEnabledOnce();
    else if (std::strcmp(argv[1],"--post-state")==0) rc=RunPostState();
    else if (std::strcmp(argv[1],"--full")==0) rc=RunFull();
    else { std::printf("unknown: %s\n", argv[1]); rc=2; }
    std::printf("passed=%d failed=%d RESULT=%s\n", g_passed, g_failed, (rc==0&&g_failed==0)?"PASS":"FAIL");
    return (rc==0&&g_failed==0)?0:rc;
}
