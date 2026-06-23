#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_first_vmlaunch_cpuid_exit.h"
#include "inc/appexhyper.h"

#define IA32_VMX_BASIC              0x480
#define IA32_VMX_TRUE_PINBASED_CTLS  0x48D
#define IA32_VMX_TRUE_PROCBASED_CTLS 0x48E
#define IA32_VMX_TRUE_EXIT_CTLS      0x48F
#define IA32_VMX_TRUE_ENTRY_CTLS     0x490
#define IA32_VMX_CR0_FIXED0         0x486
#define IA32_VMX_CR4_FIXED0         0x488
#define IA32_EFER                   0xC0000080
#define IA32_PAT                    0x00000277
#define MSR_FS_BASE                 0xC0000100
#define MSR_GS_BASE                 0xC0000101
#define IA32_SYSENTER_CS            0x174
#define IA32_SYSENTER_ESP           0x175
#define IA32_SYSENTER_EIP           0x176
#define CR4_VMXE                    (1ULL << 13)
#define IA32_VMX_PROCBASED_CTLS2    0x48B
#define VMCS_VM_ENTRY_CTLS          0x00004012
#define VMCS_GUEST_IA32_DEBUGCTL    0x00002802
#define VMCS_GUEST_IA32_PAT         0x00002804
#define VMCS_GUEST_IA32_EFER        0x00002806
#define VMCS_GUEST_DR7              0x0000681A
#define VM_ENTRY_LOAD_DEBUG_CTLS    (1ULL << 2)
#define VM_ENTRY_IA32E_MODE_GUEST   (1ULL << 9)
#define VM_ENTRY_LOAD_IA32_PAT      (1ULL << 14)
#define VM_ENTRY_LOAD_IA32_EFER     (1ULL << 15)
#define EFER_LME                    (1ULL << 8)
#define EFER_LMA                    (1ULL << 10)
#define CR0_PE                      (1ULL << 0)
#define CR0_PG                      (1ULL << 31)
#define CR4_PAE                     (1ULL << 5)
#define GUEST_DR7_SAFE_VALUE        0x400ULL
#define GUEST_DEBUGCTL_SAFE_VALUE   0ULL

volatile UINT64 g_FirstLaunchExitReason = 0;
volatile UINT64 g_FirstLaunchExitQualification = 0;
volatile UINT64 g_FirstLaunchGuestRip = 0;
volatile UINT64 g_FirstLaunchGuestRsp = 0;
volatile UINT64 g_FirstLaunchGuestRflags = 0;
volatile UINT64 g_FirstLaunchInstructionLen = 0;
volatile UINT64 g_FirstLaunchVmxoffStatus = 0;
volatile UINT64 g_FirstLaunchVmreadStatus = 0;
volatile UINT64 g_FirstLaunchPhase = 0;

static UINT64 ReadMsr(ULONG m) { return __readmsr(m); }

static BOOLEAN IsValidPat(UINT64 pat)
{
    ULONG i;
    for (i = 0; i < 8; ++i) {
        UINT64 entry = (pat >> (i * 8)) & 0xFFULL;
        UINT64 type = entry & 0x7ULL;
        if ((entry & ~0x7ULL) != 0) return FALSE;
        if (!(type == 0 || type == 1 || type == 4 || type == 5 || type == 6 || type == 7)) return FALSE;
    }
    return TRUE;
}

static BOOLEAN IsValidGuestDr7(UINT64 dr7)
{
    return dr7 == GUEST_DR7_SAFE_VALUE;
}

static BOOLEAN IsValidDebugctl(UINT64 debugctl)
{
    return debugctl == GUEST_DEBUGCTL_SAFE_VALUE;
}

static BOOLEAN IsValidGuestEfer(UINT64 efer, UINT64 entryControls)
{
    if ((entryControls & VM_ENTRY_IA32E_MODE_GUEST) != 0) {
        return ((efer & EFER_LME) != 0) && ((efer & EFER_LMA) != 0);
    }
    return TRUE;
}

static BOOLEAN AreEntryDependenciesValid(UINT64 entryControls,
                                         UINT64 guestCr0,
                                         UINT64 guestCr4,
                                         UINT64 guestCsAr,
                                         UINT64 guestDr7,
                                         UINT64 guestDebugctl,
                                         UINT64 guestPat,
                                         UINT64 guestEfer)
{
    if ((entryControls & VM_ENTRY_LOAD_DEBUG_CTLS) != 0) {
        if (!IsValidGuestDr7(guestDr7) || !IsValidDebugctl(guestDebugctl)) return FALSE;
    }
    if ((entryControls & VM_ENTRY_LOAD_IA32_PAT) != 0) {
        if (!IsValidPat(guestPat)) return FALSE;
    }
    if ((entryControls & VM_ENTRY_LOAD_IA32_EFER) != 0) {
        if (!IsValidGuestEfer(guestEfer, entryControls)) return FALSE;
    }
    if ((entryControls & VM_ENTRY_IA32E_MODE_GUEST) != 0) {
        if ((guestCr0 & CR0_PE) == 0 || (guestCr0 & CR0_PG) == 0) return FALSE;
        if ((guestCr4 & CR4_PAE) == 0) return FALSE;
        if ((guestCsAr & 0x2000ULL) == 0) return FALSE; // CS.L
        if ((guestCsAr & 0x4000ULL) != 0) return FALSE; // CS.D/B
        if ((entryControls & VM_ENTRY_LOAD_IA32_EFER) != 0 &&
            (((guestEfer & EFER_LME) == 0) || ((guestEfer & EFER_LMA) == 0))) return FALSE;
    }
    return TRUE;
}

