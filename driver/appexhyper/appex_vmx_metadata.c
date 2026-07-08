#include "inc/appex_vmx_metadata.h"

unsigned long long
AppexVmxApplyAllowedMask(
    unsigned long long Desired,
    unsigned long long Allowed0,
    unsigned long long Allowed1)
{
    return (Desired & Allowed1) | Allowed0;
}

int
AppexVmxBitIsSet64(
    unsigned long long Value,
    unsigned int Bit)
{
    if (Bit >= 64) return 0;
    return (Value >> Bit) & 1;
}

static const APPEX_VMX_FIELD_META g_AppexVmxFieldMeta[] = {
    { 0x00000000, "VPID", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00000002, "PostedIntrNotifyVector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00000004, "EptpIndex", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00000800, "GuestEsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00000802, "GuestCsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00000804, "GuestSsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00000806, "GuestDsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00000808, "GuestFsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x0000080A, "GuestGsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x0000080C, "GuestLdtrSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x0000080E, "GuestTrSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00000C00, "HostEsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00000C02, "HostCsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00000C04, "HostSsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00000C06, "HostDsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00000C08, "HostFsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00000C0A, "HostGsSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00000C0C, "HostTrSelector", APPEX_VMX_WIDTH_16BIT, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00002000, "IoBitmapA", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00002002, "IoBitmapB", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00002004, "MsrBitmap", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00002006, "VmExitMsrStoreAddr", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00002008, "VmExitMsrLoadAddr", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x0000200A, "VmEntryMsrLoadAddr", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x0000200C, "ExecutiveVmcsPointer", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x0000201A, "EptPointer", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00002400, "GuestPhysicalAddress", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_RO, 1 },
    { 0x00002400, "GuestLinearAddress", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_RO, 1 },
    { 0x00002800, "VmcsLinkPointer", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00002802, "GuestIa32Debugctl", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00002804, "GuestIa32Pat", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00002806, "GuestIa32Efer", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x0000280A, "GuestPdpte0", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000280C, "GuestPdpt1", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000280E, "GuestPdpt2", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00002810, "GuestPdpt3", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00002C00, "HostIa32Pat", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_HOST, 0 },
    { 0x00002C02, "HostIa32Efer", APPEX_VMX_WIDTH_64BIT, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00004000, "PinBasedVmExecCtrl", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00004002, "CpuBasedVmExecCtrl", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00004004, "Cr0GuestHostMask", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00004006, "Cr4GuestHostMask", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00004008, "Cr0ReadShadow", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x0000400A, "Cr4ReadShadow", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x0000400C, "VmExitControls", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x0000400E, "VmExitMsrStoreCount", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x0000400E, "ExceptionBitmap", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00004010, "PageFaultErrorCodeMask", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00004010, "VmExitMsrLoadCount", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00004012, "VmEntryControls", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00004012, "Cr3TargetCount", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00004014, "Cr3TargetValue0", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00004016, "Cr3TargetValue1", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x00004018, "Cr3TargetValue2", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x0000401A, "Cr3TargetValue3", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x0000401C, "VmEntryIntrInfoField", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x0000401E, "SecondaryCpuExecCtrl", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00004016, "VmEntryExceptionBmp", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 0 },
    { 0x0000401A, "VmEntryInstLen", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_CONTROL, 1 },
    { 0x00004402, "VmExitReason", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_RO, 1 },
    { 0x00004404, "VmExitQualification", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_RO, 1 },
    { 0x00004406, "VmExitIntrInfo", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_RO, 0 },
    { 0x00004408, "VmExitIntrErrorCode", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_RO, 0 },
    { 0x0000440A, "VmxInstructionInfo", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_RO, 0 },
    { 0x0000440C, "VmExitInstructionLen", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_RO, 1 },
    { 0x00004800, "GuestEsLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004802, "GuestCsLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004804, "GuestSsLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004806, "GuestDsLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004808, "GuestFsLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000480A, "GuestGsLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000480C, "GuestLdtrLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000480E, "GuestTrLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004810, "GuestGdtrLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004812, "GuestIdtrLimit", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004814, "GuestEsArBytes", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004816, "GuestCsArBytes", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00004818, "GuestSsArBytes", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000481A, "GuestDsArBytes", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000481C, "GuestFsArBytes", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000481E, "GuestGsArBytes", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004820, "GuestLdtrArBytes", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00004822, "GuestTrArBytes", APPEX_VMX_WIDTH_32BIT, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00006800, "GuestCr0", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006802, "GuestCr3", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006804, "GuestCr4", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006806, "GuestEsBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006808, "GuestCsBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x0000680A, "GuestSsBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x0000680C, "GuestDsBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x0000680E, "GuestFsBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006810, "GuestGsBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006812, "GuestLdtrBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006814, "GuestTrBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006816, "GuestGdtrBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006818, "GuestIdtrBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x0000681A, "GuestDr7", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000681C, "GuestRsp", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x0000681E, "GuestRip", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006820, "GuestRflags", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 1 },
    { 0x00006822, "GuestPendingDbgExceptions", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00006824, "GuestSysenterEsp", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00006826, "GuestSysenterEip", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x0000682C, "GuestSysenterCs", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_GUEST, 0 },
    { 0x00006C00, "HostCr0", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C02, "HostCr3", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C04, "HostCr4", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C06, "HostFsBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C08, "HostGsBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C0A, "HostTrBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C0C, "HostGdtrBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C0E, "HostIdtrBase", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C10, "HostRsp", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C12, "HostRip", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 1 },
    { 0x00006C14, "HostSysenterEsp", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 0 },
    { 0x00006C16, "HostSysenterEip", APPEX_VMX_WIDTH_NATURAL, APPEX_VMX_FIELD_CATEGORY_HOST, 0 },
};

static const APPEX_VMX_MSR_META g_AppexVmxMsrMeta[] = {
    { 0x0480, "IA32_VMX_BASIC", 1, 1 },
    { 0x0481, "IA32_VMX_PINBASED_CTLS", 1, 1 },
    { 0x0482, "IA32_VMX_PROCBASED_CTLS", 1, 1 },
    { 0x0483, "IA32_VMX_EXIT_CTLS", 1, 1 },
    { 0x0484, "IA32_VMX_ENTRY_CTLS", 1, 1 },
    { 0x0485, "IA32_VMX_MISC", 1, 1 },
    { 0x0486, "IA32_VMX_CR0_FIXED0", 1, 1 },
    { 0x0487, "IA32_VMX_CR0_FIXED1", 1, 1 },
    { 0x0488, "IA32_VMX_CR4_FIXED0", 1, 1 },
    { 0x0489, "IA32_VMX_CR4_FIXED1", 1, 1 },
    { 0x048A, "IA32_VMX_VMCS_ENUM", 1, 1 },
    { 0x048B, "IA32_VMX_PROCBASED_CTLS2", 1, 1 },
    { 0x048C, "IA32_VMX_EPT_VPID_CAP", 1, 1 },
    { 0x048D, "IA32_VMX_TRUE_PINBASED_CTLS", 1, 1 },
    { 0x048E, "IA32_VMX_TRUE_PROCBASED_CTLS", 1, 1 },
    { 0x048F, "IA32_VMX_TRUE_EXIT_CTLS", 1, 1 },
    { 0x0490, "IA32_VMX_TRUE_ENTRY_CTLS", 1, 1 },
    { 0x0491, "IA32_VMX_VMFUNC", 1, 1 },
    { 0x003A, "IA32_FEATURE_CONTROL", 1, 0 },
    { 0x001B, "IA32_APIC_BASE", 0, 0 },
    { 0x01D9, "IA32_DEBUGCTL", 0, 0 },
    { 0x0122, "IA32_TM2_CTLS", 0, 0 },
    { 0x01A0, "IA32_MISC_ENABLE", 0, 0 },
    { 0x0277, "IA32_PAT", 0, 0 },
    { 0x0174, "IA32_SYSENTER_CS", 0, 0 },
    { 0x0175, "IA32_SYSENTER_ESP", 0, 0 },
    { 0x0176, "IA32_SYSENTER_EIP", 0, 0 },
    { 0xC0000080, "IA32_EFER", 0, 0 },
    { 0xC0000081, "IA32_STAR", 0, 0 },
    { 0xC0000082, "IA32_LSTAR", 0, 0 },
    { 0xC0000083, "IA32_CSTAR", 0, 0 },
    { 0xC0000084, "IA32_SFMASK", 0, 0 },
    { 0xC0000100, "IA32_FS_BASE", 0, 0 },
    { 0xC0000101, "IA32_GS_BASE", 0, 0 },
    { 0xC0000102, "IA32_KERNEL_GS_BASE", 0, 0 },
};

static const APPEX_VMX_EXIT_REASON_META g_AppexVmxExitReasonMeta[] = {
    { 0, "ExceptionOrNmi", 1, 0 },
    { 1, "ExternalInterrupt", 0, 0 },
    { 2, "TripleFault", 0, 1 },
    { 3, "InitEvent", 0, 0 },
    { 4, "StartupIpi", 0, 0 },
    { 5, "IoSmmi", 0, 0 },
    { 6, "OtherSmi", 0, 0 },
    { 7, "InterruptWindow", 0, 0 },
    { 8, "NmiWindow", 0, 0 },
    { 9, "TaskSwitch", 0, 0 },
    { 10, "Cpuid", 1, 0 },
    { 11, "Getsec", 0, 0 },
    { 12, "Hlt", 1, 0 },
    { 13, "Invd", 0, 0 },
    { 14, "Invlpg", 0, 0 },
    { 15, "Rdpmc", 0, 0 },
    { 16, "Rdtsc", 0, 0 },
    { 17, "Rsm", 0, 0 },
    { 18, "Vmcall", 1, 0 },
    { 19, "Vmclear", 0, 0 },
    { 20, "Vmlaunch", 1, 0 },
    { 21, "Vmptrld", 0, 0 },
    { 22, "Vmptrst", 0, 0 },
    { 23, "Vmread", 0, 0 },
    { 24, "Vmresume", 1, 0 },
    { 25, "Vmwrite", 0, 0 },
    { 26, "Vmoff", 0, 0 },
    { 27, "Vmon", 0, 0 },
    { 28, "CrAccess", 1, 0 },
    { 29, "DrAccess", 0, 0 },
    { 30, "IoInstruction", 1, 0 },
    { 31, "MsrRead", 1, 0 },
    { 32, "MsrWrite", 1, 0 },
    { 33, "InvalidGuestState", 0, 1 },
    { 34, "MsrLoadFail", 0, 1 },
    { 36, "Mwait", 0, 0 },
    { 37, "MonitorTrapFlag", 0, 0 },
    { 38, "Monitor", 0, 0 },
    { 39, "Pause", 0, 0 },
    { 40, "MceDuringVmEntry", 0, 1 },
    { 41, "TprBelowThreshold", 0, 0 },
    { 42, "ApicAccess", 0, 0 },
    { 43, "VirtualizedEoi", 0, 0 },
    { 44, "GdescAccess", 0, 0 },
    { 45, "ApicWrite", 0, 0 },
    { 46, "GdtrOrIdtrAccess", 0, 0 },
    { 47, "LdtrOrTrAccess", 0, 0 },
    { 48, "EptViolation", 1, 0 },
    { 49, "EptMisconfig", 0, 1 },
    { 50, "Invept", 0, 0 },
    { 51, "Rdtscp", 0, 0 },
    { 52, "VmxPreemptionTimerExpired", 0, 0 },
    { 53, "Invpcid", 0, 0 },
    { 54, "Invvpid", 0, 0 },
    { 55, "PmlFull", 0, 0 },
    { 56, "Xsaves", 0, 0 },
    { 57, "Xrstors", 0, 0 },
    { 58, "SppRelatedEvent", 0, 0 },
    { 59, "UmWait", 0, 0 },
    { 60, "UmiRet", 0, 0 },
    { 61, "Encls", 0, 0 },
};

const APPEX_VMX_FIELD_META*
AppexVmxFindFieldMeta(
    unsigned long long Encoding)
{
    unsigned int count = sizeof(g_AppexVmxFieldMeta) / sizeof(g_AppexVmxFieldMeta[0]);
    for (unsigned int i = 0; i < count; i++) {
        if (g_AppexVmxFieldMeta[i].Encoding == Encoding) {
            return &g_AppexVmxFieldMeta[i];
        }
    }
    return 0;
}

const APPEX_VMX_MSR_META*
AppexVmxFindMsrMeta(
    unsigned int Msr)
{
    unsigned int count = sizeof(g_AppexVmxMsrMeta) / sizeof(g_AppexVmxMsrMeta[0]);
    for (unsigned int i = 0; i < count; i++) {
        if (g_AppexVmxMsrMeta[i].Msr == Msr) {
            return &g_AppexVmxMsrMeta[i];
        }
    }
    return 0;
}

const APPEX_VMX_EXIT_REASON_META*
AppexVmxFindExitReasonMeta(
    unsigned int Reason)
{
    unsigned int count = sizeof(g_AppexVmxExitReasonMeta) / sizeof(g_AppexVmxExitReasonMeta[0]);
    for (unsigned int i = 0; i < count; i++) {
        if (g_AppexVmxExitReasonMeta[i].Reason == Reason) {
            return &g_AppexVmxExitReasonMeta[i];
        }
    }
    return 0;
}

unsigned int
AppexVmxGetFieldMetaCount(void)
{
    return sizeof(g_AppexVmxFieldMeta) / sizeof(g_AppexVmxFieldMeta[0]);
}

unsigned int
AppexVmxGetMsrMetaCount(void)
{
    return sizeof(g_AppexVmxMsrMeta) / sizeof(g_AppexVmxMsrMeta[0]);
}

unsigned int
AppexVmxGetExitReasonMetaCount(void)
{
    return sizeof(g_AppexVmxExitReasonMeta) / sizeof(g_AppexVmxExitReasonMeta[0]);
}
