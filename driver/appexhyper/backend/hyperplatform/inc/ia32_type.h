// Copyright (c) 2015-2022, Satoshi Tanda. All rights reserved.
// Use of this source code is governed by a MIT-style license that can be
// found in the LICENSE file.

#pragma once

#include <ntddk.h>

enum class VmcsField : unsigned long {
    // 16-bit control fields
    kVirtualProcessorId = 0x00000000,
    kPostedInterruptNotification = 0x00000002,
    kEptpIndex = 0x00000004,

    // 16-bit guest state fields
    kGuestEsSelector = 0x00000800,
    kGuestCsSelector = 0x00000802,
    kGuestSsSelector = 0x00000804,
    kGuestDsSelector = 0x00000806,
    kGuestFsSelector = 0x00000808,
    kGuestGsSelector = 0x0000080A,
    kGuestLdtrSelector = 0x0000080C,
    kGuestTrSelector = 0x0000080E,
    kGuestInterruptStatus = 0x00000810,
    kPmlIndex = 0x00000812,

    // 16-bit host state fields
    kHostEsSelector = 0x00000C00,
    kHostCsSelector = 0x00000C02,
    kHostSsSelector = 0x00000C04,
    kHostDsSelector = 0x00000C06,
    kHostFsSelector = 0x00000C08,
    kHostGsSelector = 0x00000C0A,
    kHostTrSelector = 0x00000C0C,

    // 64-bit control fields
    kIoBitmapA = 0x00002000,
    kIoBitmapB = 0x00002002,
    kMsrBitmapAddress = 0x00002004,
    kMsrExitBitmapAddress = 0x00002006,
    kApexMsrBitmapAddressLow = 0x00002008,
    kApexMsrBitmapAddressHigh = 0x0000200A,
    kVmExitLinkPointer = 0x0000200C,
    kVmcsLinkPointer = 0x0000200E,
    kVirtualApicAddress = 0x00002010,
    kEventInjectorAddress = 0x00002012,
    kXssExitingBitmap = 0x00002014,
    kTscMultiplier = 0x00002032,

    // 64-bit read-only fields
    kGuestPhysicalAddress = 0x00002400,

    // 64-bit guest state fields
    kVmcsLinkPointerFull = 0x00002800,
    kGuestIa32DebugCtl = 0x00002802,
    kGuestIa32Pat = 0x00002804,
    kGuestIa32Efer = 0x00002806,
    kGuestIa32PerfGlobalCtl = 0x00002808,
    kGuestPdpte0 = 0x0000280A,
    kGuestPdpte1 = 0x0000280C,
    kGuestPdpte2 = 0x0000280E,
    kGuestPdpte3 = 0x00002810,
    kGuestIa32Bndcfgs = 0x00002812,

    // 64-bit host state fields
    kHostIa32Pat = 0x00002C00,
    kHostIa32Efer = 0x00002C02,
    kHostIa32PerfGlobalCtl = 0x00002C04,

    // 32-bit control fields
    kPinBasedVmExecControl = 0x00004000,
    kPrimaryProcessorBasedVmExecControl = 0x00004002,
    kExceptionBitmap = 0x00004004,
    kPageFaultErrorCodeMask = 0x00004006,
    kPageFaultErrorCodeMatch = 0x00004008,
    kCr3TargetCount = 0x0000400A,
    kVmExitControls = 0x0000400C,
    kVmEntryControls = 0x0000400E,
    kSecondaryProcessorBasedVmExecControl = 0x00004010,
    kVmEntryExceptionErrorCode = 0x00004018,
    kVmEntryInstructionLen = 0x0000401A,
    kPleGap = 0x00004012,
    kPleWindow = 0x00004014,
    kVmEntryInterruptionInformation = 0x00004016,

    // 32-bit read-only fields
    kVmInstructionError = 0x00004400,
    kVmExitReason = 0x00004402,
    kVmExitInterruptionInformation = 0x00004404,
    kVmExitInterruptionErrorCode = 0x00004406,
    kIdtVectoringInformation = 0x00004408,
    kIdtVectoringErrorCode = 0x0000440A,
    kVmExitInstructionLength = 0x0000440C,
    kVmxInstructionInfo = 0x0000440E,

