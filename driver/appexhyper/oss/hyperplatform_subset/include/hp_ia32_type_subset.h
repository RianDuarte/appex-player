// Copyright (c) 2015-2019, Satoshi Tanda. All rights reserved.
// Use of this source code is governed by a MIT-style license that can be
// found in the LICENSE file.
//
// Derivative subset from HyperPlatform ia32_type.h for APPEXHyper offline
// definitions. Upstream preserved at third_party/hyperplatform/upstream/.
// This file contains ONLY definitions — no executable runtime code.

#ifndef APPEX_HP_IA32_TYPE_SUBSET_H_
#define APPEX_HP_IA32_TYPE_SUBSET_H_

#include <ntddk.h>

static constexpr SIZE_T kVmxMaxVmcsSize = 4096;
static constexpr ULONG32 kHyperVCpuidInterface = 0x40000001;

union FlagRegister {
  ULONG_PTR all;
  struct {
    ULONG_PTR cf : 1;
    ULONG_PTR reserved1 : 1;
    ULONG_PTR pf : 1;
    ULONG_PTR reserved2 : 1;
    ULONG_PTR af : 1;
    ULONG_PTR reserved3 : 1;
    ULONG_PTR zf : 1;
    ULONG_PTR sf : 1;
    ULONG_PTR tf : 1;
    ULONG_PTR intf : 1;
    ULONG_PTR df : 1;
    ULONG_PTR of : 1;
    ULONG_PTR iopl : 2;
    ULONG_PTR nt : 1;
    ULONG_PTR reserved4 : 1;
    ULONG_PTR rf : 1;
    ULONG_PTR vm : 1;
    ULONG_PTR ac : 1;
    ULONG_PTR vif : 1;
    ULONG_PTR vip : 1;
    ULONG_PTR id : 1;
    ULONG_PTR reserved5 : 10;
  } fields;
};

struct GpRegistersX64 {
  ULONG_PTR r15;
  ULONG_PTR r14;
  ULONG_PTR r13;
  ULONG_PTR r12;
  ULONG_PTR r11;
  ULONG_PTR r10;
  ULONG_PTR r9;
  ULONG_PTR r8;
  ULONG_PTR di;
  ULONG_PTR si;
  ULONG_PTR bp;
  ULONG_PTR sp;
  ULONG_PTR bx;
  ULONG_PTR dx;
  ULONG_PTR cx;
  ULONG_PTR ax;
};

struct GpRegistersX86 {
  ULONG_PTR di;
  ULONG_PTR si;
  ULONG_PTR bp;
  ULONG_PTR sp;
  ULONG_PTR bx;
  ULONG_PTR dx;
  ULONG_PTR cx;
  ULONG_PTR ax;
};

enum class Msr : ULONG32 {
  kIa32ApicBase = 0x1B,
  kIa32Debugctl = 0x1D9,
  kIa32FeatureControl = 0x3A,
  kIa32VmxBasic = 0x480,
  kIa32VmxPinbasedCtls = 0x481,
  kIa32VmxProcbasedCtls = 0x482,
  kIa32VmxExitCtls = 0x483,
  kIa32VmxEntryCtls = 0x484,
  kIa32VmxMisc = 0x485,
  kIa32VmxCr0Fixed0 = 0x486,
  kIa32VmxCr0Fixed1 = 0x487,
  kIa32VmxCr4Fixed0 = 0x488,
  kIa32VmxCr4Fixed1 = 0x489,
  kIa32VmxVmcsEnum = 0x48A,
  kIa32VmxProcbasedCtls2 = 0x48B,
  kIa32VmxEptVpidCap = 0x48C,
  kIa32VmxTruePinbasedCtls = 0x48D,
  kIa32VmxTrueProcbasedCtls = 0x48E,
  kIa32VmxTrueExitCtls = 0x48F,
  kIa32VmxTrueEntryCtls = 0x490,
  kIa32VmxVmfunc = 0x491,
  kIa32GsBase = 0xC0000101,
  kIa32FsBase = 0xC0000100,
  kIa32Efer = 0xC0000080,
  kIa32Star = 0xC0000081,
  kIa32Lstar = 0xC0000082,
  kIa32Cstar = 0xC0000083,
  kIa32SFmask = 0xC0000084,
  kIa32KernelGsBase = 0xC0000102,
  kIa32Tm2Ctls = 0x122,
  kIa32MiscEnable = 0x1A0,
  kIa32Pat = 0x277,
  kIa32SysenterCs = 0x174,
  kIa32SysenterEsp = 0x175,
  kIa32SysenterEip = 0x176,
};