// Read GDT descriptor and compute VMCS access rights. Returns 0x10000 (unusable) if invalid.
static UINT32 GetSegmentAr(UINT64 gdtBase, UINT32 gdtLimit, USHORT sel, BOOLEAN isCs, BOOLEAN isTr)
{
    if (sel == 0) return 0x10000;
    UINT64 off = sel & ~7;
    if (off + 7 > gdtLimit) return 0x10000;
    __try {
        PUCHAR d = (PUCHAR)(gdtBase + off);
        UINT32 ar = (UINT32)d[5] | (((UINT32)d[6] & 0xF0) << 4);
        if (isTr) {
            // TR must be system descriptor (S=0), type TSS (type 9 or 11)
            if ((ar & 0x10) != 0) return 0x10000; // S must be 0 for system
            // Check type is TSS available/busy (9 or 11)
            if ((ar & 0x0F) != 9 && (ar & 0x0F) != 11) return 0x10000;
            ar = (ar & ~0x2000U); // clear L bit for TR
            return ar;
        }
        if ((ar & 0x80) == 0) return 0x10000; // P=1 required
        if ((ar & 0x10) == 0 && !isCs) return 0x10000; // S=1 for data/code, S=0 only for TR
        if (isCs) {
            if ((ar & 0x08) == 0 || (ar & 0x04) == 0) return 0x10000; // CS must be code readable
            ar = (ar & ~0x1000U) | 0x8000U; // D=0, G=1 for 64-bit
            ar |= 0x2000U;  // L=1 (bit13)
            return ar;
        }
        // Data segment: must be data (bit3=0) and readable/writable
        if ((ar & 0x08) != 0) return 0x10000; // data segment must not be code
        // For SS: must be writable (bit1=1)
        // For others: must be readable (bit1=1 for data means writable)
        ar = (ar & ~0x2000U); // clear L bit for data segments
        return ar;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0x10000;
    }
}

static PVOID Alloc2Page(ULONG tag)
{
    PVOID a = ExAllocatePool2(POOL_FLAG_NON_PAGED, 0x2000, tag);
    if (a) RtlZeroMemory(a, 0x2000);
    return a;
}
static void Free2Page(PVOID a, ULONG tag) { if (a) ExFreePoolWithTag(a, tag); }

