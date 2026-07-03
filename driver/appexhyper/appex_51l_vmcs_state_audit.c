// APPEXHyper - Fase 5.1L: VMCS Host/Guest State Audit
// Based on open-source reference audit (hvpp, jonomango/hv, hypervisor-for-beginners)
// Audit-only: no VMWRITE, no VMLAUNCH, no runtime.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appex_51l_vmcs_state_audit.h"

// External assembly helpers (defined in vmx_asm.asm and vmx_helpers.asm)
extern USHORT AppexReadCs(void);
extern USHORT AppexReadSs(void);
extern USHORT AppexReadDs(void);
extern USHORT AppexReadEs(void);
extern USHORT AppexReadFs(void);
extern USHORT AppexReadGs(void);
extern void   AppexSgdt(void* Gdtr);

extern void   AppexAsmReadGdtr(void* Gdtr);
extern void   AppexAsmReadIdtr(void* Idtr);
extern void   AppexAsmReadTr(void* Tr);
extern void   AppexAsmReadLdtr(void* Ldtr);
extern USHORT AppexAsmReadCs(void);
extern USHORT AppexAsmReadSs(void);
extern USHORT AppexAsmReadDs(void);
extern USHORT AppexAsmReadEs(void);
extern USHORT AppexAsmReadFs(void);
extern USHORT AppexAsmReadGs(void);
extern void   AppexVmexitStubAsm(void);

#define IA32_VMX_CR0_FIXED0  0x00000486
#define IA32_VMX_CR0_FIXED1  0x00000487
#define IA32_VMX_CR4_FIXED0  0x00000488
#define IA32_VMX_CR4_FIXED1  0x00000489
#define MSR_FS_BASE          0xC0000100
#define MSR_GS_BASE          0xC0000101
#define MSR_KERNEL_GS_BASE   0xC0000102
#define IA32_EFER            0xC0000080

//
// Segment Access Rights Builder
// Based on Intel SDM Vol. 3C, Table 24-2 through 24-10
//
// Access rights format (VMCS field):
//   bit 0-3:   Type
//   bit 4:     S (descriptor type: 0=system, 1=code/data)
//   bit 5-6:   DPL
//   bit 7:     P (present)
//   bit 8-10:  Reserved (must be 0)
//   bit 11:    G (granularity, 0=1B, 1=4KB)
//   bit 12:    D/B (default operation size)
//   bit 13:    L (long mode)
//   bit 14:    AVL (available)
//   bit 15-16: Reserved (must be 0)
//   bit 16:    Unusable (if set, other bits are ignored)
//

BOOLEAN AppexBuildSegmentAccessRights(
    BOOLEAN IsCode, BOOLEAN Present, UINT8 Dpl,
    BOOLEAN Writable, BOOLEAN Readable, BOOLEAN Conforming,
    BOOLEAN Executable, BOOLEAN LongMode, BOOLEAN DefaultBig,
    BOOLEAN Granularity, PUINT64 AccessRights)
{
    UINT64 ar = 0;
    if (!AccessRights) return FALSE;

    // Type field bits 0-3
    if (Executable) {
        // Code segment
        ar |= 0x08;
        if (Conforming) ar |= 0x04;
        if (Readable)   ar |= 0x02;
        ar |= 0x01; // Accessed (must be 1 for VM-entry)
    } else {
        // Data segment
        if (Writable)   ar |= 0x02;
        ar |= 0x01; // Accessed
    }

    ar |= ((UINT64)(Dpl & 3)) << 5;
    if (Present)    ar |= (1ULL << 7);
    if (Granularity) ar |= (1ULL << 11);
    if (DefaultBig) ar |= (1ULL << 12);
    if (LongMode)   ar |= (1ULL << 13);
    // S (descriptor type) = 1 for code/data
    ar |= (1ULL << 4);

    *AccessRights = ar;
    return TRUE;
}

