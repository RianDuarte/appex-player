#include "inc/appex_bootfast_3b2_vmentry_diag.h"

#if defined(APPEX_BOOTFAST_USERMODE_TEST)
#include <string.h>
#define APPEX_BOOTFAST_SUCCESS 0
#define APPEX_BOOTFAST_INVALID_PARAMETER ((NTSTATUS)0xC000000DL)
#define AppexBootfastZeroMemory(Destination, Size) memset((Destination), 0, (Size))
#define UNREFERENCED_PARAMETER(P) (void)(P)
#else
#define APPEX_BOOTFAST_SUCCESS STATUS_SUCCESS
#define APPEX_BOOTFAST_INVALID_PARAMETER STATUS_INVALID_PARAMETER
#define AppexBootfastZeroMemory(Destination, Size) RtlZeroMemory((Destination), (Size))
#endif

#define APPEX_BOOTFAST_3B2_CR0_PE 0x00000001ULL
#define APPEX_BOOTFAST_3B2_CR0_PG 0x80000000ULL
#define APPEX_BOOTFAST_3B2_CR4_PAE 0x00000020ULL
#define APPEX_BOOTFAST_3B2_CR4_VMXE 0x00002000ULL
#define APPEX_BOOTFAST_3B2_RFLAGS_IF 0x00000200ULL
#define APPEX_BOOTFAST_3B2_RFLAGS_RESERVED1 0x00000002ULL

UINT64
AppexBootfast3b2ApplyFixedBits64(
    _In_ UINT64 Value,
    _In_ UINT64 Fixed0,
    _In_ UINT64 Fixed1
)
{
    return (Value | Fixed0) & Fixed1;
}

BOOLEAN
AppexBootfast3b2ValidateFixedBits64(
    _In_ UINT64 Value,
    _In_ UINT64 Fixed0,
    _In_ UINT64 Fixed1
)
{
    UINT64 applied;
    applied = AppexBootfast3b2ApplyFixedBits64(Value, Fixed0, Fixed1);
    return (applied == Value) ? TRUE : FALSE;
}

static void AppexBootfast3b2DecodeAccessRights(
    _Inout_ APPEX_BOOTFAST_3B2_SEGMENT_DIAG* Seg
)
{
    UINT32 ar;
    if (Seg == NULL) return;
    ar = Seg->AccessRights;

    // Unusable segments are marked with bit 16 = 1
    Seg->Unusable = (ar & APPEX_BOOTFAST_3B2_ACCESS_UNUSABLE) ? 1 : 0;
    if (Seg->Unusable) {
        Seg->Present = 0;
        Seg->Type = 0;
        Seg->S = 0;
        Seg->Dpl = 0;
        Seg->Db = 0;
        Seg->G = 0;
        Seg->L = 0;
        Seg->Valid = 1;
        return;
    }

    Seg->Present = (ar & APPEX_BOOTFAST_3B2_ACCESS_PRESENT) ? 1 : 0;
    Seg->Dpl = (ar >> 5) & 3;
    Seg->S = (ar >> 4) & 1;
    Seg->Type = ar & 0x0F;
    Seg->Db = (ar >> 14) & 1;
    Seg->G = (ar >> 15) & 1;
    Seg->L = (ar >> 13) & 1;
    Seg->Valid = 1;
}

NTSTATUS
AppexBootfast3b2BuildSegmentDiagProtectedFlatCode(
    _Out_ APPEX_BOOTFAST_3B2_SEGMENT_DIAG* Seg,
    _In_ UINT16 Selector
)
{
    if (Seg == NULL) return APPEX_BOOTFAST_INVALID_PARAMETER;

    AppexBootfastZeroMemory(Seg, sizeof(*Seg));
    Seg->Selector = Selector;
    Seg->Base = 0;
    Seg->Limit = 0xFFFFFFFF;
    Seg->AccessRights = 0xC09B;

    Seg->Present = 1;
    Seg->Unusable = 0;
    Seg->S = 1;
    Seg->Type = 0xB;
    Seg->Dpl = 0;
    Seg->Db = 1;
    Seg->G = 1;
    Seg->L = 0;
    Seg->Valid = 1;
    Seg->BlockedReason = 0;
    return APPEX_BOOTFAST_SUCCESS;
}

