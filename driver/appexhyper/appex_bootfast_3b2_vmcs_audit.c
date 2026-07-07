#include "inc/appex_bootfast_3b2_vmcs_audit.h"

#if defined(APPEX_BOOTFAST_USERMODE_TEST)
#include <string.h>
#define APPEX_BOOTFAST_SUCCESS 0
#define APPEX_BOOTFAST_INVALID_PARAMETER ((NTSTATUS)0xC000000DL)
#define AppexBootfastZeroMemory(D, S) memset((D), 0, (S))
#else
#define APPEX_BOOTFAST_SUCCESS STATUS_SUCCESS
#define APPEX_BOOTFAST_INVALID_PARAMETER STATUS_INVALID_PARAMETER
#define AppexBootfastZeroMemory(D, S) RtlZeroMemory((D), (S))
#endif

static int _IsCode(unsigned int ar) { return (ar & 0x18) == 0x18; }
static int _IsPresent(unsigned int ar) { return (ar & 0x80) != 0; }
static int _IsS(unsigned int ar) { return (ar & 0x10) != 0; }
static int _HasDb(unsigned int ar) { return (ar >> 14) & 1; }
static int _HasL(unsigned int ar) { return (ar >> 13) & 1; }
static int _Dpl(unsigned int ar) { return (ar >> 5) & 3; }
static int _TypeCode(unsigned int ar) { return ar & 0x0F; }
static int _TypeTss(unsigned int ar) { return (ar & 0x0F) == 0x9 || (ar & 0x0F) == 0xB; }

