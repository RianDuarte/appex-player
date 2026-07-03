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
// VMX MSR control definitions — adapted from hvpp ia32/msr/vmx.h (MIT)
//
#define IA32_VMX_PINBASED_CTLS      0x481
#define IA32_VMX_PROCBASED_CTLS     0x482
#define IA32_VMX_EXIT_CTLS          0x483
#define IA32_VMX_ENTRY_CTLS         0x484
#define IA32_VMX_TRUE_PINBASED_CTLS 0x48D
#define IA32_VMX_TRUE_PROCBASED_CTLS 0x48E
#define IA32_VMX_TRUE_EXIT_CTLS     0x48F
#define IA32_VMX_TRUE_ENTRY_CTLS    0x490
#define IA32_VMX_PROCBASED_CTLS2    0x48B

//
// Pin-based VM execution controls bit definitions
//
#define APPEX_REF_PIN_EXTINT_EXITING            (1ULL << 0)
#define APPEX_REF_PIN_NMI_EXITING               (1ULL << 3)
#define APPEX_REF_PIN_VIRTUAL_NMI               (1ULL << 5)
#define APPEX_REF_PIN_ACTIVATE_VMX_PREEMPTION   (1ULL << 6)
#define APPEX_REF_PIN_PROCESS_POSTED_INTERRUPTS (1ULL << 7)

//
// Primary processor-based VM execution controls bit definitions
//
#define APPEX_REF_PROC_INTERRUPT_WINDOW         (1ULL << 2)
#define APPEX_REF_PROC_USE_TSC_OFFSETTING       (1ULL << 3)
#define APPEX_REF_PROC_HLT_EXITING              (1ULL << 7)
#define APPEX_REF_PROC_INVLPG_EXITING           (1ULL << 9)
#define APPEX_REF_PROC_MWAIT_EXITING            (1ULL << 10)
#define APPEX_REF_PROC_RDPMC_EXITING            (1ULL << 11)
#define APPEX_REF_PROC_RDTSC_EXITING            (1ULL << 12)
#define APPEX_REF_PROC_CR3_LOAD_EXITING         (1ULL << 15)
#define APPEX_REF_PROC_CR3_STORE_EXITING        (1ULL << 16)
#define APPEX_REF_PROC_CR8_LOAD_EXITING         (1ULL << 19)
#define APPEX_REF_PROC_CR8_STORE_EXITING        (1ULL << 20)
#define APPEX_REF_PROC_USE_TPR_SHADOW           (1ULL << 21)
#define APPEX_REF_PROC_NMI_WINDOW               (1ULL << 22)
#define APPEX_REF_PROC_MOV_DR_EXITING           (1ULL << 23)
#define APPEX_REF_PROC_UNCOND_IO_EXITING        (1ULL << 24)
#define APPEX_REF_PROC_USE_IO_BITMAPS           (1ULL << 25)
#define APPEX_REF_PROC_MONITOR_TRAP_FLAG        (1ULL << 27)
#define APPEX_REF_PROC_USE_MSR_BITMAPS          (1ULL << 28)
#define APPEX_REF_PROC_MONITOR_EXITING          (1ULL << 29)
#define APPEX_REF_PROC_PAUSE_EXITING            (1ULL << 30)
#define APPEX_REF_PROC_ACTIVATE_SECONDARY       (1ULL << 31)

//
// Secondary processor-based VM execution controls bit definitions
//
#define APPEX_REF_SEC_VIRTUALIZE_APIC           (1ULL << 0)
#define APPEX_REF_SEC_ENABLE_EPT                (1ULL << 1)
#define APPEX_REF_SEC_DESCRIPTOR_TABLE_EXITING  (1ULL << 2)
#define APPEX_REF_SEC_ENABLE_RDTSCP             (1ULL << 3)
#define APPEX_REF_SEC_VIRTUALIZE_X2APIC         (1ULL << 4)
#define APPEX_REF_SEC_ENABLE_VPID               (1ULL << 5)
#define APPEX_REF_SEC_WBINVD_EXITING            (1ULL << 6)
#define APPEX_REF_SEC_UNRESTRICTED_GUEST        (1ULL << 7)
#define APPEX_REF_SEC_APIC_REG_VIRT             (1ULL << 8)
#define APPEX_REF_SEC_VIRTUAL_INTR_DELIVERY     (1ULL << 9)
#define APPEX_REF_SEC_PAUSE_LOOP_EXITING        (1ULL << 10)
#define APPEX_REF_SEC_RDRAND_EXITING            (1ULL << 11)
#define APPEX_REF_SEC_ENABLE_INVPCID            (1ULL << 12)
#define APPEX_REF_SEC_ENABLE_VM_FUNCTIONS       (1ULL << 13)
#define APPEX_REF_SEC_VMCS_SHADOWING            (1ULL << 14)
#define APPEX_REF_SEC_ENABLE_ENCLS_EXITING      (1ULL << 15)
#define APPEX_REF_SEC_RDSEED_EXITING            (1ULL << 16)
#define APPEX_REF_SEC_ENABLE_PML                (1ULL << 17)
#define APPEX_REF_SEC_EPT_VIOLATION_VE          (1ULL << 18)
#define APPEX_REF_SEC_CONCEAL_VMX_FROM_PT       (1ULL << 19)
#define APPEX_REF_SEC_ENABLE_XSAVES             (1ULL << 20)
#define APPEX_REF_SEC_MODE_BASED_EXECUTE_EPT    (1ULL << 22)
#define APPEX_REF_SEC_USE_TSC_SCALING           (1ULL << 25)