    // 32-bit guest state fields
    kGuestEsLimit = 0x00004800,
    kGuestCsLimit = 0x00004802,
    kGuestSsLimit = 0x00004804,
    kGuestDsLimit = 0x00004806,
    kGuestFsLimit = 0x00004808,
    kGuestGsLimit = 0x0000480A,
    kGuestLdtrLimit = 0x0000480C,
    kGuestTrLimit = 0x0000480E,
    kGuestGdtrLimit = 0x00004810,
    kGuestIdtrLimit = 0x00004812,
    kGuestEsAccessRights = 0x00004814,
    kGuestCsAccessRights = 0x00004816,
    kGuestSsAccessRights = 0x00004818,
    kGuestDsAccessRights = 0x0000481A,
    kGuestFsAccessRights = 0x0000481C,
    kGuestGsAccessRights = 0x0000481E,
    kGuestLdtrAccessRights = 0x00004820,
    kGuestTrAccessRights = 0x00004822,
    kGuestInterruptibilityState = 0x00004824,
    kGuestActivityState = 0x00004826,
    kGuestSysenterCs = 0x0000482A,
    kVmxPreemptionTimerValue = 0x0000482E,

    // 32-bit host state fields
    kHostSysenterCs = 0x00004C00,

    // Natural-width control fields
    kCr0GuestHostMask = 0x00006000,
    kCr4GuestHostMask = 0x00006002,
    kCr0ReadShadow = 0x00006004,
    kCr4ReadShadow = 0x00006006,
    kCr3TargetValue0 = 0x00006008,
    kCr3TargetValue1 = 0x0000600A,
    kCr3TargetValue2 = 0x0000600C,
    kCr3TargetValue3 = 0x0000600E,

    // Natural-width read-only fields
    kExitQualification = 0x00006400,
    kIoRcx = 0x00006402,
    kIoRsi = 0x00006404,
    kIoRdi = 0x00006406,
    kIoRip = 0x00006408,
    kGuestLinearAddress = 0x0000640A,

    // Natural-width guest state fields
    kGuestCr0 = 0x00006800,
    kGuestCr3 = 0x00006802,
    kGuestCr4 = 0x00006804,
    kGuestEsBase = 0x00006806,
    kGuestCsBase = 0x00006808,
    kGuestSsBase = 0x0000680A,
    kGuestDsBase = 0x0000680C,
    kGuestFsBase = 0x0000680E,
    kGuestGsBase = 0x00006810,
    kGuestLdtrBase = 0x00006812,
    kGuestTrBase = 0x00006814,
    kGuestGdtrBase = 0x00006816,
    kGuestIdtrBase = 0x00006818,
    kGuestDr7 = 0x0000681A,
    kGuestRsp = 0x0000681C,
    kGuestRip = 0x0000681E,
    kGuestRflags = 0x00006820,
    kGuestPendingDebugExceptions = 0x00006822,
    kGuestSysenterEsp = 0x00006824,
    kGuestSysenterEip = 0x00006826,

    // Natural-width host state fields
    kHostCr0 = 0x00006C00,
    kHostCr3 = 0x00006C02,
    kHostCr4 = 0x00006C04,
    kHostFsBase = 0x00006C06,
    kHostGsBase = 0x00006C08,
    kHostTrBase = 0x00006C0A,
    kHostGdtrBase = 0x00006C0C,
    kHostIdtrBase = 0x00006C0E,
    kHostSysenterEsp = 0x00006C10,
    kHostSysenterEip = 0x00006C12,
    kHostRsp = 0x00006C14,
    kHostRip = 0x00006C16,
};

