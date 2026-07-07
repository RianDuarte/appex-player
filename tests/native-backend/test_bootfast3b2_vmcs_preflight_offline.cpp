// APPEXPlayer - BOOTFAST-3B2 offline VMCS preflight security test.
// No runtime. No VMX. No driver open. No DeviceIoControl.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>

#define APPEX_BOOTFAST_USERMODE_TEST 1
#include "../../driver/appexhyper/inc/appex_bootfast_guest_contract.h"
#include "../../driver/appexhyper/appex_bootfast_guest_contract.c"
#include "../../driver/appexhyper/inc/appex_bootfast_3b2_vmcs_plan.h"
#include "../../driver/appexhyper/appex_bootfast_3b2_vmcs_plan.c"

static int g_passed = 0;
static int g_failed = 0;

static void Check(bool condition, const char* name)
{
    if (condition) {
        ++g_passed;
    } else {
        ++g_failed;
        std::printf("FAIL: %s\n", name);
    }
}

static void TestGdtPlan()
{
    APPEX_BOOTFAST_3B2_GDT_PLAN gdt;
    NTSTATUS status;

    status = AppexBootfast3b2BuildGdtPlanOffline(&gdt, 0x101000, 0x101100);
    Check(status >= 0, "GDT plan build success");
    Check(gdt.Valid == 1, "GDT valid");
    Check(gdt.GuestGdtGpa == 0x101000, "GDT GPA set");
    Check(gdt.GuestGdtLimit == 31, "GDT limit = 31");
    Check(gdt.NullSelector == 0, "null selector = 0");
    Check(gdt.CodeSelector == 0x8, "code selector = 8");
    Check(gdt.DataSelector == 0x10, "data selector = 10");
    Check(gdt.TssSelector == 0x18, "TSS selector = 18");
    Check(gdt.HasNullDescriptor == 1, "has null");
    Check(gdt.HasCodeDescriptor == 1, "has code");
    Check(gdt.HasDataDescriptor == 1, "has data");
    Check(gdt.HasTssDescriptor == 1, "has TSS");
    Check(gdt.CodeDescriptor != 0, "code desc non-zero");
    Check(gdt.DataDescriptor != 0, "data desc non-zero");

    status = AppexBootfast3b2BuildGdtPlanOffline(nullptr, 0x101000, 0x101100);
    Check(status < 0, "null GDT blocked");

    status = AppexBootfast3b2BuildGdtPlanOffline(&gdt, 0, 0x101100);
    Check(status < 0, "zero GPA blocked");
}

static void TestTssPlan()
{
    APPEX_BOOTFAST_3B2_TSS_PLAN tss;
    NTSTATUS status;

    status = AppexBootfast3b2BuildTssPlanOffline(&tss, 0x101100);
    Check(status >= 0, "TSS plan build success");
    Check(tss.Valid == 1, "TSS valid");
    Check(tss.GuestTssGpa == 0x101100, "TSS GPA set");
    Check(tss.GuestTssSize >= 104, "TSS size >= 104");

    status = AppexBootfast3b2BuildTssPlanOffline(nullptr, 0x101100);
    Check(status < 0, "null TSS blocked");

    status = AppexBootfast3b2BuildTssPlanOffline(&tss, 0);
    Check(status < 0, "zero TSS GPA blocked");
}

