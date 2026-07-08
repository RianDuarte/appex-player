#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _APPEX_VMX_FIELD_META {
    unsigned long long Encoding;
    const char* Name;
    unsigned int Width;
    unsigned int Category;
    unsigned int Critical;
} APPEX_VMX_FIELD_META;

typedef struct _APPEX_VMX_MSR_META {
    unsigned int Msr;
    const char* Name;
    unsigned int RequiredForVmx;
    unsigned int ReadOnly;
} APPEX_VMX_MSR_META;

typedef struct _APPEX_VMX_EXIT_REASON_META {
    unsigned int Reason;
    const char* Name;
    unsigned int ExpectedIn1Hlt;
    unsigned int FatalIfUnexpected;
} APPEX_VMX_EXIT_REASON_META;

#define APPEX_VMX_FIELD_CATEGORY_GUEST 1
#define APPEX_VMX_FIELD_CATEGORY_HOST 2
#define APPEX_VMX_FIELD_CATEGORY_CONTROL 3
#define APPEX_VMX_FIELD_CATEGORY_RO 4
#define APPEX_VMX_FIELD_CATEGORY_MSR 5

#define APPEX_VMX_WIDTH_16BIT 0
#define APPEX_VMX_WIDTH_32BIT 1
#define APPEX_VMX_WIDTH_64BIT 2
#define APPEX_VMX_WIDTH_NATURAL 3

unsigned long long
AppexVmxApplyAllowedMask(
    unsigned long long Desired,
    unsigned long long Allowed0,
    unsigned long long Allowed1);

int
AppexVmxBitIsSet64(
    unsigned long long Value,
    unsigned int Bit);

const APPEX_VMX_FIELD_META*
AppexVmxFindFieldMeta(
    unsigned long long Encoding);

const APPEX_VMX_MSR_META*
AppexVmxFindMsrMeta(
    unsigned int Msr);

const APPEX_VMX_EXIT_REASON_META*
AppexVmxFindExitReasonMeta(
    unsigned int Reason);

unsigned int
AppexVmxGetFieldMetaCount(void);

unsigned int
AppexVmxGetMsrMetaCount(void);

unsigned int
AppexVmxGetExitReasonMetaCount(void);