NTSTATUS
AppexBootfast3b2BuildSegmentDiagProtectedFlatData(
    _Out_ APPEX_BOOTFAST_3B2_SEGMENT_DIAG* Seg,
    _In_ UINT16 Selector
)
{
    if (Seg == NULL) return APPEX_BOOTFAST_INVALID_PARAMETER;

    AppexBootfastZeroMemory(Seg, sizeof(*Seg));
    Seg->Selector = Selector;
    Seg->Base = 0;
    Seg->Limit = 0xFFFFFFFF;
    Seg->AccessRights = 0xC093;

    Seg->Present = 1;
    Seg->Unusable = 0;
    Seg->S = 1;
    Seg->Type = 0x3;
    Seg->Dpl = 0;
    Seg->Db = 1;
    Seg->G = 1;
    Seg->L = 0;
    Seg->Valid = 1;
    Seg->BlockedReason = 0;
    return APPEX_BOOTFAST_SUCCESS;
}

NTSTATUS
AppexBootfast3b2BuildSegmentDiagProtectedTss(
    _Out_ APPEX_BOOTFAST_3B2_SEGMENT_DIAG* Seg,
    _In_ UINT16 Selector,
    _In_ UINT64 Base,
    _In_ UINT32 Limit
)
{
    if (Seg == NULL) return APPEX_BOOTFAST_INVALID_PARAMETER;

    AppexBootfastZeroMemory(Seg, sizeof(*Seg));
    Seg->Selector = Selector;
    Seg->Base = Base;
    Seg->Limit = Limit;
    Seg->AccessRights = 0x89;

    Seg->Present = 1;
    Seg->Unusable = 0;
    Seg->S = 0;
    Seg->Type = 0x9;
    Seg->Dpl = 0;
    Seg->Db = 0;
    Seg->G = 0;
    Seg->L = 0;
    Seg->Valid = 1;
    Seg->BlockedReason = 0;
    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfast3b2ValidateProtectedModeSegments(
    _In_ const APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG* Diag
)
{
    if (Diag == NULL) return FALSE;

    if (Diag->Cs.Valid != 1 || Diag->Ss.Valid != 1 ||
        Diag->Ds.Valid != 1 || Diag->Es.Valid != 1) {
        return FALSE;
    }

    if (Diag->Cs.Present != 1 || Diag->Ss.Present != 1 ||
        Diag->Ds.Present != 1 || Diag->Es.Present != 1) {
        return FALSE;
    }

    if (Diag->Cs.S != 1 || Diag->Ss.S != 1 ||
        Diag->Ds.S != 1 || Diag->Es.S != 1) {
        return FALSE;
    }

    if ((Diag->Cs.Type & 0x08) == 0) return FALSE;
    if ((Diag->Ss.Type & 0x02) == 0) return FALSE;
    if ((Diag->Ds.Type & 0x02) == 0) return FALSE;

    if (Diag->Cs.Db != 1 || Diag->Ss.Db != 1 ||
        Diag->Ds.Db != 1 || Diag->Es.Db != 1) {
        return FALSE;
    }

    if (Diag->Cs.L != 0) return FALSE;

    if (Diag->Cs.Dpl != 0 || Diag->Ss.Dpl != 0 ||
        Diag->Ds.Dpl != 0 || Diag->Es.Dpl != 0) {
        return FALSE;
    }

    if (Diag->Cs.Unusable != 0 || Diag->Ss.Unusable != 0) {
        return FALSE;
    }

    return TRUE;
}

NTSTATUS
AppexBootfast3b2BuildGuestStateDiagOffline(
    _Out_ APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG* Diag,
    _In_ const APPEX_BOOTFAST_3B2_FIXED_BITS* Fixed,
    _In_ UINT64 DesiredCr0,
    _In_ UINT64 DesiredCr4,
    _In_ UINT64 GuestCr3,
    _In_ UINT64 GuestRip,
    _In_ UINT64 GuestRsp,
    _In_ UINT64 GuestEfer,
    _In_ UINT32 UnrestrictedGuestEnabled
)
{
    if (Diag == NULL || Fixed == NULL || Fixed->Valid != 1) {
        return APPEX_BOOTFAST_INVALID_PARAMETER;
    }

    AppexBootfastZeroMemory(Diag, sizeof(*Diag));

    Diag->GuestCr0Raw = DesiredCr0;
    Diag->GuestCr0Fixed = AppexBootfast3b2ApplyFixedBits64(DesiredCr0, Fixed->Cr0Fixed0, Fixed->Cr0Fixed1);
    Diag->GuestCr4Raw = DesiredCr4;
    Diag->GuestCr4Fixed = AppexBootfast3b2ApplyFixedBits64(DesiredCr4, Fixed->Cr4Fixed0, Fixed->Cr4Fixed1);
    Diag->GuestCr3 = GuestCr3;
    Diag->GuestRflags = 0x2;
    Diag->GuestRip = GuestRip;
    Diag->GuestRsp = GuestRsp;
    Diag->GuestEfer = GuestEfer;
    Diag->UnrestrictedGuestEnabled = UnrestrictedGuestEnabled;

    AppexBootfast3b2BuildSegmentDiagProtectedFlatCode(&Diag->Cs, 0x8);
    AppexBootfast3b2BuildSegmentDiagProtectedFlatData(&Diag->Ss, 0x10);
    AppexBootfast3b2BuildSegmentDiagProtectedFlatData(&Diag->Ds, 0x10);
    AppexBootfast3b2BuildSegmentDiagProtectedFlatData(&Diag->Es, 0x10);
    AppexBootfast3b2BuildSegmentDiagProtectedTss(&Diag->Tr, 0x18, GuestRsp, 0x67);

    AppexBootfastZeroMemory(&Diag->Ldtr, sizeof(Diag->Ldtr));
    Diag->Ldtr.Valid = 1;
    Diag->Ldtr.Unusable = 1;

    Diag->ProtectedMode = (Diag->GuestCr0Fixed & APPEX_BOOTFAST_3B2_CR0_PE) ? 1 : 0;
    Diag->PagingEnabled = (Diag->GuestCr0Fixed & APPEX_BOOTFAST_3B2_CR0_PG) ? 1 : 0;
    Diag->LongModeEnabled = (GuestEfer & 0x100) ? 1 : 0;

    Diag->Cr0FixedBitsOk = AppexBootfast3b2ValidateFixedBits64(Diag->GuestCr0Fixed,
        Fixed->Cr0Fixed0, Fixed->Cr0Fixed1) ? 1 : 0;

    Diag->Cr4FixedBitsOk = AppexBootfast3b2ValidateFixedBits64(Diag->GuestCr4Fixed,
        Fixed->Cr4Fixed0, Fixed->Cr4Fixed1) ? 1 : 0;

    Diag->RflagsOk = ((Diag->GuestRflags & APPEX_BOOTFAST_3B2_RFLAGS_RESERVED1) != 0) ? 1 : 0;

    Diag->RipRspOk = (GuestRip != 0 && GuestRsp != 0) ? 1 : 0;

    Diag->SegmentsOk = AppexBootfast3b2ValidateProtectedModeSegments(Diag) ? 1 : 0;

    Diag->TrOk = (Diag->Tr.Valid == 1 && Diag->Tr.Present == 1 &&
                  Diag->Tr.S == 0 && (Diag->Tr.Type == 0x9 || Diag->Tr.Type == 0xB)) ? 1 : 0;

    Diag->EferOk = (GuestEfer == 0) ? 1 : 0;

    Diag->OverallValid = 0;
    Diag->BlockedReason = APPEX_BOOTFAST_3B2_DIAG_BLOCK_NONE;

    if (Diag->Cr0FixedBitsOk != 1) {
        Diag->BlockedReason = APPEX_BOOTFAST_3B2_DIAG_BLOCK_CR0_FIXED;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Diag->Cr4FixedBitsOk != 1) {
        Diag->BlockedReason = APPEX_BOOTFAST_3B2_DIAG_BLOCK_CR4_FIXED;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Diag->RflagsOk != 1) {
        Diag->BlockedReason = APPEX_BOOTFAST_3B2_DIAG_BLOCK_RFLAGS;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Diag->RipRspOk != 1) {
        Diag->BlockedReason = APPEX_BOOTFAST_3B2_DIAG_BLOCK_RIP_RSP;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Diag->SegmentsOk != 1) {
        Diag->BlockedReason = APPEX_BOOTFAST_3B2_DIAG_BLOCK_SEGMENTS;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Diag->TrOk != 1) {
        Diag->BlockedReason = APPEX_BOOTFAST_3B2_DIAG_BLOCK_TR;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Diag->EferOk != 1) {
        Diag->BlockedReason = APPEX_BOOTFAST_3B2_DIAG_BLOCK_EFER;
        return APPEX_BOOTFAST_SUCCESS;
    }

    if (Diag->PagingEnabled == 0 && Diag->UnrestrictedGuestEnabled == 0) {
        Diag->BlockedReason = APPEX_BOOTFAST_3B2_DIAG_BLOCK_PG_REQUIRED;
        return APPEX_BOOTFAST_SUCCESS;
    }

    Diag->OverallValid = 1;
    return APPEX_BOOTFAST_SUCCESS;
}

BOOLEAN
AppexBootfast3b2IsGuestStateValidForVmEntryOffline(
    _In_ const APPEX_BOOTFAST_3B2_GUEST_STATE_DIAG* Diag
)
{
    if (Diag == NULL) return FALSE;
    return (Diag->OverallValid == 1) ? TRUE : FALSE;
}