static void TestControlPlan()
{
    APPEX_BOOTFAST_3B2_CONTROL_PLAN ctrl;
    NTSTATUS status;

    // MSR format: Allowed0 = bits that must be 1, Allowed1 = bits that may be 1
    UINT32 pinA0 = 0x00000000, pinA1 = 0xFFFFFFFF;
    UINT32 procA0 = 0x00000000, procA1 = 0x00000080;  // HLT_EXITING (bit 7) may be 1
    UINT32 exitA0 = 0x00000000, exitA1 = 0xFFFFFFFF;
    UINT32 entryA0 = 0x00000000, entryA1 = 0xFFFFFFFF;

    status = AppexBootfast3b2BuildControlPlanOffline(&ctrl, pinA0, pinA1,
        procA0, procA1, exitA0, exitA1, entryA0, entryA1);
    Check(status >= 0, "control plan build success");
    Check(ctrl.Valid == 1, "controls valid");
    Check(ctrl.UsesTrueControls == 1, "uses true controls");
    Check(ctrl.ControlsAdjustedByAllowedMasks == 1, "adjusted by masks");
    Check(ctrl.UnrestrictedGuestRequired == 0, "no unrestricted guest required");
    Check(ctrl.EptRequired == 0, "no EPT required");
    Check(ctrl.PrimaryProcBased & 0x80, "HLT_EXITING set");
    Check(ctrl.BlockedReason == APPEX_BOOTFAST_3B2_BLOCK_NONE, "no block reason");

    status = AppexBootfast3b2BuildControlPlanOffline(nullptr, 0, 0, 0, 0, 0, 0, 0, 0);
    Check(status < 0, "null controls blocked");
}

static void TestRejectBadControls()
{
    APPEX_BOOTFAST_3B2_CONTROL_PLAN ctrl;
    NTSTATUS status;

    // HLT_EXITING is 0x80. Allowed1 = 0x80 means bit 7 may be 1.
    status = AppexBootfast3b2BuildControlPlanOffline(&ctrl,
        0, 0xFFFFFFFF, 0, 0x00000080, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF);
    Check(status >= 0, "HLT allowed: OK");
    Check(ctrl.Valid == 1, "HLT allowed: valid");

    // Simulate HLT_EXITING not allowed: bit 7 = 0 in Allowed1
    status = AppexBootfast3b2BuildControlPlanOffline(&ctrl,
        0, 0xFFFFFFFF, 0, 0x00000000, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF);
    Check(status >= 0, "HLT blocked: function handles gracefully");
    Check(ctrl.Valid != 1, "HLT blocked: not valid");
    Check(ctrl.BlockedReason == APPEX_BOOTFAST_3B2_BLOCK_CONTROL_INVALID, "HLT blocked: reason set");
}

static void TestProtectedModeFlat()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT mem;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT guest;
    APPEX_BOOTFAST_3B2_GDT_PLAN gdt;
    APPEX_BOOTFAST_3B2_TSS_PLAN tss;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&mem, buffer, fakePa, sizeof(buffer));
    Check(status >= 0, "PM: memory contract built");

    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&guest, &mem);
    Check(status >= 0, "PM: guest state built");

    status = AppexBootfast3b2BuildGdtPlanOffline(&gdt, 0x101000, 0x101100);
    Check(status >= 0, "PM: GDT plan built");

    status = AppexBootfast3b2BuildTssPlanOffline(&tss, 0x101100);
    Check(status >= 0, "PM: TSS plan built");

    Check(AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &guest, &gdt, &tss), "PM: valid");

    // Null checks
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(nullptr, &guest, &gdt, &tss), "PM: null mem blocked");
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, nullptr, &gdt, &tss), "PM: null guest blocked");
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &guest, nullptr, &tss), "PM: null GDT blocked");
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &guest, &gdt, nullptr), "PM: null TSS blocked");

    // Invalid guest: CR0 = 0
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT badGuest = guest;
    badGuest.GuestCr0 = 0;
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &badGuest, &gdt, &tss), "PM: CR0=0 blocked");

    // Invalid: zero RIP
    badGuest = guest;
    badGuest.GuestRip = 0;
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &badGuest, &gdt, &tss), "PM: zero RIP blocked");

    // Invalid: CR3 != 0 (no paging in flat mode, but some may set CR3)
    badGuest = guest;
    badGuest.GuestCr3 = 0x1000;
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &badGuest, &gdt, &tss), "PM: CR3 non-zero blocked");

    // Invalid GDT
    APPEX_BOOTFAST_3B2_GDT_PLAN badGdt = gdt;
    badGdt.Valid = 0;
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &guest, &badGdt, &tss), "PM: bad GDT blocked");

    badGdt = gdt;
    badGdt.HasCodeDescriptor = 0;
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &guest, &badGdt, &tss), "PM: no code desc blocked");

    // Invalid TSS
    APPEX_BOOTFAST_3B2_TSS_PLAN badTss = tss;
    badTss.Valid = 0;
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &guest, &gdt, &badTss), "PM: bad TSS blocked");

    badTss = tss;
    badTss.GuestTssSize = 64;
    Check(!AppexBootfast3b2ValidateProtectedModeFlatGuestOffline(&mem, &guest, &gdt, &badTss), "PM: small TSS blocked");
}