enum class VmcsField : ULONG32 {
  kVirtualProcessorId = 0x00000000,
  kPostedIntrNotifyVector = 0x00000002,
  kEptpIndex = 0x00000004,
  kGuestEsSelector = 0x00000800,
  kGuestCsSelector = 0x00000802,
  kGuestSsSelector = 0x00000804,
  kGuestDsSelector = 0x00000806,
  kGuestFsSelector = 0x00000808,
  kGuestGsSelector = 0x0000080A,
  kGuestLdtrSelector = 0x0000080C,
  kGuestTrSelector = 0x0000080E,
  kHostEsSelector = 0x00000C00,
  kHostCsSelector = 0x00000C02,
  kHostSsSelector = 0x00000C04,
  kHostDsSelector = 0x00000C06,
  kHostFsSelector = 0x00000C08,
  kHostGsSelector = 0x00000C0A,
  kHostTrSelector = 0x00000C0C,
  kIoBitmapA = 0x00002000,
  kIoBitmapB = 0x00002002,
  kMsrBitmaps = 0x00002004,
  kVmExitMsrStoreAddr = 0x00002006,
  kVmExitMsrLoadAddr = 0x00002008,
  kVmEntryMsrLoadAddr = 0x0000200A,
  kExecutiveVmcsPointer = 0x0000200C,
  kPleGap = 0x00002010,
  kPleWindow = 0x00002012,
  kVmcsLinkPointer = 0x00002800,
  kGuestIa32Debugctl = 0x00002802,
  kGuestIa32Pat = 0x00002804,
  kGuestIa32Efer = 0x00002806,
  kGuestPdpte0 = 0x0000280A,
  kGuestPdptr1 = 0x0000280C,
  kGuestPdptr2 = 0x0000280E,
  kGuestPdptr3 = 0x00002810,
  kHostIa32Pat = 0x00002C00,
  kHostIa32Efer = 0x00002C02,
  kPinBasedCtls = 0x00004000,
  kPrimaryProcessorBasedCtls = 0x00004002,
  kVmExitCtls = 0x0000400C,
  kVmEntryCtls = 0x00004012,
  kSecondaryProcessorBasedCtls = 0x0000401E,
  kVmEntryExceptionBmp = 0x00004016,
  kVmEntryInstLen = 0x0000401A,
  kVmEntryIntrInfoField = 0x0000401C,
  kCr0GuestHostMask = 0x00004004,
  kCr4GuestHostMask = 0x00004006,
  kCr0ReadShadow = 0x00004008,
  kCr4ReadShadow = 0x0000400A,
  kExceptionBitmap = 0x0000400E,
  kPageFaultErrorCodeMask = 0x00004010,
  kCr3TargetCount = 0x00004012,
  kVmExitCtls2 = 0x0000401C,
  kCr3TargetValue0 = 0x00004014,
  kCr3TargetValue1 = 0x00004016,
  kCr3TargetValue2 = 0x00004018,
  kCr3TargetValue3 = 0x0000401A,
  kGuestLinearAddress = 0x00002400,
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
  kGuestPendingDbgExceptions = 0x00006822,
  kGuestSysenterEsp = 0x00006824,
  kGuestSysenterEip = 0x00006826,
  kHostCr0 = 0x00006C00,
  kHostCr3 = 0x00006C02,
  kHostCr4 = 0x00006C04,
  kHostFsBase = 0x00006C06,
  kHostGsBase = 0x00006C08,
  kHostTrBase = 0x00006C0A,
  kHostGdtrBase = 0x00006C0C,
  kHostIdtrBase = 0x00006C0E,
  kHostRsp = 0x00006C10,
  kHostRip = 0x00006C12,
  kHostSysenterEsp = 0x00006C14,
  kHostSysenterEip = 0x00006C16,
  kCpuBasedCtls = 0x00004002,
  kSecondaryCpuBasedCtls = 0x0000401E,
  kGuestIa32PerfGlobalCtl = 0x00002808,
  kGuestIa32PerfGlobalCtlHigh = 0x00002809,
  kHostIa32PerfGlobalCtl = 0x00002C04,
  kHostIa32PerfGlobalCtlHigh = 0x00002C05,
  kVmExitReason = 0x00004402,
  kVmExitQualification = 0x00004404,
  kVmExitIntrInfo = 0x00004406,
  kVmExitIntrErrorCode = 0x00004408,
  kVmExitInstLen = 0x0000440C,
  kVmExitInstructionLen = 0x0000440C,
  kVmxInstructionInfo = 0x0000440A,
  kGuestPhysicalAddress = 0x00002400,
  kEptPointer = 0x0000201A,
  kGuestPdptr0 = 0x0000280A,
  kGuestPdptr1 = 0x0000280C,
  kGuestPdptr2 = 0x0000280E,
  kGuestPdptr3 = 0x00002810,
  kGuestSysenterCs = 0x0000682C,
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
  kGuestEsArBytes = 0x00004814,
  kGuestCsArBytes = 0x00004816,
  kGuestSsArBytes = 0x00004818,
  kGuestDsArBytes = 0x0000481A,
  kGuestFsArBytes = 0x0000481C,
  kGuestGsArBytes = 0x0000481E,
  kGuestLdtrArBytes = 0x00004820,
  kGuestTrArBytes = 0x00004822,
};