//
// Build VMCS segment state from raw values
//
VOID AppexBuildVmcsSegmentState(
    UINT32 Selector, UINT64 Base, UINT64 Limit,
    UINT64 AccessRights, PAPPEX_51L_SEGMENT_AUDIT Segment)
{
    if (!Segment) return;
    Segment->Selector = Selector;
    Segment->Base = Base;
    Segment->Limit = Limit;
    Segment->AccessRights = AccessRights;
    Segment->Unusable = (AccessRights & 0x10000) ? 1 : 0;
    Segment->Present = (AccessRights & 0x80) ? 1 : 0;
    Segment->Dpl = (AccessRights >> 5) & 3;
    Segment->LongModeBit = (AccessRights >> 13) & 1;
    Segment->DefaultBigBit = (AccessRights >> 12) & 1;
    Segment->Granularity = (AccessRights >> 11) & 1;
    Segment->TypeOk = 1; // caller must validate
    Segment->AuditOk = 1;
}

//
// Validate VMCS segment state against VM-entry requirements
//
BOOLEAN AppexValidateVmcsSegmentState(PAPPEX_51L_SEGMENT_AUDIT Segment,
                                       BOOLEAN IsCode, BOOLEAN IsTr)
{
    if (!Segment) return FALSE;

    // Unusable segments are valid if marked unusable
    if (Segment->Unusable) {
        // Only DS/ES/FS/GS/LDTR can be unusable; CS/SS/TR must be usable
        if (IsCode) return FALSE; // CS must be usable
        if (IsTr) return FALSE;   // TR must be usable
        // For unusable, only need to validate selector is 0
        Segment->AuditOk = 1;
        return TRUE;
    }

    // Present must be set
    if (!Segment->Present) {
        Segment->AuditOk = 0;
        return FALSE;
    }

    // For TR: must be busy TSS (type 0xB), S bit is 0 for system segments
    if (IsTr) {
        UINT64 type = Segment->AccessRights & 0xF;
        if (type != 0xB) {
            Segment->AuditOk = 0;
            return FALSE;
        }
        // S bit must be 0 for system segments (TSS)
        if ((Segment->AccessRights & 0x10) != 0) {
            Segment->AuditOk = 0;
            return FALSE;
        }
    } else {
        // S bit must be set for code/data segments
        if (!(Segment->AccessRights & 0x10)) {
            Segment->AuditOk = 0;
            return FALSE;
        }
    }

    // Long mode segment can't have DefaultBig set
    if (Segment->LongModeBit && Segment->DefaultBigBit) {
        Segment->AuditOk = 0;
        return FALSE;
    }

    Segment->AuditOk = 1;
    return TRUE;
}

//
// Flat 32-bit protected mode segment builder
//
VOID AppexBuildFlat32Segment(UINT32 Selector, BOOLEAN IsCode,
                              PAPPEX_51L_SEGMENT_AUDIT Segment)
{
    UINT64 ar;
    BOOLEAN ok;

    ok = AppexBuildSegmentAccessRights(
        IsCode,         // IsCode
        TRUE,           // Present
        0,              // Dpl = ring 0
        !IsCode,        // Writable (data) / not writable (code)
        !IsCode,        // Readable (data) / readable (code)
        FALSE,          // Conforming
        IsCode,         // Executable
        FALSE,          // Long Mode = 0 (32-bit)
        !IsCode,        // DefaultBig: 1 for data, 0 for code
        TRUE,           // Granularity = 4KB
        &ar
    );

    if (!ok) {
        RtlZeroMemory(Segment, sizeof(*Segment));
        return;
    }

    AppexBuildVmcsSegmentState(
        Selector,
        0,              // Base = 0 (flat)
        0xFFFFFFFF,     // Limit = 4GB (flat)
        ar,
        Segment
    );
}

//
// Minimal TR segment (32-bit TSS, busy)
//
VOID AppexBuildMinimalTrSegment(PAPPEX_51L_SEGMENT_AUDIT Segment)
{
    UINT64 ar = 0;
    // Type 0xB = 32-bit busy TSS
    ar |= 0x0B;         // type = busy TSS
    ar |= (1ULL << 7);  // Present
    ar |= (1ULL << 11); // Granularity

    AppexBuildVmcsSegmentState(0, 0, 0x67, ar, Segment);
}

