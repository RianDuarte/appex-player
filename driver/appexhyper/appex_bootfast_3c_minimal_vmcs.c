#include "inc/appex_bootfast_3c_minimal_vmcs.h"

#if defined(APPEX_BOOTFAST_USERMODE_TEST)
#include <string.h>
#define AppexBootfast3cZeroMemory(D, S) memset((D), 0, (S))
#else
#include <ntddk.h>
#define AppexBootfast3cZeroMemory(D, S) RtlZeroMemory((D), (S))
#endif

#define APPEX_BOOTFAST_3C_SUCCESS 0
#define APPEX_BOOTFAST_3C_INVALID_PARAMETER (-1)

#define APPEX_3C_FIELD_GUEST_ES_SELECTOR 0x00000800ULL
#define APPEX_3C_FIELD_GUEST_CS_SELECTOR 0x00000802ULL
#define APPEX_3C_FIELD_GUEST_SS_SELECTOR 0x00000804ULL
#define APPEX_3C_FIELD_GUEST_DS_SELECTOR 0x00000806ULL
#define APPEX_3C_FIELD_GUEST_FS_SELECTOR 0x00000808ULL
#define APPEX_3C_FIELD_GUEST_GS_SELECTOR 0x0000080AULL
#define APPEX_3C_FIELD_GUEST_LDTR_SELECTOR 0x0000080CULL
#define APPEX_3C_FIELD_GUEST_TR_SELECTOR 0x0000080EULL
#define APPEX_3C_FIELD_HOST_ES_SELECTOR 0x00000C00ULL
#define APPEX_3C_FIELD_HOST_CS_SELECTOR 0x00000C02ULL
#define APPEX_3C_FIELD_HOST_SS_SELECTOR 0x00000C04ULL
#define APPEX_3C_FIELD_HOST_DS_SELECTOR 0x00000C06ULL
#define APPEX_3C_FIELD_HOST_FS_SELECTOR 0x00000C08ULL
#define APPEX_3C_FIELD_HOST_GS_SELECTOR 0x00000C0AULL
#define APPEX_3C_FIELD_HOST_TR_SELECTOR 0x00000C0CULL

#define APPEX_3C_FIELD_GUEST_IA32_EFER 0x00002806ULL
#define APPEX_3C_FIELD_HOST_IA32_EFER 0x00002C02ULL

#define APPEX_3C_FIELD_PIN_BASED_VM_EXEC_CONTROL 0x00004000ULL
#define APPEX_3C_FIELD_CPU_BASED_VM_EXEC_CONTROL 0x00004002ULL
#define APPEX_3C_FIELD_EXCEPTION_BITMAP 0x00004004ULL
#define APPEX_3C_FIELD_VM_EXIT_CONTROLS 0x0000400CULL
#define APPEX_3C_FIELD_VM_ENTRY_CONTROLS 0x00004012ULL
#define APPEX_3C_FIELD_GUEST_ES_LIMIT 0x00004800ULL
#define APPEX_3C_FIELD_GUEST_CS_LIMIT 0x00004802ULL
#define APPEX_3C_FIELD_GUEST_SS_LIMIT 0x00004804ULL
#define APPEX_3C_FIELD_GUEST_DS_LIMIT 0x00004806ULL
#define APPEX_3C_FIELD_GUEST_FS_LIMIT 0x00004808ULL
#define APPEX_3C_FIELD_GUEST_GS_LIMIT 0x0000480AULL
#define APPEX_3C_FIELD_GUEST_LDTR_LIMIT 0x0000480CULL
#define APPEX_3C_FIELD_GUEST_TR_LIMIT 0x0000480EULL
#define APPEX_3C_FIELD_GUEST_GDTR_LIMIT 0x00004810ULL
#define APPEX_3C_FIELD_GUEST_IDTR_LIMIT 0x00004812ULL
#define APPEX_3C_FIELD_GUEST_ES_ACCESS_RIGHTS 0x00004814ULL
#define APPEX_3C_FIELD_GUEST_CS_ACCESS_RIGHTS 0x00004816ULL
#define APPEX_3C_FIELD_GUEST_SS_ACCESS_RIGHTS 0x00004818ULL
#define APPEX_3C_FIELD_GUEST_DS_ACCESS_RIGHTS 0x0000481AULL
#define APPEX_3C_FIELD_GUEST_FS_ACCESS_RIGHTS 0x0000481CULL
#define APPEX_3C_FIELD_GUEST_GS_ACCESS_RIGHTS 0x0000481EULL
#define APPEX_3C_FIELD_GUEST_LDTR_ACCESS_RIGHTS 0x00004820ULL
#define APPEX_3C_FIELD_GUEST_TR_ACCESS_RIGHTS 0x00004822ULL
#define APPEX_3C_FIELD_GUEST_INTERRUPTIBILITY_STATE 0x00004824ULL
#define APPEX_3C_FIELD_GUEST_ACTIVITY_STATE 0x00004826ULL
#define APPEX_3C_FIELD_HOST_IA32_SYSENTER_CS 0x00004C00ULL