enum class VmxExitReason : unsigned long {
    kExceptionOrNmi = 0,
    kExternalInterrupt = 1,
    kTripleFault = 2,
    kInitEvent = 3,
    kSipi = 4,
    kIoSmih = 5,
    kSmi = 6,
    kInterruptWindow = 7,
    kNmiWindow = 8,
    kTaskSwitch = 9,
    kCpuid = 10,
    kGetsec = 11,
    kHlt = 12,
    kInvd = 13,
    kInvlpg = 14,
    kRdpmc = 15,
    kRdtsc = 16,
    kRsm = 17,
    kVmcallThreeA = 18,
    kVmclear = 19,
    kVmlaunch = 20,
    kVmptrld = 21,
    kVmptrst = 22,
    kVmread = 23,
    kVmresume = 24,
    kVmwrite = 25,
    kVmxoff = 26,
    kVmxon = 27,
    kCrAccess = 28,
    kDrAccess = 29,
    kIoInstruction = 30,
    kMsrRead = 31,
    kMsrWrite = 32,
    kInvalidGuestState = 33,
    kMsrLoadFail = 34,
    kMonitorInstruction = 39,
    kMonitorTrapFlag = 37,
    kMwaitInstruction = 36,
    kPauseInstruction = 40,
    kRdtscp = 51,
    kXsetbv = 55,
    kGdtrOrIdtrAccess = 46,
    kLdtrOrTrAccess = 47,
    kEptViolation = 48,
    kEptMisconfig = 49,
    kInvpic = 55,
    kInvept = 50,
    kInvvpid = 53,
    kInvpcid = 58,
    kPmlFull = 46,
    kVmxPreemptionTimerExpired = 52,
    kWbinvd = 54,
    kXsave = 61,
    kXrstors = 62,
};

struct EptPointer {
    ULONG64 All;
    struct {
        ULONG64 memory_type : 3;
        ULONG64 page_walk_length_minus_1 : 3;
        ULONG64 enable_access_dirty_flags : 1;
        ULONG64 reserved_1 : 5;
        ULONG64 dma_translation_available : 1;
        ULONG64 reserved_2 : 3;
        ULONG64 physical_address : 40;
        ULONG64 reserved_3 : 8;
    } Fields;
};

struct EptCommonEntry {
    ULONG64 All;
    struct {
        ULONG64 read_access : 1;
        ULONG64 write_access : 1;
        ULONG64 execute_access : 1;
        ULONG64 memory_type : 3;
        ULONG64 ignore_pat : 1;
        ULONG64 huge_page : 1;
        ULONG64 accessed : 1;
        ULONG64 dirty : 1;
        ULONG64 execute_access_for_guest_linear_addr : 4;
        ULONG64 physical_address : 36;
        ULONG64 reserved : 12;
        ULONG64 suppress_ve : 1;
        ULONG64 reserved2 : 2;
    } Fields;
};

struct EptViolationQualification {
    ULONG64 All;
    struct {
        ULONG64 read_access : 1;
        ULONG64 write_access : 1;
        ULONG64 execute_access : 1;
        ULONG64 ept_readable : 1;
        ULONG64 ept_writable : 1;
        ULONG64 ept_executable : 1;
        ULONG64 valid_guest_linear_address : 1;
        ULONG64 guest_linear_addr_read_access : 1;
        ULONG64 guest_linear_addr_write_access : 1;
        ULONG64 guest_linear_addr_execute_access : 1;
        ULONG64 reserved : 1;
        ULONG64 nmi_unblocking : 1;
        ULONG64 reserved2 : 18;
    } Fields;
};

enum class InvEptType : unsigned long {
    kSingleContextInvalidation = 1,
    kGlobalInvalidation = 2,
};

enum class InvVpidType : unsigned long {
    kIndividualAddressInvalidation = 0,
    kSingleContextInvalidation = 1,
    kAllContextInvalidation = 2,
    kSingleContextExceptGlobalInvalidation = 3,
};

struct InvEptDescriptor {
    ULONG64 eptp;
    ULONG64 reserved;
};

struct InvVpidDescriptor {
    ULONG64 vpid;
    ULONG64 reserved;
};