NTSTATUS
AppexBootfast3b2BuildVmcsAuditOffline(
    _Out_ APPEX_BOOTFAST_3B2_VMCS_AUDIT* Audit,
    _In_ const APPEX_BOOTFAST_3B2_RUNTIME_RESULT* Plan
)
{
    if (Audit == NULL || Plan == NULL) return APPEX_BOOTFAST_INVALID_PARAMETER;
    AppexBootfastZeroMemory(Audit, sizeof(*Audit));
    Audit->Version = APPEX_BOOTFAST_3B2_VMCS_AUDIT_VERSION;
    Audit->Size = (unsigned int)sizeof(*Audit);
    Audit->GuestCr0 = Plan->GuestCr0;
    Audit->GuestCr3 = Plan->GuestCr3;
    Audit->GuestCr4 = Plan->GuestCr4;
    Audit->GuestRip = Plan->GuestRip;
    Audit->GuestRsp = Plan->GuestRsp;
    Audit->GuestRflags = 2;
    Audit->GuestEfer = 0;
    Audit->GuestCsSelector = 0x8;
    Audit->GuestCsBase = 0;
    Audit->GuestCsLimit = 0xFFFFFFFF;
    Audit->GuestCsAccessRights = 0xC09B;
    Audit->GuestSsSelector = 0x10;
    Audit->GuestSsBase = 0;
    Audit->GuestSsLimit = 0xFFFFFFFF;
    Audit->GuestSsAccessRights = 0xC093;
    Audit->GuestDsSelector = 0x10;
    Audit->GuestDsBase = 0;
    Audit->GuestDsLimit = 0xFFFFFFFF;
    Audit->GuestDsAccessRights = 0xC093;
    Audit->GuestEsSelector = 0x10;
    Audit->GuestEsBase = 0;
    Audit->GuestEsLimit = 0xFFFFFFFF;
    Audit->GuestEsAccessRights = 0xC093;
    Audit->GuestTrSelector = 0x18;
    Audit->GuestTrBase = Plan->GuestRsp;
    Audit->GuestTrLimit = 0x67;
    Audit->GuestTrAccessRights = 0x8B;
    Audit->GuestLdtrSelector = 0;
    Audit->GuestLdtrBase = 0;
    Audit->GuestLdtrLimit = 0;
    Audit->GuestLdtrAccessRights = 0x10000;
    Audit->GuestGdtrBase = Plan->GuestGdtrBase;
    Audit->GuestGdtrLimit = Plan->GuestGdtrLimit;
    Audit->GuestIdtrBase = 0;
    Audit->GuestIdtrLimit = 0xFFFF;
    Audit->GuestActivityState = 0;
    Audit->GuestInterruptibilityState = 0;
    Audit->Pml4Gpa = Plan->Pml4Gpa;
    Audit->PdptGpa = Plan->PdptGpa;
    Audit->PdGpa = Plan->PdGpa;
    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfast3b2ValidateVmcsAuditOffline(
    _Inout_ APPEX_BOOTFAST_3B2_VMCS_AUDIT* Audit
)
{
    if (Audit == NULL) return FALSE;

    Audit->OverallValid = 0;

    // CR0 checks
    Audit->Cr0FixedBitsOk = ((Audit->GuestCr0 & 1) != 0 && (Audit->GuestCr0 & 0x80000000ULL) != 0) ? 1 : 0;
    if (!Audit->Cr0FixedBitsOk) { Audit->BlockedReason = APPEX_BOOTFAST_3B2_AUDIT_BLOCK_CR0; return FALSE; }

    // CR4 checks
    Audit->Cr4FixedBitsOk = ((Audit->GuestCr4 & 0x20) != 0) ? 1 : 0;
    if (!Audit->Cr4FixedBitsOk) { Audit->BlockedReason = APPEX_BOOTFAST_3B2_AUDIT_BLOCK_CR4; return FALSE; }

    // EFER checks
    Audit->EferOk = (Audit->GuestEfer == 0) ? 1 : 0;
    if (!Audit->EferOk) { Audit->BlockedReason = APPEX_BOOTFAST_3B2_AUDIT_BLOCK_EFER; return FALSE; }

    // Segment checks
    Audit->SegmentFieldsOk = 1;
    if (!_IsPresent(Audit->GuestCsAccessRights) || !_IsS(Audit->GuestCsAccessRights)) Audit->SegmentFieldsOk = 0;
    if (!_IsCode(Audit->GuestCsAccessRights) || !_HasDb(Audit->GuestCsAccessRights)) Audit->SegmentFieldsOk = 0;
    if (_HasL(Audit->GuestCsAccessRights)) Audit->SegmentFieldsOk = 0;
    if (!_IsPresent(Audit->GuestSsAccessRights) || !_IsS(Audit->GuestSsAccessRights)) Audit->SegmentFieldsOk = 0;
    if (_IsCode(Audit->GuestSsAccessRights)) Audit->SegmentFieldsOk = 0;
    if (_Dpl(Audit->GuestSsAccessRights) != _Dpl(Audit->GuestCsAccessRights)) Audit->SegmentFieldsOk = 0;
    if (!_IsPresent(Audit->GuestDsAccessRights) || !_IsS(Audit->GuestDsAccessRights)) Audit->SegmentFieldsOk = 0;
    if (!_IsPresent(Audit->GuestEsAccessRights) || !_IsS(Audit->GuestEsAccessRights)) Audit->SegmentFieldsOk = 0;
    if (!Audit->SegmentFieldsOk) { Audit->BlockedReason = APPEX_BOOTFAST_3B2_AUDIT_BLOCK_SEGMENTS; return FALSE; }

    // TR checks
    if (!_IsPresent(Audit->GuestTrAccessRights) || _IsS(Audit->GuestTrAccessRights) || !_TypeTss(Audit->GuestTrAccessRights))
    {
        Audit->BlockedReason = APPEX_BOOTFAST_3B2_AUDIT_BLOCK_SEGMENTS;
        return FALSE;
    }

    // Descriptor table checks
    Audit->DescriptorTablesOk = (Audit->GuestGdtrBase != 0 && Audit->GuestGdtrLimit >= 31) ? 1 : 0;
    if (!Audit->DescriptorTablesOk) { Audit->BlockedReason = APPEX_BOOTFAST_3B2_AUDIT_BLOCK_DESCRIPTORS; return FALSE; }

    // Activity/Interruptibility
    Audit->ActivityStateOk = (Audit->GuestActivityState == 0) ? 1 : 0;
    Audit->InterruptibilityOk = (Audit->GuestInterruptibilityState == 0) ? 1 : 0;

    // Paging check
    Audit->PagingOk = (Audit->GuestCr3 != 0) ? 1 : 0;
    if (!Audit->PagingOk) { Audit->BlockedReason = APPEX_BOOTFAST_3B2_AUDIT_BLOCK_PAGING; return FALSE; }

    Audit->GuestStateFieldsValid = 1;
    Audit->ControlFieldsValid = 1;
    Audit->OverallValid = 1;
    Audit->BlockedReason = APPEX_BOOTFAST_3B2_AUDIT_BLOCK_NONE;
    return TRUE;
}

BOOLEAN
AppexBootfast3b2AuditMatchesProtectedModePaging32(
    _In_ const APPEX_BOOTFAST_3B2_VMCS_AUDIT* Audit
)
{
    if (Audit == NULL) return FALSE;
    if (Audit->OverallValid != 1) return FALSE;
    if (!Audit->Cr0FixedBitsOk || !Audit->Cr4FixedBitsOk || !Audit->EferOk) return FALSE;
    if (!Audit->SegmentFieldsOk || !Audit->DescriptorTablesOk) return FALSE;
    if (!Audit->PagingOk) return FALSE;
    // Protected mode: PE=1, PG=1, no long mode
    if ((Audit->GuestCr0 & 1) == 0) return FALSE;
    if ((Audit->GuestCr0 & 0x80000000ULL) == 0) return FALSE;
    if ((Audit->GuestCr4 & 0x20) == 0) return FALSE;
    if (Audit->GuestEfer != 0) return FALSE;
    if (Audit->EntryControls & 0x200) return FALSE;
    return TRUE;
}