static void TestRejectHostVa()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT mem;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT guest;
    APPEX_BOOTFAST_3B2_GDT_PLAN gdt;
    APPEX_BOOTFAST_3B2_TSS_PLAN tss;
    APPEX_BOOTFAST_3B2_CONTROL_PLAN ctrl;
    APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN plan;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&mem, buffer, fakePa, sizeof(buffer));
    Check(status >= 0, "HV: mem built");

    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&guest, &mem);
    Check(status >= 0, "HV: guest built");

    status = AppexBootfast3b2BuildGdtPlanOffline(&gdt, 0x101000, 0x101100);
    status = AppexBootfast3b2BuildTssPlanOffline(&tss, 0x101100);
    status = AppexBootfast3b2BuildControlPlanOffline(&ctrl, 0, 0xFFFFFFFF,
        0, 0x00000080, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF);

    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &guest, &gdt, &tss, &ctrl);
    Check(status >= 0, "HV: plan built");
    Check(plan.HostVaRipRspBlocked == 1, "HV: HostVaRipRspBlocked flag");
    Check(plan.SafeFor3B2Vmlaunch == 1, "HV: safe for vmlaunch");

    // Corrupt memory: GuestRipGpa = HostVa
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT badMem = mem;
    badMem.GuestRipGpa = (uint64_t)(uintptr_t)buffer;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &badMem, &guest, &gdt, &tss, &ctrl);
    Check(status >= 0, "HV: plan handles HostVa as RIP gracefully");
    Check(plan.SafeFor3B2Vmlaunch == 0, "HV: HostVa as RIP blocks safe");

    // Corrupt: UsesHostVaForRipRsp = 1
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT badGuest = guest;
    badGuest.UsesHostVaForRipRsp = 1;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &badGuest, &gdt, &tss, &ctrl);
    Check(status >= 0, "HV: plan handles UsesHostVaForRipRsp gracefully");
    Check(plan.SafeFor3B2Vmlaunch == 0, "HV: UsesHostVaForRipRsp blocks safe");
}

static void TestRejectHostStateReuse()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT mem;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT guest;
    APPEX_BOOTFAST_3B2_GDT_PLAN gdt;
    APPEX_BOOTFAST_3B2_TSS_PLAN tss;
    APPEX_BOOTFAST_3B2_CONTROL_PLAN ctrl;
    APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN plan;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&mem, buffer, fakePa, sizeof(buffer));
    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&guest, &mem);
    status = AppexBootfast3b2BuildGdtPlanOffline(&gdt, 0x101000, 0x101100);
    status = AppexBootfast3b2BuildTssPlanOffline(&tss, 0x101100);
    status = AppexBootfast3b2BuildControlPlanOffline(&ctrl, 0, 0xFFFFFFFF,
        0, 0x00000080, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF);

    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &guest, &gdt, &tss, &ctrl);
    Check(status >= 0, "HSR: plan built");
    Check(plan.HostStateReuseBlocked == 1, "HSR: HostStateReuseBlocked flag");

    APPEX_BOOTFAST_GUEST_STATE_CONTRACT badGuest = guest;
    badGuest.UsesHostCr3 = 1;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &badGuest, &gdt, &tss, &ctrl);
    Check(status >= 0, "HSR: plan handles host CR3 gracefully");
    Check(plan.SafeFor3B2Vmlaunch == 0, "HSR: host CR3 blocks safe");

    badGuest = guest;
    badGuest.UsesHostGdtr = 1;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &badGuest, &gdt, &tss, &ctrl);
    Check(plan.SafeFor3B2Vmlaunch == 0, "HSR: host GDTR blocks safe");

    badGuest = guest;
    badGuest.UsesHostIdtr = 1;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &badGuest, &gdt, &tss, &ctrl);
    Check(plan.SafeFor3B2Vmlaunch == 0, "HSR: host IDTR blocks safe");

    badGuest = guest;
    badGuest.UsesHostTr = 1;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &badGuest, &gdt, &tss, &ctrl);
    Check(plan.SafeFor3B2Vmlaunch == 0, "HSR: host TR blocks safe");
}