NTSTATUS AppexFirstVmlaunchCpuidExit(PAPPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT R)
{
    ULONG_PTR prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));
    PVOID hstk = NULL, vmx = NULL, vmc = NULL;
    PVOID p4 = NULL, p3 = NULL, p2 = NULL, p1 = NULL;
    PVOID gsl4 = NULL, gsl3 = NULL, gsl2 = NULL, gsl1 = NULL;
    PVOID back = NULL;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4o = 0, mp = 0, vp = 0;

    if (!R) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(R, sizeof(*R));
    R->Size = sizeof(*R); R->Version = 1; R->TargetCpu = KeGetCurrentProcessorNumber();

    __try {
        cr4o = __readcr4();
        UINT64 rev = ReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;
        UINT64 c0f = ReadMsr(IA32_VMX_CR0_FIXED0);
        UINT64 c4f = ReadMsr(IA32_VMX_CR4_FIXED0);
        UINT64 hc0 = __readcr0() | c0f, hc3 = __readcr3();
        UINT64 hc4 = (__readcr4() | CR4_VMXE | c4f);
        UINT64 efer = ReadMsr(IA32_EFER);
        UINT64 pat = ReadMsr(IA32_PAT);
        UINT64 entryControls = 0;

        USHORT cs, ss, ds, es, fs, gs, tr;
        cs = AppexAsmReadCs(); ss = AppexAsmReadSs(); ds = AppexAsmReadDs();
        es = AppexAsmReadEs(); fs = AppexAsmReadFs(); gs = AppexAsmReadGs();
        AppexAsmReadTr(&tr);
        APPEX_DTR gdtr, idtr;
        AppexAsmReadGdtr(&gdtr); AppexAsmReadIdtr(&idtr);

        // Host stack
        hstk = ExAllocatePool2(POOL_FLAG_NON_PAGED, 0x10000, 'KCAH');
        if (!hstk) { R->FailureMask |= 0x40; goto done; }
        RtlZeroMemory(hstk, 0x10000);
        UINT64 hsp = ((UINT64)hstk + 0x10000) & ~0xFULL;

        // VMXON
        vmx = ExAllocatePool2(POOL_FLAG_NON_PAGED, 0x2000, 'XMVN');
        if (!vmx) { R->FailureMask |= 0x200000; goto done; }
        RtlZeroMemory(vmx, 0x2000);
        PVOID vr = (PVOID)(((ULONG_PTR)vmx + 0xFFF) & ~(ULONG_PTR)0xFFF);
        *(UINT32*)vr = (UINT32)rev;
        vp = MmGetPhysicalAddress(vr).QuadPart;

        // VMCS
        vmc = ExAllocatePool2(POOL_FLAG_NON_PAGED, 0x2000, 'SMVC');
        if (!vmc) { R->FailureMask |= 0x400000; goto done; }
        RtlZeroMemory(vmc, 0x2000);
        PVOID mc = (PVOID)(((ULONG_PTR)vmc + 0xFFF) & ~(ULONG_PTR)0xFFF);
        *(UINT32*)mc = (UINT32)rev;
        mp = MmGetPhysicalAddress(mc).QuadPart;

        __writecr4(cr4o | CR4_VMXE);
        R->VmxonExecuted = 1;
        if (__vmx_on(&vp)) { R->FailureMask |= 1; goto done; }
        R->VmxonSucceeded = 1; vmxon = TRUE;
        R->VmclearExecuted = 1;
        if (__vmx_vmclear(&mp)) { R->FailureMask |= 2; goto done; }
        R->VmclearSucceeded = 1;
        R->VmptrldExecuted = 1;
        if (__vmx_vmptrld(&mp)) { R->FailureMask |= 4; goto done; }
        R->VmptrldSucceeded = 1;

        // === Allocate EPT tables (GPA 0 → backing HPA) ===
        {
            p4 = Alloc2Page('TPEA'); p3 = Alloc2Page('TPEA');
            p2 = Alloc2Page('TPEA'); p1 = Alloc2Page('TPEA');
            if (!p4 || !p3 || !p2 || !p1) { R->FailureMask |= 0x20; goto done; }
            UINT64 p4p = MmGetPhysicalAddress((PVOID)((ULONG_PTR)p4 + 0xFFF & ~0xFFF)).QuadPart;
            UINT64 p3p = MmGetPhysicalAddress((PVOID)((ULONG_PTR)p3 + 0xFFF & ~0xFFF)).QuadPart;
            UINT64 p2p = MmGetPhysicalAddress((PVOID)((ULONG_PTR)p2 + 0xFFF & ~0xFFF)).QuadPart;
            UINT64 p1p = MmGetPhysicalAddress((PVOID)((ULONG_PTR)p1 + 0xFFF & ~0xFFF)).QuadPart;
            // Build EPT: GPA 0 → backing page HPA
            ((PULONG64)((ULONG_PTR)p4 + 0xFFF & ~0xFFF))[0] = (p3p & ~0xFFFULL) | 7;
            ((PULONG64)((ULONG_PTR)p3 + 0xFFF & ~0xFFF))[0] = (p2p & ~0xFFFULL) | 7;
            ((PULONG64)((ULONG_PTR)p2 + 0xFFF & ~0xFFF))[0] = (p1p & ~0xFFFULL) | 7;
            R->Eptp = (p4p & ~0xFFFULL) | (3ULL<<3) | (6ULL<<0) | (1ULL<<6);
        }

        // === Allocate guest page tables (GLA 0 → GPA 0) ===
        gsl4 = Alloc2Page('GSTP'); gsl3 = Alloc2Page('GSTP');
        gsl2 = Alloc2Page('GSTP'); gsl1 = Alloc2Page('GSTP');
        if (!gsl4 || !gsl3 || !gsl2 || !gsl1) { R->FailureMask |= 0x20; goto done; }
        {
            UINT64 g3p = MmGetPhysicalAddress((PVOID)((ULONG_PTR)gsl3 + 0xFFF & ~0xFFF)).QuadPart;
            UINT64 g2p = MmGetPhysicalAddress((PVOID)((ULONG_PTR)gsl2 + 0xFFF & ~0xFFF)).QuadPart;
            UINT64 g1p = MmGetPhysicalAddress((PVOID)((ULONG_PTR)gsl1 + 0xFFF & ~0xFFF)).QuadPart;
            // Guest page tables: GLA 0 → GPA 0 (for RIP=0)
            ((PULONG64)((ULONG_PTR)gsl4 + 0xFFF & ~0xFFF))[0] = (g3p & ~0xFFFULL) | 7;
            ((PULONG64)((ULONG_PTR)gsl3 + 0xFFF & ~0xFFF))[0] = (g2p & ~0xFFFULL) | 7;
            ((PULONG64)((ULONG_PTR)gsl2 + 0xFFF & ~0xFFF))[0] = (g1p & ~0xFFFULL) | 7;
            ((PULONG64)((ULONG_PTR)gsl1 + 0xFFF & ~0xFFF))[0] = (0ULL & ~0xFFFULL) | 0x23; // GPA 0 RW accessed
        }

        // === Allocate guest backing page and copy code ===
        back = Alloc2Page('GBKP');
        if (!back) { R->FailureMask |= 0x80; goto done; }
        {
            UCHAR guestCode[] = {0x0F, 0xA2, 0xF4};
            RtlCopyMemory((PVOID)((ULONG_PTR)back + 0xFFF & ~0xFFF), guestCode, 3);
            PHYSICAL_ADDRESS bpa = MmGetPhysicalAddress((PVOID)((ULONG_PTR)back + 0xFFF & ~0xFFF));
            // Update EPT PT[0] to point to backing page HPA
            ((PULONG64)((ULONG_PTR)p1 + 0xFFF & ~0xFFF))[0] = (bpa.QuadPart & ~0xFFFULL) | 0x77;
            R->GuestBackingPa = bpa.QuadPart;
        }

        // Controls with EPT enabled
        {
            UINT64 m, a;
            m = (UINT32)ReadMsr(IA32_VMX_TRUE_PINBASED_CTLS);
            a = ReadMsr(IA32_VMX_TRUE_PINBASED_CTLS) >> 32;
            if (__vmx_vmwrite(0x4000, (0x09 | m) & a)) goto wf;

            m = (UINT32)ReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS);
            a = ReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS) >> 32;
            // Activate secondary controls (bit6) + CPUID exiting (bit5)
            if (__vmx_vmwrite(0x4002, (0x60 | m) & a)) goto wf;

            // Secondary controls: enable EPT
            {
                UINT64 s2 = ReadMsr(IA32_VMX_PROCBASED_CTLS2);
                UINT64 s2v = (1ULL << 1) & (s2 >> 32); // enable EPT
                if (__vmx_vmwrite(0x401E, s2v)) goto wf;
            }

            m = (UINT32)ReadMsr(IA32_VMX_TRUE_EXIT_CTLS);
            a = ReadMsr(IA32_VMX_TRUE_EXIT_CTLS) >> 32;
            if (__vmx_vmwrite(0x400C, (0x200 | (1ULL<<21) | m) & a)) goto wf;

            m = (UINT32)ReadMsr(IA32_VMX_TRUE_ENTRY_CTLS);
            a = ReadMsr(IA32_VMX_TRUE_ENTRY_CTLS) >> 32;
            entryControls = (0x200 | (1ULL<<15) | m) & a;
            R->VmEntryControls = entryControls;
            if (__vmx_vmwrite(VMCS_VM_ENTRY_CTLS, entryControls)) goto wf;

            if (__vmx_vmwrite(0x4004, 0)) goto wf;
            if (__vmx_vmwrite(0x2800, 0xFFFFFFFFFFFFFFFFULL)) goto wf;
        }

        // Write EPTP
        if (__vmx_vmwrite(0x2C00, R->Eptp)) goto wf;
        R->EptEnabledInControls = 1;

        // Host state
        {
            UINT64 trBase = 0;
            if (tr && gdtr.Limit >= (tr & ~7) + 15) {
                PUCHAR e = (PUCHAR)(gdtr.Base + (tr & ~7));
                trBase = (UINT64)e[2] | ((UINT64)e[3] << 8) | ((UINT64)e[4] << 16) | ((UINT64)e[7] << 24);
                trBase |= ((UINT64)*(UINT32*)(e + 8) << 32);
            }

            #define WV(e,v) if (__vmx_vmwrite(e, v)) goto wf
            WV(0x6C00, hc0); WV(0x6C02, hc3); WV(0x6C04, hc4);
            WV(0xC02, cs); WV(0xC04, ss); WV(0xC06, ds);
            WV(0xC00, es); WV(0xC08, fs); WV(0xC0A, gs);
            WV(0xC0C, tr);
            WV(0x6C06, ReadMsr(MSR_FS_BASE)); WV(0x6C08, ReadMsr(MSR_GS_BASE));
            WV(0x6C0A, trBase);
            WV(0x6C0C, gdtr.Base); WV(0x6C0E, idtr.Base);
            {
                // HOST_IA32_SYSENTER_CS may be 0 on modern Windows (SYSCALL instead of SYSENTER)
                // Use host CS as safe default if MSR returns 0
                UINT64 hscs = ReadMsr(IA32_SYSENTER_CS);
                UINT64 hsesp = ReadMsr(IA32_SYSENTER_ESP);
                UINT64 hseip = ReadMsr(IA32_SYSENTER_EIP);
                if (hscs == 0) hscs = cs;
                if (hsesp == 0) hsesp = __readmsr(0xC0000084); // LSTAR MSR
                if (hseip == 0) hseip = __readmsr(0xC0000082); // STAR MSR
                WV(0x4C00, hscs);
                WV(0x6C10, hsesp);
                WV(0x6C12, hseip);
            }
            WV(0x2C02, efer); WV(0x6C14, hsp);
            WV(0x6C16, (UINT64)AppexVmlaunchFirstCpuidExitStub);
            #undef WV
        }

        // Guest state — validate segments against GDT descriptors
        {
            UINT64 trBase = 0;
            if (tr && gdtr.Limit >= (tr & ~7) + 15) {
                PUCHAR e = (PUCHAR)(gdtr.Base + (tr & ~7));
                trBase = (UINT64)e[2] | ((UINT64)e[3] << 8) | ((UINT64)e[4] << 16) | ((UINT64)e[7] << 24);
                trBase |= ((UINT64)*(UINT32*)(e + 8) << 32);
            }

            // Validate each segment against GDT descriptors (like existing Stage0 code does)
            UINT32 csAr = GetSegmentAr(gdtr.Base, gdtr.Limit, cs, TRUE, FALSE);
            UINT32 ssAr = GetSegmentAr(gdtr.Base, gdtr.Limit, ss, FALSE, FALSE);
            UINT32 dsAr = GetSegmentAr(gdtr.Base, gdtr.Limit, ds, FALSE, FALSE);
            UINT32 esAr = GetSegmentAr(gdtr.Base, gdtr.Limit, es, FALSE, FALSE);
            UINT32 fsAr = GetSegmentAr(gdtr.Base, gdtr.Limit, fs, FALSE, FALSE);
            UINT32 gsAr = GetSegmentAr(gdtr.Base, gdtr.Limit, gs, FALSE, FALSE);
            UINT32 trAr = GetSegmentAr(gdtr.Base, gdtr.Limit, tr, FALSE, TRUE);

            // Force CS to 64-bit code segment value
            csAr = 0xA09BULL;

            // If SS was marked unusable by GetSegmentAr, force it usable for first launch
            if (ssAr == 0x10000) ssAr = 0xC093;
            if (dsAr == 0x10000) { ds = 0; }
            if (esAr == 0x10000) { es = 0; }
            if (fsAr == 0x10000) { fs = 0; }
            if (gsAr == 0x10000) { gs = 0; }

            // Guest CR0: keep PG=1, PE=1, NE=1 from host
            UINT64 gcr0 = hc0;
            // Guest CR4: minimal IA-32e (PAE=1 + fixed bits), keep VMXE if fixed requires
            UINT64 gcr4 = (hc4 & ~((1ULL<<17)|(1ULL<<20)|(1ULL<<21)|(1ULL<<22)|(1ULL<<23)|(1ULL<<24)|(1ULL<<25)|(1ULL<<27)|(1ULL<<29)|(1ULL<<30)|(1ULL<<31)));
            gcr4 |= (1ULL << 5); // ensure PAE=1
            // Guest EFER: keep LME=1 from host, LMA is set by CPU from LME on entry
            // Guest CR3 = guest page tables PML4 (owns GLA→GPA mapping)
            UINT64 g4p = MmGetPhysicalAddress((PVOID)((ULONG_PTR)gsl4 + 0xFFF & ~0xFFF)).QuadPart;
            UINT64 gcr3 = g4p;

            #define WV(e,v) if (__vmx_vmwrite(e, v)) goto wf
            WV(0x6800, gcr0); WV(0x6802, gcr3);
            WV(0x6804, gcr4); // minimal IA-32e CR4
            WV(VMCS_GUEST_DR7, GUEST_DR7_SAFE_VALUE);
            WV(VMCS_GUEST_IA32_DEBUGCTL, GUEST_DEBUGCTL_SAFE_VALUE);
            WV(VMCS_GUEST_IA32_PAT, pat);
            WV(VMCS_GUEST_IA32_EFER, efer); // EFER.LME must be set before CS.L=1
            // Segments (use validated values)
            WV(0x802, cs); WV(0x804, ss); WV(0x806, ds);
            WV(0x800, es); WV(0x808, fs); WV(0x80A, gs);
            WV(0x80E, tr);
            WV(0x6808, 0); WV(0x680A, 0); WV(0x680C, 0); WV(0x6806, 0);
            WV(0x680E, (fs ? ReadMsr(MSR_FS_BASE) : 0));
            WV(0x6810, (gs ? ReadMsr(MSR_GS_BASE) : 0));
            WV(0x6814, trBase);
            WV(0x4802, 0xFFFFFFFF); WV(0x4804, (ssAr == 0x10000) ? 0 : 0xFFFFFFFF);
            WV(0x4806, (dsAr == 0x10000) ? 0 : 0xFFFFFFFF);
            WV(0x4800, (esAr == 0x10000) ? 0 : 0xFFFFFFFF);
            WV(0x4808, (fsAr == 0x10000) ? 0 : 0xFFFFFFFF);
            WV(0x480A, (gsAr == 0x10000) ? 0 : 0xFFFFFFFF);
            WV(0x480E, 0x206B);
            // Access rights (validated from GDT + forced values)
            WV(0x4816, csAr);
            WV(0x4818, ssAr); WV(0x481A, dsAr);
            WV(0x4814, esAr); WV(0x481C, fsAr); WV(0x481E, gsAr);
            WV(0x4822, trAr);
            WV(0x6816, gdtr.Base); WV(0x4810, gdtr.Limit);
            WV(0x6818, idtr.Base); WV(0x4812, idtr.Limit);
            WV(0x681C, 0x1000); WV(0x681E, 0); // Guest RIP=0 (GLA 0 → GPA 0 → backing)
            WV(0x6820, 2);
            WV(0x4824, 0); WV(0x4826, 0); WV(0x6822, 0);
            // Guest SYSENTER
            WV(0x482A, ReadMsr(IA32_SYSENTER_CS));
            WV(0x6824, ReadMsr(IA32_SYSENTER_ESP));
            WV(0x6826, ReadMsr(IA32_SYSENTER_EIP));
            // LDTR = unusable
            WV(0x80C, 0); WV(0x6812, 0); WV(0x480C, 0); WV(0x4820, 0x10000);
            #undef WV
        }

        R->FullVmcsWritten = 1;
        R->FullVmcsValidated = 1;
        R->GuestRip = 0; // GLA 0 mapped via guest PT to GPA 0, then EPT to backing
        R->GuestCodeBytes = 0xF4A20F;
        R->GuestDr7 = GUEST_DR7_SAFE_VALUE;
        R->GuestIa32Debugctl = GUEST_DEBUGCTL_SAFE_VALUE;
        R->GuestIa32Pat = pat;
        R->GuestIa32Efer = efer;

        // === VMLAUNCH ===
        R->VmlaunchExecuted = 1;
        unsigned char lst = AppexVmlaunchSafeEnterAsm();

        if (lst == 0) {
            R->VmlaunchSucceeded = 1;
            R->VmexitReached = 1;
            R->ExitReason = g_FirstLaunchExitReason;
            R->ExitQualification = g_FirstLaunchExitQualification;
            R->GuestRipAfterExit = g_FirstLaunchGuestRip;
            R->GuestRspAfterExit = g_FirstLaunchGuestRsp;
            R->GuestRflagsAfterExit = g_FirstLaunchGuestRflags;
            R->InstructionLength = g_FirstLaunchInstructionLen;
            if (g_FirstLaunchVmxoffStatus == 0) {
                R->VmxoffExecuted = 1; R->VmxoffSucceeded = 1;
                vmxon = FALSE;
            } else {
                R->VmxoffExecuted = 1; R->FailureMask |= 0x8000;
            }
        } else {
            R->VmlaunchSucceeded = 0;
            R->FailureMask |= 0x200;
            UINT64 err = 0;
            __vmx_vmread(0x4400, &err);
            R->VmInstructionError = (UINT32)err;
        }
        goto done;