static const unsigned long long AppexVmxFieldEncodingGuestEsSelector = 0x00000800;
static const unsigned long long AppexVmxFieldEncodingGuestCsSelector = 0x00000802;
static const unsigned long long AppexVmxFieldEncodingGuestSsSelector = 0x00000804;
static const unsigned long long AppexVmxFieldEncodingGuestDsSelector = 0x00000806;
static const unsigned long long AppexVmxFieldEncodingGuestFsSelector = 0x00000808;
static const unsigned long long AppexVmxFieldEncodingGuestGsSelector = 0x0000080A;
static const unsigned long long AppexVmxFieldEncodingGuestLdtrSelector = 0x0000080C;
static const unsigned long long AppexVmxFieldEncodingGuestTrSelector = 0x0000080E;
static const unsigned long long AppexVmxFieldEncodingGuestEsLimit = 0x00004800;
static const unsigned long long AppexVmxFieldEncodingGuestCsLimit = 0x00004802;
static const unsigned long long AppexVmxFieldEncodingGuestSsLimit = 0x00004804;
static const unsigned long long AppexVmxFieldEncodingGuestDsLimit = 0x00004806;
static const unsigned long long AppexVmxFieldEncodingGuestFsLimit = 0x00004808;
static const unsigned long long AppexVmxFieldEncodingGuestGsLimit = 0x0000480A;
static const unsigned long long AppexVmxFieldEncodingGuestLdtrLimit = 0x0000480C;
static const unsigned long long AppexVmxFieldEncodingGuestTrLimit = 0x0000480E;
static const unsigned long long AppexVmxFieldEncodingGuestGdtrLimit = 0x00004810;
static const unsigned long long AppexVmxFieldEncodingGuestIdtrLimit = 0x00004812;
static const unsigned long long AppexVmxFieldEncodingGuestEsArBytes = 0x00004814;
static const unsigned long long AppexVmxFieldEncodingGuestCsArBytes = 0x00004816;
static const unsigned long long AppexVmxFieldEncodingGuestSsArBytes = 0x00004818;
static const unsigned long long AppexVmxFieldEncodingGuestDsArBytes = 0x0000481A;
static const unsigned long long AppexVmxFieldEncodingGuestFsArBytes = 0x0000481C;
static const unsigned long long AppexVmxFieldEncodingGuestGsArBytes = 0x0000481E;
static const unsigned long long AppexVmxFieldEncodingGuestLdtrArBytes = 0x00004820;
static const unsigned long long AppexVmxFieldEncodingGuestTrArBytes = 0x00004822;
static const unsigned long long AppexVmxFieldEncodingGuestEsBase = 0x00006806;
static const unsigned long long AppexVmxFieldEncodingGuestCsBase = 0x00006808;
static const unsigned long long AppexVmxFieldEncodingGuestSsBase = 0x0000680A;
static const unsigned long long AppexVmxFieldEncodingGuestDsBase = 0x0000680C;
static const unsigned long long AppexVmxFieldEncodingGuestFsBase = 0x0000680E;
static const unsigned long long AppexVmxFieldEncodingGuestGsBase = 0x00006810;
static const unsigned long long AppexVmxFieldEncodingGuestLdtrBase = 0x00006812;
static const unsigned long long AppexVmxFieldEncodingGuestTrBase = 0x00006814;
static const unsigned long long AppexVmxFieldEncodingGuestGdtrBase = 0x00006816;
static const unsigned long long AppexVmxFieldEncodingGuestIdtrBase = 0x00006818;
static const unsigned long long AppexVmxFieldEncodingGuestDr7 = 0x0000681A;
static const unsigned long long AppexVmxFieldEncodingGuestRsp = 0x0000681C;
static const unsigned long long AppexVmxFieldEncodingGuestRip = 0x0000681E;
static const unsigned long long AppexVmxFieldEncodingGuestRflags = 0x00006820;
static const unsigned long long AppexVmxFieldEncodingGuestCr0 = 0x00006800;
static const unsigned long long AppexVmxFieldEncodingGuestCr3 = 0x00006802;
static const unsigned long long AppexVmxFieldEncodingGuestCr4 = 0x00006804;
static const unsigned long long AppexVmxFieldEncodingGuestIa32Debugctl = 0x00002802;
static const unsigned long long AppexVmxFieldEncodingGuestIa32Pat = 0x00002804;
static const unsigned long long AppexVmxFieldEncodingGuestIa32Efer = 0x00002806;
static const unsigned long long AppexVmxFieldEncodingGuestPdpte0 = 0x0000280A;
static const unsigned long long AppexVmxFieldEncodingGuestPdpte1 = 0x0000280C;
static const unsigned long long AppexVmxFieldEncodingGuestPdpte2 = 0x0000280E;
static const unsigned long long AppexVmxFieldEncodingGuestPdpte3 = 0x00002810;
static const unsigned long long AppexVmxFieldEncodingGuestSysenterCs = 0x0000682C;
static const unsigned long long AppexVmxFieldEncodingGuestSysenterEsp = 0x00006824;
static const unsigned long long AppexVmxFieldEncodingGuestSysenterEip = 0x00006826;
static const unsigned long long AppexVmxFieldEncodingHostEsSelector = 0x00000C00;
static const unsigned long long AppexVmxFieldEncodingHostCsSelector = 0x00000C02;
static const unsigned long long AppexVmxFieldEncodingHostSsSelector = 0x00000C04;
static const unsigned long long AppexVmxFieldEncodingHostDsSelector = 0x00000C06;
static const unsigned long long AppexVmxFieldEncodingHostFsSelector = 0x00000C08;
static const unsigned long long AppexVmxFieldEncodingHostGsSelector = 0x00000C0A;
static const unsigned long long AppexVmxFieldEncodingHostTrSelector = 0x00000C0C;
static const unsigned long long AppexVmxFieldEncodingHostFsBase = 0x00006C06;
static const unsigned long long AppexVmxFieldEncodingHostGsBase = 0x00006C08;
static const unsigned long long AppexVmxFieldEncodingHostTrBase = 0x00006C0A;
static const unsigned long long AppexVmxFieldEncodingHostGdtrBase = 0x00006C0C;
static const unsigned long long AppexVmxFieldEncodingHostIdtrBase = 0x00006C0E;
static const unsigned long long AppexVmxFieldEncodingHostRsp = 0x00006C10;
static const unsigned long long AppexVmxFieldEncodingHostRip = 0x00006C12;
static const unsigned long long AppexVmxFieldEncodingHostSysenterEsp = 0x00006C14;
static const unsigned long long AppexVmxFieldEncodingHostSysenterEip = 0x00006C16;
static const unsigned long long AppexVmxFieldEncodingHostCr0 = 0x00006C00;
static const unsigned long long AppexVmxFieldEncodingHostCr3 = 0x00006C02;
static const unsigned long long AppexVmxFieldEncodingHostCr4 = 0x00006C04;
static const unsigned long long AppexVmxFieldEncodingHostIa32Pat = 0x00002C00;
static const unsigned long long AppexVmxFieldEncodingHostIa32Efer = 0x00002C02;
static const unsigned long long AppexVmxFieldEncodingVPid = 0x00000000;
static const unsigned long long AppexVmxFieldEncodingPinBasedVmExecCtrl = 0x00004000;
static const unsigned long long AppexVmxFieldEncodingCpuBasedVmExecCtrl = 0x00004002;
static const unsigned long long AppexVmxFieldEncodingExceptionBitmap = 0x0000400E;
static const unsigned long long AppexVmxFieldEncodingPageFaultErrorCodeMask = 0x00004010;
static const unsigned long long AppexVmxFieldEncodingCr0GuestHostMask = 0x00004004;
static const unsigned long long AppexVmxFieldEncodingCr4GuestHostMask = 0x00004006;
static const unsigned long long AppexVmxFieldEncodingCr0ReadShadow = 0x00004008;
static const unsigned long long AppexVmxFieldEncodingCr4ReadShadow = 0x0000400A;
static const unsigned long long AppexVmxFieldEncodingCr3TargetCount = 0x00004012;
static const unsigned long long AppexVmxFieldEncodingSecondaryCpuExecCtrl = 0x0000401E;
static const unsigned long long AppexVmxFieldEncodingVmExitControls = 0x0000400C;
static const unsigned long long AppexVmxFieldEncodingVmExitMsrStoreCount = 0x0000400E;
static const unsigned long long AppexVmxFieldEncodingVmExitMsrLoadCount = 0x00004010;
static const unsigned long long AppexVmxFieldEncodingVmEntryControls = 0x00004012;
static const unsigned long long AppexVmxFieldEncodingVmEntryMsrLoadCount = 0x00004014;
static const unsigned long long AppexVmxFieldEncodingVmEntryIntrInfoField = 0x0000401C;
static const unsigned long long AppexVmxFieldEncodingVmEntryExceptionBmp = 0x00004016;
static const unsigned long long AppexVmxFieldEncodingVmEntryInstLen = 0x0000401A;
static const unsigned long long AppexVmxFieldEncodingIoBitmapA = 0x00002000;
static const unsigned long long AppexVmxFieldEncodingIoBitmapB = 0x00002002;
static const unsigned long long AppexVmxFieldEncodingMsrBitmap = 0x00002004;
static const unsigned long long AppexVmxFieldEncodingVmExitMsrStoreAddr = 0x00002006;
static const unsigned long long AppexVmxFieldEncodingVmExitMsrLoadAddr = 0x00002008;
static const unsigned long long AppexVmxFieldEncodingVmEntryMsrLoadAddr = 0x0000200A;
static const unsigned long long AppexVmxFieldEncodingEptPointer = 0x0000201A;
static const unsigned long long AppexVmxFieldEncodingVmcsLinkPointer = 0x00002800;
static const unsigned long long AppexVmxFieldEncodingVmExitReason = 0x00004402;
static const unsigned long long AppexVmxFieldEncodingVmExitQualification = 0x00004404;
static const unsigned long long AppexVmxFieldEncodingVmExitIntrInfo = 0x00004406;
static const unsigned long long AppexVmxFieldEncodingVmExitIntrErrorCode = 0x00004408;
static const unsigned long long AppexVmxFieldEncodingVmExitInstructionLen = 0x0000440C;
static const unsigned long long AppexVmxFieldEncodingVmExitInstLen = 0x0000440C;
static const unsigned long long AppexVmxFieldEncodingVmxInstructionInfo = 0x0000440A;
static const unsigned long long AppexVmxFieldEncodingGuestPhysicalAddr = 0x00002400;
static const unsigned long long AppexVmxFieldEncodingGuestLinearAddr = 0x00002400;

#ifdef __cplusplus
}
#endif