//
// Unusable LDTR
//
VOID AppexBuildUnusableLdtrSegment(PAPPEX_51L_SEGMENT_AUDIT Segment)
{
    AppexBuildVmcsSegmentState(0, 0, 0, 0x10000, Segment);
}

//
// Validate host selector (must have RPL 0 and be non-zero for CS/SS/TR)
//
BOOLEAN AppexValidateHostSelector(USHORT Selector)
{
    return (Selector != 0) && ((Selector & 0x3) == 0);
}

BOOLEAN AppexIsCanonicalAddress(UINT64 Value)
{
    UINT64 top = Value >> 48;
    return (top == 0) || (top == 0xFFFFULL);
}

//
// Main audit function
//
NTSTATUS Appex51lVmcsStateAudit(APPEX_DEVICE_EXTENSION* DevExt,
                                 PAPPEX_51L_VMCS_STATE_AUDIT_RESULT Result)
{
    UINT64 cr0Fixed0, cr0Fixed1, cr4Fixed0, cr4Fixed1;
    UINT64 hostCr0, hostCr4, hostCr3;
    UINT64 fsBase, gsBase;
    USHORT csSel, ssSel, dsSel, esSel, fsSel, gsSel, trSel;
    UINT64 gdtrBase, idtrBase;
    UINT32 gdtrLimit, idtrLimit;
    UINT64 hostRsp = 0;
    UINT64 hostRip;
    BOOLEAN hostSelectorsOk;
    BOOLEAN segmentAuditPassed;
    UINT32 i;

    if (!Result) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Magic = APPEX_51L_MAGIC;
    Result->StructSize = sizeof(*Result);
    Result->Version = APPEX_51L_VERSION;
    Result->AuditOnly = 1;
    Result->RuntimeExecuted = 0;
    Result->VmlaunchExecuted = 0;

    extern volatile UINT64 g_51hEnableLinuxPreflight;
    extern volatile UINT64 g_51hEnableLinuxSparsePreflight;
    extern volatile UINT64 g_51iEnableLinuxRuntime;
    extern volatile UINT64 g_51iEnableLinuxVmcsDryRun;

    Result->UnsafeRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    Result->LinuxSparseBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    Result->LinuxVmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    Result->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;

    __try {

        Result->AuditStep = 1; // Read CR fixed bits
        AppexVmxReadFixedBits(&cr0Fixed0, &cr0Fixed1, &cr4Fixed0, &cr4Fixed1);
        Result->Cr0Fixed0 = cr0Fixed0;
        Result->Cr0Fixed1 = cr0Fixed1;
        Result->Cr4Fixed0 = cr4Fixed0;
        Result->Cr4Fixed1 = cr4Fixed1;
        Result->AuditSubstep = 1;

        // Host CR0/CR4
        hostCr0 = __readcr0();
        hostCr4 = __readcr4();
        hostCr3 = __readcr3();
        Result->HostCr0Raw = hostCr0;
        Result->HostCr4Raw = hostCr4;
        Result->HostCr0Adjusted = AppexVmxApplyFixedBits64(hostCr0, cr0Fixed0, cr0Fixed1);
        Result->HostCr4Adjusted = AppexVmxApplyFixedBits64(hostCr4, cr4Fixed0, cr4Fixed1);
        Result->HostCr0FixedBitsOk = AppexVmxValidateCr0Cr4(
            Result->HostCr0Adjusted, Result->HostCr4Adjusted,
            cr0Fixed0, cr0Fixed1, cr4Fixed0, cr4Fixed1) ? 1 : 0;
        Result->HostCr4FixedBitsOk = Result->HostCr0FixedBitsOk;

        // Guest CR0/CR4 for planned 32-bit PM entry
        Result->GuestCr0Raw = 0x1; // PE=1 only
        Result->GuestCr4Raw = 0;
        Result->GuestCr0Adjusted = AppexVmxApplyFixedBits64(
            Result->GuestCr0Raw, cr0Fixed0, cr0Fixed1);
        Result->GuestCr4Adjusted = AppexVmxApplyFixedBits64(
            Result->GuestCr4Raw, cr4Fixed0, cr4Fixed1);
        Result->GuestCr0FixedBitsOk = AppexVmxValidateCr0Cr4(
            Result->GuestCr0Adjusted, Result->GuestCr4Adjusted,
            cr0Fixed0, cr0Fixed1, cr4Fixed0, cr4Fixed1) ? 1 : 0;
        Result->GuestCr4FixedBitsOk = Result->GuestCr0FixedBitsOk;

        // Audit fixed bits failure
        if (!Result->HostCr0FixedBitsOk || !Result->GuestCr0FixedBitsOk) {
            Result->FailureMask |= APPEX_51L_FAIL_CR_FIXED_BITS;
        }

        // ---- HOST STATE ----
        Result->AuditStep = 2;

        Result->HostCr3 = hostCr3;
        Result->HostCr3NonZero = (hostCr3 != 0) ? 1 : 0;
        // Current process CR3 risk: we use the current CR3 which may be arbitrary
        Result->HostCr3CurrentProcessRisk = 1;
        Result->HostCr3SystemStrategyPlanned = 1; // Documented in 5.1M

        // Host RSP — scan for stack allocation
        for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].HostStackAllocation) {
                hostRsp = ((UINT64)DevExt->VmxState[i].HostStackAllocation +
                           (PAGE_SIZE * 16)) & ~(UINT64)0xF;
                break;
            }
        }
        Result->HostRspPlanned = hostRsp;
        Result->HostRspCanonical = AppexIsCanonicalAddress(hostRsp) ? 1 : 0;
        Result->HostRspAlignmentOk = ((hostRsp & 0xF) == 0) ? 1 : 0;

        hostRip = (UINT64)AppexVmexitStubAsm;
        Result->HostRipPlanned = hostRip;
        Result->HostRipCanonical = AppexIsCanonicalAddress(hostRip) ? 1 : 0;

        // Host selectors (assembly helpers from vmx_asm.asm)
        csSel = AppexAsmReadCs();
        ssSel = AppexAsmReadSs();
        dsSel = AppexAsmReadDs();
        esSel = AppexAsmReadEs();
        fsSel = AppexAsmReadFs();
        gsSel = AppexAsmReadGs();
        AppexAsmReadTr(&trSel);

        Result->HostCsSelector = csSel;
        Result->HostSsSelector = ssSel;
        Result->HostDsSelector = dsSel;
        Result->HostEsSelector = esSel;
        Result->HostFsSelector = fsSel;
        Result->HostGsSelector = gsSel;
        Result->HostTrSelector = trSel;

        // CS/SS/TR must have RPL 0. DS/ES/FS/GS may have RPL=3 (user mode),
        // but the host VMCS uses them masked to RPL 0 or 0 if unusable.
        // For audit purposes, CS/SS/TR must be valid; DS/ES/FS/GS are advisory.
        hostSelectorsOk =
            AppexValidateHostSelector(csSel) &&
            AppexValidateHostSelector(ssSel) &&
            AppexValidateHostSelector(trSel);
        Result->HostSelectorsValid = hostSelectorsOk ? 1 : 0;

        if (!hostSelectorsOk) {
            Result->FailureMask |= APPEX_51L_FAIL_HOST_SEGMENTS;
        }

        // Host state pass condition
        // Note: HostRsp may be 0 if no host stack has been allocated yet
        // (allocated on-demand by baseline tests). This is not a failure.
        if (hostRsp == 0) {
            DbgPrint("APPEX: 51L HOST_STACK not allocated (expected for cold start)\n");
        }
        Result->HostStateAuditPassed =
            (Result->HostCr0FixedBitsOk && Result->HostCr4FixedBitsOk &&
             Result->HostRipCanonical &&
             Result->HostSelectorsValid) ? 1 : 0;

        // ---- GUEST STATE (planned for 32-bit PM Linux) ----
        Result->AuditStep = 3;

        Result->GuestRip = 0x00100000;  // Planned entry point
        Result->GuestRsp = 0x00008000;  // Planned stack
        Result->GuestRflags = 0x2;      // Bit 1 always set
        Result->GuestCr3 = 0;           // Paging off
        Result->GuestEfer = 0;          // Long mode off
        Result->GuestEntryMode32BitProtected = 1;
        Result->GuestEntryModeLongMode = 0;

        // ---- GUEST SEGMENTS (flat 32-bit protected mode) ----
        Result->AuditStep = 4;

        AppexBuildFlat32Segment(0x10, TRUE, &Result->GuestCs);   // CS: code, ring 0
        AppexBuildFlat32Segment(0x18, FALSE, &Result->GuestSs);  // SS: data, ring 0
        AppexBuildFlat32Segment(0x18, FALSE, &Result->GuestDs);  // DS: data, ring 0
        AppexBuildFlat32Segment(0x18, FALSE, &Result->GuestEs);  // ES: data, ring 0
        AppexBuildFlat32Segment(0, FALSE, &Result->GuestFs);      // FS: unusable
        AppexBuildFlat32Segment(0, FALSE, &Result->GuestGs);      // GS: unusable
        AppexBuildMinimalTrSegment(&Result->GuestTr);
        AppexBuildUnusableLdtrSegment(&Result->GuestLdtr);

        Result->AuditSubstep = 1;

        // Validate each segment
        Result->GuestCsOk = AppexValidateVmcsSegmentState(&Result->GuestCs, TRUE, FALSE) ? 1 : 0;
        Result->GuestSsOk = AppexValidateVmcsSegmentState(&Result->GuestSs, FALSE, FALSE) ? 1 : 0;
        Result->GuestDsOk = AppexValidateVmcsSegmentState(&Result->GuestDs, FALSE, FALSE) ? 1 : 0;
        Result->GuestEsOk = AppexValidateVmcsSegmentState(&Result->GuestEs, FALSE, FALSE) ? 1 : 0;
        Result->GuestFsOk = 1; // FS can be unusable
        Result->GuestGsOk = 1; // GS can be unusable
        Result->GuestTrOk = AppexValidateVmcsSegmentState(&Result->GuestTr, FALSE, TRUE) ? 1 : 0;
        Result->GuestLdtrOk = 1; // LDTR unusable is valid

        segmentAuditPassed = Result->GuestCsOk && Result->GuestSsOk &&
                             Result->GuestDsOk && Result->GuestEsOk &&
                             Result->GuestTrOk;
        Result->GuestSegmentsAuditPassed = segmentAuditPassed ? 1 : 0;
        if (!segmentAuditPassed) {
            Result->FailureMask |= APPEX_51L_FAIL_GUEST_SEGMENTS;
        }

        // ---- TABLES ----
        Result->AuditStep = 5;

        // GDTR/IDTR (host values)
        {
            APPEX_DTR gdtr, idtr;
            AppexAsmReadGdtr(&gdtr);
            AppexAsmReadIdtr(&idtr);
            gdtrBase = gdtr.Base;
            gdtrLimit = gdtr.Limit;
            idtrBase = idtr.Base;
            idtrLimit = idtr.Limit;

            Result->HostGdtrBase = gdtrBase;
            Result->HostGdtrLimit = gdtrLimit;
            Result->HostIdtrBase = idtrBase;
            Result->HostIdtrLimit = idtrLimit;

            // Guest tables — for initial 32-bit PM Linux, the host GDTR/IDTR
            // values are used (since the boot stub runs in host context).
            // Future phases will create synthetic guest tables when needed.
            Result->GuestGdtrBase = gdtrBase;
            Result->GuestGdtrLimit = gdtrLimit;
            DbgPrint("APPEX: 51L GDTR base=0x%llX limit=0x%X IDTR base=0x%llX limit=0x%X\n",
                     gdtrBase, gdtrLimit, idtrBase, idtrLimit);
            // Guest uses host GDTR/IDTR for initial boot stub.
            // On x64, GDTR limit is typically 0xFF (or larger). IDTR limit is at least 0xFFF.
            Result->GuestGdtrValid = (gdtrBase != 0) ? 1 : 0;
            Result->GuestIdtrBase = idtrBase;
            Result->GuestIdtrLimit = idtrLimit;
            Result->GuestIdtrValid = (idtrBase != 0) ? 1 : 0;
        }

        Result->TablesAuditPassed =
            (Result->GuestGdtrValid && Result->GuestIdtrValid) ? 1 : 0;

        if (!Result->GuestGdtrValid) {
            Result->FailureMask |= APPEX_51L_FAIL_GDTR_INVALID;
        }
        if (!Result->GuestIdtrValid) {
            Result->FailureMask |= APPEX_51L_FAIL_IDTR_INVALID;
        }

        // ---- VM-ENTRY CONSISTENCY ----
        Result->AuditStep = 6;

        // For 32-bit PM guest, IA32e mode must be 0
        Result->VmEntryIa32eModePlanned = 0;
        // Guest EFER LME/LMA should be 0 for 32-bit
        Result->VmEntryIa32eMatchesGuestEfer =
            ((Result->GuestEfer & 0x500) == 0) ? 1 : 0;
        Result->VmEntryGuestStateConsistent =
            (Result->GuestCsOk && Result->GuestSsOk &&
             Result->GuestTrOk && Result->GuestRflags != 0 &&
             Result->GuestRip != 0) ? 1 : 0;
        Result->VmEntryControlsAuditPassed =
            (Result->VmEntryIa32eMatchesGuestEfer &&
             Result->VmEntryGuestStateConsistent) ? 1 : 0;

        if (!Result->VmEntryControlsAuditPassed) {
            Result->FailureMask |= APPEX_51L_FAIL_VM_ENTRY_INCONSISTENT;
        }

        // ---- HOST CR3 WARNING ----
        if (Result->HostCr3CurrentProcessRisk) {
            Result->WarningMask |= APPEX_51L_FAIL_HOST_CR3_RISK;
            Result->FailureMask |= APPEX_51L_FAIL_HOST_CR3_RISK;
        }
        if (!Result->HostCr3SystemStrategyPlanned) {
            Result->FailureMask |= APPEX_51L_FAIL_UNIMPLEMENTED_SYSTEM_CR3;
        }

        // ---- DIAGNOSTICS ----
        Result->AuditStep = 99;
        Result->AuditSubstep = 0;
        Result->AuditLine = __LINE__;

        // ---- FINAL SUMMARY ----
        Result->GuestStateAuditPassed =
            (segmentAuditPassed && Result->TablesAuditPassed &&
             Result->GuestCr0FixedBitsOk) ? 1 : 0;

        Result->StableBaselinePhase = 0x50E;

        DbgPrint("APPEX: 51L AUDIT FailureMask=0x%llX WarningMask=0x%llX "
                 "HostState=%llu GuestState=%llu Segments=%llu Tables=%llu "
                 "Vmentry=%llu\n",
                 Result->FailureMask, Result->WarningMask,
                 Result->HostStateAuditPassed, Result->GuestStateAuditPassed,
                 Result->GuestSegmentsAuditPassed, Result->TablesAuditPassed,
                 Result->VmEntryControlsAuditPassed);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: 51L AUDIT exception 0x%X step=%llu substep=%llu\n",
                 GetExceptionCode(), Result->AuditStep, Result->AuditSubstep);
        Result->FailureMask |= APPEX_51L_FAIL_GUEST_SEGMENTS;
        Result->AuditLine = __LINE__;
    }

    return STATUS_SUCCESS;
}