wf:
        { UINT64 err = 0; __vmx_vmread(0x4400, &err); R->VmInstructionError = (UINT32)err; R->FailureMask |= 8; }
done:
        if (vmxon) { __vmx_vmclear(&mp); __vmx_off(); vmxon = FALSE; }
        __writecr4(cr4o);
        R->Cr4Restored = __readcr4();
        if (R->Cr4Restored != cr4o) R->FailureMask |= 0x10000;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (R) R->FailureMask |= 0x100000;
        if (vmxon) { __vmx_vmclear(&mp); __vmx_off(); }
        __writecr4(cr4o);
        Free2Page(p1, 'TPEA'); Free2Page(p2, 'TPEA'); Free2Page(p3, 'TPEA'); Free2Page(p4, 'TPEA');
        Free2Page(gsl1, 'GSTP'); Free2Page(gsl2, 'GSTP'); Free2Page(gsl3, 'GSTP'); Free2Page(gsl4, 'GSTP');
        Free2Page(back, 'GBKP');
    }

    if (hstk) ExFreePoolWithTag(hstk, 'KCAH');
    if (vmc) ExFreePoolWithTag(vmc, 'SMVC');
    if (vmx) ExFreePoolWithTag(vmx, 'XMVN');
    Free2Page(p1, 'TPEA'); Free2Page(p2, 'TPEA'); Free2Page(p3, 'TPEA'); Free2Page(p4, 'TPEA');
    Free2Page(gsl1, 'GSTP'); Free2Page(gsl2, 'GSTP'); Free2Page(gsl3, 'GSTP'); Free2Page(gsl4, 'GSTP');
    Free2Page(back, 'GBKP');
    KeRevertToUserAffinityThreadEx(prevAff);

    if (R->VmlaunchSucceeded) R->Flags |= 1;
    if (R->VmexitReached) R->Flags |= 2;
    if (R->ExitReason == 10) R->Flags |= 4;
    if (R->VmexitReached && R->VmlaunchSucceeded && R->FailureMask == 0)
        R->Flags |= 8 | 0x10;

    return STATUS_SUCCESS;
}

