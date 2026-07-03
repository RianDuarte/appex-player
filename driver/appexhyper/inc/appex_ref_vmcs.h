/*
 * APPEXHyper OSS RefCore
 * Portions adapted from:
 *   hvpp by wbenny — MIT License
 *   jonomango/hv — MIT License
 *
 * See third_party/NOTICE.md for attribution.
 */
#pragma once

#include <ntddk.h>

#ifdef __cplusplus
extern "C" {
#endif

//
// VMCS field definitions — adapted from hvpp ia32/vmx/vmcs.h (MIT)
// and jonomango/hv VMCS field usage.
//

//
// 16-bit control fields
//
#define APPEX_REF_VMCS_VPID                     0x0000

//
// 64-bit control fields
//
#define APPEX_REF_VMCS_IO_BITMAP_A              0x2000
#define APPEX_REF_VMCS_IO_BITMAP_B              0x2002
#define APPEX_REF_VMCS_MSR_BITMAP               0x2004
#define APPEX_REF_VMCS_VMEXIT_MSR_STORE         0x2006
#define APPEX_REF_VMCS_VMEXIT_MSR_LOAD          0x2008
#define APPEX_REF_VMCS_VMENTRY_MSR_LOAD         0x200A
#define APPEX_REF_VMCS_EXECUTIVE_VMCS           0x200C
#define APPEX_REF_VMCS_TSC_OFFSET               0x2010
#define APPEX_REF_VMCS_VIRTUAL_APIC             0x2012
#define APPEX_REF_VMCS_APIC_ACCESS              0x2014
#define APPEX_REF_VMCS_POSTED_INTR_DESC         0x2016
#define APPEX_REF_VMCS_VMFUNC_CONTROLS          0x2018
#define APPEX_REF_VMCS_EPT_POINTER              0x201A
#define APPEX_REF_VMCS_EOI_EXIT0                0x201C
#define APPEX_REF_VMCS_EOI_EXIT1                0x201E
#define APPEX_REF_VMCS_EOI_EXIT2                0x2020
#define APPEX_REF_VMCS_EOI_EXIT3                0x2022
#define APPEX_REF_VMCS_EPT_POINTER_LIST         0x2024
#define APPEX_REF_VMCS_VMREAD_BITMAP            0x2026
#define APPEX_REF_VMCS_VMWRITE_BITMAP           0x2028
#define APPEX_REF_VMCS_TSC_MULTIPLIER           0x2032

//
// 32-bit control fields
//
#define APPEX_REF_VMCS_PIN_BASED_CTLS           0x4000
#define APPEX_REF_VMCS_PROC_BASED_CTLS          0x4002
#define APPEX_REF_VMCS_EXCEPTION_BITMAP         0x4004
#define APPEX_REF_VMCS_PF_ERROR_MASK            0x4006
#define APPEX_REF_VMCS_PF_ERROR_MATCH           0x4008
#define APPEX_REF_VMCS_CR3_TARGET_COUNT         0x400A
#define APPEX_REF_VMCS_EXIT_CTLS                0x400C
#define APPEX_REF_VMCS_EXIT_MSR_STORE_COUNT     0x400E
#define APPEX_REF_VMCS_EXIT_MSR_LOAD_COUNT      0x4010
#define APPEX_REF_VMCS_ENTRY_CTLS               0x4012
#define APPEX_REF_VMCS_ENTRY_MSR_LOAD_COUNT     0x4014
#define APPEX_REF_VMCS_ENTRY_INTERRUPTION_INFO  0x4016
#define APPEX_REF_VMCS_ENTRY_EXCEPTION_ERRCODE  0x4018
#define APPEX_REF_VMCS_ENTRY_INSTRUCTION_LEN    0x401A
#define APPEX_REF_VMCS_TPR_THRESHOLD            0x401C
#define APPEX_REF_VMCS_SECONDARY_PROC_CTLS      0x401E
#define APPEX_REF_VMCS_PLE_GAP                  0x4020
#define APPEX_REF_VMCS_PLE_WINDOW               0x4022

//
// Natural-width control fields
//
#define APPEX_REF_VMCS_CR0_GUEST_HOST_MASK      0x6000
#define APPEX_REF_VMCS_CR4_GUEST_HOST_MASK      0x6002
#define APPEX_REF_VMCS_CR0_READ_SHADOW          0x6004
#define APPEX_REF_VMCS_CR4_READ_SHADOW          0x6006
#define APPEX_REF_VMCS_CR3_TARGET0              0x6008
#define APPEX_REF_VMCS_CR3_TARGET1              0x600A
#define APPEX_REF_VMCS_CR3_TARGET2              0x600C
#define APPEX_REF_VMCS_CR3_TARGET3              0x600E

//
// 16-bit guest state fields
//
#define APPEX_REF_VMCS_GUEST_ES_SEL             0x0800
#define APPEX_REF_VMCS_GUEST_CS_SEL             0x0802
#define APPEX_REF_VMCS_GUEST_SS_SEL             0x0804
#define APPEX_REF_VMCS_GUEST_DS_SEL             0x0806
#define APPEX_REF_VMCS_GUEST_FS_SEL             0x0808
#define APPEX_REF_VMCS_GUEST_GS_SEL             0x080A
#define APPEX_REF_VMCS_GUEST_LDTR_SEL           0x080C
#define APPEX_REF_VMCS_GUEST_TR_SEL             0x080E
#define APPEX_REF_VMCS_GUEST_INTR_STATUS        0x0810

//
// 64-bit guest state fields
//
#define APPEX_REF_VMCS_GUEST_VMCS_LINK_PTR      0x2800
#define APPEX_REF_VMCS_GUEST_DEBUGCTL           0x2802
#define APPEX_REF_VMCS_GUEST_PAT                0x2804
#define APPEX_REF_VMCS_GUEST_EFER               0x2806
#define APPEX_REF_VMCS_GUEST_PERF_GLOBAL_CTRL   0x2808
#define APPEX_REF_VMCS_GUEST_PDPTE0             0x280A
#define APPEX_REF_VMCS_GUEST_PDPTE1             0x280C
#define APPEX_REF_VMCS_GUEST_PDPTE2             0x280E
#define APPEX_REF_VMCS_GUEST_PDPTE3             0x2810

//
// 32-bit guest state fields
//
#define APPEX_REF_VMCS_GUEST_ES_LIMIT           0x4800
#define APPEX_REF_VMCS_GUEST_CS_LIMIT           0x4802
#define APPEX_REF_VMCS_GUEST_SS_LIMIT           0x4804
#define APPEX_REF_VMCS_GUEST_DS_LIMIT           0x4806
#define APPEX_REF_VMCS_GUEST_FS_LIMIT           0x4808
#define APPEX_REF_VMCS_GUEST_GS_LIMIT           0x480A
#define APPEX_REF_VMCS_GUEST_LDTR_LIMIT         0x480C
#define APPEX_REF_VMCS_GUEST_TR_LIMIT           0x480E
#define APPEX_REF_VMCS_GUEST_GDTR_LIMIT         0x4810
#define APPEX_REF_VMCS_GUEST_IDTR_LIMIT         0x4812
#define APPEX_REF_VMCS_GUEST_ES_ACCESS          0x4814
#define APPEX_REF_VMCS_GUEST_CS_ACCESS          0x4816
#define APPEX_REF_VMCS_GUEST_SS_ACCESS          0x4818
#define APPEX_REF_VMCS_GUEST_DS_ACCESS          0x481A
#define APPEX_REF_VMCS_GUEST_FS_ACCESS          0x481C
#define APPEX_REF_VMCS_GUEST_GS_ACCESS          0x481E
#define APPEX_REF_VMCS_GUEST_LDTR_ACCESS        0x4820
#define APPEX_REF_VMCS_GUEST_TR_ACCESS          0x4822
#define APPEX_REF_VMCS_GUEST_INTERRUPTIBILITY   0x4824
#define APPEX_REF_VMCS_GUEST_ACTIVITY           0x4826
#define APPEX_REF_VMCS_GUEST_SYSENTER_CS        0x482A
#define APPEX_REF_VMCS_GUEST_PREEMPTION_TIMER   0x482E

//
// Natural-width guest state fields
//
#define APPEX_REF_VMCS_GUEST_CR0                0x6800
#define APPEX_REF_VMCS_GUEST_CR3                0x6802
#define APPEX_REF_VMCS_GUEST_CR4                0x6804
#define APPEX_REF_VMCS_GUEST_ES_BASE            0x6806
#define APPEX_REF_VMCS_GUEST_CS_BASE            0x6808
#define APPEX_REF_VMCS_GUEST_SS_BASE            0x680A
#define APPEX_REF_VMCS_GUEST_DS_BASE            0x680C
#define APPEX_REF_VMCS_GUEST_FS_BASE            0x680E
#define APPEX_REF_VMCS_GUEST_GS_BASE            0x6810
#define APPEX_REF_VMCS_GUEST_LDTR_BASE          0x6812
#define APPEX_REF_VMCS_GUEST_TR_BASE            0x6814
#define APPEX_REF_VMCS_GUEST_GDTR_BASE          0x6816
#define APPEX_REF_VMCS_GUEST_IDTR_BASE          0x6818
#define APPEX_REF_VMCS_GUEST_DR7                0x681A
#define APPEX_REF_VMCS_GUEST_RSP                0x681C
#define APPEX_REF_VMCS_GUEST_RIP                0x681E
#define APPEX_REF_VMCS_GUEST_RFLAGS             0x6820
#define APPEX_REF_VMCS_GUEST_PENDING_DBG        0x6822
#define APPEX_REF_VMCS_GUEST_SYSENTER_ESP       0x6824
#define APPEX_REF_VMCS_GUEST_SYSENTER_EIP       0x6826

//
// 16-bit host state fields
//
#define APPEX_REF_VMCS_HOST_ES_SEL              0x0C00
#define APPEX_REF_VMCS_HOST_CS_SEL              0x0C02
#define APPEX_REF_VMCS_HOST_SS_SEL              0x0C04
#define APPEX_REF_VMCS_HOST_DS_SEL              0x0C06
#define APPEX_REF_VMCS_HOST_FS_SEL              0x0C08
#define APPEX_REF_VMCS_HOST_GS_SEL              0x0C0A
#define APPEX_REF_VMCS_HOST_TR_SEL              0x0C0C

//
// 64-bit host state fields
//
#define APPEX_REF_VMCS_HOST_PAT                 0x2C00
#define APPEX_REF_VMCS_HOST_EFER                0x2C02
#define APPEX_REF_VMCS_HOST_PERF_GLOBAL_CTRL    0x2C04

//
// 32-bit host state fields
//
#define APPEX_REF_VMCS_HOST_SYSENTER_CS         0x4C00

//
// Natural-width host state fields
//
#define APPEX_REF_VMCS_HOST_CR0                 0x6C00
#define APPEX_REF_VMCS_HOST_CR3                 0x6C02
#define APPEX_REF_VMCS_HOST_CR4                 0x6C04
#define APPEX_REF_VMCS_HOST_FS_BASE             0x6C06
#define APPEX_REF_VMCS_HOST_GS_BASE             0x6C08
#define APPEX_REF_VMCS_HOST_TR_BASE             0x6C0A
#define APPEX_REF_VMCS_HOST_GDTR_BASE           0x6C0C
#define APPEX_REF_VMCS_HOST_IDTR_BASE           0x6C0E
#define APPEX_REF_VMCS_HOST_SYSENTER_ESP        0x6C10
#define APPEX_REF_VMCS_HOST_SYSENTER_EIP        0x6C12
#define APPEX_REF_VMCS_HOST_RSP                 0x6C14
#define APPEX_REF_VMCS_HOST_RIP                 0x6C16

//
// VM-exit read-only fields
//
#define APPEX_REF_VMCS_EXIT_REASON              0x4402
#define APPEX_REF_VMCS_EXIT_QUALIFICATION       0x6400
#define APPEX_REF_VMCS_EXIT_INSTRUCTION_LEN     0x440C
#define APPEX_REF_VMCS_EXIT_INSTRUCTION_INFO    0x440E
#define APPEX_REF_VMCS_EXIT_GUEST_LINEAR_ADDR   0x640A
#define APPEX_REF_VMCS_EXIT_GUEST_PHYSICAL_ADDR 0x2400
#define APPEX_REF_VMCS_EXIT_INTERRUPTION_INFO   0x4404
#define APPEX_REF_VMCS_EXIT_INTERRUPTION_ERR    0x4406
#define APPEX_REF_VMCS_EXIT_IDT_VECTORING_INFO  0x4408
#define APPEX_REF_VMCS_EXIT_IDT_VECTORING_ERR   0x440A

//
// VM-instruction error field
//
#define APPEX_REF_VMCS_INSTRUCTION_ERROR        0x4400

//
// Segment access rights helpers (adapted from jonomango/hv segment.h)
//
#define APPEX_REF_SEGMENT_TYPE_CODE_EXEC        0x18
#define APPEX_REF_SEGMENT_TYPE_DATA_RW          0x12
#define APPEX_REF_SEGMENT_TYPE_DATA_RO          0x10
#define APPEX_REF_SEGMENT_TYPE_TSS              0x0B

#define APPEX_REF_SEGMENT_S_SYSTEM              0x00
#define APPEX_REF_SEGMENT_S_CODE_DATA           0x10
#define APPEX_REF_SEGMENT_DPL_0                 0x00
#define APPEX_REF_SEGMENT_DPL_3                 0x60
#define APPEX_REF_SEGMENT_PRESENT               0x80
#define APPEX_REF_SEGMENT_LONG_MODE             0x2000
#define APPEX_REF_SEGMENT_DEFAULT_OP            0x4000
#define APPEX_REF_SEGMENT_GRANULARITY           0x8000

#define APPEX_REF_SEGMENT_CS_KERNEL (APPEX_REF_SEGMENT_S_CODE_DATA | \
                                     APPEX_REF_SEGMENT_DPL_0 | \
                                     APPEX_REF_SEGMENT_PRESENT | \
                                     APPEX_REF_SEGMENT_LONG_MODE | \
                                     APPEX_REF_SEGMENT_GRANULARITY | \
                                     0x29)