struct VmxPinBasedControls {
    ULONG32 All;
    struct {
        ULONG32 external_interrupt_exiting : 1;
        ULONG32 nm_interrupt_exiting : 1;
        ULONG32 virtual_nmis : 1;
        ULONG32 activate_vmx_preemption_timer : 1;
        ULONG32 process_posted_interrupts : 1;
        ULONG32 reserved : 27;
    } Fields;
};

struct VmxProcessorBasedControls {
    ULONG32 All;
    struct {
        ULONG32 interrupt_window_exiting : 1;
        ULONG32 tsc_offsetting : 1;
        ULONG32 hlt_exiting : 1;
        ULONG32 invlpg_exiting : 1;
        ULONG32 mwait_exiting : 1;
        ULONG32 rdpmc_exiting : 1;
        ULONG32 rdtsc_exiting : 1;
        ULONG32 cr3_load_exiting : 1;
        ULONG32 cr3_store_exiting : 1;
        ULONG32 activate_tertiary_controls : 1;
        ULONG32 cr8_load_exiting : 1;
        ULONG32 cr8_store_exiting : 1;
        ULONG32 use_tpr_shadow : 1;
        ULONG32 nmi_window_exiting : 1;
        ULONG32 mov_dr_exiting : 1;
        ULONG32 unconditional_io_exiting : 1;
        ULONG32 use_io_bitmaps : 1;
        ULONG32 monitor_trap_flag : 1;
        ULONG32 use_msr_bitmaps : 1;
        ULONG32 monitor_exiting : 1;
        ULONG32 pause_exiting : 1;
        ULONG32 activate_secondary_controls : 1;
        ULONG32 reserved : 11;
    } Fields;
};

struct VmxSecondaryProcessorBasedControls {
    ULONG32 All;
    struct {
        ULONG32 virtualize_apic_accesses : 1;
        ULONG32 enable_ept : 1;
        ULONG32 descriptor_table_exiting : 1;
        ULONG32 enable_rdtscp : 1;
        ULONG32 virtualize_x2apic_mode : 1;
        ULONG32 enable_vpid : 1;
        ULONG32 wbinvd_exiting : 1;
        ULONG32 unrestricted_guest : 1;
        ULONG32 apic_register_virtualization : 1;
        ULONG32 virtual_interrupt_delivery : 1;
        ULONG32 pause_loop_exiting : 1;
        ULONG32 rdrand_exiting : 1;
        ULONG32 enable_invpcid : 1;
        ULONG32 enable_vm_functions : 1;
        ULONG32 vmcs_shadowing : 1;
        ULONG32 rdseed_exiting : 1;
        ULONG32 enable_pml : 1;
        ULONG32 use_virtual_interrupt_delivery : 1;
        ULONG32 enable_xsaves_xrstors : 1;
        ULONG32 use_tsc_scaling : 1;
        ULONG32 reserved : 12;
    } Fields;
};

struct VmxVmExitControls {
    ULONG32 All;
    struct {
        ULONG32 save_debug_controls : 1;
        ULONG32 host_address_space_size : 1;
        ULONG32 load_ia32_perf_global_ctl : 1;
        ULONG32 acknowledge_interrupt_on_exit : 1;
        ULONG32 save_ia32_pat : 1;
        ULONG32 load_ia32_pat : 1;
        ULONG32 save_ia32_efer : 1;
        ULONG32 load_ia32_efer : 1;
        ULONG32 save_vmx_preemption_timer_value : 1;
        ULONG32 clear_ia32_bndcfgs : 1;
        ULONG32 conceal_vmx_from_pt : 1;
        ULONG32 reserved : 21;
    } Fields;
};

struct VmxVmEntryControls {
    ULONG32 All;
    struct {
        ULONG32 load_debug_controls : 1;
        ULONG32 ia_32e_mode_guest : 1;
        ULONG32 entry_to_smm : 1;
        ULONG32 deactivate_dual_monitor_treatment : 1;
        ULONG32 reserved1 : 1;
        ULONG32 load_ia32_perf_global_ctl : 1;
        ULONG32 load_ia32_pat : 1;
        ULONG32 load_ia32_efer : 1;
        ULONG32 load_ia32_bndcfgs : 1;
        ULONG32 conceal_vmx_from_pt : 1;
        ULONG32 reserved2 : 22;
    } Fields;
};