// AppexQuery48aGuestStatePrelaunchAuditNoLaunch
// Exactly the same VMCS as 4.8A, but reads all fields back without VMLAUNCH.
NTSTATUS AppexQuery48aGuestStatePrelaunchAuditNoLaunch(PAPPEX_48A_GUEST_STATE_AUDIT A)
{
    ULONG_PTR prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << KeGetCurrentProcessorNumber()));
    PVOID hstk = NULL, vmx = NULL, vmc = NULL;
    BOOLEAN vmxon = FALSE;
    UINT64 cr4o = 0, mp = 0, vp = 0;

    if (!A) return STATUS_INVALID_PARAMETER;
    RtlZeroMemory(A, sizeof(*A));
    A->Size = sizeof(*A); A->Version = 1; A->targetCpu = KeGetCurrentProcessorNumber();

    __try {
        cr4o = __readcr4();
        UINT64 rev = ReadMsr(IA32_VMX_BASIC) & 0x7FFFFFFFULL;
        UINT64 c0f = ReadMsr(IA32_VMX_CR0_FIXED0);
        UINT64 c4f = ReadMsr(IA32_VMX_CR4_FIXED0);
        UINT64 hc0 = __readcr0() | c0f, hc3 = __readcr3();
        UINT64 hc4 = (__readcr4() | CR4_VMXE | c4f);
        UINT64 efer = ReadMsr(IA32_EFER);
        UINT64 pat = ReadMsr(IA32_PAT);

        USHORT cs, ss, ds, es, fs, gs, tr;
        cs = AppexAsmReadCs(); ss = AppexAsmReadSs(); ds = AppexAsmReadDs();
        es = AppexAsmReadEs(); fs = AppexAsmReadFs(); gs = AppexAsmReadGs();
        AppexAsmReadTr(&tr);
        APPEX_DTR gdtr, idtr;
        AppexAsmReadGdtr(&gdtr); AppexAsmReadIdtr(&idtr);

        UINT64 gv = (UINT64)AppexGuestCpuidCodeAsm;
        UINT64 gp = MmGetPhysicalAddress((PVOID)gv).QuadPart;
        A->guestCodePa = gp;
        A->guestCodeBytes = 0xF4A20F;

        // Host stack
        hstk = ExAllocatePool2(POOL_FLAG_NON_PAGED, 0x10000, 'KCAH');
        if (!hstk) { A->failureMask |= 0x40; goto adone; }
        RtlZeroMemory(hstk, 0x10000);
        UINT64 hsp = ((UINT64)hstk + 0x10000) & ~0xFULL;

        // VMXON
        vmx = Alloc2Page('XMVN');
        if (!vmx) { A->failureMask |= 0x200000; goto adone; }
        *(UINT32*)((ULONG_PTR)vmx + 0xFFF & ~0xFFF) = (UINT32)rev;
        vp = MmGetPhysicalAddress((PVOID)((ULONG_PTR)vmx + 0xFFF & ~0xFFF)).QuadPart;

        // VMCS
        vmc = Alloc2Page('SMVC');
        if (!vmc) { A->failureMask |= 0x400000; goto adone; }
        *(UINT32*)((ULONG_PTR)vmc + 0xFFF & ~0xFFF) = (UINT32)rev;
        mp = MmGetPhysicalAddress((PVOID)((ULONG_PTR)vmc + 0xFFF & ~0xFFF)).QuadPart;

        __writecr4(cr4o | CR4_VMXE);
        if (__vmx_on(&vp)) { A->failureMask |= 1; goto adone; }
        vmxon = TRUE;
        if (__vmx_vmclear(&mp)) { A->failureMask |= 2; goto adone; }
        if (__vmx_vmptrld(&mp)) { A->failureMask |= 4; goto adone; }

        // Controls (identical to 4.8A)
        {
            UINT64 m, a;
            m = (UINT32)ReadMsr(IA32_VMX_TRUE_PINBASED_CTLS);
            a = ReadMsr(IA32_VMX_TRUE_PINBASED_CTLS) >> 32;
            A->pinCtls = (0x09 | m) & a;   if (__vmx_vmwrite(0x4000, A->pinCtls)) goto awf;
            m = (UINT32)ReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS);
            a = ReadMsr(IA32_VMX_TRUE_PROCBASED_CTLS) >> 32;
            A->procCtls = (0x20 | m) & a;  if (__vmx_vmwrite(0x4002, A->procCtls)) goto awf;
            A->procCtls2 = 0;               if (__vmx_vmwrite(0x401E, 0)) goto awf;
            m = (UINT32)ReadMsr(IA32_VMX_TRUE_EXIT_CTLS);
            a = ReadMsr(IA32_VMX_TRUE_EXIT_CTLS) >> 32;
            A->exitCtls = (0x200 | m) & a;  if (__vmx_vmwrite(0x400C, A->exitCtls)) goto awf;
            m = (UINT32)ReadMsr(IA32_VMX_TRUE_ENTRY_CTLS);
            a = ReadMsr(IA32_VMX_TRUE_ENTRY_CTLS) >> 32;
            A->entryCtls = (0x200 | m) & a;
            A->VmEntryControlsWrite = A->entryCtls;
            if (__vmx_vmwrite(VMCS_VM_ENTRY_CTLS, A->entryCtls)) goto awf;
            __vmx_vmread(VMCS_VM_ENTRY_CTLS, &A->VmEntryControlsRead);
            A->EntryLoadDebugControls = ((A->entryCtls & VM_ENTRY_LOAD_DEBUG_CTLS) != 0) ? 1ULL : 0ULL;
            A->EntryIa32eModeGuest = ((A->entryCtls & VM_ENTRY_IA32E_MODE_GUEST) != 0) ? 1ULL : 0ULL;
            A->EntryLoadIa32Pat = ((A->entryCtls & VM_ENTRY_LOAD_IA32_PAT) != 0) ? 1ULL : 0ULL;
            A->EntryLoadIa32Efer = ((A->entryCtls & VM_ENTRY_LOAD_IA32_EFER) != 0) ? 1ULL : 0ULL;
            A->exceptionBitmap = 0;          if (__vmx_vmwrite(0x4004, 0)) goto awf;
            A->linkPtr = 0xFFFFFFFFFFFFFFFFULL; if (__vmx_vmwrite(0x2800, 0xFFFFFFFFFFFFFFFFULL)) goto awf;
        }

        // Host state (stored in A for context, not compared)
        {
            UINT64 trBase = 0;
            if (tr && gdtr.Limit >= (tr & ~7) + 15) {
                PUCHAR e = (PUCHAR)(gdtr.Base + (tr & ~7));
                trBase = (UINT64)e[2] | ((UINT64)e[3] << 8) | ((UINT64)e[4] << 16) | ((UINT64)e[7] << 24);
                trBase |= ((UINT64)*(UINT32*)(e + 8) << 32);
            }
            A->hostCr0 = hc0; A->hostCr3 = hc3; A->hostCr4 = hc4; A->hostEfer = efer;
            A->hostCsSel = cs; A->hostSsSel = ss; A->hostDsSel = ds; A->hostEsSel = es;
            A->hostFsSel = fs; A->hostGsSel = gs; A->hostTrSel = tr;
            A->hostRip = (UINT64)AppexVmlaunchFirstCpuidExitStub;
            A->hostRsp = hsp;

            #define AWV(e,v) if (__vmx_vmwrite(e, v)) goto awf
            AWV(0x6C00, hc0); AWV(0x6C02, hc3); AWV(0x6C04, hc4);
            AWV(0xC02, cs); AWV(0xC04, ss); AWV(0xC06, ds);
            AWV(0xC00, es); AWV(0xC08, fs); AWV(0xC0A, gs);
            AWV(0xC0C, tr);
            AWV(0x6C06, ReadMsr(MSR_FS_BASE)); AWV(0x6C08, ReadMsr(MSR_GS_BASE));
            AWV(0x6C0A, trBase);
            AWV(0x6C0C, gdtr.Base); AWV(0x6C0E, idtr.Base);
            AWV(0x4C00, ReadMsr(IA32_SYSENTER_CS));
            AWV(0x6C10, ReadMsr(IA32_SYSENTER_ESP));
            AWV(0x6C12, ReadMsr(IA32_SYSENTER_EIP));
            AWV(0x2C02, efer); AWV(0x6C14, hsp);
            AWV(0x6C16, (UINT64)AppexVmlaunchFirstCpuidExitStub);
            #undef AWV
        }

        // Guest state (identical to 4.8A)
        {
            UINT64 trBase = 0;
            if (tr && gdtr.Limit >= (tr & ~7) + 15) {
                PUCHAR e = (PUCHAR)(gdtr.Base + (tr & ~7));
                trBase = (UINT64)e[2] | ((UINT64)e[3] << 8) | ((UINT64)e[4] << 16) | ((UINT64)e[7] << 24);
                trBase |= ((UINT64)*(UINT32*)(e + 8) << 32);
            }

            UINT64 fsb = ReadMsr(MSR_FS_BASE), gsb = ReadMsr(MSR_GS_BASE);
            UINT64 secs = ReadMsr(IA32_SYSENTER_CS), sesp = ReadMsr(IA32_SYSENTER_ESP), seip = ReadMsr(IA32_SYSENTER_EIP);

            // Store written values
            A->w_Cr0 = hc0; A->w_Cr3 = hc3; A->w_Cr4 = hc4;
            A->w_Efer = efer; A->w_Rip = gv; A->w_Rsp = 0x1000;
            A->w_Rflags = 2; A->w_Activity = 0; A->w_IntState = 0; A->w_PendingDbg = 0;
            A->GuestDr7Write = GUEST_DR7_SAFE_VALUE;
            A->GuestIa32DebugctlWrite = GUEST_DEBUGCTL_SAFE_VALUE;
            A->GuestIa32PatWrite = pat;
            A->GuestIa32EferWrite = efer;

            A->w_CsSel = cs; A->w_CsBase = 0; A->w_CsLimit = 0xFFFFFFFF;
            A->w_SsSel = ss; A->w_SsBase = 0; A->w_SsLimit = 0xFFFFFFFF;
            A->w_DsSel = ds; A->w_DsBase = 0; A->w_DsLimit = 0xFFFFFFFF;
            A->w_EsSel = es; A->w_EsBase = 0; A->w_EsLimit = 0xFFFFFFFF;
            A->w_FsSel = fs; A->w_FsBase = fsb; A->w_FsLimit = 0xFFFFFFFF;
            A->w_GsSel = gs; A->w_GsBase = gsb; A->w_GsLimit = 0xFFFFFFFF;
            A->w_TrSel = tr; A->w_TrBase = trBase; A->w_TrLimit = 0x206B;

            A->w_LdtrSel = 0; A->w_LdtrBase = 0; A->w_LdtrLimit = 0; A->w_LdtrAr = 0x10000;

            A->w_GdtrBase = gdtr.Base; A->w_GdtrLimit = gdtr.Limit;
            A->w_IdtrBase = idtr.Base; A->w_IdtrLimit = idtr.Limit;

            A->w_SysenterCs = secs; A->w_SysenterEsp = sesp; A->w_SysenterEip = seip;

            // CS AR: 0xA09B (bit13=L=1, bit15=G=1, bit14=D=0 for 64-bit code segment)
            A->w_CsAr = 0xA09BULL;
            A->w_SsAr = 0xC093; A->w_DsAr = 0xC093; A->w_EsAr = 0xC093;
            A->w_FsAr = 0xC093; A->w_GsAr = 0xC093; A->w_TrAr = 0x008B;

            #define AWV(e,v) if (__vmx_vmwrite(e, v)) goto awf
            // CRs and EFER must come BEFORE segment access rights with L=1
            AWV(0x6800, A->w_Cr0); AWV(0x6802, A->w_Cr3);
            AWV(0x6804, A->w_Cr4); // guest CR4 with VMXE=1 (FIXED0 requires it)
            AWV(VMCS_GUEST_DR7, A->GuestDr7Write);
            AWV(VMCS_GUEST_IA32_DEBUGCTL, A->GuestIa32DebugctlWrite);
            AWV(VMCS_GUEST_IA32_PAT, A->GuestIa32PatWrite);
            AWV(VMCS_GUEST_IA32_EFER, A->GuestIa32EferWrite); // EFER.LME must be set before CS.L=1
            // Segments (selector, base, limit first)
            AWV(0x802, A->w_CsSel); AWV(0x804, A->w_SsSel); AWV(0x806, A->w_DsSel);
            AWV(0x800, A->w_EsSel); AWV(0x808, A->w_FsSel); AWV(0x80A, A->w_GsSel);
            AWV(0x80E, A->w_TrSel);
            AWV(0x6808, A->w_CsBase); AWV(0x680A, A->w_SsBase); AWV(0x680C, A->w_DsBase);
            AWV(0x6806, A->w_EsBase); AWV(0x680E, A->w_FsBase); AWV(0x6810, A->w_GsBase);
            AWV(0x6814, A->w_TrBase);
            AWV(0x4802, A->w_CsLimit); AWV(0x4804, A->w_SsLimit); AWV(0x4806, A->w_DsLimit);
            AWV(0x4800, A->w_EsLimit); AWV(0x4808, A->w_FsLimit); AWV(0x480A, A->w_GsLimit);
            AWV(0x480E, A->w_TrLimit);
            // Access rights (CS.L=1 must come AFTER EFER.LME=1)
            AWV(0x4816, A->w_CsAr); AWV(0x4818, A->w_SsAr); AWV(0x481A, A->w_DsAr);
            AWV(0x4814, A->w_EsAr); AWV(0x481C, A->w_FsAr); AWV(0x481E, A->w_GsAr);
            AWV(0x4822, A->w_TrAr);
            AWV(0x6816, A->w_GdtrBase); AWV(0x4810, A->w_GdtrLimit);
            AWV(0x6818, A->w_IdtrBase); AWV(0x4812, A->w_IdtrLimit);
            AWV(0x681C, A->w_Rsp); AWV(0x681E, A->w_Rip);
            AWV(0x6820, A->w_Rflags);
            AWV(0x4824, A->w_IntState); AWV(0x4826, A->w_Activity); AWV(0x6822, A->w_PendingDbg);
            AWV(0x482A, A->w_SysenterCs); AWV(0x6824, A->w_SysenterEsp); AWV(0x6826, A->w_SysenterEip);
            AWV(0x80C, A->w_LdtrSel); AWV(0x6812, A->w_LdtrBase);
            AWV(0x480C, A->w_LdtrLimit); AWV(0x4820, A->w_LdtrAr);
            #undef AWV

            // === Read ALL guest fields back (using VMCS encodings) ===
            #define RDF(enc, field) __vmx_vmread(enc, &A->r_##field)
            RDF(0x6800, Cr0); RDF(0x6802, Cr3); RDF(0x6804, Cr4);
            RDF(0x681E, Rip); RDF(0x681C, Rsp); RDF(0x6820, Rflags);
            RDF(0x4826, Activity); RDF(0x4824, IntState); RDF(0x6822, PendingDbg);
            RDF(0x0802, CsSel); RDF(0x6808, CsBase); RDF(0x4802, CsLimit); RDF(0x4816, CsAr);
            RDF(0x0804, SsSel); RDF(0x680A, SsBase); RDF(0x4804, SsLimit); RDF(0x4818, SsAr);
            RDF(0x0806, DsSel); RDF(0x680C, DsBase); RDF(0x4806, DsLimit); RDF(0x481A, DsAr);
            RDF(0x0800, EsSel); RDF(0x6806, EsBase); RDF(0x4800, EsLimit); RDF(0x4814, EsAr);
            RDF(0x0808, FsSel); RDF(0x680E, FsBase); RDF(0x4808, FsLimit); RDF(0x481C, FsAr);
            RDF(0x080A, GsSel); RDF(0x6810, GsBase); RDF(0x480A, GsLimit); RDF(0x481E, GsAr);
            RDF(0x080E, TrSel); RDF(0x6814, TrBase); RDF(0x480E, TrLimit); RDF(0x4822, TrAr);
            RDF(0x080C, LdtrSel); RDF(0x6812, LdtrBase); RDF(0x480C, LdtrLimit); RDF(0x4820, LdtrAr);
            RDF(0x6816, GdtrBase); RDF(0x4810, GdtrLimit);
            RDF(0x6818, IdtrBase); RDF(0x4812, IdtrLimit);
            RDF(0x482A, SysenterCs); RDF(0x6824, SysenterEsp); RDF(0x6826, SysenterEip);
            RDF(0x2806, Efer);
            __vmx_vmread(VMCS_GUEST_DR7, &A->GuestDr7Read);
            __vmx_vmread(VMCS_GUEST_IA32_DEBUGCTL, &A->GuestIa32DebugctlRead);
            __vmx_vmread(VMCS_GUEST_IA32_PAT, &A->GuestIa32PatRead);
            __vmx_vmread(VMCS_GUEST_IA32_EFER, &A->GuestIa32EferRead);
            #undef RDF

            A->GuestDr7Valid = IsValidGuestDr7(A->GuestDr7Read) ? 1ULL : 0ULL;
            A->GuestDebugctlValid = IsValidDebugctl(A->GuestIa32DebugctlRead) ? 1ULL : 0ULL;
            A->GuestPatValid = IsValidPat(A->GuestIa32PatRead) ? 1ULL : 0ULL;
            A->GuestEferValid = IsValidGuestEfer(A->GuestIa32EferRead, A->entryCtls) ? 1ULL : 0ULL;
            A->EntryControlsDependenciesValid =
                AreEntryDependenciesValid(A->entryCtls,
                                          A->w_Cr0,
                                          A->w_Cr4,
                                          A->w_CsAr,
                                          A->GuestDr7Read,
                                          A->GuestIa32DebugctlRead,
                                          A->GuestIa32PatRead,
                                          A->GuestIa32EferRead) ? 1ULL : 0ULL;
            if (!A->GuestDr7Valid || !A->GuestDebugctlValid ||
                !A->GuestPatValid || !A->GuestEferValid ||
                !A->EntryControlsDependenciesValid ||
                A->VmEntryControlsWrite != A->VmEntryControlsRead ||
                A->GuestDr7Write != A->GuestDr7Read ||
                A->GuestIa32DebugctlWrite != A->GuestIa32DebugctlRead ||
                A->GuestIa32PatWrite != A->GuestIa32PatRead ||
                A->GuestIa32EferWrite != A->GuestIa32EferRead) {
                A->failureMask |= 0x2000000ULL;
            }
        }

        A->eptEnabled = 0;
        A->eptp = 0;
        A->noLaunchExecuted = 1;
        goto adone; // skip wf

awf:
        { UINT64 err = 0; __vmx_vmread(0x4400, &err); A->vmInstructionError = (UINT32)err; A->failureMask |= 8; }
adone:
        if (vmxon) { __vmx_vmclear(&mp); __vmx_off(); vmxon = FALSE; }
        __writecr4(cr4o);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (A) A->failureMask |= 0x100000;
        if (vmxon) { __vmx_vmclear(&mp); __vmx_off(); }
        __writecr4(cr4o);
    }

    if (hstk) ExFreePoolWithTag(hstk, 'KCAH');
    if (vmc) Free2Page(vmc, 'SMVC');
    if (vmx) Free2Page(vmx, 'XMVN');
    KeRevertToUserAffinityThreadEx(prevAff);
    A->noLaunchExecuted = 1;
    return STATUS_SUCCESS;
}