#define APPEX_REF_SEGMENT_SS_KERNEL (APPEX_REF_SEGMENT_S_CODE_DATA | \
                                     APPEX_REF_SEGMENT_DPL_0 | \
                                     APPEX_REF_SEGMENT_PRESENT | \
                                     APPEX_REF_SEGMENT_DEFAULT_OP | \
                                     APPEX_REF_SEGMENT_GRANULARITY | \
                                     0x13)

#define APPEX_REF_SEGMENT_DS_KERNEL (APPEX_REF_SEGMENT_S_CODE_DATA | \
                                     APPEX_REF_SEGMENT_DPL_0 | \
                                     APPEX_REF_SEGMENT_PRESENT | \
                                     APPEX_REF_SEGMENT_DEFAULT_OP | \
                                     APPEX_REF_SEGMENT_GRANULARITY | \
                                     0x13)

#define APPEX_REF_SEGMENT_TR_KERNEL (APPEX_REF_SEGMENT_S_SYSTEM | \
                                     APPEX_REF_SEGMENT_DPL_0 | \
                                     APPEX_REF_SEGMENT_PRESENT | \
                                     0x0B)

//
// Host state plan — values that will be written to VMCS host fields
//
typedef struct _APPEX_REF_HOST_STATE_PLAN {
    UINT16  EsSelector;
    UINT16  CsSelector;
    UINT16  SsSelector;
    UINT16  DsSelector;
    UINT16  FsSelector;
    UINT16  GsSelector;
    UINT16  TrSelector;
    UINT64  Cr0;
    UINT64  Cr3;
    UINT64  Cr4;
    UINT64  FsBase;
    UINT64  GsBase;
    UINT64  TrBase;
    UINT64  GdtrBase;
    UINT64  IdtrBase;
    UINT64  SysenterCs;
    UINT64  SysenterEsp;
    UINT64  SysenterEip;
    UINT64  Rsp;
    UINT64  Rip;
    UINT64  Pat;
    UINT64  Efer;
    UINT64  PerfGlobalCtrl;
} APPEX_REF_HOST_STATE_PLAN;
typedef APPEX_REF_HOST_STATE_PLAN *PAPPEX_REF_HOST_STATE_PLAN;