enum class Msr : unsigned long {
    kIa32ApicBase = 0x0000001B,
    kIa32FeatureControl = 0x0000003A,
    kIa32SysenterCs = 0x00000174,
    kIa32SysenterEsp = 0x00000175,
    kIa32SysenterEip = 0x00000176,
    kIa32DebugCtl = 0x000001D9,
    kIa32Pat = 0x00000277,
    kIa32Efer = 0xC0000080,
    kIa32Star = 0xC0000081,
    kIa32Lstar = 0xC0000082,
    kIa32Cstar = 0xC0000083,
    kIa32Fmask = 0xC0000084,
    kIa32FsBase = 0xC0000100,
    kIa32GsBase = 0xC0000101,
    kIa32KernelGsBase = 0xC0000102,
    kIa32TscAux = 0xC0000103,
    kIa32Bndcfgs = 0x00000D90,
    kIa32VmxBasic = 0x00000480,
    kIa32VmxPinbasedCtls = 0x00000481,
    kIa32VmxProcbasedCtls = 0x00000482,
    kIa32VmxExitCtls = 0x00000483,
    kIa32VmxEntryCtls = 0x00000484,
    kIa32VmxMisc = 0x00000485,
    kIa32VmxCr0Fixed0 = 0x00000486,
    kIa32VmxCr0Fixed1 = 0x00000487,
    kIa32VmxCr4Fixed0 = 0x00000488,
    kIa32VmxCr4Fixed1 = 0x00000489,
    kIa32VmxVmcsEnum = 0x0000048A,
    kIa32VmxProcbasedCtls2 = 0x0000048B,
    kIa32VmxEptVpidCap = 0x0000048C,
    kIa32VmxTruePinbasedCtls = 0x0000048D,
    kIa32VmxTrueProcbasedCtls = 0x0000048E,
    kIa32VmxTrueExitCtls = 0x0000048F,
    kIa32VmxTrueEntryCtls = 0x00000490,
    kIa32PerfGlobalCtl = 0x0000038F,
};

enum class memory_type : unsigned char {
    kUncacheable = 0,
    kWriteCombining = 1,
    kWriteThrough = 4,
    kWriteProtected = 5,
    kWriteBack = 6,
    kUncached = 7,
};

union Ia32FeatureControlMsr {
    ULONG64 all;
    struct {
        ULONG64 lock : 1;
        ULONG64 enable_smx : 1;
        ULONG64 enable_vmxon : 1;
        ULONG64 reserved1 : 5;
        ULONG64 enable_local_senter : 1;
        ULONG64 enable_global_senter : 1;
        ULONG64 reserved2 : 2;
        ULONG64 enable_sw_smi_senter_wake : 8;
        ULONG64 reserved3 : 44;
    } fields;
};

union Ia32VmxBasicMsr {
    ULONG64 all;
    struct {
        ULONG64 revision_identifier : 31;
        ULONG64 reserved1 : 1;
        ULONG64 region_size : 12;
        ULONG64 reserved2 : 4;
        ULONG64 memory_type : 4;
        ULONG64 vm_exit_report : 1;
        ULONG64 vmx_capability_hint : 1;
        ULONG64 reserved3 : 10;
    } fields;
};

constexpr ULONG32 kExceptionBitPF = (1 << 14);
constexpr ULONG32 kExceptionBitBP = (1 << 3);
constexpr ULONG32 kExceptionBitGP = (1 << 13);