static void TestVmcsFieldPlan()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT mem;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT guest;
    APPEX_BOOTFAST_3B2_GDT_PLAN gdt;
    APPEX_BOOTFAST_3B2_TSS_PLAN tss;
    APPEX_BOOTFAST_3B2_CONTROL_PLAN ctrl;
    APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN plan;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&mem, buffer, fakePa, sizeof(buffer));
    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&guest, &mem);
    status = AppexBootfast3b2BuildGdtPlanOffline(&gdt, 0x101000, 0x101100);
    status = AppexBootfast3b2BuildTssPlanOffline(&tss, 0x101100);
    status = AppexBootfast3b2BuildControlPlanOffline(&ctrl, 0, 0xFFFFFFFF,
        0, 0x00000080, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF);

    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &guest, &gdt, &tss, &ctrl);
    Check(status >= 0, "VF: plan build success");
    Check(plan.Version == APPEX_BOOTFAST_3B2_PLAN_VERSION, "VF: version set");
    Check(plan.Size == sizeof(plan), "VF: size set");
    Check(plan.HostStateRequired == 1, "VF: host state required");
    Check(plan.GuestStateRequired == 1, "VF: guest state required");
    Check(plan.ControlStateRequired == 1, "VF: control state required");
    Check(plan.ExitHandlerRequired == 1, "VF: exit handler required");
    Check(plan.VmresumeForbidden == 1, "VF: VMRESUME forbidden");
    Check(plan.LoopForbidden == 1, "VF: loop forbidden");
    Check(plan.FourHltForbidden == 1, "VF: 4-HLT forbidden");
    Check(plan.SafeFor3B2Vmlaunch == 1, "VF: safe for vmlaunch");

    // Null input
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(nullptr, &mem, &guest, &gdt, &tss, &ctrl);
    Check(status < 0, "VF: null plan blocked");

    // Invalid memory
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT badMem = mem;
    badMem.Valid = 0;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &badMem, &guest, &gdt, &tss, &ctrl);
    Check(plan.SafeFor3B2Vmlaunch == 0, "VF: invalid memory blocks safe");

    // Invalid controls
    APPEX_BOOTFAST_3B2_CONTROL_PLAN badCtrl = ctrl;
    badCtrl.Valid = 0;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &guest, &gdt, &tss, &badCtrl);
    Check(plan.SafeFor3B2Vmlaunch == 0, "VF: invalid controls blocks safe");

    // Invalid GDT
    APPEX_BOOTFAST_3B2_GDT_PLAN badGdt = gdt;
    badGdt.Valid = 0;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &guest, &badGdt, &tss, &ctrl);
    Check(plan.SafeFor3B2Vmlaunch == 0, "VF: invalid GDT blocks safe");

    // Zero RIP
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT zeroRip = guest;
    zeroRip.GuestRip = 0;
    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &zeroRip, &gdt, &tss, &ctrl);
    Check(plan.SafeFor3B2Vmlaunch == 0, "VF: zero RIP blocks safe");
}