//
// VM-exit controls bit definitions
//
#define APPEX_REF_EXIT_SAVE_DEBUG_CTLS          (1ULL << 2)
#define APPEX_REF_EXIT_HOST_ADDR_SPACE_SIZE     (1ULL << 9)
#define APPEX_REF_EXIT_LOAD_PERF_GLOBAL_CTRL    (1ULL << 12)
#define APPEX_REF_EXIT_ACKNOWLEDGE_INTERRUPT    (1ULL << 15)
#define APPEX_REF_EXIT_SAVE_PAT                 (1ULL << 18)
#define APPEX_REF_EXIT_LOAD_PAT                 (1ULL << 19)
#define APPEX_REF_EXIT_SAVE_EFER                (1ULL << 20)
#define APPEX_REF_EXIT_LOAD_EFER                (1ULL << 21)
#define APPEX_REF_EXIT_SAVE_VMX_PREEMPTION      (1ULL << 22)
#define APPEX_REF_EXIT_CLEAR_BNDCFGS            (1ULL << 23)
#define APPEX_REF_EXIT_CONCEAL_VMX_FROM_PT      (1ULL << 24)

//
// VM-entry controls bit definitions
//
#define APPEX_REF_ENTRY_LOAD_DEBUG_CTLS         (1ULL << 2)
#define APPEX_REF_ENTRY_IA32E_MODE_GUEST        (1ULL << 9)
#define APPEX_REF_ENTRY_ENTRY_TO_SMM            (1ULL << 10)
#define APPEX_REF_ENTRY_DEACTIVATE_DUAL_MONITOR (1ULL << 11)
#define APPEX_REF_ENTRY_LOAD_PERF_GLOBAL_CTRL   (1ULL << 13)
#define APPEX_REF_ENTRY_LOAD_PAT                (1ULL << 14)
#define APPEX_REF_ENTRY_LOAD_EFER               (1ULL << 15)
#define APPEX_REF_ENTRY_LOAD_BNDCFGS            (1ULL << 16)
#define APPEX_REF_ENTRY_CONCEAL_VMX_FROM_PT     (1ULL << 17)

//
// Struct to hold the adjusted control values
//
typedef struct _APPEX_REF_VMX_CONTROLS {
    UINT32 PinBased;
    UINT32 PrimaryProc;
    UINT32 SecondaryProc;
    UINT32 ExitControls;
    UINT32 EntryControls;
} APPEX_REF_VMX_CONTROLS;
typedef APPEX_REF_VMX_CONTROLS *PAPPEX_REF_VMX_CONTROLS;

//
// Adjust a VMX control value using the TRUE capability MSRs.
// Pattern from hvpp: desired.flags |= true_ctls.allowed_0; desired.flags &= true_ctls.allowed_1;
//
UINT32
NTAPI
AppexRefAdjustVmxControls(
    _In_ UINT32 DesiredValue,
    _In_ UINT32 MsrId
);

//
// Build recommended control values for typical hypervisor usage.
//
UINT32
NTAPI
AppexRefBuildPinControls(
    VOID
);

UINT32
NTAPI
AppexRefBuildPrimaryProcControls(
    VOID
);

UINT32
NTAPI
AppexRefBuildSecondaryProcControls(
    VOID
);

UINT32
NTAPI
AppexRefBuildExitControls(
    VOID
);

UINT32
NTAPI
AppexRefBuildEntryControls(
    VOID
);

//
// Build all controls at once and return in struct.
//
VOID
NTAPI
AppexRefBuildAllControls(
    _Out_ PAPPEX_REF_VMX_CONTROLS Controls
);

//
// Validate controls against capability MSRs.
//
BOOLEAN
NTAPI
AppexRefValidateControls(
    _In_ PAPPEX_REF_VMX_CONTROLS Controls
);

#ifdef __cplusplus
}
#endif