struct SegmentDescriptor {
    USHORT limit_0_15;
    USHORT base_0_15;
    UCHAR base_16_23;
    union {
        UCHAR All;
        struct {
            UCHAR type : 4;
            UCHAR descriptor_type : 1;
            UCHAR dpl : 2;
            UCHAR present : 1;
        } Bits;
        struct {
            UCHAR type : 4;
            UCHAR descriptor_type : 1;
            UCHAR dpl : 2;
            UCHAR present : 1;
            UCHAR limit_16_19 : 4;
            UCHAR available : 1;
            UCHAR long_mode : 1;
            UCHAR default_big : 1;
            UCHAR granularity : 1;
        } HighBits;
    } access;
    UCHAR base_24_31;
};

#pragma pack(push, 1)
struct Gdtr {
    USHORT limit;
    ULONG64 base;
};

struct Idtr {
    USHORT limit;
    ULONG64 base;
};
#pragma pack(pop)

static_assert(sizeof(Gdtr) == 10, "Gdtr must be exactly 10 bytes to match SGDT output");
static_assert(sizeof(Idtr) == 10, "Idtr must be exactly 10 bytes to match SIDT output");

union Cr0 {
    ULONG_PTR all;
    struct {
        unsigned pe : 1;
        unsigned mp : 1;
        unsigned em : 1;
        unsigned ts : 1;
        unsigned et : 1;
        unsigned ne : 1;
        unsigned reserved1 : 10;
        unsigned wp : 1;
        unsigned reserved2 : 1;
        unsigned am : 1;
        unsigned reserved3 : 10;
        unsigned nw : 1;
        unsigned cd : 1;
        unsigned pg : 1;
    } fields;
};

union Cr4 {
    ULONG_PTR all;
    struct {
        unsigned vme : 1;
        unsigned pvi : 1;
        unsigned tsd : 1;
        unsigned de : 1;
        unsigned pse : 1;
        unsigned pae : 1;
        unsigned mce : 1;
        unsigned pge : 1;
        unsigned pce : 1;
        unsigned osfxsr : 1;
        unsigned osxmmexcpt : 1;
        unsigned reserved1 : 2;
        unsigned vmxe : 1;
        unsigned smxe : 1;
        unsigned reserved2 : 2;
        unsigned pcide : 1;
        unsigned osxsave : 1;
        unsigned reserved3 : 1;
        unsigned smep : 1;
        unsigned smap : 1;
        unsigned reserved4 : 10;
    } fields;
};

union CpuFeaturesEcx {
    ULONG32 all;
    struct {
        ULONG32 sse3 : 1;
        ULONG32 pclmulqdq : 1;
        ULONG32 dtes64 : 1;
        ULONG32 monitor : 1;
        ULONG32 ds_cpl : 1;
        ULONG32 vmx : 1;
        ULONG32 smx : 1;
        ULONG32 est : 1;
        ULONG32 tm2 : 1;
        ULONG32 ssse3 : 1;
        ULONG32 cid : 1;
        ULONG32 sdbg : 1;
        ULONG32 fma : 1;
        ULONG32 cx16 : 1;
        ULONG32 xtpr : 1;
        ULONG32 pdcm : 1;
        ULONG32 reserved : 1;
        ULONG32 pcid : 1;
        ULONG32 dca : 1;
        ULONG32 sse4_1 : 1;
        ULONG32 sse4_2 : 1;
        ULONG32 x2_apic : 1;
        ULONG32 movbe : 1;
        ULONG32 popcnt : 1;
        ULONG32 reserved3 : 1;
        ULONG32 aes : 1;
        ULONG32 xsave : 1;
        ULONG32 osxsave : 1;
        ULONG32 avx : 1;
        ULONG32 f16c : 1;
        ULONG32 rdrand : 1;
        ULONG32 not_used : 1;
    } fields;
};

union MovDrQualification {
    ULONG_PTR all;
    struct {
        ULONG_PTR debugl_register : 3;
        ULONG_PTR reserved1 : 1;
        ULONG_PTR direction : 1;
        ULONG_PTR reserved2 : 3;
        ULONG_PTR gp_register : 4;
        ULONG_PTR reserved3 : 20;
        ULONG_PTR reserved4 : 32;
    } fields;
};