static void TestSafeForVmlaunch()
{
    uint8_t buffer[0x4000];
    PHYSICAL_ADDRESS fakePa;
    APPEX_BOOTFAST_GUEST_MEMORY_CONTRACT mem;
    APPEX_BOOTFAST_GUEST_STATE_CONTRACT guest;
    APPEX_BOOTFAST_3B2_GDT_PLAN gdt;
    APPEX_BOOTFAST_3B2_TSS_PLAN tss;
    APPEX_BOOTFAST_3B2_CONTROL_PLAN ctrl;
    APPEX_BOOTFAST_3B2_VMCS_FIELD_PLAN plan;
    NTSTATUS status;

    fakePa.QuadPart = 0x100000;
    std::memset(buffer, 0, sizeof(buffer));

    status = AppexBootfastGuestBuild1HltMemoryContractOffline(&mem, buffer, fakePa, sizeof(buffer));
    status = AppexBootfastGuestBuildFlatProtectedModeContractOffline(&guest, &mem);
    status = AppexBootfast3b2BuildGdtPlanOffline(&gdt, 0x101000, 0x101100);
    status = AppexBootfast3b2BuildTssPlanOffline(&tss, 0x101100);
    status = AppexBootfast3b2BuildControlPlanOffline(&ctrl, 0, 0xFFFFFFFF,
        0, 0x00000080, 0, 0xFFFFFFFF, 0, 0xFFFFFFFF);

    status = AppexBootfast3b2BuildVmcsFieldPlanOffline(&plan, &mem, &guest, &gdt, &tss, &ctrl);
    Check(status >= 0, "SF: plan built");

    Check(AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: valid plan safe");

    // Null
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(nullptr), "SF: null blocked");

    // SafeFor3B2Vmlaunch = 0
    plan.SafeFor3B2Vmlaunch = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: not safe blocked");
    plan.SafeFor3B2Vmlaunch = 1;

    // Memory invalid
    plan.Memory.Valid = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: bad memory blocked");
    plan.Memory.Valid = 1;

    // GDT invalid
    plan.Gdt.Valid = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: bad GDT blocked");
    plan.Gdt.Valid = 1;

    // TSS invalid
    plan.Tss.Valid = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: bad TSS blocked");
    plan.Tss.Valid = 1;

    // Controls invalid
    plan.Controls.Valid = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: bad controls blocked");
    plan.Controls.Valid = 1;

    // HostVaRipRspBlocked = 0
    plan.HostVaRipRspBlocked = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: HostVa not blocked -> reject");
    plan.HostVaRipRspBlocked = 1;

    // HostStateReuseBlocked = 0
    plan.HostStateReuseBlocked = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: state reuse not blocked -> reject");
    plan.HostStateReuseBlocked = 1;

    // VmresumeForbidden = 0
    plan.VmresumeForbidden = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: VMRESUME allowed -> reject");
    plan.VmresumeForbidden = 1;

    // LoopForbidden = 0
    plan.LoopForbidden = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: loop allowed -> reject");
    plan.LoopForbidden = 1;

    // FourHltForbidden = 0
    plan.FourHltForbidden = 0;
    Check(!AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: 4-HLT allowed -> reject");
    plan.FourHltForbidden = 1;

    Check(AppexBootfast3b2IsSafeForVmlaunchOffline(&plan), "SF: restored safe");
}

static bool CheckNoVmxInSource(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (!f) return false;

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* text = (char*)malloc((size_t)size + 1);
    if (!text) { fclose(f); return false; }

    size_t read = fread(text, 1, (size_t)size, f);
    fclose(f);
    text[read] = 0;

    bool found = false;
    const char* forbidden[] = {
        "__vmx_on", "__vmx_vmlaunch", "__vmx_vmresume", "__vmx_vmcall",
        "__vmx_vmclear", "__vmx_vmptrld", "__vmx_vmwrite", "__vmx_vmread",
        "__vmx_vmxon", "__vmx_vmxoff", "DeviceIoControl", "CreateFile",
        "sc.exe start"
    };
    for (const char* token : forbidden) {
        if (strstr(text, token)) {
            std::printf("VMX/IO FOUND in %s: '%s'\n", path, token);
            found = true;
        }
    }

    free(text);
    return !found;
}

static int TestSourceAudit()
{
    const char* paths[] = {
        "../../driver/appexhyper/inc/appex_bootfast_3b2_vmcs_plan.h",
        "../../driver/appexhyper/appex_bootfast_3b2_vmcs_plan.c"
    };
    for (const char* path : paths) {
        bool clean = CheckNoVmxInSource(path);
        Check(clean, path);
    }
    return g_failed == 0 ? 0 : 1;
}

static int RunGdtPlan() { TestGdtPlan(); return g_failed == 0 ? 0 : 1; }
static int RunTssPlan() { TestTssPlan(); return g_failed == 0 ? 0 : 1; }
static int RunControlPlan() { TestControlPlan(); return g_failed == 0 ? 0 : 1; }
static int RunRejectBadControls() { TestRejectBadControls(); return g_failed == 0 ? 0 : 1; }
static int RunProtectedModeFlat() { TestProtectedModeFlat(); return g_failed == 0 ? 0 : 1; }
static int RunRejectHostVa() { TestRejectHostVa(); return g_failed == 0 ? 0 : 1; }
static int RunRejectHostStateReuse() { TestRejectHostStateReuse(); return g_failed == 0 ? 0 : 1; }
static int RunVmcsFieldPlan() { TestVmcsFieldPlan(); return g_failed == 0 ? 0 : 1; }
static int RunSafeForVmlaunch() { TestSafeForVmlaunch(); return g_failed == 0 ? 0 : 1; }
static int RunSourceAudit() { return TestSourceAudit(); }

static int RunFull()
{
    TestGdtPlan();
    TestTssPlan();
    TestControlPlan();
    TestRejectBadControls();
    TestProtectedModeFlat();
    TestRejectHostVa();
    TestRejectHostStateReuse();
    TestVmcsFieldPlan();
    TestSafeForVmlaunch();
    TestSourceAudit();
    return g_failed == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    int rc = 2;

    if (argc != 2) {
        std::printf("usage: test_bootfast3b2_vmcs_preflight_offline.exe \\\n");
        std::printf("  --gdt-plan | --tss-plan | --control-plan | --reject-bad-controls |\n");
        std::printf("  --protected-mode-flat | --reject-host-va | --reject-host-state-reuse |\n");
        std::printf("  --vmcs-field-plan | --safe-for-vmlaunch | --source-audit | --full\n");
        return 2;
    }

    if (std::strcmp(argv[1], "--gdt-plan") == 0) rc = RunGdtPlan();
    else if (std::strcmp(argv[1], "--tss-plan") == 0) rc = RunTssPlan();
    else if (std::strcmp(argv[1], "--control-plan") == 0) rc = RunControlPlan();
    else if (std::strcmp(argv[1], "--reject-bad-controls") == 0) rc = RunRejectBadControls();
    else if (std::strcmp(argv[1], "--protected-mode-flat") == 0) rc = RunProtectedModeFlat();
    else if (std::strcmp(argv[1], "--reject-host-va") == 0) rc = RunRejectHostVa();
    else if (std::strcmp(argv[1], "--reject-host-state-reuse") == 0) rc = RunRejectHostStateReuse();
    else if (std::strcmp(argv[1], "--vmcs-field-plan") == 0) rc = RunVmcsFieldPlan();
    else if (std::strcmp(argv[1], "--safe-for-vmlaunch") == 0) rc = RunSafeForVmlaunch();
    else if (std::strcmp(argv[1], "--source-audit") == 0) rc = RunSourceAudit();
    else if (std::strcmp(argv[1], "--full") == 0) rc = RunFull();
    else {
        std::printf("unknown mode: %s\n", argv[1]);
        rc = 2;
    }

    std::printf("passed=%d failed=%d\n", g_passed, g_failed);
    std::printf("RESULT: %s\n", (rc == 0 && g_failed == 0) ? "PASS" : "FAIL");
    return (rc == 0 && g_failed == 0) ? 0 : rc;
}