enum class VmxExitReason : ULONG32 {
  kExceptionOrNmi = 0,
  kTripleFault = 2,
  kCpuid = 10,
  kInvd = 13,
  kInvlpg = 14,
  kRdtsc = 16,
  kCrAccess = 28,
  kDrAccess = 29,
  kIoInstruction = 30,
  kMsrRead = 31,
  kMsrWrite = 32,
  kMonitorTrapFlag = 37,
  kGdtrOrIdtrAccess = 46,
  kLdtrOrTrAccess = 47,
  kEptViolation = 48,
  kEptMisconfig = 49,
  kVmcall = 18,
  kVmclear = 19,
  kVmlaunch = 20,
  kVmptrld = 21,
  kVmptrst = 22,
  kVmread = 23,
  kVmresume = 24,
  kVmwrite = 25,
  kVmoff = 26,
  kVmon = 27,
  kInvept = 54,
  kInvvpid = 55,
  kRdtscp = 51,
  kXsetbv = 57,
};

union Cr0 {
  ULONG_PTR all;
  struct {
    ULONG_PTR pe : 1;
    ULONG_PTR mp : 1;
    ULONG_PTR em : 1;
    ULONG_PTR ts : 1;
    ULONG_PTR et : 1;
    ULONG_PTR ne : 1;
    ULONG_PTR reserved : 10;
    ULONG_PTR wp : 1;
    ULONG_PTR reserved1 : 1;
    ULONG_PTR am : 1;
    ULONG_PTR reserved2 : 10;
    ULONG_PTR nw : 1;
    ULONG_PTR cd : 1;
    ULONG_PTR pg : 1;
  } fields;
};

union Cr4 {
  ULONG_PTR all;
  struct {
    ULONG_PTR vme : 1;
    ULONG_PTR pvi : 1;
    ULONG_PTR tsd : 1;
    ULONG_PTR de : 1;
    ULONG_PTR pse : 1;
    ULONG_PTR pae : 1;
    ULONG_PTR mce : 1;
    ULONG_PTR pge : 1;
    ULONG_PTR pce : 1;
    ULONG_PTR osfxsr : 1;
    ULONG_PTR osxmmexcpt : 1;
    ULONG_PTR umip : 1;
    ULONG_PTR la57 : 1;
    ULONG_PTR vmxe : 1;
    ULONG_PTR smxe : 1;
    ULONG_PTR reserved : 1;
    ULONG_PTR fsgsbase : 1;
    ULONG_PTR pcide : 1;
    ULONG_PTR osxsave : 1;
    ULONG_PTR kl : 1;
    ULONG_PTR reserved2 : 3;
    ULONG_PTR smep : 1;
    ULONG_PTR smap : 1;
    ULONG_PTR pke : 1;
    ULONG_PTR cet : 1;
    ULONG_PTR pks : 1;
    ULONG_PTR reserved3 : 3;
    ULONG_PTR uintr : 1;
  } fields;
};