#define APPEX_3C_FIELD_CR0_GUEST_HOST_MASK 0x00006000ULL
#define APPEX_3C_FIELD_CR4_GUEST_HOST_MASK 0x00006002ULL
#define APPEX_3C_FIELD_CR0_READ_SHADOW 0x00006004ULL
#define APPEX_3C_FIELD_CR4_READ_SHADOW 0x00006006ULL
#define APPEX_3C_FIELD_GUEST_CR0 0x00006800ULL
#define APPEX_3C_FIELD_GUEST_CR3 0x00006802ULL
#define APPEX_3C_FIELD_GUEST_CR4 0x00006804ULL
#define APPEX_3C_FIELD_GUEST_ES_BASE 0x00006806ULL
#define APPEX_3C_FIELD_GUEST_CS_BASE 0x00006808ULL
#define APPEX_3C_FIELD_GUEST_SS_BASE 0x0000680AULL
#define APPEX_3C_FIELD_GUEST_DS_BASE 0x0000680CULL
#define APPEX_3C_FIELD_GUEST_FS_BASE 0x0000680EULL
#define APPEX_3C_FIELD_GUEST_GS_BASE 0x00006810ULL
#define APPEX_3C_FIELD_GUEST_LDTR_BASE 0x00006812ULL
#define APPEX_3C_FIELD_GUEST_TR_BASE 0x00006814ULL
#define APPEX_3C_FIELD_GUEST_GDTR_BASE 0x00006816ULL
#define APPEX_3C_FIELD_GUEST_IDTR_BASE 0x00006818ULL
#define APPEX_3C_FIELD_GUEST_RSP 0x0000681CULL
#define APPEX_3C_FIELD_GUEST_RIP 0x0000681EULL
#define APPEX_3C_FIELD_GUEST_RFLAGS 0x00006820ULL
#define APPEX_3C_FIELD_HOST_CR0 0x00006C00ULL
#define APPEX_3C_FIELD_HOST_CR3 0x00006C02ULL
#define APPEX_3C_FIELD_HOST_CR4 0x00006C04ULL
#define APPEX_3C_FIELD_HOST_FS_BASE 0x00006C06ULL
#define APPEX_3C_FIELD_HOST_GS_BASE 0x00006C08ULL
#define APPEX_3C_FIELD_HOST_TR_BASE 0x00006C0AULL
#define APPEX_3C_FIELD_HOST_GDTR_BASE 0x00006C0CULL
#define APPEX_3C_FIELD_HOST_IDTR_BASE 0x00006C0EULL
#define APPEX_3C_FIELD_HOST_IA32_SYSENTER_ESP 0x00006C10ULL
#define APPEX_3C_FIELD_HOST_IA32_SYSENTER_EIP 0x00006C12ULL
#define APPEX_3C_FIELD_HOST_RSP 0x00006C14ULL
#define APPEX_3C_FIELD_HOST_RIP 0x00006C16ULL

#define APPEX_3C_CR0_PE 0x00000001ULL
#define APPEX_3C_CR0_NE 0x00000020ULL
#define APPEX_3C_CR0_PG 0x80000000ULL
#define APPEX_3C_CR4_PAE 0x00000020ULL
#define APPEX_3C_CR4_VMXE 0x00002000ULL
#define APPEX_3C_EFER_LME 0x00000100ULL
#define APPEX_3C_EFER_LMA 0x00000400ULL
#define APPEX_3C_RFLAGS_FIXED 0x00000002ULL
#define APPEX_3C_SEG_AR_CODE32 0x0000C09BULL
#define APPEX_3C_SEG_AR_DATA32 0x0000C093ULL
#define APPEX_3C_SEG_AR_TSS32_BUSY 0x0000008BULL
#define APPEX_3C_SEG_AR_UNUSABLE 0x00010000ULL
#define APPEX_3C_SEG_LIMIT_FLAT 0xFFFFFFFFULL
#define APPEX_3C_TSS_LIMIT_32 0x00000067ULL