//
// Guest state plan — values that will be written to VMCS guest fields
//
typedef struct _APPEX_REF_GUEST_STATE_PLAN {
    UINT16  EsSelector;
    UINT16  CsSelector;
    UINT16  SsSelector;
    UINT16  DsSelector;
    UINT16  FsSelector;
    UINT16  GsSelector;
    UINT16  LdtrSelector;
    UINT16  TrSelector;
    UINT64  EsBase;
    UINT64  CsBase;
    UINT64  SsBase;
    UINT64  DsBase;
    UINT64  FsBase;
    UINT64  GsBase;
    UINT64  LdtrBase;
    UINT64  TrBase;
    UINT64  GdtrBase;
    UINT64  IdtrBase;
    UINT32  EsLimit;
    UINT32  CsLimit;
    UINT32  SsLimit;
    UINT32  DsLimit;
    UINT32  FsLimit;
    UINT32  GsLimit;
    UINT32  LdtrLimit;
    UINT32  TrLimit;
    UINT32  GdtrLimit;
    UINT32  IdtrLimit;
    UINT32  EsAccess;
    UINT32  CsAccess;
    UINT32  SsAccess;
    UINT32  DsAccess;
    UINT32  FsAccess;
    UINT32  GsAccess;
    UINT32  LdtrAccess;
    UINT32  TrAccess;
    UINT64  Cr0;
    UINT64  Cr3;
    UINT64  Cr4;
    UINT64  Dr7;
    UINT64  Rsp;
    UINT64  Rip;
    UINT64  Rflags;
    UINT64  DebugCtl;
    UINT64  Pat;
    UINT64  Efer;
    UINT64  PerfGlobalCtl;
    UINT32  SysenterCs;
    UINT64  SysenterEsp;
    UINT64  SysenterEip;
    UINT32  Interruptibility;
    UINT32  Activity;
    UINT64  PendingDebug;
    UINT64  VmcsLinkPtr;
    UINT32  PreemptionTimer;
} APPEX_REF_GUEST_STATE_PLAN;
typedef APPEX_REF_GUEST_STATE_PLAN *PAPPEX_REF_GUEST_STATE_PLAN;

//
// Build host state plan using current CPU values.
// Adapted from jonomango/hv vmcs.cpp write_vmcs_host_fields pattern.
//
VOID
NTAPI
AppexRefBuildHostStatePlan(
    _Out_ PAPPEX_REF_HOST_STATE_PLAN Plan
);

//
// Build guest state plan using current CPU values.
// Adapted from jonomango/hv vmcs.cpp write_vmcs_guest_fields pattern.
//
VOID
NTAPI
AppexRefBuildGuestStatePlan(
    _Out_ PAPPEX_REF_GUEST_STATE_PLAN Plan
);

//
// Validate the VMCS state plan against known constraints.
//
BOOLEAN
NTAPI
AppexRefValidateVmcsStatePlan(
    _In_ PAPPEX_REF_HOST_STATE_PLAN HostPlan,
    _In_ PAPPEX_REF_GUEST_STATE_PLAN GuestPlan
);

#ifdef __cplusplus
}
#endif
