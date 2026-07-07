#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_BOOTFAST_3C_MINIMAL_VMCS_VERSION 1U
#define APPEX_BOOTFAST_3C_MAX_FIELDS 96U

#define APPEX_BOOTFAST_3C_GUEST_MODE_PENDING 0U
#define APPEX_BOOTFAST_3C_GUEST_MODE_PROTECTED32_PAGING 1U
#define APPEX_BOOTFAST_3C_GUEST_MODE_UNRESTRICTED 2U

#define APPEX_BOOTFAST_3C_BLOCK_NONE 0U
#define APPEX_BOOTFAST_3C_BLOCK_NULL_PLAN 1U
#define APPEX_BOOTFAST_3C_BLOCK_SIZE_VERSION 2U
#define APPEX_BOOTFAST_3C_BLOCK_FIELD_COUNT 3U
#define APPEX_BOOTFAST_3C_BLOCK_CR0 4U
#define APPEX_BOOTFAST_3C_BLOCK_CR4 5U
#define APPEX_BOOTFAST_3C_BLOCK_SEGMENTS 6U
#define APPEX_BOOTFAST_3C_BLOCK_DESCRIPTOR_TABLES 7U
#define APPEX_BOOTFAST_3C_BLOCK_ACTIVITY 8U
#define APPEX_BOOTFAST_3C_BLOCK_EFER 9U
#define APPEX_BOOTFAST_3C_BLOCK_PAGING 10U
#define APPEX_BOOTFAST_3C_BLOCK_CONTROLS 11U
#define APPEX_BOOTFAST_3C_BLOCK_REFERENCES 12U

typedef struct _APPEX_BOOTFAST_3C_FIELD {
    unsigned long long Encoding;
    unsigned long long Value;
    unsigned long long Mask;
    unsigned int Required;
    unsigned int ExactCompare;
    unsigned int Valid;
    unsigned int Reserved;
} APPEX_BOOTFAST_3C_FIELD;

typedef struct _APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN {
    unsigned int Version;
    unsigned int Size;

    unsigned int GuestMode;
    unsigned int UsesUnrestrictedGuest;
    unsigned int UsesProtectedMode;
    unsigned int UsesPaging;
    unsigned int UsesLongMode;

    unsigned int FieldCount;
    unsigned int GuestFieldCount;
    unsigned int HostFieldCount;
    unsigned int ControlFieldCount;

    unsigned int Cr0FixedOk;
    unsigned int Cr4FixedOk;
    unsigned int ControlsFixedOk;
    unsigned int SegmentStateOk;
    unsigned int DescriptorTablesOk;
    unsigned int ActivityStateOk;
    unsigned int EferOk;
    unsigned int PagingStateOk;

    unsigned int OverallValid;
    unsigned int BlockedReason;

    unsigned long long GuestCr0;
    unsigned long long GuestCr3;
    unsigned long long GuestCr4;
    unsigned long long GuestRip;
    unsigned long long GuestRsp;
    unsigned long long GuestRflags;
    unsigned long long GuestEfer;

    unsigned long long HostCr0;
    unsigned long long HostCr3;
    unsigned long long HostCr4;
    unsigned long long HostRsp;
    unsigned long long HostRip;
    unsigned long long HostEfer;

    APPEX_BOOTFAST_3C_FIELD Fields[96];
} APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN;

int
AppexBootfast3cBuildKnownGoodMinimalVmcsPlan(
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* Plan
);

int
AppexBootfast3cValidateKnownGoodMinimalVmcsPlan(
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* Plan
);

int
AppexBootfast3cAuditAgainstKnownGoodReferences(
    APPEX_BOOTFAST_3C_MINIMAL_VMCS_PLAN* Plan
);

#ifdef __cplusplus
}
#endif