static void
AppexBootfast3cAddField(
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* Plan,
    unsigned long long Encoding,
    unsigned long long Value,
    unsigned long long Mask,
    unsigned int ExactCompare
)
{
    APPEX_BOOTFAST_3C_FIELD* field;

    if (Plan == 0 || Plan->FieldCount >= APPEX_BOOTFAST_3C_MAX_FIELDS) {
        return;
    }

    field = &Plan->Fields[Plan->FieldCount++];
    field->Encoding = Encoding;
    field->Value = Value;
    field->Mask = Mask;
    field->Required = 1;
    field->ExactCompare = ExactCompare;
    field->Valid = 1;
    field->Reserved = 0;
}

static APPEX_BOOTFAST_3C_FIELD*
AppexBootfast3cFindField(
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* Plan,
    unsigned long long Encoding
)
{
    unsigned int i;

    if (Plan == 0) {
        return 0;
    }

    for (i = 0; i < Plan->FieldCount; ++i) {
        if (Plan->Fields[i].Encoding == Encoding) {
            return &Plan->Fields[i];
        }
    }

    return 0;
}

static int
AppexBootfast3cIsPresentSegment(
    unsigned long long AccessRights
)
{
    return (AccessRights & 0x80ULL) != 0;
}

static int
AppexBootfast3cIsCodeSegment(
    unsigned long long AccessRights
)
{
    return (AccessRights & 0x18ULL) == 0x18ULL;
}

static int
AppexBootfast3cIsDataSegment(
    unsigned long long AccessRights
)
{
    return (AccessRights & 0x18ULL) == 0x10ULL;
}

static int
AppexBootfast3cIsUnusableSegment(
    unsigned long long AccessRights
)
{
    return (AccessRights & APPEX_3C_SEG_AR_UNUSABLE) != 0;
}

static void
AppexBootfast3cAddGuestSegment(
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* Plan,
    unsigned long long SelectorEncoding,
    unsigned long long BaseEncoding,
    unsigned long long LimitEncoding,
    unsigned long long AccessEncoding,
    unsigned long long Selector,
    unsigned long long Base,
    unsigned long long Limit,
    unsigned long long Access
)
{
    AppexBootfast3cAddField(Plan, SelectorEncoding, Selector, 0xFFFFULL, 1);
    AppexBootfast3cAddField(Plan, BaseEncoding, Base, 0xFFFFFFFFFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, LimitEncoding, Limit, 0xFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, AccessEncoding, Access, 0x1FFFFULL, 1);
}