union VmxPinBasedControls {
  ULONG32 all;
  struct {
    ULONG32 external_interrupt_exiting : 1;
    ULONG32 nmi_exiting : 1;
    ULONG32 virtual_nmis : 1;
    ULONG32 activate_vmx_preemption_timer : 1;
    ULONG32 process_posted_interrupts : 1;
  } fields;
};

union VmxProcessorBasedControls {
  ULONG32 all;
  struct {
    ULONG32 reserved0 : 2;
    ULONG32 interrupt_window_exiting : 1;
    ULONG32 use_tsc_offsetting : 1;
    ULONG32 hlt_exiting : 1;
    ULONG32 reserved1 : 1;
    ULONG32 invlpg_exiting : 1;
    ULONG32 mwait_exiting : 1;
    ULONG32 rdpmc_exiting : 1;
    ULONG32 rdtsc_exiting : 1;
    ULONG32 reserved2 : 3;
    ULONG32 cr3_load_exiting : 1;
    ULONG32 cr3_store_exiting : 1;
    ULONG32 reserved3 : 1;
    ULONG32 cr8_load_exiting : 1;
    ULONG32 cr8_store_exiting : 1;
    ULONG32 use_tpr_shadow : 1;
    ULONG32 nmi_window_exiting : 1;
    ULONG32 mov_dr_exiting : 1;
    ULONG32 unconditional_io_exiting : 1;
    ULONG32 use_io_bitmaps : 1;
    ULONG32 reserved4 : 1;
    ULONG32 monitor_trap_flag : 1;
    ULONG32 use_msr_bitmaps : 1;
    ULONG32 monitor_exiting : 1;
    ULONG32 pause_exiting : 1;
    ULONG32 activate_secondary_controls : 1;
  } fields;
};

union VmxSecondaryProcessorBasedControls {
  ULONG32 all;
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
    ULONG32 enable_vmfunc : 1;
    ULONG32 vmcs_shadowing : 1;
    ULONG32 enable_encls_exiting : 1;
    ULONG32 rdseed_exiting : 1;
    ULONG32 enable_pml : 1;
    ULONG32 use_virt_exception : 1;
    ULONG32 conceal_vmexits_from_pt : 1;
    ULONG32 enable_xsaves : 1;
    ULONG32 reserved : 11;
  } fields;
};

union VmxVmExitControls {
  ULONG32 all;
  struct {
    ULONG32 reserved0 : 2;
    ULONG32 save_guest_ia32_pat : 1;
    ULONG32 load_host_ia32_pat : 1;
    ULONG32 save_guest_ia32_efer : 1;
    ULONG32 load_host_ia32_efer : 1;
    ULONG32 save_vmx_preemption_timer : 1;
    ULONG32 clear_ia32e_mode_guest : 1;
    ULONG32 reserved1 : 10;
    ULONG32 pre_emption_timer_migrate : 1;
    ULONG32 reserved2 : 8;
    ULONG32 conceal_vmexits_from_intel_pt : 1;
  } fields;
};

union VmxVmEntryControls {
  ULONG32 all;
  struct {
    ULONG32 reserved0 : 2;
    ULONG32 load_guest_ia32_pat : 1;
    ULONG32 load_guest_ia32_efer : 1;
    ULONG32 reserved1 : 6;
    ULONG32 ia32e_mode_guest : 1;
    ULONG32 reserved2 : 1;
    ULONG32 entry_to_smm : 1;
    ULONG32 deactivate_dual_monitor_treatment : 1;
    ULONG32 reserved3 : 1;
    ULONG32 load_guest_ia32_perf_global_ctrl : 1;
    ULONG32 reserved4 : 3;
    ULONG32 load_guest_ia32_bndcfgs : 1;
    ULONG32 conceal_vmentry_from_intel_pt : 1;
    ULONG32 load_guest_ia32_rtit_ctrl : 1;
    ULONG32 reserved5 : 8;
  } fields;
};

union VmxVmExitControls2 {
  ULONG32 all;
  struct {
    ULONG32 reserved0 : 2;
    ULONG32 save_guest_ia32_pat : 1;
    ULONG32 load_host_ia32_pat : 1;
    ULONG32 save_guest_ia32_efer : 1;
    ULONG32 load_host_ia32_efer : 1;
    ULONG32 reserved1 : 26;
  } fields;
};

#endif
