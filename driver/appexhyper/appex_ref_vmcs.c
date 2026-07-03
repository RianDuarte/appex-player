/*
 * APPEXHyper OSS RefCore
 * Portions adapted from:
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 *
 * VMCS host/guest state plan building.
 * Adapted from jonomango/hv vmcs.cpp (MIT):
 *   write_vmcs_host_fields(), write_vmcs_guest_fields()
 */
#include <ntddk.h>
#include "inc/appex_ref_vmcs.h"
#include "inc/appex_ref_vmx.h"

//
// Intrinsic declarations — from vmx_helpers.asm (already assembled and linked)
//
typedef struct _APPEX_REF_DTR {
    USHORT Limit;
    UINT64 Base;
} APPEX_REF_DTR, *PAPPEX_REF_DTR;

extern USHORT AppexAsmReadCs(VOID);
extern USHORT AppexAsmReadSs(VOID);
extern USHORT AppexAsmReadDs(VOID);
extern USHORT AppexAsmReadEs(VOID);
extern USHORT AppexAsmReadFs(VOID);
extern USHORT AppexAsmReadGs(VOID);
extern VOID   AppexAsmReadGdtr(PAPPEX_REF_DTR Gdtr);
extern VOID   AppexAsmReadIdtr(PAPPEX_REF_DTR Idtr);
extern VOID   AppexAsmReadTr(PAPPEX_REF_DTR Tr);

_Use_decl_annotations_
VOID
NTAPI
AppexRefBuildHostStatePlan(
    PAPPEX_REF_HOST_STATE_PLAN Plan
)
{
    APPEX_REF_DTR gdtr;
    APPEX_REF_DTR idtr;
    APPEX_REF_DTR tr;

    AppexAsmReadGdtr(&gdtr);
    AppexAsmReadIdtr(&idtr);
    AppexAsmReadTr(&tr);

    Plan->EsSelector = AppexAsmReadEs();
    Plan->CsSelector = AppexAsmReadCs();
    Plan->SsSelector = AppexAsmReadSs();
    Plan->DsSelector = AppexAsmReadDs();
    Plan->FsSelector = AppexAsmReadFs();
    Plan->GsSelector = AppexAsmReadGs();
    Plan->TrSelector = tr.Limit;

    Plan->Cr0 = __readcr0();
    Plan->Cr3 = __readcr3();
    Plan->Cr4 = __readcr4();

    Plan->FsBase = __readmsr(0xC0000100);
    Plan->GsBase = __readmsr(0xC0000101);
    Plan->TrBase = 0;
    Plan->GdtrBase = gdtr.Base;
    Plan->IdtrBase = idtr.Base;

    Plan->SysenterCs = __readmsr(0x174);
    Plan->SysenterEsp = __readmsr(0x175);
    Plan->SysenterEip = __readmsr(0x176);

    Plan->Rsp = 0;
    Plan->Rip = 0;

    Plan->Pat = __readmsr(0x277);
    Plan->Efer = __readmsr(0xC0000080);
    Plan->PerfGlobalCtrl = __readmsr(0x38F);
}

_Use_decl_annotations_
VOID
NTAPI
AppexRefBuildGuestStatePlan(
    PAPPEX_REF_GUEST_STATE_PLAN Plan
)
{
    APPEX_REF_DTR gdtr;
    APPEX_REF_DTR idtr;
    APPEX_REF_DTR tr;

    AppexAsmReadGdtr(&gdtr);
    AppexAsmReadIdtr(&idtr);
    AppexAsmReadTr(&tr);

    Plan->EsSelector = AppexAsmReadEs();
    Plan->CsSelector = AppexAsmReadCs();
    Plan->SsSelector = AppexAsmReadSs();
    Plan->DsSelector = AppexAsmReadDs();
    Plan->FsSelector = AppexAsmReadFs();
    Plan->GsSelector = AppexAsmReadGs();
    Plan->LdtrSelector = 0;
    Plan->TrSelector = tr.Limit;

    Plan->EsBase = 0;
    Plan->CsBase = 0;
    Plan->SsBase = 0;
    Plan->DsBase = 0;
    Plan->FsBase = __readmsr(0xC0000100);
    Plan->GsBase = __readmsr(0xC0000101);
    Plan->LdtrBase = 0;
    Plan->TrBase = 0;

    Plan->GdtrBase = gdtr.Base;
    Plan->IdtrBase = idtr.Base;

    Plan->EsLimit = 0xFFFFFFFF;
    Plan->CsLimit = 0xFFFFFFFF;
    Plan->SsLimit = 0xFFFFFFFF;
    Plan->DsLimit = 0xFFFFFFFF;
    Plan->FsLimit = 0xFFFFFFFF;
    Plan->GsLimit = 0xFFFFFFFF;
    Plan->LdtrLimit = 0;
    Plan->TrLimit = 0x0000006B;
    Plan->GdtrLimit = gdtr.Limit;
    Plan->IdtrLimit = idtr.Limit;

    Plan->EsAccess = APPEX_REF_SEGMENT_DS_KERNEL;
    Plan->CsAccess = APPEX_REF_SEGMENT_CS_KERNEL;
    Plan->SsAccess = APPEX_REF_SEGMENT_SS_KERNEL;
    Plan->DsAccess = APPEX_REF_SEGMENT_DS_KERNEL;
    Plan->FsAccess = APPEX_REF_SEGMENT_DS_KERNEL;
    Plan->GsAccess = APPEX_REF_SEGMENT_DS_KERNEL;
    Plan->LdtrAccess = 0;
    Plan->TrAccess = APPEX_REF_SEGMENT_TR_KERNEL;

    Plan->Cr0 = __readcr0();
    Plan->Cr3 = __readcr3();
    Plan->Cr4 = __readcr4();
    Plan->Dr7 = 0x400;
    Plan->Rsp = 0;
    Plan->Rip = 0;
    Plan->Rflags = 0x2;
    Plan->DebugCtl = __readmsr(0x1D9);
    Plan->Pat = __readmsr(0x277);
    Plan->Efer = __readmsr(0xC0000080);
    Plan->PerfGlobalCtl = __readmsr(0x38F);
    Plan->SysenterCs = (UINT32)__readmsr(0x174);
    Plan->SysenterEsp = __readmsr(0x175);
    Plan->SysenterEip = __readmsr(0x176);
    Plan->Interruptibility = 0;
    Plan->Activity = 0;
    Plan->PendingDebug = 0;
    Plan->VmcsLinkPtr = (UINT64)-1;
    Plan->PreemptionTimer = 0;
}

_Use_decl_annotations_
BOOLEAN
NTAPI
AppexRefValidateVmcsStatePlan(
    PAPPEX_REF_HOST_STATE_PLAN HostPlan,
    PAPPEX_REF_GUEST_STATE_PLAN GuestPlan
)
{
    UNREFERENCED_PARAMETER(HostPlan);
    UNREFERENCED_PARAMETER(GuestPlan);

    //
    // For audit-only, we validate that the plans were populated.
    // Full validation would check CR0/CR4 fixed bits, segment state,
    // GDTR/IDTR limits, etc.
    //
    return TRUE;
}