int
AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* Plan
)
{
    if (Plan == 0) {
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    AppexBootfast3cZeroMemory(Plan, sizeof(*Plan));

    Plan->Version = APPEX_BOOTFAST_3C_MINIMAL_VMCS_VERSION;
    Plan->Size = (unsigned int)sizeof(*Plan);
    Plan->GuestMode = APPEX_BOOTFAST_3C_GUEST_MODE_PROTECTED32_PAGING;
    Plan->UsesUnrestrictedGuest = 0;
    Plan->UsesProtectedMode = 1;
    Plan->UsesPaging = 1;
    Plan->UsesLongMode = 0;

    Plan->GuestCr0 = APPEX_3C_CR0_PE | APPEX_3C_CR0_NE | APPEX_3C_CR0_PG;
    Plan->GuestCr3 = 0x00100000ULL;
    Plan->GuestCr4 = APPEX_3C_CR4_PAE;
    Plan->GuestRip = 0x00101000ULL;
    Plan->GuestRsp = 0x0010F000ULL;
    Plan->GuestRflags = APPEX_3C_RFLAGS_FIXED;
    Plan->GuestEfer = 0;

    Plan->HostCr0 = 0x80050033ULL;
    Plan->HostCr3 = 0x00200000ULL;
    Plan->HostCr4 = APPEX_3C_CR4_PAE | APPEX_3C_CR4_VMXE;
    Plan->HostRsp = 0x0020F000ULL;
    Plan->HostRip = 0x00201000ULL;
    Plan->HostEfer = APPEX_3C_EFER_LME | APPEX_3C_EFER_LMA;

    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_CR0, Plan->GuestCr0, 0xFFFFFFFFFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_CR3, Plan->GuestCr3, 0xFFFFFFFFFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_CR4, Plan->GuestCr4, 0xFFFFFFFFFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_RIP, Plan->GuestRip, 0xFFFFFFFFFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_RSP, Plan->GuestRsp, 0xFFFFFFFFFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_RFLAGS, Plan->GuestRflags, 0xFFFFFFFFFFFFFFFFULL, 1);

    AppexBootfast3cAddGuestSegment(Plan, APPEX_3C_FIELD_GUEST_CS_SELECTOR, APPEX_3C_FIELD_GUEST_CS_BASE, APPEX_3C_FIELD_GUEST_CS_LIMIT, APPEX_3C_FIELD_GUEST_CS_ACCESS_RIGHTS, 0x8, 0, APPEX_3C_SEG_LIMIT_FLAT, APPEX_3C_SEG_AR_CODE32);
    AppexBootfast3cAddGuestSegment(Plan, APPEX_3C_FIELD_GUEST_SS_SELECTOR, APPEX_3C_FIELD_GUEST_SS_BASE, APPEX_3C_FIELD_GUEST_SS_LIMIT, APPEX_3C_FIELD_GUEST_SS_ACCESS_RIGHTS, 0x10, 0, APPEX_3C_SEG_LIMIT_FLAT, APPEX_3C_SEG_AR_DATA32);
    AppexBootfast3cAddGuestSegment(Plan, APPEX_3C_FIELD_GUEST_DS_SELECTOR, APPEX_3C_FIELD_GUEST_DS_BASE, APPEX_3C_FIELD_GUEST_DS_LIMIT, APPEX_3C_FIELD_GUEST_DS_ACCESS_RIGHTS, 0x10, 0, APPEX_3C_SEG_LIMIT_FLAT, APPEX_3C_SEG_AR_DATA32);
    AppexBootfast3cAddGuestSegment(Plan, APPEX_3C_FIELD_GUEST_ES_SELECTOR, APPEX_3C_FIELD_GUEST_ES_BASE, APPEX_3C_FIELD_GUEST_ES_LIMIT, APPEX_3C_FIELD_GUEST_ES_ACCESS_RIGHTS, 0x10, 0, APPEX_3C_SEG_LIMIT_FLAT, APPEX_3C_SEG_AR_DATA32);
    AppexBootfast3cAddGuestSegment(Plan, APPEX_3C_FIELD_GUEST_FS_SELECTOR, APPEX_3C_FIELD_GUEST_FS_BASE, APPEX_3C_FIELD_GUEST_FS_LIMIT, APPEX_3C_FIELD_GUEST_FS_ACCESS_RIGHTS, 0x10, 0, APPEX_3C_SEG_LIMIT_FLAT, APPEX_3C_SEG_AR_DATA32);
    AppexBootfast3cAddGuestSegment(Plan, APPEX_3C_FIELD_GUEST_GS_SELECTOR, APPEX_3C_FIELD_GUEST_GS_BASE, APPEX_3C_FIELD_GUEST_GS_LIMIT, APPEX_3C_FIELD_GUEST_GS_ACCESS_RIGHTS, 0x10, 0, APPEX_3C_SEG_LIMIT_FLAT, APPEX_3C_SEG_AR_DATA32);
    AppexBootfast3cAddGuestSegment(Plan, APPEX_3C_FIELD_GUEST_TR_SELECTOR, APPEX_3C_FIELD_GUEST_TR_BASE, APPEX_3C_FIELD_GUEST_TR_LIMIT, APPEX_3C_FIELD_GUEST_TR_ACCESS_RIGHTS, 0x18, 0x00102000ULL, APPEX_3C_TSS_LIMIT_32, APPEX_3C_SEG_AR_TSS32_BUSY);
    AppexBootfast3cAddGuestSegment(Plan, APPEX_3C_FIELD_GUEST_LDTR_SELECTOR, APPEX_3C_FIELD_GUEST_LDTR_BASE, APPEX_3C_FIELD_GUEST_LDTR_LIMIT, APPEX_3C_FIELD_GUEST_LDTR_ACCESS_RIGHTS, 0, 0, 0, APPEX_3C_SEG_AR_UNUSABLE);

    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_GDTR_BASE, 0x00103000ULL, 0xFFFFFFFFFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_GDTR_LIMIT, 0x27ULL, 0xFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_IDTR_BASE, 0, 0xFFFFFFFFFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_IDTR_LIMIT, 0x3FFULL, 0xFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_ACTIVITY_STATE, 0, 0xFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_INTERRUPTIBILITY_STATE, 0, 0xFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_GUEST_IA32_EFER, Plan->GuestEfer, 0xFFFFFFFFFFFFFFFFULL, 1);

    Plan->GuestFieldCount = Plan->FieldCount;

    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_PIN_BASED_VM_EXEC_CONTROL, 0, 0xFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_CPU_BASED_VM_EXEC_CONTROL, 0x00000080ULL, 0xFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_EXCEPTION_BITMAP, 0, 0xFFFFFFFFULL, 1);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_VM_EXIT_CONTROLS, 0, 0xFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_VM_ENTRY_CONTROLS, 0, 0xFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_CR0_GUEST_HOST_MASK, 0, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_CR4_GUEST_HOST_MASK, 0, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_CR0_READ_SHADOW, Plan->GuestCr0, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_CR4_READ_SHADOW, Plan->GuestCr4, 0xFFFFFFFFFFFFFFFFULL, 0);

    Plan->ControlFieldCount = Plan->FieldCount - Plan->GuestFieldCount;

    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_CR0, Plan->HostCr0, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_CR3, Plan->HostCr3, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_CR4, Plan->HostCr4, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_RSP, Plan->HostRsp, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_RIP, Plan->HostRip, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_CS_SELECTOR, 0x10, 0xFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_DS_SELECTOR, 0x2B, 0xFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_ES_SELECTOR, 0x2B, 0xFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_SS_SELECTOR, 0x18, 0xFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_FS_SELECTOR, 0x53, 0xFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_GS_SELECTOR, 0x2B, 0xFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_TR_SELECTOR, 0x40, 0xFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_FS_BASE, 0, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_GS_BASE, 0, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_TR_BASE, 0x00203000ULL, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_GDTR_BASE, 0x00204000ULL, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_IDTR_BASE, 0x00205000ULL, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_IA32_EFER, Plan->HostEfer, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_IA32_SYSENTER_CS, 0, 0xFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_IA32_SYSENTER_ESP, 0, 0xFFFFFFFFFFFFFFFFULL, 0);
    AppexBootfast3cAddField(Plan, APPEX_3C_FIELD_HOST_IA32_SYSENTER_EIP, 0, 0xFFFFFFFFFFFFFFFFULL, 0);

    Plan->HostFieldCount = Plan->FieldCount - Plan->GuestFieldCount - Plan->ControlFieldCount;

    return AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(Plan);
}

int
AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* Plan
)
{
    APPEX_BOOTFAST_3C_FIELD* cs;
    APPEX_BOOTFAST_3C_FIELD* ss;
    APPEX_BOOTFAST_3C_FIELD* tr;
    APPEX_BOOTFAST_3C_FIELD* ldtr;
    unsigned int i;

    if (Plan == 0) {
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    Plan->OverallValid = 0;
    Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_NONE;

    if (Plan->Version != APPEX_BOOTFAST_3C_MINIMAL_VMCS_VERSION ||
        Plan->Size != (unsigned int)sizeof(*Plan)) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_SIZE_VERSION;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    if (Plan->FieldCount == 0 ||
        Plan->FieldCount > APPEX_BOOTFAST_3C_MAX_FIELDS ||
        Plan->FieldCount != (Plan->GuestFieldCount + Plan->ControlFieldCount + Plan->HostFieldCount)) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_FIELD_COUNT;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    for (i = 0; i < Plan->FieldCount; ++i) {
        if (Plan->Fields[i].Required != 1 || Plan->Fields[i].Valid != 1) {
            Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_FIELD_COUNT;
            return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
        }
    }

    Plan->Cr0FixedOk = ((Plan->GuestCr0 & APPEX_3C_CR0_PE) != 0 &&
        (Plan->GuestCr0 & APPEX_3C_CR0_NE) != 0 &&
        (Plan->GuestCr0 & APPEX_3C_CR0_PG) != 0) ? 1U : 0U;
    if (Plan->Cr0FixedOk != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_CR0;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    Plan->Cr4FixedOk = ((Plan->GuestCr4 & APPEX_3C_CR4_PAE) != 0) ? 1U : 0U;
    if (Plan->Cr4FixedOk != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_CR4;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    cs = AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_CS_ACCESS_RIGHTS);
    ss = AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_SS_ACCESS_RIGHTS);
    tr = AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_TR_ACCESS_RIGHTS);
    ldtr = AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_LDTR_ACCESS_RIGHTS);
    Plan->SegmentStateOk = (cs != 0 && ss != 0 && tr != 0 && ldtr != 0 &&
        AppexBootfast3cIsPresentSegment(cs->Value) &&
        AppexBootfast3cIsCodeSegment(cs->Value) &&
        AppexBootfast3cIsPresentSegment(ss->Value) &&
        AppexBootfast3cIsDataSegment(ss->Value) &&
        AppexBootfast3cIsPresentSegment(tr->Value) &&
        !AppexBootfast3cIsUnusableSegment(tr->Value) &&
        AppexBootfast3cIsUnusableSegment(ldtr->Value)) ? 1U : 0U;
    if (Plan->SegmentStateOk != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_SEGMENTS;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    Plan->DescriptorTablesOk =
        (AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_GDTR_BASE) != 0 &&
         AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_GDTR_LIMIT) != 0 &&
         AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_IDTR_BASE) != 0 &&
         AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_IDTR_LIMIT) != 0) ? 1U : 0U;
    if (Plan->DescriptorTablesOk != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_DESCRIPTOR_TABLES;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    Plan->ActivityStateOk =
        (AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_ACTIVITY_STATE) != 0 &&
         AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_GUEST_INTERRUPTIBILITY_STATE) != 0) ? 1U : 0U;
    if (Plan->ActivityStateOk != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_ACTIVITY;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    Plan->EferOk = (Plan->GuestEfer == 0 && Plan->UsesLongMode == 0) ? 1U : 0U;
    if (Plan->EferOk != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_EFER;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    Plan->PagingStateOk = (Plan->UsesPaging == 1 && Plan->GuestCr3 != 0) ? 1U : 0U;
    if (Plan->PagingStateOk != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_PAGING;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    Plan->ControlsFixedOk =
        (AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_PIN_BASED_VM_EXEC_CONTROL) != 0 &&
         AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_CPU_BASED_VM_EXEC_CONTROL) != 0 &&
         AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_VM_EXIT_CONTROLS) != 0 &&
         AppexBootfast3cFindField(Plan, APPEX_3C_FIELD_VM_ENTRY_CONTROLS) != 0) ? 1U : 0U;
    if (Plan->ControlsFixedOk != 1) {
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_CONTROLS;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    Plan->OverallValid = 1;
    return APPEX_BOOTFAST_3C_SUCCESS;
}

int
AppexBootfast3cAuditAgainstKnownGoodReferences(
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* Plan
)
{
    if (Plan == 0) {
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    if (AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(Plan) != APPEX_BOOTFAST_3C_SUCCESS) {
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    if (Plan->GuestMode != APPEX_BOOTFAST_3C_GUEST_MODE_PROTECTED32_PAGING ||
        Plan->UsesUnrestrictedGuest != 0 ||
        Plan->UsesProtectedMode != 1 ||
        Plan->UsesPaging != 1 ||
        Plan->UsesLongMode != 0) {
        Plan->OverallValid = 0;
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_REFERENCES;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    if (Plan->GuestFieldCount != 45 ||
        Plan->ControlFieldCount != 9 ||
        Plan->HostFieldCount != 21 ||
        Plan->FieldCount != 75) {
        Plan->OverallValid = 0;
        Plan->BlockedReason = APPEX_BOOTFAST_3C_BLOCK_REFERENCES;
        return APPEX_BOOTFAST_3C_INVALID_PARAMETER;
    }

    return APPEX_BOOTFAST_3C_SUCCESS;
}
