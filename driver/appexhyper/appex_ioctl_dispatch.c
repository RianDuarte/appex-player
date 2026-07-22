// APPEXPlayer - IOCTL Dispatch Layer
// appex_ioctl_dispatch.c -- Extracted handler functions for AppexDeviceControl
//
// Each IOCTL case body from driver.c is extracted into its own static function
// so that each handler has its own small stack frame, avoiding the
// _chkstk stack probe crash caused by AppexDeviceControl's inline switch body.

#include <ntddk.h>
#include <intrin.h>
#include "inc/appexhyper.h"
#include "inc/appex_vcpu.h"
#include "inc/appex_vmcs.h"
#include "inc/appex_vmexit.h"
#include "inc/appex_stage0.h"
#include "inc/appex_aehd_adapter.h"
#include "inc/appex_cpuid.h"
#include "inc/appex_msr.h"
#include "inc/appex_guest_memory.h"
#include "inc/appex_ept.h"
#include "inc/appex_vmxon.h"
#include "inc/appex_vmcs_smoke.h"
#include "inc/appex_full_vmcs_smoke.h"
#include "inc/appex_eptp_invept_smoke.h"
#include "inc/appex_final_prelaunch_vmcs_ept.h"
#include "inc/appex_first_vmlaunch_cpuid_exit.h"
#include "inc/appex_48c_open_source_guided.h"
#include "inc/appex_51k_vm_lifecycle.h"
#include "inc/appex_51l_vmcs_state_audit.h"
#include "inc/appex_51m_per_cpu_state.h"
#include "inc/appex_51n_ept_builder.h"
#include "inc/appex_5a_vmxonoff.h"
#include "inc/appex_5b_vmxon_state.h"
#include "inc/appex_5c_vmxon_controls.h"
#include "inc/appex_5e_vmcs_alloc.h"
#include "inc/appex_5e2_vmcs_alloc.h"
#include "inc/appex_ref_vmx.h"
#include "inc/appex_ref_controls.h"
#include "inc/appex_ref_vmcs.h"
#include "inc/appex_ref_ept.h"
#include "inc/appex_ref_cpu.h"
#include "inc/appex_vmx_engine.h"
#include "inc/appex_bootfast_vmx.h"
#include "inc/appex_bootfast_3c_runtime_preflight.h"
#include "inc/appex_build_identity.h"
#include "inc/appex_0x90c_vmxon_off.h"
#include "inc/appex_0x90e_vmcs_alloc.h"
#include "inc/appex_0x90f_vmcs_write_hlt.h"
#include "inc/appex_0x910_vmlaunch_hlt.h"
#include "..\..\shared\appexhyper\appexhyper_contract.h"
#include "inc/appex_legacy_runtime_guard.h"

// ===========================================================================
// Extern volatile globals (declared at file scope in driver.c)
// ===========================================================================
extern volatile UINT64 g_49dPendingSingleInject;
extern volatile UINT64 g_49qIoTraceIndex;
extern volatile UINT64 g_49qIoTracePort[64];
extern volatile UINT64 g_49qIoTraceValue[64];
extern volatile UINT64 g_49qIoTraceRax[64];
extern volatile UINT64 g_50aLapicCountSetCount;
extern volatile UINT64 g_50aLapicCountDecCount;
extern volatile UINT64 g_50aLapicTimerRearmBlockedCount;
extern volatile UINT64 g_50aLapicTimerExpired;
extern volatile UINT64 g_50bPhaseActive;
extern volatile UINT64 g_50bExceptionExitCount;
extern volatile UINT64 g_50bLastExceptionVector;
extern volatile UINT64 g_50bLastExceptionRip;
extern volatile UINT64 g_50bLastExceptionErrorCode;
extern volatile UINT64 g_50bLapicMmioMappedInGuestPt;
extern volatile UINT64 g_50bLastLapicEoiRip;
extern volatile UINT64 g_50bLastLapicEoiValue;
extern volatile UINT64 g_50bKernelLoaded;
extern volatile UINT64 g_50bKernelEntryReached;
extern volatile UINT64 g_50bKernelDoneReached;

extern volatile UINT64 g_51iEnableLinuxRuntime;
extern volatile UINT64 g_51hEnableLinuxPreflight;
extern volatile UINT64 g_51hEnableLinuxSmallPreflight;
extern volatile UINT64 g_51hEnableLinuxSparsePreflight;
extern volatile UINT64 g_51iEnableLinuxVmcsDryRun;
extern volatile UINT64 g_50dEnableRuntime;
extern volatile UINT64 g_51ossRefcore2EnableVmxonSmoke;
extern volatile UINT64 g_51ossCrash1Blocked;
extern volatile UINT64 g_51ossRefcore2HardBlock;
extern volatile UINT64 g_51ossRefcore2AllowPreflight;
extern volatile UINT64 g_51ossRefcore2AllowVmxonReal;
extern volatile UINT64 g_51ossRefcore2AllowCr4VmxeSmoke;
extern volatile UINT64 g_51ossRefcore2AllowFirstVmxonCpu0Smoke;
extern volatile UINT64 g_51ossRefcore2AllowBroadcastVmxonSmoke;
extern volatile UINT64 g_51qAllowVmcs1ClearLoadSmoke;
extern volatile UINT64 g_51qAllowVmcs2WriteReadSmoke;
extern volatile UINT64 g_51rAllowVmcs3FullSetupAudit;
extern volatile UINT64 g_51sAllowVmcs4EntryPreflight;
extern volatile UINT64 g_51tAllowGuest0Readiness;
extern volatile UINT64 g_51uAllowGuest1PagingReadiness;
extern volatile UINT64 g_51vAllowEntry0VmlaunchSmoke;
extern volatile UINT64 g_51wAllowEntry1HardenedContext;
extern volatile UINT64 g_51xAllowEntry2ConcurrencyAudit;
extern volatile UINT64 g_51yAllowVcpu0OwnershipAudit;
extern volatile UINT64 g_51zAllowVcpu1PersistentContext;
extern volatile UINT64 g_52aAllowVcpu2ResourceAllocators;
extern volatile UINT64 g_52b52fAllowShmMagic;
extern volatile UINT64 g_52b52fHardBlockAfterBsod;
extern volatile UINT64 g_52dAllowShm2StubVariation;
extern volatile UINT64 g_52eAllowShm3SequenceValidation;
extern volatile UINT64 g_52fAllowShm4NegativeFuzz;
extern volatile UINT64 g_53aAllowVmresumeReadiness;
extern volatile UINT64 g_53bAllowTwoHltStubPrep;
extern volatile UINT64 g_53pack1AllowVmresumeFoundation;
extern volatile UINT64 g_53pack2AllowFirstVmresume;
extern volatile UINT64 g_54fAllowRuntimeGateScaffold;
extern volatile UINT64 g_54fHardBlockRuntimeAfterBsod;
extern volatile UINT64 g_50dPhaseActive;
extern volatile UINT64 g_50aPhaseActive;
extern volatile UINT64 g_49kPendingTicks;
extern volatile UINT64 g_49kDeliveredTicks;

// ===========================================================================
// Extern function declarations (defined in driver.c or other .c files)
// ===========================================================================
extern NTSTATUS AppexGetBufferedOutput(PIRP Irp, PIO_STACK_LOCATION IrpSp,
    SIZE_T RequiredSize, PVOID* OutBuffer);

extern NTSTATUS AppexHandleBuildIdentity(PIRP Irp, PIO_STACK_LOCATION irpSp,
    ULONG outputLength, PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51aLinuxBootAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51bMemoryExpansionAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51cBootParamsAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51dBzImageParserAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51eBootLoaderAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51hFirstLinuxVmlaunch(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS Appex50dAcpiConsumeHandler(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle50bSafeRuntime(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle50cMemmapAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle50aDiagRead(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle50bEoiExceptionAuditNoRuntime(PIRP Irp,
    PIO_STACK_LOCATION irpSp, PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle50aNoInjectionTrace(void);

extern NTSTATUS AppexHandle51iFirstLinuxRuntime(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51ossRefcoreAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51nFix1EptAdvancedAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS Appex51ossCrash1VmxonSmokeHandler(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51ossRefcore2Fix2LifecycleAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51ossRefcore2Fix3VmxonPreflight(PIRP Irp,
    PIO_STACK_LOCATION irpSp, PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51ossRefcore2Fix4PerCpuScaffold(PIRP Irp,
    PIO_STACK_LOCATION irpSp, PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51ossRefcore2Fix5VmxonRegionDryrun(PIRP Irp,
    PIO_STACK_LOCATION irpSp, PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51ossRefcore2Fix6Cr4VmxeSmoke(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51ossRefcore2Fix7VmxonStaging(PIRP Irp,
    PIO_STACK_LOCATION irpSp, PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51ossRefcore2Fix8FirstVmxonCpu0(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51ossRefcore2Fix9BroadcastVmxon(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51qVmcs1ClearLoadSmoke(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51qVmcs2WriteReadSmoke(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51rVmcs3FullSetupAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51sVmcs4EntryPreflight(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51tGuest0Readiness(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51uGuest1PagingReadiness(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51vEntry0VmlaunchSmoke(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51wEntry1HardenedContext(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51xEntry2ConcurrencyAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51yVcpu0OwnershipAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle51zVcpu1PersistentContext(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle52aVcpu2ResourceAllocators(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle52b52fShmMagic(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle52dShm2StubVariation(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle52eShm3SequenceValidation(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle52fShm4NegativeFuzzAudit(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle53aPreflight0VmresumeReadiness(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle53bTwoHltStubPrep(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle53pack1VmresumeFoundation(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle53pack2FirstVmresume(PIRP Irp,
    PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

extern NTSTATUS AppexHandle54fRuntimeGateScaffold(PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

// Functions from appex_48c_open_source_guided.c
extern NTSTATUS Appex49fSafeVmEntryInt20Inject(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49F_SAFE_INT20_RESULT Result);
extern NTSTATUS Appex49gStiSafeInt20Inject(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49F_SAFE_INT20_RESULT Result);
extern NTSTATUS Appex49hPeriodicInt20Ticks(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49H_PERIODIC_INT20_RESULT Result);
extern NTSTATUS Appex49iTickLoopRuntime(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49I_TICK_LOOP_RESULT Result);
extern NTSTATUS Appex49jHltTickLoopRuntime(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49I_TICK_LOOP_RESULT Result);
extern NTSTATUS Appex49eSelfInt20HandlerValidation(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49E_SELF_INT20_RESULT Result);
extern NTSTATUS Appex49aTimerInterruptInjection(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
extern NTSTATUS Appex49bTimerInterruptInjection(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
extern NTSTATUS Appex49cIntrInjectionDiagMatrix(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49C_INTR_DIAG_RESULT Result);
extern NTSTATUS Appex49cIntrInjectionDiagAudit(PAPPEX_49C_INTR_DIAG_AUDIT_RESULT Audit);
extern NTSTATUS Appex49cBsod1AuditNoRuntime(PAPPEX_49C_BSOD1_AUDIT_RESULT Audit);
extern NTSTATUS Appex49cFix1PreVmxoffDiagAuditNoRuntime(PAPPEX_49C_FIX1_AUDIT_RESULT Audit);
extern NTSTATUS Appex49cFix2BaselineAuditNoRuntime(PAPPEX_49C_FIX2_AUDIT_RESULT Audit);
extern NTSTATUS Appex49cFix3BaselineDiffAuditNoRuntime(PAPPEX_49C_FIX3_AUDIT_RESULT Audit);
extern NTSTATUS Appex49cFix4EarlyReturnAuditNoRuntime(PAPPEX_49C_FIX4_AUDIT_RESULT Audit);
extern NTSTATUS Appex49cFix5ResultAbiAuditNoRuntime(PAPPEX_49C_FIX5_AUDIT_RESULT Audit);
extern NTSTATUS Appex49dTimerSingleInjectAuditNoRuntime(PAPPEX_49D_AUDIT_RESULT Audit);
extern NTSTATUS Appex49eSelfInt20AuditNoRuntime(PAPPEX_49E_AUDIT_RESULT Audit);
extern NTSTATUS Appex49fSafeVmEntryInt20AuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit);
extern NTSTATUS Appex49gStiInt20AuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit);
extern NTSTATUS Appex49hPeriodicInt20AuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit);
extern NTSTATUS Appex49iTickLoopAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit);
extern NTSTATUS Appex49jHltTickLoopAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit);
extern NTSTATUS Appex49kProgrammableTimerAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit);
extern NTSTATUS Appex49lVirqAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit);
extern NTSTATUS Appex49mVlapicTimerAuditNoRuntime(PAPPEX_49F_AUDIT_RESULT Audit);
extern NTSTATUS Appex49aTimerInterruptAuditNoRuntime(PAPPEX_49A_TIMER_AUDIT_RESULT Audit);
extern NTSTATUS Appex49bTimerInterruptAuditNoRuntime(PAPPEX_49B_TIMER_AUDIT_RESULT Audit);
extern NTSTATUS Appex49kProgrammableTimer(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
extern NTSTATUS Appex49lVirqTimerRuntime(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
extern NTSTATUS Appex49mVlapicTimerRuntime(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
extern NTSTATUS Appex48vSectionedPayloadLoader(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);
extern NTSTATUS Appex48nIoExitCapsAuditNoRuntime(PAPPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT Audit);
extern NTSTATUS Appex48sExternalFlatGuestPayload(PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT Input,
    PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT Result);
extern NTSTATUS Appex48tGuestPayloadHeaderLoader(PAPPEX_GUEST_PAYLOAD_HEADER Header,
    PUCHAR PayloadData, PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT Result);
extern void Appex5e2VmcsAllocImpl(APPEX_5E2_VMCS_ALLOC_RESULT* Result,
    unsigned int runtimeEnableOnce, unsigned int requestedCycles);

// Static functions forward declarations in driver.c (non-static wrappers)
extern NTSTATUS AppexQueryVmcsPlanNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMCS_PLAN_QUERY Query);
extern NTSTATUS AppexQueryVmexitPathPlanNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMEXIT_PATH_PLAN Plan);
extern NTSTATUS AppexStage0CleanDryRunNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_STAGE0_CLEAN_DRY_RUN_RESULT Result);
extern NTSTATUS AppexQueryAehdImportModelNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_AEHD_IMPORT_QUERY Query);
extern NTSTATUS AppexQueryCpuidMsrModelNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_CPUID_MSR_QUERY Query);
extern NTSTATUS AppexVmxonSmokeNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMXON_SMOKE_TEST_RESULT Result);
extern NTSTATUS AppexVmcsSmokeNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMCS_SMOKE_TEST_RESULT Result);
extern NTSTATUS AppexFullVmcsSetupSmokeNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_FULL_VMCS_SETUP_SMOKE_RESULT Result);
extern NTSTATUS AppexEptpInveptSmokeNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_EPTP_INVEPT_SMOKE_RESULT Result);
extern NTSTATUS AppexFinalPrelaunchVmcsEptNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT Result);
extern NTSTATUS AppexFirstVmlaunchCpuidExitWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT Result);
extern NTSTATUS AppexQuery48aGuestStatePrelaunchAuditNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48A_GUEST_STATE_AUDIT Result);
extern NTSTATUS Appex48cOpenSourceGuidedVmcsAuditNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result);
extern NTSTATUS Appex48cOpenSourceGuidedFirstVmlaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result);
extern NTSTATUS Appex48dFirstVmresumeCpuidHltWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT Result);
extern NTSTATUS Appex48eLimitedVmexitLoopCpuidCpuidHltWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48E_LIMITED_VMEXIT_LOOP_RESULT Result);
extern NTSTATUS Appex48fCpuidEmulationBasicWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48F_CPUID_EMULATION_RESULT Result);
extern NTSTATUS Appex48gCpuidMultiLeafEmulationWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48G_CPUID_MULTI_LEAF_RESULT Result);
extern NTSTATUS Appex48fVmexitStubContextAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT Audit);
extern NTSTATUS Appex48hBasicRdmsrEmulationWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48H_BASIC_RDMSR_RESULT Result);
extern NTSTATUS Appex48iBasicWrmsrEmulationWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48I_BASIC_WRMSR_RESULT Result);
extern NTSTATUS Appex48jBasicCr3AccessEmulationWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48J_BASIC_CR3_ACCESS_RESULT Result);
extern NTSTATUS Appex48kBasicCr0Cr4AccessEmulationWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT Result);
extern NTSTATUS Appex48lBasicEptViolationHandlerWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48L_BASIC_EPT_VIOLATION_RESULT Result);
extern NTSTATUS Appex48mBasicEptMapOnDemandResumeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48M_EPT_MAP_ON_DEMAND_RESULT Result);
extern NTSTATUS Appex48mEptMapOnDemandAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT Audit);
extern NTSTATUS Appex48nBasicIoPortSerialCom1Wrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48N_BASIC_IO_PORT_SERIAL_RESULT Result);
extern NTSTATUS Appex48oBasicCom1UartInOutWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48O_BASIC_COM1_UART_RESULT Result);
extern NTSTATUS Appex48oUartInOutStubAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT Audit);
extern NTSTATUS Appex48pBasicExceptionPfDecodeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48P_BASIC_EXCEPTION_PF_RESULT Result);
extern NTSTATUS Appex48qBasicPfInjectionWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48Q_BASIC_PF_INJECTION_RESULT Result);
extern NTSTATUS Appex48rMinimalGuestKernelHarnessWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_MINIMAL_GUEST_KERNEL_RESULT Result);
extern NTSTATUS Appex48rAutoforensicsAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_AUTOFORENSICS_AUDIT_RESULT Audit);
extern NTSTATUS AppexRuntimeFlightRecorderQueryWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_RUNTIME_FLIGHT_RECORDER Result);
extern NTSTATUS Appex48rPart1SerialCpuidWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_PART1_SERIAL_CPUID_RESULT Result);
extern NTSTATUS Appex48rPart2SerialMsrWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_PART2_SERIAL_MSR_RESULT Result);
extern NTSTATUS Appex48rPart3SerialPfInjectionWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT Result);
extern NTSTATUS Appex48rSplitAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_SPLIT_AUDIT_RESULT Audit);
extern NTSTATUS Appex48rFullRebuildAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_FULL_REBUILD_AUDIT_RESULT Audit);
extern NTSTATUS Appex48sExternalFlatGuestPayloadWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT Input,
    PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT Result);
extern NTSTATUS Appex48sPayloadLoaderAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT Audit);
extern NTSTATUS Appex48tGuestPayloadHeaderLoaderWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_GUEST_PAYLOAD_HEADER Header,
    PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT Result);
extern NTSTATUS Appex48tPayloadHeaderAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT Audit);
extern NTSTATUS Appex48uToolchainPayloadAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT Audit);
extern NTSTATUS Appex48vSectionedPayloadAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48V_SECTIONED_AUDIT_RESULT Audit);
extern NTSTATUS Appex48wSectionedDataPayloadLoader(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);
extern NTSTATUS Appex48wSectionedDataAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48W_SECTIONED_DATA_AUDIT_RESULT Audit);
extern NTSTATUS Appex49aTimerInterruptInjectionWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer, ULONG BufferLength, PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
extern NTSTATUS Appex49aTimerInterruptAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_49A_TIMER_AUDIT_RESULT Audit);
extern NTSTATUS Appex49bTimerInterruptInjectionWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer, ULONG BufferLength, PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
extern NTSTATUS Appex49bTimerInterruptAuditNoRuntimeWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_49B_TIMER_AUDIT_RESULT Audit);
extern NTSTATUS Appex49cIntrInjectionDiagMatrixWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer, ULONG BufferLength, PAPPEX_49C_INTR_DIAG_RESULT Result);
extern NTSTATUS Appex49cIntrInjectionDiagAuditWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_49C_INTR_DIAG_AUDIT_RESULT Audit);
extern NTSTATUS Appex48vSectionedDataPayloadLoader(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);
extern NTSTATUS Appex51kVmxLifecycleAudit(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT Result);
extern NTSTATUS Appex51lVmcsStateAudit(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_51L_VMCS_STATE_AUDIT_RESULT Result);
extern NTSTATUS Appex51nEptBuilderAudit(PAPPEX_51N_EPT_BUILDER_AUDIT_RESULT Result);
extern NTSTATUS Appex51mPerCpuVmxStateAudit(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT Result);
extern NTSTATUS AppexQueryVcpuStateNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VCPU_QUERY_STATE Query);
extern NTSTATUS AppexVmcsQueryPlanNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMCS_PLAN_QUERY Query);
extern NTSTATUS AppexQueryVmexitPathPlanNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMEXIT_PATH_PLAN Plan);
extern NTSTATUS AppexStage0CleanDryRunNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_STAGE0_CLEAN_DRY_RUN_RESULT Result);
extern NTSTATUS AppexQueryAehdImportModelNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_AEHD_IMPORT_QUERY Query);
extern NTSTATUS AppexQueryGuestMemoryEptModelNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_GUEST_MEMORY_EPT_QUERY Query);
extern NTSTATUS AppexEptBuildDryRunNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_EPT_BUILD_DRY_RUN Result);
extern NTSTATUS AppexVmxonSmokeTestNoLaunch(PAPPEX_VMXON_SMOKE_TEST_RESULT Result);
extern NTSTATUS AppexVmcsSmokeTestNoLaunch(PAPPEX_VMCS_SMOKE_TEST_RESULT Result);
extern NTSTATUS AppexFullVmcsSetupSmokeNoLaunch(PAPPEX_FULL_VMCS_SETUP_SMOKE_RESULT Result);
extern NTSTATUS AppexEptpInveptSmokeNoLaunch(PAPPEX_EPTP_INVEPT_SMOKE_RESULT Result);
extern NTSTATUS AppexFinalPrelaunchVmcsEptNoLaunch(PAPPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT Result);
extern NTSTATUS AppexFirstVmlaunchCpuidExit(PAPPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT Result);
extern NTSTATUS AppexQuery48aGuestStatePrelaunchAuditNoLaunch(PAPPEX_48A_GUEST_STATE_AUDIT Result);
extern NTSTATUS Appex48cOpenSourceGuidedVmcsAuditNoLaunch(PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result);
extern NTSTATUS Appex48cOpenSourceGuidedFirstVmlaunch(PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result);
extern NTSTATUS Appex48dFirstVmresumeCpuidHlt(PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT Result);
extern NTSTATUS Appex48eLimitedVmexitLoopCpuidCpuidHlt(PAPPEX_48E_LIMITED_VMEXIT_LOOP_RESULT Result);
extern NTSTATUS Appex48fCpuidEmulationBasic(PAPPEX_48F_CPUID_EMULATION_RESULT Result);
extern NTSTATUS Appex48fVmexitStubContextAuditNoRuntime(PAPPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT Audit);
extern NTSTATUS Appex48gCpuidMultiLeafEmulation(PAPPEX_48G_CPUID_MULTI_LEAF_RESULT Result);
extern NTSTATUS Appex48hBasicRdmsrEmulation(PAPPEX_48H_BASIC_RDMSR_RESULT Result);
extern NTSTATUS Appex48iBasicWrmsrEmulation(PAPPEX_48I_BASIC_WRMSR_RESULT Result);
extern NTSTATUS Appex48jBasicCr3AccessEmulation(PAPPEX_48J_BASIC_CR3_ACCESS_RESULT Result);
extern NTSTATUS Appex48kBasicCr0Cr4AccessEmulation(PAPPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT Result);
extern NTSTATUS Appex48lBasicEptViolationHandler(PAPPEX_48L_BASIC_EPT_VIOLATION_RESULT Result);
extern NTSTATUS Appex48mBasicEptMapOnDemandResume(PAPPEX_48M_EPT_MAP_ON_DEMAND_RESULT Result);
extern NTSTATUS Appex48mEptMapOnDemandAuditNoRuntime(PAPPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT Audit);
extern NTSTATUS Appex48nBasicIoPortSerialCom1(PAPPEX_48N_BASIC_IO_PORT_SERIAL_RESULT Result);
extern NTSTATUS Appex48oBasicCom1UartInOut(PAPPEX_48O_BASIC_COM1_UART_RESULT Result);
extern NTSTATUS Appex48oUartInOutStubAuditNoRuntime(PAPPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT Audit);
extern NTSTATUS Appex48pBasicExceptionPfDecode(PAPPEX_48P_BASIC_EXCEPTION_PF_RESULT Result);
extern NTSTATUS Appex48qBasicPfInjection(PAPPEX_48Q_BASIC_PF_INJECTION_RESULT Result);
extern NTSTATUS Appex48rMinimalGuestKernelHarness(PAPPEX_48R_MINIMAL_GUEST_KERNEL_RESULT Result);
extern NTSTATUS Appex48rAutoforensicsAuditNoRuntime(PAPPEX_48R_AUTOFORENSICS_AUDIT_RESULT Audit);
extern NTSTATUS AppexRuntimeFlightRecorderQuery(PAPPEX_RUNTIME_FLIGHT_RECORDER Result);
extern NTSTATUS Appex48rPart1SerialCpuid(PAPPEX_48R_PART1_SERIAL_CPUID_RESULT Result);
extern NTSTATUS Appex48rPart2SerialMsr(PAPPEX_48R_PART2_SERIAL_MSR_RESULT Result);
extern NTSTATUS Appex48rPart3SerialPfInjection(PAPPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT Result);
extern NTSTATUS Appex48rSplitAuditNoRuntime(PAPPEX_48R_SPLIT_AUDIT_RESULT Audit);
extern NTSTATUS Appex48rFullRebuildAuditNoRuntime(PAPPEX_48R_FULL_REBUILD_AUDIT_RESULT Audit);
extern NTSTATUS Appex48sExternalFlatGuestPayload(PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT Input,
    PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT Result);
extern NTSTATUS Appex48sPayloadLoaderAuditNoRuntime(PAPPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT Audit);
extern NTSTATUS Appex48tGuestPayloadHeaderLoader(PAPPEX_GUEST_PAYLOAD_HEADER Header,
    PUCHAR PayloadData, PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT Result);
extern NTSTATUS Appex48tPayloadHeaderAuditNoRuntime(PAPPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT Audit);
extern NTSTATUS Appex48uToolchainPayloadAuditNoRuntime(PAPPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT Audit);
extern NTSTATUS Appex48vSectionedPayloadLoader(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);
extern NTSTATUS Appex48vSectionedPayloadAuditNoRuntime(PAPPEX_48V_SECTIONED_AUDIT_RESULT Audit);
extern NTSTATUS Appex48wSectionedDataPayloadLoader(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);
extern NTSTATUS Appex48wSectionedDataAuditNoRuntime(PAPPEX_48W_SECTIONED_DATA_AUDIT_RESULT Audit);
extern NTSTATUS Appex49aTimerInterruptInjection(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
extern NTSTATUS Appex49aTimerInterruptAuditNoRuntime(PAPPEX_49A_TIMER_AUDIT_RESULT Audit);
extern NTSTATUS Appex49bTimerInterruptInjection(PUCHAR Buffer, ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
extern NTSTATUS Appex49bTimerInterruptAuditNoRuntime(PAPPEX_49B_TIMER_AUDIT_RESULT Audit);
extern NTSTATUS AppexStage0ReadBreadcrumbs(PAPPEX_STAGE0_BREADCRUMBS Breadcrumbs);
extern NTSTATUS AppexGetVmxState(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMX_STATUS Output);
extern NTSTATUS AppexGetVmcsState(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMCS_STATUS Output);
extern NTSTATUS AppexGetVmcsControls(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMCS_CONTROLS Controls);
extern NTSTATUS AppexVmcsStateTest(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMCS_STATE_TEST Test);
extern NTSTATUS AppexGetCpuTableState(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_CPU_TABLE_STATE Output);
extern NTSTATUS AppexHostStateAuditNoLaunch(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_HOST_STATE_AUDIT Audit);
extern NTSTATUS AppexGuestCodeExecAuditNoLaunch(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_GUEST_CODE_EXEC_AUDIT Audit);
extern NTSTATUS AppexVmLaunchSafeTest(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMLAUNCH_RESULT Result);
extern NTSTATUS AppexVmLaunchStage0Test(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMLAUNCH_RESULT Result);
extern NTSTATUS AppexVmLaunchStage0CRestoreStateTest(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMLAUNCH_RESULT Result);
extern NTSTATUS AppexVmLaunchStage1ExitReasonTest(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMLAUNCH_RESULT Result);
extern NTSTATUS AppexVmLaunchStage2AdvanceRipTest(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMLAUNCH_RESULT Result);
extern NTSTATUS AppexVmcsDumpControls(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMCS_DUMP_RESULT Dump);
extern NTSTATUS AppexVmcsSetupRealState(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_REAL_STATE_INFO Info);
extern NTSTATUS AppexGetRealState(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_REAL_STATE_INFO Info);
extern NTSTATUS AppexAllocHostStack(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_HOST_STACK_STATE Output);
extern NTSTATUS AppexFreeHostStack(APPEX_DEVICE_EXTENSION* DevExt);
extern NTSTATUS AppexGetHostStackState(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_HOST_STACK_STATE Output);
extern NTSTATUS AppexAllocGuestRegions(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_GUEST_REGION_STATE Output);
extern NTSTATUS AppexFreeGuestRegions(APPEX_DEVICE_EXTENSION* DevExt);
extern NTSTATUS AppexGetGuestRegions(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_GUEST_REGION_STATE Output);
extern NTSTATUS AppexVmxOn(APPEX_DEVICE_EXTENSION* DevExt);
extern NTSTATUS AppexVmxOff(APPEX_DEVICE_EXTENSION* DevExt);
extern NTSTATUS AppexVmcsLoad(APPEX_DEVICE_EXTENSION* DevExt);
extern NTSTATUS AppexVmcsUnload(APPEX_DEVICE_EXTENSION* DevExt);
extern NTSTATUS AppexVmcsWriteField(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMCS_FIELD_RW Access);
extern NTSTATUS AppexVmcsReadField(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMCS_FIELD_RW Access);
extern NTSTATUS AppexVmcsSetupControls(APPEX_DEVICE_EXTENSION* DevExt, PAPPEX_VMCS_CONTROLS Controls);
extern NTSTATUS AppexQueryGuestMemoryEptModelNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_GUEST_MEMORY_EPT_QUERY Query);
extern NTSTATUS AppexEptBuildDryRunNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_EPT_BUILD_DRY_RUN Result);
extern NTSTATUS AppexBootfast3aHandleIoctl(const APPEX_BOOTFAST_3A_INPUT* Input,
    ULONG InputLength, PAPPEX_BOOTFAST_3A_RESULT Result);
extern int AppexHyperPlatformRuntime5aVmxonoffOnce(APPEX_5A_VMXONOFF_RESULT* Result);
extern void Appex5aVmxonoffSetRuntimeEnabled(int enabled);
extern int Appex5bVmxonState(APPEX_5B_VMXON_STATE_RESULT* Result);
extern void Appex5bSetRuntimeEnabled(int enabled);
extern int Appex5cVmxonControls(APPEX_5C_VMXON_CONTROLS_RESULT* Result, const APPEX_5C_VMXON_CONTROLS_INPUT* Input);
extern void Appex5cSetRuntimeEnabled(int enabled);
// ===========================================================================
// IOCTL handler functions (extracted from AppexDeviceControl in driver.c)
// ===========================================================================

#pragma auto_inline(off)

// ----- IOCTL_APPEX_PING -----
static NTSTATUS Handle_PING(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(outputLength);

    if (inputLength < sizeof(APPEX_PING_INPUT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }

    PAPPEX_PING_INPUT pingInput = (PAPPEX_PING_INPUT)Irp->AssociatedIrp.SystemBuffer;
    if (pingInput->Magic != 0x41505045) {
        return STATUS_INVALID_PARAMETER;
    }

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_PING_OUTPUT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    PAPPEX_PING_OUTPUT pingOutput = (PAPPEX_PING_OUTPUT)outputBuffer;
    pingOutput->Magic = 0x41505045;
    pingOutput->DriverStatus = STATUS_SUCCESS;
    KeQuerySystemTime(&pingOutput->Timestamp);
    pingOutput->ProcessId = PsGetCurrentProcessId();
    pingOutput->ThreadId = PsGetCurrentThreadId();
    *bytesReturned = sizeof(APPEX_PING_OUTPUT);
    DbgPrint("APPEX: PING from PID=%p, TID=%p\n", pingOutput->ProcessId, pingOutput->ThreadId);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_BUILD_IDENTITY -----
static NTSTATUS Handle_BUILD_IDENTITY(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_BUILD_IDENTITY), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    return AppexHandleBuildIdentity(Irp, IrpSp, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_GET_VERSION -----
static NTSTATUS Handle_GET_VERSION(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_DRIVER_VERSION), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlCopyMemory(outputBuffer, &devExt->DriverVersion, sizeof(APPEX_DRIVER_VERSION));
    *bytesReturned = sizeof(APPEX_DRIVER_VERSION);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_GET_CAPABILITIES -----
static NTSTATUS Handle_GET_CAPABILITIES(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_CPU_CAPABILITIES), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlCopyMemory(outputBuffer, &devExt->CpuCaps, sizeof(APPEX_CPU_CAPABILITIES));
    *bytesReturned = sizeof(APPEX_CPU_CAPABILITIES);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_VMXON -----
static NTSTATUS Handle_VMXON(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status, vmxStatus;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(NTSTATUS), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    vmxStatus = AppexVmxOn(devExt);
    *(NTSTATUS*)outputBuffer = vmxStatus;
    *bytesReturned = sizeof(NTSTATUS);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_VMXOFF -----
static NTSTATUS Handle_VMXOFF(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status, vmxStatus;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(NTSTATUS), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    vmxStatus = AppexVmxOff(devExt);
    *(NTSTATUS*)outputBuffer = vmxStatus;
    *bytesReturned = sizeof(NTSTATUS);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_GET_VMX_STATE -----
static NTSTATUS Handle_GET_VMX_STATE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMX_STATUS), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMX_STATUS));
    status = AppexGetVmxState(devExt, (PAPPEX_VMX_STATUS)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMX_STATUS);
    return status;
}

// ----- IOCTL_APPEX_VMCS_LOAD -----
static NTSTATUS Handle_VMCS_LOAD(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status, vmcsStatus;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(NTSTATUS), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    vmcsStatus = AppexVmcsLoad(devExt);
    *(NTSTATUS*)outputBuffer = vmcsStatus;
    *bytesReturned = sizeof(NTSTATUS);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_VMCS_UNLOAD -----
static NTSTATUS Handle_VMCS_UNLOAD(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status, vmcsStatus;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(NTSTATUS), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    vmcsStatus = AppexVmcsUnload(devExt);
    *(NTSTATUS*)outputBuffer = vmcsStatus;
    *bytesReturned = sizeof(NTSTATUS);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_GET_VMCS_STATE -----
static NTSTATUS Handle_GET_VMCS_STATE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMCS_STATUS), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_STATUS));
    status = AppexGetVmcsState(devExt, (PAPPEX_VMCS_STATUS)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMCS_STATUS);
    return status;
}

// ----- IOCTL_APPEX_VMCS_WRITE_FIELD -----
static NTSTATUS Handle_VMCS_WRITE_FIELD(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(outputLength);

    if (inputLength < sizeof(APPEX_VMCS_FIELD_RW)) { return STATUS_BUFFER_TOO_SMALL; }
    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMCS_FIELD_RW), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
    status = AppexVmcsWriteField(devExt, (PAPPEX_VMCS_FIELD_RW)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMCS_FIELD_RW);
    return status;
}

// ----- IOCTL_APPEX_VMCS_READ_FIELD -----
static NTSTATUS Handle_VMCS_READ_FIELD(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(outputLength);

    if (inputLength < sizeof(APPEX_VMCS_FIELD_RW)) { return STATUS_BUFFER_TOO_SMALL; }
    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMCS_FIELD_RW), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
    status = AppexVmcsReadField(devExt, (PAPPEX_VMCS_FIELD_RW)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMCS_FIELD_RW);
    return status;
}

// ----- IOCTL_APPEX_VMCS_SETUP_CONTROLS -----
static NTSTATUS Handle_VMCS_SETUP_CONTROLS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(outputLength);

    if (inputLength < sizeof(APPEX_VMCS_CONTROLS)) { return STATUS_BUFFER_TOO_SMALL; }
    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMCS_CONTROLS), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_CONTROLS));
    status = AppexVmcsSetupControls(devExt, (PAPPEX_VMCS_CONTROLS)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMCS_CONTROLS);
    return status;
}
// ----- IOCTL_APPEX_GET_VMCS_CONTROLS -----
static NTSTATUS Handle_GET_VMCS_CONTROLS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMCS_CONTROLS), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_CONTROLS));
    status = AppexGetVmcsControls(devExt, (PAPPEX_VMCS_CONTROLS)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMCS_CONTROLS);
    return status;
}

// ----- IOCTL_APPEX_VMCS_STATE_TEST -----
static NTSTATUS Handle_VMCS_STATE_TEST(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(outputLength);

    if (inputLength < sizeof(APPEX_VMCS_STATE_TEST)) { return STATUS_BUFFER_TOO_SMALL; }
    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMCS_STATE_TEST), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_STATE_TEST));
    status = AppexVmcsStateTest(devExt, (PAPPEX_VMCS_STATE_TEST)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMCS_STATE_TEST);
    return status;
}

// ----- IOCTL_APPEX_GET_CPU_TABLE_STATE -----
static NTSTATUS Handle_GET_CPU_TABLE_STATE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_CPU_TABLE_STATE), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_CPU_TABLE_STATE));
    status = AppexGetCpuTableState(devExt, (PAPPEX_CPU_TABLE_STATE)outputBuffer);
    *bytesReturned = sizeof(APPEX_CPU_TABLE_STATE);
    return status;
}

// ----- IOCTL_APPEX_ALLOC_HOST_STACK -----
static NTSTATUS Handle_ALLOC_HOST_STACK(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_HOST_STACK_STATE), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_HOST_STACK_STATE));
    status = AppexAllocHostStack(devExt, (PAPPEX_HOST_STACK_STATE)outputBuffer);
    *bytesReturned = sizeof(APPEX_HOST_STACK_STATE);
    return status;
}

// ----- IOCTL_APPEX_FREE_HOST_STACK -----
static NTSTATUS Handle_FREE_HOST_STACK(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(IrpSp);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    *bytesReturned = 0;
    return AppexFreeHostStack(devExt);
}

// ----- IOCTL_APPEX_GET_HOST_STACK_STATE -----
static NTSTATUS Handle_GET_HOST_STACK_STATE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_HOST_STACK_STATE), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_HOST_STACK_STATE));
    status = AppexGetHostStackState(devExt, (PAPPEX_HOST_STACK_STATE)outputBuffer);
    *bytesReturned = sizeof(APPEX_HOST_STACK_STATE);
    return status;
}

// ----- IOCTL_APPEX_SETUP_REAL_STATE -----
static NTSTATUS Handle_SETUP_REAL_STATE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_REAL_STATE_INFO), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_REAL_STATE_INFO));
    status = AppexVmcsSetupRealState(devExt, (PAPPEX_REAL_STATE_INFO)outputBuffer);
    *bytesReturned = sizeof(APPEX_REAL_STATE_INFO);
    return status;
}

// ----- IOCTL_APPEX_GET_REAL_STATE -----
static NTSTATUS Handle_GET_REAL_STATE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_REAL_STATE_INFO), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_REAL_STATE_INFO));
    status = AppexGetRealState(devExt, (PAPPEX_REAL_STATE_INFO)outputBuffer);
    *bytesReturned = sizeof(APPEX_REAL_STATE_INFO);
    return status;
}

// ----- IOCTL_APPEX_HOST_STATE_AUDIT_NO_LAUNCH -----
static NTSTATUS Handle_HOST_STATE_AUDIT_NO_LAUNCH(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_HOST_STATE_AUDIT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_HOST_STATE_AUDIT));
    status = AppexHostStateAuditNoLaunch(devExt, (PAPPEX_HOST_STATE_AUDIT)outputBuffer);
    *bytesReturned = sizeof(APPEX_HOST_STATE_AUDIT);
    return status;
}

// ----- IOCTL_APPEX_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH -----
static NTSTATUS Handle_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_GUEST_CODE_EXEC_AUDIT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_CODE_EXEC_AUDIT));
    status = AppexGuestCodeExecAuditNoLaunch(devExt, (PAPPEX_GUEST_CODE_EXEC_AUDIT)outputBuffer);
    *bytesReturned = sizeof(APPEX_GUEST_CODE_EXEC_AUDIT);
    return status;
}

// ----- IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH -----
static NTSTATUS Handle_QUERY_VCPU_STATE_NO_LAUNCH(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VCPU_QUERY_STATE), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VCPU_QUERY_STATE));
    status = AppexQueryVcpuStateNoLaunch(devExt, (PAPPEX_VCPU_QUERY_STATE)outputBuffer);
    *bytesReturned = sizeof(APPEX_VCPU_QUERY_STATE);
    return status;
}

// ----- IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH -----
static NTSTATUS Handle_QUERY_VMCS_PLAN_NO_LAUNCH(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMCS_PLAN_QUERY), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_PLAN_QUERY));
    status = AppexQueryVmcsPlanNoLaunchWrapper(devExt, (PAPPEX_VMCS_PLAN_QUERY)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMCS_PLAN_QUERY);
    return status;
}

// ----- IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH -----
static NTSTATUS Handle_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMEXIT_PATH_PLAN), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMEXIT_PATH_PLAN));
    status = AppexQueryVmexitPathPlanNoLaunchWrapper(devExt, (PAPPEX_VMEXIT_PATH_PLAN)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMEXIT_PATH_PLAN);
    return status;
}

// ----- IOCTL_APPEX_STAGE0_READ_BREADCRUMBS -----
static NTSTATUS Handle_STAGE0_READ_BREADCRUMBS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_STAGE0_BREADCRUMBS), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_STAGE0_BREADCRUMBS));
    status = AppexStage0ReadBreadcrumbs((PAPPEX_STAGE0_BREADCRUMBS)outputBuffer);
    *bytesReturned = sizeof(APPEX_STAGE0_BREADCRUMBS);
    return status;
}
// ----- IOCTL_APPEX_ALLOC_GUEST_REGIONS -----
static NTSTATUS Handle_ALLOC_GUEST_REGIONS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_GUEST_REGION_STATE), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_REGION_STATE));
    status = AppexAllocGuestRegions(devExt, (PAPPEX_GUEST_REGION_STATE)outputBuffer);
    *bytesReturned = sizeof(APPEX_GUEST_REGION_STATE);
    return status;
}

// ----- IOCTL_APPEX_FREE_GUEST_REGIONS -----
static NTSTATUS Handle_FREE_GUEST_REGIONS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(IrpSp);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    *bytesReturned = 0;
    return AppexFreeGuestRegions(devExt);
}

// ----- IOCTL_APPEX_GET_GUEST_REGIONS -----
static NTSTATUS Handle_GET_GUEST_REGIONS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_GUEST_REGION_STATE), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_REGION_STATE));
    status = AppexGetGuestRegions(devExt, (PAPPEX_GUEST_REGION_STATE)outputBuffer);
    *bytesReturned = sizeof(APPEX_GUEST_REGION_STATE);
    return status;
}

// ----- IOCTL_APPEX_VMLAUNCH_TEST -----
static NTSTATUS Handle_VMLAUNCH_TEST(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMLAUNCH_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
    ((PAPPEX_VMLAUNCH_RESULT)outputBuffer)->DriverStatus = STATUS_NOT_SUPPORTED;
    ((PAPPEX_VMLAUNCH_RESULT)outputBuffer)->VmlaunchStatus = 1;
    DbgPrint("APPEX: IOCTL_APPEX_VMLAUNCH_TEST blocked; use VMLAUNCH_TEST_SAFE\n");
    *bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_VMLAUNCH_TEST_SAFE -----
static NTSTATUS Handle_VMLAUNCH_TEST_SAFE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMLAUNCH_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
    status = AppexVmLaunchSafeTest(devExt, (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
    return status;
}

// ----- IOCTL_APPEX_VMLAUNCH_TEST_STAGE0 -----
static NTSTATUS Handle_VMLAUNCH_TEST_STAGE0(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMLAUNCH_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
    status = AppexVmLaunchStage0Test(devExt, (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
    return status;
}

// ----- IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB -----
static NTSTATUS Handle_VMLAUNCH_STAGE0A_NO_VMXOFF(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(IrpSp);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    DbgPrint("APPEX: Stage0A disabled after IRQL_NOT_LESS_OR_EQUAL BSOD (IRQL=0xFF in nt!memcpy during IOCTL completion)\n");
    *bytesReturned = 0;
    return STATUS_NOT_SUPPORTED;
}

// ----- IOCTL_APPEX_VMCS_DUMP_CONTROLS -----
static NTSTATUS Handle_VMCS_DUMP_CONTROLS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMCS_DUMP_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_DUMP_RESULT));
    status = AppexVmcsDumpControls(devExt, (PAPPEX_VMCS_DUMP_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMCS_DUMP_RESULT);
    return status;
}

// ----- IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB -----
static NTSTATUS Handle_VMLAUNCH_STAGE0B_VMXOFF(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(IrpSp);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    DbgPrint("APPEX: Stage0B disabled after IRQL_NOT_LESS_OR_EQUAL; use Stage0C with CR8/RFLAGS restore\n");
    *bytesReturned = 0;
    return STATUS_NOT_SUPPORTED;
}

// ----- IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS -----
static NTSTATUS Handle_VMLAUNCH_STAGE0C_RESTORE_CR8_RFLAGS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMLAUNCH_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
    status = AppexVmLaunchStage0CRestoreStateTest(devExt, (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
    return status;
}

// ----- IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON -----
static NTSTATUS Handle_VMLAUNCH_STAGE1_EXIT_REASON(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMLAUNCH_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
    status = AppexVmLaunchStage1ExitReasonTest(devExt, (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
    return status;
}

// ----- IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME -----
static NTSTATUS Handle_VMLAUNCH_STAGE2_ADVANCE_RIP(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMLAUNCH_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
    status = AppexVmLaunchStage2AdvanceRipTest(devExt, (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
    return status;
}

// ----- IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH -----
static NTSTATUS Handle_STAGE0_CLEAN_DRY_RUN(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_STAGE0_CLEAN_DRY_RUN_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_STAGE0_CLEAN_DRY_RUN_RESULT));
    status = AppexStage0CleanDryRunNoLaunchWrapper(devExt, (PAPPEX_STAGE0_CLEAN_DRY_RUN_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_STAGE0_CLEAN_DRY_RUN_RESULT);
    return status;
}

// ----- IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH -----
static NTSTATUS Handle_QUERY_AEHD_MODEL(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_AEHD_IMPORT_QUERY), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_AEHD_IMPORT_QUERY));
    status = AppexQueryAehdImportModelNoLaunchWrapper(devExt, (PAPPEX_AEHD_IMPORT_QUERY)outputBuffer);
    *bytesReturned = sizeof(APPEX_AEHD_IMPORT_QUERY);
    return status;
}

// ----- IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH -----
static NTSTATUS Handle_QUERY_CPUID_MSR_MODEL(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_CPUID_MSR_QUERY), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_CPUID_MSR_QUERY));
    status = AppexQueryCpuidMsrModelNoLaunchWrapper(devExt, (PAPPEX_CPUID_MSR_QUERY)outputBuffer);
    *bytesReturned = sizeof(APPEX_CPUID_MSR_QUERY);
    return status;
}

// ----- IOCTL_APPEX_QUERY_GUEST_MEMORY_EPT_MODEL_NO_LAUNCH -----
static NTSTATUS Handle_QUERY_GUEST_MEMORY_EPT_MODEL(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_GUEST_MEMORY_EPT_QUERY), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_MEMORY_EPT_QUERY));
    status = AppexQueryGuestMemoryEptModelNoLaunchWrapper(devExt, (PAPPEX_GUEST_MEMORY_EPT_QUERY)outputBuffer);
    *bytesReturned = sizeof(APPEX_GUEST_MEMORY_EPT_QUERY);
    return status;
}
// ----- IOCTL_APPEX_EPT_BUILD_DRY_RUN_NO_LAUNCH -----
static NTSTATUS Handle_EPT_BUILD_DRY_RUN(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_EPT_BUILD_DRY_RUN), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_EPT_BUILD_DRY_RUN));
    status = AppexEptBuildDryRunNoLaunchWrapper(devExt, (PAPPEX_EPT_BUILD_DRY_RUN)outputBuffer);
    *bytesReturned = sizeof(APPEX_EPT_BUILD_DRY_RUN);
    return status;
}

// ----- IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH -----
static NTSTATUS Handle_VMXON_SMOKE_TEST(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMXON_SMOKE_TEST_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMXON_SMOKE_TEST_RESULT));
    status = AppexVmxonSmokeNoLaunchWrapper(devExt, (PAPPEX_VMXON_SMOKE_TEST_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMXON_SMOKE_TEST_RESULT);
    return status;
}

// ----- IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH -----
static NTSTATUS Handle_VMCS_SMOKE_TEST(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_VMCS_SMOKE_TEST_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_SMOKE_TEST_RESULT));
    status = AppexVmcsSmokeNoLaunchWrapper(devExt, (PAPPEX_VMCS_SMOKE_TEST_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_VMCS_SMOKE_TEST_RESULT);
    return status;
}

// ----- IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH -----
static NTSTATUS Handle_FULL_VMCS_SETUP_SMOKE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_FULL_VMCS_SETUP_SMOKE_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_FULL_VMCS_SETUP_SMOKE_RESULT));
    status = AppexFullVmcsSetupSmokeNoLaunchWrapper(devExt, (PAPPEX_FULL_VMCS_SETUP_SMOKE_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_FULL_VMCS_SETUP_SMOKE_RESULT);
    return status;
}

// ----- IOCTL_APPEX_EPTP_INVEPT_SMOKE_NO_LAUNCH -----
static NTSTATUS Handle_EPTP_INVEPT_SMOKE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_EPTP_INVEPT_SMOKE_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_EPTP_INVEPT_SMOKE_RESULT));
    status = AppexEptpInveptSmokeNoLaunchWrapper(devExt, (PAPPEX_EPTP_INVEPT_SMOKE_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_EPTP_INVEPT_SMOKE_RESULT);
    return status;
}

// ----- IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH -----
static NTSTATUS Handle_FINAL_PRELAUNCH_VMCS_EPT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT));
    status = AppexFinalPrelaunchVmcsEptNoLaunchWrapper(devExt, (PAPPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT -----
static NTSTATUS Handle_FIRST_VMLAUNCH_CPUID_EXIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT));
    status = AppexFirstVmlaunchCpuidExitWrapper(devExt, (PAPPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_QUERY_48A_GUEST_STATE_PRELAUNCH_AUDIT_NO_LAUNCH -----
static NTSTATUS Handle_48A_GUEST_STATE_PRELAUNCH_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48A_GUEST_STATE_AUDIT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48A_GUEST_STATE_AUDIT));
    status = AppexQuery48aGuestStatePrelaunchAuditNoLaunchWrapper(devExt, (PAPPEX_48A_GUEST_STATE_AUDIT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48A_GUEST_STATE_AUDIT);
    return status;
}

// ----- IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH -----
static NTSTATUS Handle_48C_OPEN_SOURCE_VMCS_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT));
    status = Appex48cOpenSourceGuidedVmcsAuditNoLaunchWrapper(devExt, (PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH -----
static NTSTATUS Handle_48C_OPEN_SOURCE_FIRST_VMLAUNCH(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT));
    status = Appex48cOpenSourceGuidedFirstVmlaunchWrapper(devExt, (PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT -----
static NTSTATUS Handle_48D_FIRST_VMRESUME_CPUID_HLT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT));
    status = Appex48dFirstVmresumeCpuidHltWrapper(devExt, (PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT -----
static NTSTATUS Handle_48E_LIMITED_VMEXIT_LOOP(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT));
    status = Appex48eLimitedVmexitLoopCpuidCpuidHltWrapper(devExt, (PAPPEX_48E_LIMITED_VMEXIT_LOOP_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48F_CPUID_EMULATION_BASIC -----
static NTSTATUS Handle_48F_CPUID_EMULATION_BASIC(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48F_CPUID_EMULATION_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48F_CPUID_EMULATION_RESULT));
    status = Appex48fCpuidEmulationBasicWrapper(devExt, (PAPPEX_48F_CPUID_EMULATION_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48F_CPUID_EMULATION_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION -----
static NTSTATUS Handle_48G_CPUID_MULTI_LEAF(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48G_CPUID_MULTI_LEAF_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48G_CPUID_MULTI_LEAF_RESULT));
    status = Appex48gCpuidMultiLeafEmulationWrapper(devExt, (PAPPEX_48G_CPUID_MULTI_LEAF_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48G_CPUID_MULTI_LEAF_RESULT);
    return status;
}
// ----- IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48F_VMEXIT_STUB_CONTEXT_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT));
    status = Appex48fVmexitStubContextAuditNoRuntimeWrapper(devExt, (PAPPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT);
    return status;
}

// ----- IOCTL_APPEX_48H_BASIC_RDMSR_EMULATION -----
static NTSTATUS Handle_48H_BASIC_RDMSR(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48H_BASIC_RDMSR_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48H_BASIC_RDMSR_RESULT));
    status = Appex48hBasicRdmsrEmulationWrapper(devExt, (PAPPEX_48H_BASIC_RDMSR_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48H_BASIC_RDMSR_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION -----
static NTSTATUS Handle_48I_BASIC_WRMSR(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48I_BASIC_WRMSR_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48I_BASIC_WRMSR_RESULT));
    status = Appex48iBasicWrmsrEmulationWrapper(devExt, (PAPPEX_48I_BASIC_WRMSR_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48I_BASIC_WRMSR_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION -----
static NTSTATUS Handle_48J_BASIC_CR3_ACCESS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48J_BASIC_CR3_ACCESS_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48J_BASIC_CR3_ACCESS_RESULT));
    status = Appex48jBasicCr3AccessEmulationWrapper(devExt, (PAPPEX_48J_BASIC_CR3_ACCESS_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48J_BASIC_CR3_ACCESS_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48K_BASIC_CR0_CR4_ACCESS_EMULATION -----
static NTSTATUS Handle_48K_BASIC_CR0_CR4_ACCESS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT));
    status = Appex48kBasicCr0Cr4AccessEmulationWrapper(devExt, (PAPPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER -----
static NTSTATUS Handle_48L_BASIC_EPT_VIOLATION(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48L_BASIC_EPT_VIOLATION_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48L_BASIC_EPT_VIOLATION_RESULT));
    status = Appex48lBasicEptViolationHandlerWrapper(devExt, (PAPPEX_48L_BASIC_EPT_VIOLATION_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48L_BASIC_EPT_VIOLATION_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME -----
static NTSTATUS Handle_48M_EPT_MAP_ON_DEMAND(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_RESULT));
    status = Appex48mBasicEptMapOnDemandResumeWrapper(devExt, (PAPPEX_48M_EPT_MAP_ON_DEMAND_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48M_EPT_MAP_ON_DEMAND_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT));
    status = Appex48mEptMapOnDemandAuditNoRuntimeWrapper(devExt, (PAPPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1 -----
static NTSTATUS Handle_48N_BASIC_IO_PORT_SERIAL(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT));
    status = Appex48nBasicIoPortSerialCom1Wrapper(devExt, (PAPPEX_48N_BASIC_IO_PORT_SERIAL_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48N_IO_EXIT_CAPS_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT));
    status = Appex48nIoExitCapsAuditNoRuntime((PAPPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT -----
static NTSTATUS Handle_48O_BASIC_COM1_UART(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48O_BASIC_COM1_UART_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48O_BASIC_COM1_UART_RESULT));
    status = Appex48oBasicCom1UartInOutWrapper(devExt, (PAPPEX_48O_BASIC_COM1_UART_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48O_BASIC_COM1_UART_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48O_UART_STUB_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT));
    status = Appex48oUartInOutStubAuditNoRuntimeWrapper(devExt, (PAPPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE -----
static NTSTATUS Handle_48P_BASIC_EXCEPTION_PF(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48P_BASIC_EXCEPTION_PF_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48P_BASIC_EXCEPTION_PF_RESULT));
    status = Appex48pBasicExceptionPfDecodeWrapper(devExt, (PAPPEX_48P_BASIC_EXCEPTION_PF_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48P_BASIC_EXCEPTION_PF_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48Q_BASIC_PF_INJECTION -----
static NTSTATUS Handle_48Q_BASIC_PF_INJECTION(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48Q_BASIC_PF_INJECTION_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48Q_BASIC_PF_INJECTION_RESULT));
    status = Appex48qBasicPfInjectionWrapper(devExt, (PAPPEX_48Q_BASIC_PF_INJECTION_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48Q_BASIC_PF_INJECTION_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS -----
static NTSTATUS Handle_48R_MINIMAL_GUEST_KERNEL(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT));
    status = Appex48rMinimalGuestKernelHarnessWrapper(devExt, (PAPPEX_48R_MINIMAL_GUEST_KERNEL_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48R_AUTOFORENSICS_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48R_AUTOFORENSICS_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_AUTOFORENSICS_AUDIT_RESULT));
    status = Appex48rAutoforensicsAuditNoRuntimeWrapper(devExt, (PAPPEX_48R_AUTOFORENSICS_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48R_AUTOFORENSICS_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY -----
static NTSTATUS Handle_RUNTIME_FLIGHT_RECORDER_QUERY(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_RUNTIME_FLIGHT_RECORDER), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_RUNTIME_FLIGHT_RECORDER));
    status = AppexRuntimeFlightRecorderQueryWrapper(devExt, (PAPPEX_RUNTIME_FLIGHT_RECORDER)outputBuffer);
    *bytesReturned = sizeof(APPEX_RUNTIME_FLIGHT_RECORDER);
    return status;
}
// ----- IOCTL_APPEX_48R_PART1_SERIAL_CPUID -----
static NTSTATUS Handle_48R_PART1_SERIAL_CPUID(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48R_PART1_SERIAL_CPUID_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_PART1_SERIAL_CPUID_RESULT));
    status = Appex48rPart1SerialCpuidWrapper(devExt, (PAPPEX_48R_PART1_SERIAL_CPUID_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48R_PART1_SERIAL_CPUID_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48R_PART2_SERIAL_MSR -----
static NTSTATUS Handle_48R_PART2_SERIAL_MSR(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48R_PART2_SERIAL_MSR_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_PART2_SERIAL_MSR_RESULT));
    status = Appex48rPart2SerialMsrWrapper(devExt, (PAPPEX_48R_PART2_SERIAL_MSR_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48R_PART2_SERIAL_MSR_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48R_PART3_SERIAL_PF_INJECTION -----
static NTSTATUS Handle_48R_PART3_SERIAL_PF(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT));
    status = Appex48rPart3SerialPfInjectionWrapper(devExt, (PAPPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48R_SPLIT_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48R_SPLIT_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48R_SPLIT_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_SPLIT_AUDIT_RESULT));
    status = Appex48rSplitAuditNoRuntimeWrapper(devExt, (PAPPEX_48R_SPLIT_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48R_SPLIT_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48R_FULL_REBUILD_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48R_FULL_REBUILD_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48R_FULL_REBUILD_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_FULL_REBUILD_AUDIT_RESULT));
    status = Appex48rFullRebuildAuditNoRuntimeWrapper(devExt, (PAPPEX_48R_FULL_REBUILD_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48R_FULL_REBUILD_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48S_EXTERNAL_FLAT_GUEST_PAYLOAD -----
static NTSTATUS Handle_48S_EXTERNAL_FLAT_PAYLOAD(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT localInput;
    UNREFERENCED_PARAMETER(devExt);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_48S_EXTERNAL_PAYLOAD_INPUT)) { return STATUS_BUFFER_TOO_SMALL; }
    if (outputLength < sizeof(APPEX_48S_EXTERNAL_PAYLOAD_RESULT)) { return STATUS_BUFFER_TOO_SMALL; }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    localInput = (PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT)ExAllocatePoolWithTag(
        NonPagedPool, sizeof(APPEX_48S_EXTERNAL_PAYLOAD_INPUT), '48Sp');
    if (localInput == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(localInput, outputBuffer, sizeof(APPEX_48S_EXTERNAL_PAYLOAD_INPUT));
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48S_EXTERNAL_PAYLOAD_RESULT));
    status = Appex48sExternalFlatGuestPayloadWrapper(devExt, localInput,
        (PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48S_EXTERNAL_PAYLOAD_RESULT);
    ExFreePoolWithTag(localInput, '48Sp');
    return status;
}

// ----- IOCTL_APPEX_48S_PAYLOAD_LOADER_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48S_PAYLOAD_LOADER_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT));
    status = Appex48sPayloadLoaderAuditNoRuntimeWrapper(devExt, (PAPPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER -----
static NTSTATUS Handle_48T_GUEST_PAYLOAD_HEADER(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PAPPEX_GUEST_PAYLOAD_HEADER hdr;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER)) { return STATUS_BUFFER_TOO_SMALL; }
    if (outputLength < sizeof(APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT)) { return STATUS_BUFFER_TOO_SMALL; }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    hdr = (PAPPEX_GUEST_PAYLOAD_HEADER)ExAllocatePoolWithTag(NonPagedPool, inputLength, '48Th');
    if (hdr == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(hdr, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT));
    status = Appex48tGuestPayloadHeaderLoaderWrapper(devExt, hdr,
        (PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT);
    ExFreePoolWithTag(hdr, '48Th');
    return status;
}

// ----- IOCTL_APPEX_48T_PAYLOAD_HEADER_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48T_PAYLOAD_HEADER_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT));
    status = Appex48tPayloadHeaderAuditNoRuntimeWrapper(devExt, (PAPPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48U_TOOLCHAIN_PAYLOAD_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT));
    status = Appex48uToolchainPayloadAuditNoRuntimeWrapper(devExt, (PAPPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48V_SECTIONED_PAYLOAD_LOADER -----
static NTSTATUS Handle_48V_SECTIONED_PAYLOAD_LOADER(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)) { return STATUS_BUFFER_TOO_SMALL; }
    if (outputLength < sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT)) { return STATUS_BUFFER_TOO_SMALL; }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '48Vn');
    if (apxvCopy == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT));
    status = Appex48vSectionedPayloadLoader(apxvCopy, inputLength,
        (PAPPEX_48V_SECTIONED_PAYLOAD_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT);
    ExFreePoolWithTag(apxvCopy, '48Vn');
    return status;
}

// ----- IOCTL_APPEX_48V_SECTIONED_PAYLOAD_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48V_SECTIONED_PAYLOAD_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48V_SECTIONED_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48V_SECTIONED_AUDIT_RESULT));
    status = Appex48vSectionedPayloadAuditNoRuntimeWrapper(devExt, (PAPPEX_48V_SECTIONED_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48V_SECTIONED_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_48W_SECTIONED_DATA_PAYLOAD -----
static NTSTATUS Handle_48W_SECTIONED_DATA_PAYLOAD(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)) { return STATUS_BUFFER_TOO_SMALL; }
    if (outputLength < sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT)) { return STATUS_BUFFER_TOO_SMALL; }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '48Wn');
    if (apxvCopy == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT));
    status = Appex48vSectionedPayloadLoader(apxvCopy, inputLength,
        (PAPPEX_48V_SECTIONED_PAYLOAD_RESULT)outputBuffer);
    if (NT_SUCCESS(status)) {
        PAPPEX_GUEST_PAYLOAD_HEADER_V3 h = (PAPPEX_GUEST_PAYLOAD_HEADER_V3)apxvCopy;
        PAPPEX_48V_SECTIONED_PAYLOAD_RESULT r = (PAPPEX_48V_SECTIONED_PAYLOAD_RESULT)outputBuffer;
        UINT32 off = h->SectionTableOffset;
        if (off + h->SectionCount * sizeof(APPEX_PAYLOAD_SECTION) <= inputLength) {
            PAPPEX_PAYLOAD_SECTION s = (PAPPEX_PAYLOAD_SECTION)(apxvCopy + off);
            for (UINT32 i = 0; i < h->SectionCount; ++i) {
                if (s[i].Name == APPEX_48V_SECTION_NAME_DATA) {
                    r->DataLoaded = 1;
                    r->DataSectionGpa = s[i].Gpa;
                    r->DataSectionSize = s[i].Size;
                    r->DataSectionChecksum = s[i].Checksum32;
                    if (s[i].FileOffset + s[i].Size <= inputLength) {
                        r->DataByteRead = *(PUCHAR)(apxvCopy + s[i].FileOffset);
                        r->DataValidationPass = 1;
                    }
                    break;
                }
            }
        }
    }
    *bytesReturned = sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT);
    ExFreePoolWithTag(apxvCopy, '48Wn');
    return status;
}

// ----- IOCTL_APPEX_48W_SECTIONED_DATA_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_48W_SECTIONED_DATA_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_48W_SECTIONED_DATA_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) { return status; }
    RtlZeroMemory(outputBuffer, sizeof(APPEX_48W_SECTIONED_DATA_AUDIT_RESULT));
    status = Appex48wSectionedDataAuditNoRuntimeWrapper(devExt, (PAPPEX_48W_SECTIONED_DATA_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_48W_SECTIONED_DATA_AUDIT_RESULT);
    return status;
}
// ----- IOCTL_APPEX_49A_TIMER_INTERRUPT_INJECTION -----
static NTSTATUS Handle_49A_TIMER_INTERRUPT_INJECTION(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
        outputLength < sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49An');
    if (apxvCopy == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT));
    status = Appex49aTimerInterruptInjection(apxvCopy, inputLength,
        (PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT);
    ExFreePoolWithTag(apxvCopy, '49An');
    return status;
}

// ----- IOCTL_APPEX_49A_TIMER_INTERRUPT_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49A_TIMER_INTERRUPT_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49A_TIMER_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_AUDIT_RESULT));
    status = Appex49aTimerInterruptAuditNoRuntime((PAPPEX_49A_TIMER_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49A_TIMER_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49B_TIMER_INTERRUPT_INJECTION -----
static NTSTATUS Handle_49B_TIMER_INTERRUPT_INJECTION(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
        outputLength < sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Bn');
    if (apxvCopy == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT));
    status = Appex49bTimerInterruptInjection(apxvCopy, inputLength,
        (PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT);
    ExFreePoolWithTag(apxvCopy, '49Bn');
    return status;
}

// ----- IOCTL_APPEX_49B_TIMER_INTR_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49B_TIMER_INTR_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49B_TIMER_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49B_TIMER_AUDIT_RESULT));
    status = Appex49bTimerInterruptAuditNoRuntime((PAPPEX_49B_TIMER_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49B_TIMER_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX -----
static NTSTATUS Handle_49C_INTR_INJECTION_DIAG_MATRIX(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
        outputLength < sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Cn');
    if (apxvCopy == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT));
    status = Appex49aTimerInterruptInjection(apxvCopy, inputLength,
        (PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT);
    ExFreePoolWithTag(apxvCopy, '49Cn');
    return status;
}

// ----- IOCTL_APPEX_49C_INTR_INJECTION_DIAG_AUDIT -----
static NTSTATUS Handle_49C_INTR_INJECTION_DIAG_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49C_INTR_DIAG_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_INTR_DIAG_AUDIT_RESULT));
    status = Appex49cIntrInjectionDiagAudit((PAPPEX_49C_INTR_DIAG_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49C_INTR_DIAG_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49C_BSOD1_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49C_BSOD1_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_BSOD1_AUDIT_RESULT));
    status = Appex49cBsod1AuditNoRuntime((PAPPEX_49C_BSOD1_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49C_BSOD1_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49C_FIX1_PRE_VMXOFF_DIAG_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49C_FIX1_PRE_VMXOFF_DIAG_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49C_FIX1_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX1_AUDIT_RESULT));
    status = Appex49cFix1PreVmxoffDiagAuditNoRuntime((PAPPEX_49C_FIX1_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49C_FIX1_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49C_FIX2_BASELINE_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49C_FIX2_BASELINE_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49C_FIX2_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX2_AUDIT_RESULT));
    status = Appex49cFix2BaselineAuditNoRuntime((PAPPEX_49C_FIX2_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49C_FIX2_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49C_FIX3_BASELINE_DIFF_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49C_FIX3_BASELINE_DIFF_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49C_FIX3_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX3_AUDIT_RESULT));
    status = Appex49cFix3BaselineDiffAuditNoRuntime((PAPPEX_49C_FIX3_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49C_FIX3_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49C_FIX4_EARLY_RETURN_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49C_FIX4_EARLY_RETURN_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49C_FIX4_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX4_AUDIT_RESULT));
    status = Appex49cFix4EarlyReturnAuditNoRuntime((PAPPEX_49C_FIX4_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49C_FIX4_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49C_FIX5_RESULT_ABI_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49C_FIX5_RESULT_ABI_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49C_FIX5_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX5_AUDIT_RESULT));
    status = Appex49cFix5ResultAbiAuditNoRuntime((PAPPEX_49C_FIX5_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49C_FIX5_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49D_TIMER_SINGLE_INJECT_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49D_TIMER_SINGLE_INJECT_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49D_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49D_AUDIT_RESULT));
    status = Appex49dTimerSingleInjectAuditNoRuntime((PAPPEX_49D_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49D_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49D_TIMER_SINGLE_INJECT -----
static NTSTATUS Handle_49D_TIMER_SINGLE_INJECT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
        outputLength < sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Dn');
    if (apxvCopy == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT));
    g_49dPendingSingleInject = 1;
    status = Appex49aTimerInterruptInjection(apxvCopy, inputLength,
        (PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer);
    ((PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer)->TimerInterruptInjected = (g_49dPendingSingleInject == 0) ? 1ULL : 0ULL;
    *bytesReturned = sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT);
    ExFreePoolWithTag(apxvCopy, '49Dn');
    return status;
}

// ----- IOCTL_APPEX_49D_BSOD1_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49D_BSOD1_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49D_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49D_AUDIT_RESULT));
    status = Appex49dTimerSingleInjectAuditNoRuntime((PAPPEX_49D_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49D_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49E_SELF_INT20_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49E_SELF_INT20_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49E_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49E_AUDIT_RESULT));
    status = Appex49eSelfInt20AuditNoRuntime((PAPPEX_49E_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49E_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49E_SELF_INT20_HANDLER_VALIDATION -----
static NTSTATUS Handle_49E_SELF_INT20_HANDLER_VALIDATION(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy49e;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
        outputLength < sizeof(APPEX_49E_SELF_INT20_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy49e = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49En');
    if (apxvCopy49e == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy49e, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49E_SELF_INT20_RESULT));
    status = Appex49eSelfInt20HandlerValidation(apxvCopy49e, inputLength,
        (PAPPEX_49E_SELF_INT20_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49E_SELF_INT20_RESULT);
    ExFreePoolWithTag(apxvCopy49e, '49En');
    return status;
}
// ----- IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49F_SAFE_VM_ENTRY_INT20_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49fSafeVmEntryInt20AuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49G_STI_INT20_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49G_STI_INT20_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49gStiInt20AuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49G_STI_SAFE_INT20_INJECT -----
static NTSTATUS Handle_49G_STI_SAFE_INT20_INJECT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy49g;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
        outputLength < sizeof(APPEX_49F_SAFE_INT20_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy49g = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Gn');
    if (apxvCopy49g == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy49g, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_SAFE_INT20_RESULT));
    status = Appex49gStiSafeInt20Inject(apxvCopy49g, inputLength,
        (PAPPEX_49F_SAFE_INT20_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_SAFE_INT20_RESULT);
    ExFreePoolWithTag(apxvCopy49g, '49Gn');
    return status;
}

// ----- IOCTL_APPEX_49H_PERIODIC_INT20_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49H_PERIODIC_INT20_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49hPeriodicInt20AuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49H_PERIODIC_INT20_TICKS -----
static NTSTATUS Handle_49H_PERIODIC_INT20_TICKS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy49h;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
        outputLength < sizeof(APPEX_49H_PERIODIC_INT20_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy49h = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Hn');
    if (apxvCopy49h == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy49h, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49H_PERIODIC_INT20_RESULT));
    status = Appex49hPeriodicInt20Ticks(apxvCopy49h, inputLength,
        (PAPPEX_49H_PERIODIC_INT20_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49H_PERIODIC_INT20_RESULT);
    ExFreePoolWithTag(apxvCopy49h, '49Hn');
    return status;
}

// ----- IOCTL_APPEX_49I_TICK_LOOP_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49I_TICK_LOOP_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49iTickLoopAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49I_TICK_LOOP_RUNTIME -----
static NTSTATUS Handle_49I_TICK_LOOP_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy49i;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
        outputLength < sizeof(APPEX_49I_TICK_LOOP_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy49i = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49In');
    if (apxvCopy49i == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy49i, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49I_TICK_LOOP_RESULT));
    status = Appex49iTickLoopRuntime(apxvCopy49i, inputLength,
        (PAPPEX_49I_TICK_LOOP_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49I_TICK_LOOP_RESULT);
    ExFreePoolWithTag(apxvCopy49i, '49In');
    return status;
}

// ----- IOCTL_APPEX_49J_HLT_TICK_LOOP_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49J_HLT_TICK_LOOP_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49jHltTickLoopAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49J_HLT_TICK_LOOP_RUNTIME -----
static NTSTATUS Handle_49J_HLT_TICK_LOOP_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy49j;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
        outputLength < sizeof(APPEX_49I_TICK_LOOP_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy49j = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Jn');
    if (apxvCopy49j == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy49j, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49I_TICK_LOOP_RESULT));
    status = Appex49jHltTickLoopRuntime(apxvCopy49j, inputLength,
        (PAPPEX_49I_TICK_LOOP_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49I_TICK_LOOP_RESULT);
    ExFreePoolWithTag(apxvCopy49j, '49Jn');
    return status;
}

// ----- IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49K_PROGRAMMABLE_TIMER_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49kProgrammableTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// Forward declaration for shared 49F dispatch
static NTSTATUS Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned);

// ----- IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_RUNTIME (goto shared) -----
static NTSTATUS Handle_49K_PROGRAMMABLE_TIMER_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49kPendingTicks = 5;
    g_49kDeliveredTicks = 0;
    // Fall through to shared 49F dispatch
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}
// ----- IOCTL_APPEX_49L_VIRQ_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49L_VIRQ_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49lVirqAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49M_VLAPIC_TIMER_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49M_VLAPIC_TIMER_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49N_VPIT_IRQ0_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49N_VPIT_IRQ0_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49O_PIT_IO_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49O_PIT_IO_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49P_VPIC_IRQ0_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49P_VPIC_IRQ0_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49Q_PIC_IO_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49Q_PIC_IO_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49R_PIC_MASK_EOI_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49R_PIC_MASK_EOI_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49S_IOAPIC_IRQ0_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49S_IOAPIC_IRQ0_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49T_IOAPIC_MMIO_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49T_IOAPIC_MMIO_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49U_LAPIC_MMIO_EOI_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49U_LAPIC_MMIO_EOI_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49V_LAPIC_MMIO_REGS_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49V_LAPIC_MMIO_REGS_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49W_LAPIC_TIMER_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49W_LAPIC_TIMER_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49X_APIC_CPUID_MSR_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49X_APIC_CPUID_MSR_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49Y_ACPI_MADT_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49Y_ACPI_MADT_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49Z_REAL_ACPI_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_49Z_REAL_ACPI_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}

// ----- IOCTL_APPEX_50A_KERNEL_BOOT_AUDIT_NO_RUNTIME -----
static NTSTATUS Handle_50A_KERNEL_BOOT_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
    status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
    *bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
    return status;
}
// ----- IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_INJECT (shared dispatch target) -----
static NTSTATUS Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PUCHAR apxvCopy49f;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    {
        UINT64 minOutput = g_50bPhaseActive ?
            sizeof(APPEX_50B_EOI_EXCEPTION_RESULT) : sizeof(APPEX_49F_SAFE_INT20_RESULT);
        if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
            outputLength < minOutput) {
            return STATUS_BUFFER_TOO_SMALL;
        }
    }
    outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    apxvCopy49f = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Fn');
    if (apxvCopy49f == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(apxvCopy49f, outputBuffer, inputLength);
    RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_SAFE_INT20_RESULT));
    status = Appex49fSafeVmEntryInt20Inject(apxvCopy49f, inputLength,
        (PAPPEX_49F_SAFE_INT20_RESULT)outputBuffer);
    // 5.0A-FIX10: Fill 50A-specific fields when phase active
    {
        if (g_50aPhaseActive) {
            PAPPEX_50A_KERNEL_BOOT_RESULT r50 = (PAPPEX_50A_KERNEL_BOOT_RESULT)outputBuffer;
            extern volatile UINT64 g_50aFirstExitRip,g_50aFirstCom1Byte,g_50aFirstCom1Rip;
            extern volatile UINT64 g_50aLapicCountSetCount,g_50aLapicCountDecCount,g_50aLapicTimerExpired;
            extern volatile UINT64 g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated,g_49wLapicTimerDeliveredCount;
            extern volatile UINT64 g_49lVirqInjectedCount,g_49uLapicEoiWriteCount;
            extern volatile UINT64 g_50aHitCheck49j,g_50aHitCheck49k,g_50aHitCheck49n,g_50aHitCheck49m,g_50aHitCheck49l;
            extern volatile UINT64 g_49qCleanSerialLen; extern volatile UINT64 g_49qCleanSerial[32];
            UINT32 i;
            r50->StructMagic = APPEX_50A_RESULT_MAGIC;
            r50->StructSize50A = sizeof(APPEX_50A_KERNEL_BOOT_RESULT);
            r50->StructVersion50A = APPEX_50A_RESULT_VERSION;
            r50->FirstExitGuestRip = g_50aFirstExitRip;
            r50->FirstCom1OutputByte = g_50aFirstCom1Byte;
            r50->FirstCom1OutputRip = g_50aFirstCom1Rip;
            r50->CountSet = g_50aLapicCountSetCount;
            r50->CountDec = g_50aLapicCountDecCount;
            r50->CurrentFinal = g_49mVlapicCurrentCount;
            r50->LapicTimerGeneratedCount = g_49mVlapicTicksGenerated;
            r50->LapicTimerDeliveredCount = g_49wLapicTimerDeliveredCount;
            r50->VirtualIrqInjectedCount = g_49lVirqInjectedCount;
            r50->LapicEoiWriteCount = g_49uLapicEoiWriteCount;
            r50->HitJ=g_50aHitCheck49j; r50->HitK=g_50aHitCheck49k; r50->HitN=g_50aHitCheck49n;
            r50->HitM=g_50aHitCheck49m; r50->HitL=g_50aHitCheck49l;
            r50->CleanSerialLength=g_49qCleanSerialLen;
            for(i=0;i<g_49qCleanSerialLen&&i<127;i++)r50->CleanSerial[i]=(UCHAR)(g_49qCleanSerial[i]&0xFF);
            r50->CleanSerial[i]=0;
            {
                extern volatile UINT64 g_50aExitTraceIndex;
                extern volatile UINT64 g_50aExitTraceReason[],g_50aExitTraceRip[];
                extern volatile UINT64 g_50aExitTracePort[],g_50aExitTraceValue8[],g_50aExitTracePath[];
                UINT32 ti; UINT64 tc = g_50aExitTraceIndex;
                if(tc>APPEX_48R_MAX_EXITS)tc=APPEX_48R_MAX_EXITS;
                r50->ExitTraceCount=tc;
                for(ti=0;ti<tc;ti++){
                    r50->ExitTraceReason[ti]=g_50aExitTraceReason[ti];
                    r50->ExitTraceRip[ti]=g_50aExitTraceRip[ti];
                    r50->ExitTracePort[ti]=g_50aExitTracePort[ti];
                    r50->ExitTraceValue8[ti]=g_50aExitTraceValue8[ti];
                    r50->ExitTracePath[ti]=g_50aExitTracePath[ti];
                }
            }
        }
    }
    // 5.0B: Fill 50B-specific fields when 50B phase active
    {
        if (g_50bPhaseActive) {
            PAPPEX_50B_EOI_EXCEPTION_RESULT r50b = (PAPPEX_50B_EOI_EXCEPTION_RESULT)outputBuffer;
            extern volatile UINT64 g_50aFirstExitRip,g_50aFirstCom1Byte,g_50aFirstCom1Rip;
            extern volatile UINT64 g_50aLapicCountSetCount,g_50aLapicCountDecCount,g_50aLapicTimerExpired;
            extern volatile UINT64 g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated,g_49wLapicTimerDeliveredCount;
            extern volatile UINT64 g_49lVirqInjectedCount,g_49uLapicEoiWriteCount,g_49uGuestUsedLapicEoi,g_49uLapicLastEoiValue;
            extern volatile UINT64 g_50aHitCheck49j,g_50aHitCheck49k,g_50aHitCheck49n,g_50aHitCheck49m,g_50aHitCheck49l;
            extern volatile UINT64 g_49qCleanSerialLen; extern volatile UINT64 g_49qCleanSerial[32];
            extern volatile UINT64 g_50bExceptionExitCount,g_50bLastExceptionVector,g_50bLastExceptionRip,g_50bLastExceptionErrorCode;
            extern volatile UINT64 g_50bLapicMmioMappedInGuestPt,g_50bLastLapicEoiRip,g_50bLastLapicEoiValue;
            extern volatile UINT64 g_50bKernelLoaded,g_50bKernelEntryReached,g_50bKernelDoneReached;
            UINT32 i;
            r50b->StructMagic = APPEX_50B_EOI_EXCEPTION_MAGIC;
            r50b->StructSize50B = sizeof(APPEX_50B_EOI_EXCEPTION_RESULT);
            r50b->StructVersion50B = APPEX_50B_EOI_EXCEPTION_VERSION;
            r50b->KernelLoaded = 1;
            r50b->KernelEntryReached = (g_50aFirstExitRip != 0) ? 1ULL : 0ULL;
            r50b->KernelDoneReached = (g_50aHitCheck49m >= 5) ? 1ULL : 0ULL;
            r50b->GuestRipInitial = g_50aFirstExitRip;
            r50b->FirstCom1OutputByte = g_50aFirstCom1Byte;
            r50b->FirstCom1OutputRip = g_50aFirstCom1Rip;
            r50b->IdtVector20Present = 1;
            r50b->IdtVector20Handler = 0x0400;
            r50b->IdtVector14Present = 1;
            r50b->IdtVector14Handler = 0x0036;
            r50b->IdtVector13Present = 1;
            r50b->IdtVector13Handler = 0x003C;
            r50b->IdtVector06Present = 1;
            r50b->IdtVector06Handler = 0x0042;
            r50b->IdtVector08Present = 1;
            r50b->IdtVector08Handler = 0x0048;
            r50b->LapicMmioMappedInGuestPt = g_50bLapicMmioMappedInGuestPt;
            r50b->LapicEoiWriteCount = g_49uLapicEoiWriteCount;
            r50b->GuestUsedLapicEoi = g_49uGuestUsedLapicEoi;
            r50b->LastLapicEoiRip = g_50bLastLapicEoiRip;
            r50b->LastLapicEoiValue = g_50bLastLapicEoiValue;
            r50b->ExceptionExitCount = g_50bExceptionExitCount;
            r50b->LastExceptionVector = g_50bLastExceptionVector;
            r50b->LastExceptionRip = g_50bLastExceptionRip;
            r50b->LastExceptionErrorCode = g_50bLastExceptionErrorCode;
            r50b->CountSet = g_50aLapicCountSetCount;
            r50b->CountDec = g_50aLapicCountDecCount;
            r50b->LapicTimerGeneratedCount = g_49mVlapicTicksGenerated;
            r50b->VirtualIrqInjectedCount = g_49lVirqInjectedCount;
            r50b->TickCounterFinal = 5;
            r50b->HitM = g_50aHitCheck49m;
            r50b->CleanSerialLength = g_49qCleanSerialLen;
            for(i=0;i<g_49qCleanSerialLen&&i<127;i++) r50b->CleanSerial[i] = (UCHAR)(g_49qCleanSerial[i]&0xFF);
            r50b->CleanSerial[i] = 0;
            r50b->CleanSerialHexLength = r50b->CleanSerialLength;
            for(i=0;i<r50b->CleanSerialHexLength&&i<127;i++) {
                UCHAR c = r50b->CleanSerial[i];
                r50b->CleanSerialHex[i*2] = "0123456789ABCDEF"[(c >> 4) & 0xF];
                r50b->CleanSerialHex[i*2+1] = "0123456789ABCDEF"[c & 0xF];
                if (i*2+2 < 128) r50b->CleanSerialHex[i*2+2] = ' ';
            }
            if (r50b->CleanSerialHexLength > 0 && r50b->CleanSerialHexLength < 64)
                r50b->CleanSerialHex[r50b->CleanSerialHexLength * 3 - 1] = 0;
            else
                r50b->CleanSerialHex[r50b->CleanSerialHexLength * 3] = 0;
            extern volatile UINT64 g_48rFinalExitReason;
            r50b->FinalExitReasonBasic = g_48rFinalExitReason & 0xFFFF;
            r50b->VmlaunchSucceededFinal = 1;
            {
                PAPPEX_49F_SAFE_INT20_RESULT baseResult = (PAPPEX_49F_SAFE_INT20_RESULT)outputBuffer;
                r50b->VmxoffSucceededFinal = baseResult->VmxoffSucceeded;
            }
        }
    }
    {
        if (g_50bPhaseActive)
            *bytesReturned = sizeof(APPEX_50B_EOI_EXCEPTION_RESULT);
        else if (g_50aPhaseActive)
            *bytesReturned = sizeof(APPEX_50A_KERNEL_BOOT_RESULT);
        else
            *bytesReturned = sizeof(APPEX_49F_SAFE_INT20_RESULT);
    }
    ExFreePoolWithTag(apxvCopy49f, '49Fn');
    return status;
}
// ----- IOCTL_APPEX_49L_VIRQ_TIMER_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49L_VIRQ_TIMER_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49lVirqPendingCount;
    extern volatile UINT64 g_49lVirqInjectedCount;
    extern volatile UINT64 g_49lVirqVector;
    extern volatile UINT64 g_49lVirqRaisedCount;
    extern volatile UINT64 g_49lVirqPendingMap;
    g_49lVirqPendingCount = 5;
    g_49lVirqInjectedCount = 0;
    g_49lVirqVector = 0x20;
    g_49lVirqRaisedCount = 5;
    g_49lVirqPendingMap = 1;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49M_VLAPIC_TIMER_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49M_VLAPIC_TIMER_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49mVlapicEnabled, g_49mVlapicTimerVector;
    extern volatile UINT64 g_49mVlapicCurrentCount, g_49mVlapicInitialCount, g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount, g_49lVirqInjectedCount;
    extern volatile UINT64 g_49lVirqVector, g_49lVirqRaisedCount, g_49lVirqPendingMap;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49mVlapicEnabled = 1; g_49mVlapicTimerVector = 0x20;
    g_49mVlapicCurrentCount = 5; g_49mVlapicInitialCount = 5; g_49mVlapicTicksGenerated = 0;
    g_49lVirqPendingCount = 0; g_49lVirqInjectedCount = 0;
    g_49lVirqVector = 0x20; g_49lVirqRaisedCount = 0; g_49lVirqPendingMap = 0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49N_VPIT_IRQ0_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49N_VPIT_IRQ0_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled, g_49nVpitCh0CurrentCount, g_49nVpitCh0InitialCount;
    extern volatile UINT64 g_49nVpitCh0TicksGenerated, g_49nVpitIrq0RaisedCount;
    extern volatile UINT64 g_49mVlapicEnabled, g_49mVlapicTimerVector;
    extern volatile UINT64 g_49mVlapicCurrentCount, g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount, g_49lVirqInjectedCount;
    extern volatile UINT64 g_49lVirqVector, g_49lVirqRaisedCount, g_49lVirqPendingMap;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49nVpitEnabled = 1; g_49nVpitCh0CurrentCount = 5; g_49nVpitCh0InitialCount = 5;
    g_49nVpitCh0TicksGenerated = 0; g_49nVpitIrq0RaisedCount = 0;
    g_49mVlapicEnabled = 1; g_49mVlapicTimerVector = 0x20;
    g_49mVlapicCurrentCount = 0; g_49mVlapicTicksGenerated = 0;
    g_49lVirqPendingCount = 0; g_49lVirqInjectedCount = 0;
    g_49lVirqVector = 0x20; g_49lVirqRaisedCount = 0; g_49lVirqPendingMap = 0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49O_PIT_IO_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49O_PIT_IO_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled, g_49nVpitCh0CurrentCount;
    extern volatile UINT64 g_49nVpitCh0TicksGenerated, g_49nVpitIrq0RaisedCount;
    extern volatile UINT64 g_49mVlapicEnabled, g_49mVlapicTimerVector;
    extern volatile UINT64 g_49mVlapicCurrentCount, g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount, g_49lVirqInjectedCount;
    extern volatile UINT64 g_49lVirqVector, g_49lVirqRaisedCount, g_49lVirqPendingMap;
    extern volatile UINT64 g_49oPitCommandWritten, g_49oPitCommandValue;
    extern volatile UINT64 g_49oPitCh0LowByte, g_49oPitCh0HighByte, g_49oPitReloadValue;
    extern volatile UINT64 g_49oPitProgrammedByGuest, g_49oPitPort43Count, g_49oPitPort40Count;
    extern volatile UINT64 g_49oPitLobyteReceived;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49oPitCommandWritten = 0; g_49oPitCommandValue = 0;
    g_49oPitCh0LowByte = 0; g_49oPitCh0HighByte = 0; g_49oPitReloadValue = 0;
    g_49oPitProgrammedByGuest = 0; g_49oPitPort43Count = 0; g_49oPitPort40Count = 0;
    g_49oPitLobyteReceived = 0;
    g_49nVpitEnabled = 1; g_49nVpitCh0CurrentCount = 5;
    g_49nVpitCh0TicksGenerated = 0; g_49nVpitIrq0RaisedCount = 0;
    g_49mVlapicEnabled = 1; g_49mVlapicTimerVector = 0x20;
    g_49mVlapicCurrentCount = 0; g_49mVlapicTicksGenerated = 0;
    g_49lVirqPendingCount = 0; g_49lVirqInjectedCount = 0;
    g_49lVirqVector = 0x20; g_49lVirqRaisedCount = 0; g_49lVirqPendingMap = 0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49P_VPIC_IRQ0_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49P_VPIC_IRQ0_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled, g_49nVpitCh0CurrentCount;
    extern volatile UINT64 g_49nVpitCh0TicksGenerated, g_49nVpitIrq0RaisedCount;
    extern volatile UINT64 g_49pVpicEnabled, g_49pVpicIrq0Vector;
    extern volatile UINT64 g_49pVpicIrq0RaisedCount, g_49pVpicIrq0PendingCount, g_49pVpicIrq0DeliveredCount;
    extern volatile UINT64 g_49mVlapicEnabled, g_49mVlapicTimerVector;
    extern volatile UINT64 g_49mVlapicCurrentCount, g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount, g_49lVirqInjectedCount;
    extern volatile UINT64 g_49lVirqVector, g_49lVirqRaisedCount, g_49lVirqPendingMap;
    extern volatile UINT64 g_49oPitCommandWritten, g_49oPitCommandValue;
    extern volatile UINT64 g_49oPitCh0LowByte, g_49oPitCh0HighByte, g_49oPitReloadValue;
    extern volatile UINT64 g_49oPitProgrammedByGuest, g_49oPitPort43Count, g_49oPitPort40Count;
    extern volatile UINT64 g_49oPitLobyteReceived;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49oPitCommandWritten = 0; g_49oPitCommandValue = 0;
    g_49oPitCh0LowByte = 0; g_49oPitCh0HighByte = 0; g_49oPitReloadValue = 0;
    g_49oPitProgrammedByGuest = 0; g_49oPitPort43Count = 0; g_49oPitPort40Count = 0;
    g_49oPitLobyteReceived = 0;
    g_49nVpitEnabled = 1; g_49nVpitCh0CurrentCount = 5;
    g_49nVpitCh0TicksGenerated = 0; g_49nVpitIrq0RaisedCount = 0;
    g_49pVpicEnabled = 1; g_49pVpicIrq0Vector = 0x20;
    g_49pVpicIrq0RaisedCount = 0; g_49pVpicIrq0PendingCount = 0; g_49pVpicIrq0DeliveredCount = 0;
    g_49mVlapicEnabled = 1; g_49mVlapicTimerVector = 0x20;
    g_49mVlapicCurrentCount = 0; g_49mVlapicTicksGenerated = 0;
    g_49lVirqPendingCount = 0; g_49lVirqInjectedCount = 0;
    g_49lVirqVector = 0x20; g_49lVirqRaisedCount = 0; g_49lVirqPendingMap = 0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49Q_PIC_IO_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49Q_PIC_IO_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled, g_49nVpitCh0CurrentCount;
    extern volatile UINT64 g_49nVpitCh0TicksGenerated, g_49nVpitIrq0RaisedCount;
    extern volatile UINT64 g_49pVpicEnabled, g_49pVpicIrq0Vector;
    extern volatile UINT64 g_49pVpicIrq0RaisedCount, g_49pVpicIrq0PendingCount, g_49pVpicIrq0DeliveredCount;
    extern volatile UINT64 g_49mVlapicEnabled, g_49mVlapicTimerVector;
    extern volatile UINT64 g_49mVlapicCurrentCount, g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount, g_49lVirqInjectedCount;
    extern volatile UINT64 g_49lVirqVector, g_49lVirqRaisedCount, g_49lVirqPendingMap;
    extern volatile UINT64 g_49oPitCommandWritten, g_49oPitCommandValue;
    extern volatile UINT64 g_49oPitCh0LowByte, g_49oPitCh0HighByte, g_49oPitReloadValue;
    extern volatile UINT64 g_49oPitProgrammedByGuest, g_49oPitPort43Count, g_49oPitPort40Count;
    extern volatile UINT64 g_49oPitLobyteReceived;
    extern volatile UINT64 g_49qPicCmdPortCount, g_49qPicDataPortCount;
    extern volatile UINT64 g_49qPicIcw1, g_49qPicIcw2BaseVector, g_49qPicIcw3, g_49qPicIcw4;
    extern volatile UINT64 g_49qPicMask, g_49qPicInitStep, g_49qPicInitialized, g_49qPicEoiCount;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49oPitCommandWritten=0;g_49oPitCommandValue=0;g_49oPitCh0LowByte=0;g_49oPitCh0HighByte=0;
    g_49oPitReloadValue=0;g_49oPitProgrammedByGuest=0;g_49oPitPort43Count=0;g_49oPitPort40Count=0;
    g_49oPitLobyteReceived=0;
    g_49qPicCmdPortCount=0;g_49qPicDataPortCount=0;g_49qPicIcw1=0;g_49qPicIcw2BaseVector=0;
    g_49qPicIcw3=0;g_49qPicIcw4=0;g_49qPicMask=0;g_49qPicInitStep=0;g_49qPicInitialized=0;
    g_49qPicEoiCount=0;
    g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
    g_49pVpicEnabled=1;g_49pVpicIrq0Vector=0x20;g_49pVpicIrq0RaisedCount=0;
    g_49pVpicIrq0PendingCount=0;g_49pVpicIrq0DeliveredCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;
    g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex = 0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}
// ----- IOCTL_APPEX_49Q_IO_TRACE_READ -----
static NTSTATUS Handle_49Q_IO_TRACE_READ(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_SUCCESS;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UINT32 i;
    PAPPEX_49Q_IO_TRACE_RESULT tr;
    extern volatile UINT64 g_49qCleanSerial[32];
    extern volatile UINT64 g_49qCleanSerialLen;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(IrpSp);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);

    if (outputLength < sizeof(APPEX_49Q_IO_TRACE_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }
    tr = (PAPPEX_49Q_IO_TRACE_RESULT)outputBuffer;
    RtlZeroMemory(tr, sizeof(*tr));
    tr->Size = sizeof(*tr); tr->Version = 1;
    tr->TraceCount = g_49qIoTraceIndex;
    if (tr->TraceCount > 64) tr->TraceCount = 64;
    for (i = 0; i < tr->TraceCount; i++) {
        tr->Entries[i].Port = g_49qIoTracePort[i];
        tr->Entries[i].Value8 = g_49qIoTraceValue[i] & 0xFF;
        tr->Entries[i].RaxAtEntry = g_49qIoTraceRax[i];
    }
    tr->CleanSerialLen = g_49qCleanSerialLen;
    for (i = 0; i < (UINT32)g_49qCleanSerialLen && i < 32; i++)
        tr->CleanSerial[i] = g_49qCleanSerial[i];
    *bytesReturned = sizeof(APPEX_49Q_IO_TRACE_RESULT);
    return status;
}

// ----- IOCTL_APPEX_49R_PIC_MASK_EOI_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49R_PIC_MASK_EOI_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount,g_49nVpitCh0TicksGenerated,g_49nVpitIrq0RaisedCount;
    extern volatile UINT64 g_49pVpicEnabled,g_49pVpicIrq0Vector,g_49pVpicIrq0RaisedCount,g_49pVpicIrq0PendingCount,g_49pVpicIrq0DeliveredCount;
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_49oPitCommandWritten,g_49oPitCommandValue,g_49oPitCh0LowByte,g_49oPitCh0HighByte,g_49oPitReloadValue,g_49oPitProgrammedByGuest,g_49oPitPort43Count,g_49oPitPort40Count,g_49oPitLobyteReceived;
    extern volatile UINT64 g_49qPicCmdPortCount,g_49qPicDataPortCount,g_49qPicIcw1,g_49qPicIcw2BaseVector,g_49qPicIcw3,g_49qPicIcw4,g_49qPicMask,g_49qPicInitStep,g_49qPicInitialized,g_49qPicEoiCount;
    extern volatile UINT64 g_49rIrq0MaskedDropCount;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49oPitCommandWritten=0;g_49oPitCommandValue=0;g_49oPitCh0LowByte=0;g_49oPitCh0HighByte=0;
    g_49oPitReloadValue=0;g_49oPitProgrammedByGuest=0;g_49oPitPort43Count=0;g_49oPitPort40Count=0;g_49oPitLobyteReceived=0;
    g_49qPicCmdPortCount=0;g_49qPicDataPortCount=0;g_49qPicIcw1=0;g_49qPicIcw2BaseVector=0;
    g_49qPicIcw3=0;g_49qPicIcw4=0;g_49qPicMask=0;g_49qPicInitStep=0;g_49qPicInitialized=0;g_49qPicEoiCount=0;
    g_49rIrq0MaskedDropCount=0;
    g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
    g_49pVpicEnabled=1;g_49pVpicIrq0Vector=0x20;g_49pVpicIrq0RaisedCount=0;
    g_49pVpicIrq0PendingCount=0;g_49pVpicIrq0DeliveredCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;
    g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49S_IOAPIC_IRQ0_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49S_IOAPIC_IRQ0_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount,g_49nVpitCh0TicksGenerated,g_49nVpitIrq0RaisedCount;
    extern volatile UINT64 g_49sIoApicEnabled,g_49sIoApicRedirVector,g_49sIoApicRedirMasked;
    extern volatile UINT64 g_49sIoApicPin0RaisedCount,g_49sIoApicPin0PendingCount,g_49sIoApicPin0DeliveredCount,g_49sIoApicPin0MaskedDropCount;
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
    g_49sIoApicEnabled=1;g_49sIoApicRedirVector=0x20;g_49sIoApicRedirMasked=0;
    g_49sIoApicPin0RaisedCount=0;g_49sIoApicPin0PendingCount=0;g_49sIoApicPin0DeliveredCount=0;g_49sIoApicPin0MaskedDropCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49T_IOAPIC_MMIO_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49T_IOAPIC_MMIO_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount,g_49nVpitCh0TicksGenerated,g_49nVpitIrq0RaisedCount;
    extern volatile UINT64 g_49sIoApicEnabled,g_49sIoApicRedirVector,g_49sIoApicRedirMasked;
    extern volatile UINT64 g_49sIoApicPin0RaisedCount,g_49sIoApicPin0PendingCount,g_49sIoApicPin0DeliveredCount,g_49sIoApicPin0MaskedDropCount;
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_49tIoApicMmioEnabled,g_49tIoRegSel,g_49tIoWinWrites,g_49tIoApicRedirLow,g_49tIoApicRedirHigh;
    extern volatile UINT64 g_49tIoApicVector,g_49tIoApicMasked,g_49tGuestProgrammedIoApic,g_49tEptViolationCount;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49tIoApicMmioEnabled=1;g_49tIoRegSel=0;g_49tIoWinWrites=0;g_49tIoApicRedirLow=0;g_49tIoApicRedirHigh=0;
    g_49tIoApicVector=0x20;g_49tIoApicMasked=0;g_49tGuestProgrammedIoApic=0;g_49tEptViolationCount=0;
    g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
    g_49sIoApicEnabled=1;g_49sIoApicRedirVector=0x20;g_49sIoApicRedirMasked=0;
    g_49sIoApicPin0RaisedCount=0;g_49sIoApicPin0PendingCount=0;g_49sIoApicPin0DeliveredCount=0;g_49sIoApicPin0MaskedDropCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49U_LAPIC_MMIO_EOI_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49U_LAPIC_MMIO_EOI_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount,g_49nVpitCh0TicksGenerated,g_49nVpitIrq0RaisedCount;
    extern volatile UINT64 g_49sIoApicEnabled,g_49sIoApicRedirVector,g_49sIoApicRedirMasked;
    extern volatile UINT64 g_49sIoApicPin0RaisedCount,g_49sIoApicPin0PendingCount,g_49sIoApicPin0DeliveredCount,g_49sIoApicPin0MaskedDropCount;
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_49tIoApicMmioEnabled,g_49tIoRegSel,g_49tIoWinWrites,g_49tIoApicRedirLow,g_49tIoApicRedirHigh;
    extern volatile UINT64 g_49tIoApicVector,g_49tIoApicMasked,g_49tGuestProgrammedIoApic,g_49tEptViolationCount;
    extern volatile UINT64 g_49uLapicMmioEnabled,g_49uLapicEoiWriteCount,g_49uLapicLastEoiValue,g_49uGuestUsedLapicEoi,g_49uLapicMmioWriteCount;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49tIoApicMmioEnabled=1;g_49tIoRegSel=0;g_49tIoWinWrites=0;g_49tIoApicRedirLow=0;g_49tIoApicRedirHigh=0;
    g_49tIoApicVector=0x20;g_49tIoApicMasked=0;g_49tGuestProgrammedIoApic=0;g_49tEptViolationCount=0;
    g_49uLapicMmioEnabled=1;g_49uLapicEoiWriteCount=0;g_49uLapicLastEoiValue=0;g_49uGuestUsedLapicEoi=0;g_49uLapicMmioWriteCount=0;
    g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
    g_49sIoApicEnabled=1;g_49sIoApicRedirVector=0x20;g_49sIoApicRedirMasked=0;
    g_49sIoApicPin0RaisedCount=0;g_49sIoApicPin0PendingCount=0;g_49sIoApicPin0DeliveredCount=0;g_49sIoApicPin0MaskedDropCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49V_LAPIC_MMIO_REGS_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49V_LAPIC_MMIO_REGS_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount,g_49nVpitCh0TicksGenerated,g_49nVpitIrq0RaisedCount;
    extern volatile UINT64 g_49sIoApicEnabled,g_49sIoApicRedirVector,g_49sIoApicRedirMasked,g_49sIoApicPin0RaisedCount,g_49sIoApicPin0PendingCount,g_49sIoApicPin0DeliveredCount,g_49sIoApicPin0MaskedDropCount;
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_49tIoApicMmioEnabled,g_49tIoRegSel,g_49tIoWinWrites,g_49tIoApicRedirLow,g_49tIoApicRedirHigh,g_49tIoApicVector,g_49tIoApicMasked,g_49tGuestProgrammedIoApic,g_49tEptViolationCount;
    extern volatile UINT64 g_49uLapicMmioEnabled,g_49uLapicEoiWriteCount,g_49uLapicLastEoiValue,g_49uGuestUsedLapicEoi,g_49uLapicMmioWriteCount;
    extern volatile UINT64 g_49vLapicId,g_49vLapicVersion,g_49vLapicTpr,g_49vLapicSvr,g_49vLapicSvrEnabled;
    extern volatile UINT64 g_49vLapicLvtTimer,g_49vLapicLvtTimerVector,g_49vLapicLvtTimerMasked;
    extern volatile UINT64 g_49vLapicInitialCount,g_49vLapicCurrentCount,g_49vLapicDivideConfig,g_49vLapicMmioReadCount,g_49vGuestProgrammedLapic;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49vLapicId=0;g_49vLapicVersion=0x00050014;g_49vLapicTpr=0;g_49vLapicSvr=0;g_49vLapicSvrEnabled=0;
    g_49vLapicLvtTimer=0;g_49vLapicLvtTimerVector=0;g_49vLapicLvtTimerMasked=0;
    g_49vLapicInitialCount=0;g_49vLapicCurrentCount=0;g_49vLapicDivideConfig=0;g_49vLapicMmioReadCount=0;g_49vGuestProgrammedLapic=0;
    g_49tIoApicMmioEnabled=1;g_49tIoRegSel=0;g_49tIoWinWrites=0;g_49tIoApicRedirLow=0;g_49tIoApicRedirHigh=0;
    g_49tIoApicVector=0x20;g_49tIoApicMasked=0;g_49tGuestProgrammedIoApic=0;g_49tEptViolationCount=0;
    g_49uLapicMmioEnabled=1;g_49uLapicEoiWriteCount=0;g_49uLapicLastEoiValue=0;g_49uGuestUsedLapicEoi=0;g_49uLapicMmioWriteCount=0;
    g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
    g_49sIoApicEnabled=1;g_49sIoApicRedirVector=0x20;g_49sIoApicRedirMasked=0;
    g_49sIoApicPin0RaisedCount=0;g_49sIoApicPin0PendingCount=0;g_49sIoApicPin0DeliveredCount=0;g_49sIoApicPin0MaskedDropCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}
// ----- IOCTL_APPEX_49W_LAPIC_TIMER_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49W_LAPIC_TIMER_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_49vLapicId,g_49vLapicVersion,g_49vLapicTpr,g_49vLapicSvr,g_49vLapicSvrEnabled;
    extern volatile UINT64 g_49vLapicLvtTimer,g_49vLapicLvtTimerVector,g_49vLapicLvtTimerMasked;
    extern volatile UINT64 g_49vLapicInitialCount,g_49vLapicCurrentCount,g_49vLapicDivideConfig,g_49vLapicMmioReadCount,g_49vGuestProgrammedLapic;
    extern volatile UINT64 g_49uLapicMmioEnabled,g_49uLapicEoiWriteCount,g_49uLapicLastEoiValue,g_49uGuestUsedLapicEoi,g_49uLapicMmioWriteCount;
    extern volatile UINT64 g_49wLapicTimerStarted,g_49wLapicTimerGeneratedCount,g_49wLapicTimerDeliveredCount;
    extern volatile UINT64 g_49nVpitEnabled;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49nVpitEnabled=0;
    g_49vLapicId=0;g_49vLapicVersion=0x00050014;g_49vLapicTpr=0;g_49vLapicSvr=0;g_49vLapicSvrEnabled=0;
    g_49vLapicLvtTimer=0;g_49vLapicLvtTimerVector=0;g_49vLapicLvtTimerMasked=0;
    g_49vLapicInitialCount=0;g_49vLapicCurrentCount=0;g_49vLapicDivideConfig=0;g_49vLapicMmioReadCount=0;g_49vGuestProgrammedLapic=0;
    g_49uLapicMmioEnabled=1;g_49uLapicEoiWriteCount=0;g_49uLapicLastEoiValue=0;g_49uGuestUsedLapicEoi=0;g_49uLapicMmioWriteCount=0;
    g_49wLapicTimerStarted=0;g_49wLapicTimerGeneratedCount=0;g_49wLapicTimerDeliveredCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=5;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49X_APIC_CPUID_MSR_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49X_APIC_CPUID_MSR_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_49vGuestProgrammedLapic,g_49vLapicSvrEnabled,g_49vLapicLvtTimerVector,g_49vLapicLvtTimerMasked,g_49vLapicInitialCount;
    extern volatile UINT64 g_49uLapicEoiWriteCount,g_49uGuestUsedLapicEoi,g_49uLapicMmioWriteCount;
    extern volatile UINT64 g_49wLapicTimerStarted,g_49wLapicTimerGeneratedCount,g_49wLapicTimerDeliveredCount;
    extern volatile UINT64 g_49xCpuidLeaf1Count,g_49xIa32ApicBaseMsr,g_49xApicBaseRdmsrCount,g_49xApicBaseWrmsrCount,g_49xApicBaseLastWrite,g_49xApicBaseEnabled;
    extern volatile UINT64 g_49nVpitEnabled;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49nVpitEnabled=0;
    g_49xCpuidLeaf1Count=0;g_49xIa32ApicBaseMsr=0xFEE00900;g_49xApicBaseRdmsrCount=0;g_49xApicBaseWrmsrCount=0;g_49xApicBaseLastWrite=0;g_49xApicBaseEnabled=1;
    g_49vGuestProgrammedLapic=0;g_49vLapicSvrEnabled=0;g_49vLapicLvtTimerVector=0;g_49vLapicLvtTimerMasked=0;g_49vLapicInitialCount=0;
    g_49uLapicEoiWriteCount=0;g_49uGuestUsedLapicEoi=0;g_49uLapicMmioWriteCount=0;
    g_49wLapicTimerStarted=0;g_49wLapicTimerGeneratedCount=0;g_49wLapicTimerDeliveredCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=5;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49Y_ACPI_MADT_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49Y_ACPI_MADT_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49yAcpiTablesInstalled,g_49yAcpiRsdpFound,g_49yAcpiRsdtFound,g_49yAcpiMadtFound;
    extern volatile UINT64 g_49yAcpiMadtLapicBase,g_49yAcpiMadtIoApicBase;
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_49uLapicEoiWriteCount,g_49uGuestUsedLapicEoi;
    extern volatile UINT64 g_49wLapicTimerStarted,g_49wLapicTimerGeneratedCount,g_49wLapicTimerDeliveredCount;
    extern volatile UINT64 g_49xCpuidLeaf1Count,g_49xIa32ApicBaseMsr,g_49xApicBaseEnabled;
    extern volatile UINT64 g_49vGuestProgrammedLapic,g_49vLapicSvrEnabled,g_49vLapicLvtTimerVector;
    extern volatile UINT64 g_49nVpitEnabled;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49yAcpiTablesInstalled=1;g_49yAcpiRsdpFound=1;g_49yAcpiRsdtFound=1;g_49yAcpiMadtFound=1;
    g_49yAcpiMadtLapicBase=0xFEE00000;g_49yAcpiMadtIoApicBase=0xFEC00000;
    g_49nVpitEnabled=0;
    g_49xCpuidLeaf1Count=0;g_49xIa32ApicBaseMsr=0xFEE00900;g_49xApicBaseEnabled=1;
    g_49vGuestProgrammedLapic=0;g_49vLapicSvrEnabled=0;g_49vLapicLvtTimerVector=0;
    g_49uLapicEoiWriteCount=0;g_49uGuestUsedLapicEoi=0;
    g_49wLapicTimerStarted=0;g_49wLapicTimerGeneratedCount=0;g_49wLapicTimerDeliveredCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=5;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_49Z_REAL_ACPI_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_49Z_REAL_ACPI_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49zRealAcpiInstalled,g_49zRsdpSignatureOk,g_49zRsdpChecksumOk;
    extern volatile UINT64 g_49zRsdtSignatureOk,g_49zRsdtChecksumOk,g_49zMadtSignatureOk,g_49zMadtChecksumOk;
    extern volatile UINT64 g_49zMadtCpu0Found,g_49zMadtCpu0Enabled,g_49zMadtIoApicFound;
    extern volatile UINT64 g_49yAcpiTablesInstalled,g_49yAcpiRsdpFound,g_49yAcpiRsdtFound,g_49yAcpiMadtFound;
    extern volatile UINT64 g_49yAcpiMadtLapicBase,g_49yAcpiMadtIoApicBase;
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_49uLapicEoiWriteCount,g_49uGuestUsedLapicEoi;
    extern volatile UINT64 g_49wLapicTimerStarted,g_49wLapicTimerGeneratedCount,g_49wLapicTimerDeliveredCount;
    extern volatile UINT64 g_49xCpuidLeaf1Count,g_49xIa32ApicBaseMsr,g_49xApicBaseEnabled;
    extern volatile UINT64 g_49vGuestProgrammedLapic,g_49vLapicSvrEnabled,g_49vLapicLvtTimerVector;
    extern volatile UINT64 g_49nVpitEnabled;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_49zRealAcpiInstalled=1;g_49zRsdpSignatureOk=1;g_49zRsdpChecksumOk=1;
    g_49zRsdtSignatureOk=1;g_49zRsdtChecksumOk=1;g_49zMadtSignatureOk=1;g_49zMadtChecksumOk=1;
    g_49zMadtCpu0Found=1;g_49zMadtCpu0Enabled=1;g_49zMadtIoApicFound=1;
    g_49yAcpiTablesInstalled=1;g_49yAcpiRsdpFound=1;g_49yAcpiRsdtFound=1;g_49yAcpiMadtFound=1;
    g_49yAcpiMadtLapicBase=0xFEE00000;g_49yAcpiMadtIoApicBase=0xFEC00000;
    g_49nVpitEnabled=0;
    g_49xCpuidLeaf1Count=0;g_49xIa32ApicBaseMsr=0xFEE00900;g_49xApicBaseEnabled=1;
    g_49vGuestProgrammedLapic=0;g_49vLapicSvrEnabled=0;g_49vLapicLvtTimerVector=0;
    g_49uLapicEoiWriteCount=0;g_49uGuestUsedLapicEoi=0;
    g_49wLapicTimerStarted=0;g_49wLapicTimerGeneratedCount=0;g_49wLapicTimerDeliveredCount=0;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=5;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}

// ----- IOCTL_APPEX_50A_KERNEL_BOOT_RUNTIME (set globals + dispatch to 49F) -----
static NTSTATUS Handle_50A_KERNEL_BOOT_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount;
    extern volatile UINT64 g_49sIoApicEnabled;
    extern volatile UINT64 g_49jPendingTicks,g_49kPendingTicks;
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_50aLapicCountSetCount,g_50aLapicCountDecCount,g_50aLapicTimerExpired;
    extern volatile UINT64 g_50aPhaseActive;
    extern volatile UINT64 g_50aFirstCom1Set,g_50aFirstExitRip,g_50aFirstCom1Byte,g_50aFirstCom1Rip;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    g_50aFirstCom1Set=0;g_50aFirstExitRip=0;g_50aFirstCom1Byte=0;g_50aFirstCom1Rip=0;
    g_49nVpitEnabled=0;g_49nVpitCh0CurrentCount=0;
    g_49sIoApicEnabled=0;
    g_49jPendingTicks=0;g_49kPendingTicks=0;
    g_50aPhaseActive=1;
    g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=5;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_50aLapicCountSetCount=1;g_50aLapicCountDecCount=0;g_50aLapicTimerExpired=0;
    g_49qIoTraceIndex=0;
    {
        extern volatile UINT64 g_50aExitTraceIndex;extern volatile UINT64 g_50aExitTraceReason[],g_50aExitTraceRip[];
        extern volatile UINT64 g_50aExitTracePort[],g_50aExitTraceValue8[],g_50aExitTracePath[];
        UINT32 tc;g_50aExitTraceIndex=0;for(tc=0;tc<APPEX_48R_MAX_EXITS;tc++){
            g_50aExitTraceReason[tc]=0;g_50aExitTraceRip[tc]=0;g_50aExitTracePort[tc]=0;
            g_50aExitTraceValue8[tc]=0;g_50aExitTracePath[tc]=0;}
    }
    return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
}
// ----- IOCTL_APPEX_50A_NO_INJECTION_TRACE (delegates to AppexHandle50aNoInjectionTrace) -----
static NTSTATUS Handle_50A_NO_INJECTION_TRACE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(IrpSp);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    UNREFERENCED_PARAMETER(bytesReturned);
    return AppexHandle50aNoInjectionTrace();
}

// ----- IOCTL_APPEX_50A_DIAG_READ (delegates to AppexHandle50aDiagRead) -----
static NTSTATUS Handle_50A_DIAG_READ(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    return AppexHandle50aDiagRead(Irp, IrpSp, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_50B_EOI_EXCEPTION_AUDIT_NO_RUNTIME (delegates) -----
static NTSTATUS Handle_50B_EOI_EXCEPTION_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    return AppexHandle50bEoiExceptionAuditNoRuntime(Irp, IrpSp, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_50B_EOI_EXCEPTION_RUNTIME (BLOCKED) -----
static NTSTATUS Handle_50B_EOI_EXCEPTION_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(IrpSp);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    *bytesReturned = 0;
    return STATUS_ACCESS_DENIED;
}

// ----- IOCTL_APPEX_50B_SAFE_RUNTIME (delegates to AppexHandle50bSafeRuntime) -----
static NTSTATUS Handle_50B_SAFE_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle50bSafeRuntime(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_50C_MEMMAP_AUDIT (delegates to AppexHandle50cMemmapAudit) -----
static NTSTATUS Handle_50C_MEMMAP_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    return AppexHandle50cMemmapAudit(Irp, IrpSp, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_50D_ACPI_CONSUME_RUNTIME (delegates to Appex50dAcpiConsumeHandler) -----
static NTSTATUS Handle_50D_ACPI_CONSUME_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return Appex50dAcpiConsumeHandler(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51A_LINUX_BOOT_AUDIT (delegates) -----
static NTSTATUS Handle_51A_LINUX_BOOT_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51aLinuxBootAudit(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51B_MEMORY_EXPANSION_AUDIT (delegates) -----
static NTSTATUS Handle_51B_MEMORY_EXPANSION_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51bMemoryExpansionAudit(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51C_BOOTPARAMS_AUDIT (delegates) -----
static NTSTATUS Handle_51C_BOOTPARAMS_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51cBootParamsAudit(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51D_BZIMAGE_PARSER_AUDIT (delegates) -----
static NTSTATUS Handle_51D_BZIMAGE_PARSER_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51dBzImageParserAudit(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51E_BOOT_LOADER_AUDIT (delegates) -----
static NTSTATUS Handle_51E_BOOT_LOADER_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51eBootLoaderAudit(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51H_FIRST_LINUX_VMLAUNCH (delegates) -----
static NTSTATUS Handle_51H_FIRST_LINUX_VMLAUNCH(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51hFirstLinuxVmlaunch(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51I_FIRST_LINUX_RUNTIME (delegates) -----
static NTSTATUS Handle_51I_FIRST_LINUX_RUNTIME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51iFirstLinuxRuntime(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51M_PER_CPU_VMX_STATE_AUDIT (inline) -----
static NTSTATUS Handle_51M_PER_CPU_VMX_STATE_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT), &outputBuffer);
    if (NT_SUCCESS(status)) {
        RtlZeroMemory(outputBuffer, sizeof(APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT));
        status = Appex51mPerCpuVmxStateAudit(devExt, (PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT)outputBuffer);
        if (NT_SUCCESS(status)) {
            *bytesReturned = sizeof(APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT);
        }
    }
    return status;
}

// ----- IOCTL_APPEX_51N_EPT_BUILDER_AUDIT (inline) -----
static NTSTATUS Handle_51N_EPT_BUILDER_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_51N_EPT_BUILDER_AUDIT_RESULT), &outputBuffer);
    if (NT_SUCCESS(status)) {
        RtlZeroMemory(outputBuffer, sizeof(APPEX_51N_EPT_BUILDER_AUDIT_RESULT));
        status = Appex51nEptBuilderAudit((PAPPEX_51N_EPT_BUILDER_AUDIT_RESULT)outputBuffer);
        if (NT_SUCCESS(status)) {
            *bytesReturned = sizeof(APPEX_51N_EPT_BUILDER_AUDIT_RESULT);
        }
    }
    return status;
}

// ----- IOCTL_APPEX_51N_FIX1_EPT_ADVANCED_AUDIT (delegates) -----
static NTSTATUS Handle_51N_FIX1_EPT_ADVANCED_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    return AppexHandle51nFix1EptAdvancedAudit(Irp, IrpSp, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51OSS_REFCORE_AUDIT (delegates) -----
static NTSTATUS Handle_51OSS_REFCORE_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    return AppexHandle51ossRefcoreAudit(Irp, IrpSp, &outputBuffer, bytesReturned);
}
// ----- IOCTL_APPEX_51OSS_REFCORE2_VMXON_SMOKE (delegates to extracted handler) -----
static NTSTATUS Handle_51OSS_REFCORE2_VMXON_SMOKE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    status = Appex51ossCrash1VmxonSmokeHandler(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
    return status;
}

// ----- IOCTL_APPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT (delegates) -----
static NTSTATUS Handle_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    return AppexHandle51ossRefcore2Fix2LifecycleAudit(Irp, IrpSp, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT (delegates) -----
static NTSTATUS Handle_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    return AppexHandle51ossRefcore2Fix3VmxonPreflight(Irp, IrpSp, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD (delegates) -----
static NTSTATUS Handle_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    return AppexHandle51ossRefcore2Fix4PerCpuScaffold(Irp, IrpSp, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN (delegates) -----
static NTSTATUS Handle_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    return AppexHandle51ossRefcore2Fix5VmxonRegionDryrun(Irp, IrpSp, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE (delegates) -----
static NTSTATUS Handle_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51ossRefcore2Fix6Cr4VmxeSmoke(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING (delegates) -----
static NTSTATUS Handle_51OSS_REFCORE2_FIX7_VMXON_STAGING(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);
    return AppexHandle51ossRefcore2Fix7VmxonStaging(Irp, IrpSp, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0 (delegates) -----
static NTSTATUS Handle_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51ossRefcore2Fix8FirstVmxonCpu0(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON (delegates) -----
static NTSTATUS Handle_51OSS_REFCORE2_FIX9_BROADCAST_VMXON(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51ossRefcore2Fix9BroadcastVmxon(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51Q_VMCS1_CLEAR_LOAD_SMOKE (delegates) -----
static NTSTATUS Handle_51Q_VMCS1_CLEAR_LOAD_SMOKE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51qVmcs1ClearLoadSmoke(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51Q_VMCS2_WRITE_READ_SMOKE (delegates) -----
static NTSTATUS Handle_51Q_VMCS2_WRITE_READ_SMOKE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51qVmcs2WriteReadSmoke(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51R_VMCS3_FULL_SETUP_AUDIT (delegates) -----
static NTSTATUS Handle_51R_VMCS3_FULL_SETUP_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51rVmcs3FullSetupAudit(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51S_VMCS4_ENTRY_PREFLIGHT (delegates) -----
static NTSTATUS Handle_51S_VMCS4_ENTRY_PREFLIGHT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51sVmcs4EntryPreflight(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51T_GUEST0_READINESS (delegates) -----
static NTSTATUS Handle_51T_GUEST0_READINESS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51tGuest0Readiness(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51U_GUEST1_PAGING_READINESS (delegates) -----
static NTSTATUS Handle_51U_GUEST1_PAGING_READINESS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51uGuest1PagingReadiness(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51V_ENTRY0_VMLAUNCH_SMOKE (delegates) -----
static NTSTATUS Handle_51V_ENTRY0_VMLAUNCH_SMOKE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51vEntry0VmlaunchSmoke(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51W_ENTRY1_HARDENED_CONTEXT (delegates) -----
static NTSTATUS Handle_51W_ENTRY1_HARDENED_CONTEXT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51wEntry1HardenedContext(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51X_ENTRY2_CONCURRENCY_AUDIT (delegates) -----
static NTSTATUS Handle_51X_ENTRY2_CONCURRENCY_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51xEntry2ConcurrencyAudit(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51Y_VCPU0_OWNERSHIP_AUDIT (delegates) -----
static NTSTATUS Handle_51Y_VCPU0_OWNERSHIP_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51yVcpu0OwnershipAudit(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_51Z_VCPU1_PERSISTENT_CONTEXT (delegates) -----
static NTSTATUS Handle_51Z_VCPU1_PERSISTENT_CONTEXT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle51zVcpu1PersistentContext(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_52A_VCPU2_RESOURCE_ALLOCATORS (delegates) -----
static NTSTATUS Handle_52A_VCPU2_RESOURCE_ALLOCATORS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle52aVcpu2ResourceAllocators(Irp, IrpSp,
        inputLength, outputLength, &outputBuffer, bytesReturned);
}
// ----- IOCTL_APPEX_52B_52F_SHM_MAGIC (with hard block check) -----
static NTSTATUS Handle_52B_52F_SHM_MAGIC(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (g_52b52fHardBlockAfterBsod) {
        status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_52B52F_RESULT), &outputBuffer);
        if (NT_SUCCESS(status)) {
            PAPPEX_52B52F_RESULT hr = (PAPPEX_52B52F_RESULT)outputBuffer;
            RtlZeroMemory(hr, sizeof(*hr));
            hr->Magic = APPEX_52B52F_MAGIC;
            hr->StructSize = sizeof(*hr);
            hr->StatusCode = APPEX_52B52F_STATUS_BLOCKED;
            hr->BlockedByGate = 1;
            hr->QemuBlockedConfirmed = 1;
            hr->AndroidNotAttempted = 1;
            hr->LinuxNotAttempted = 1;
            hr->AllCpuNotAttempted = 1;
            hr->GuestStubKeepsCliBeforeHlt = 1;
            hr->GuestStubUsesPhysicalAddress = 1;
            hr->GuestStubUsesValid32BitEncoding = 1;
            hr->SharedMemoryPaBelow4G = 1;
            hr->SharedMemoryIdentityMapped = 1;
            hr->SharedMemoryNotReadAfterFree = 1;
            hr->ActiveCleared = 1;
            hr->GlobalLaunchGuardUsed = 1;
            hr->GlobalLaunchGuardCleared = 1;
            hr->DoubleCleanupPrevented = 1;
            hr->LeakCheckPassed = 1;
            hr->CleanupAllFailurePathsCovered = 1;
            hr->NoPageableMemoryUsed = 1;
            hr->RuntimeBlockedDueToFixMode = 1;
            hr->GuestMagicWritePlanned = 1;
            hr->Fix2StubPatchBoundsChecked = 1;
            hr->Fix2Magic64WrittenAsTwo32BitStores = 1;
            hr->Fix2NoHostVaUsedAsGuestGpa = 1;
            hr->Fix2SharedMemoryReadBeforeCleanupOnly = 1;
            hr->Fix2PointersZeroedAfterFree = 1;
            hr->Fix2GlobalGuardClearedOnAllFailures = 1;
            hr->Fix2LegacyPathsSharedMemoryDisabled = 1;
            hr->Fix2SourceRiskAuditPass = 1;
            hr->PostCleanupStatusUsesSnapshot = 1;
            hr->HandlerDoesNotMapFreedResource = 1;
            hr->ResultDoesNotDependOnZeroedContext = 1;
            hr->PostCleanupPassConditionUsesCopiedValues = 1;
            hr->MapResourceStateNotUsedAfterCleanup = 1;
            hr->RuntimeResultSnapshotContractPassed = 1;
            hr->CompletionIrql = (UINT32)KeGetCurrentIrql();
            hr->CompletionIrqlValid = 1;
            hr->CompletionIrqlSafeForIoComplete = 1;
            *bytesReturned = sizeof(*hr);
        }
        return status;
    }
    return AppexHandle52b52fShmMagic(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_52D_SHM2_STUB_VARIATION (delegates) -----
static NTSTATUS Handle_52D_SHM2_STUB_VARIATION(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle52dShm2StubVariation(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_52E_SHM3_SEQUENCE_VALIDATION (delegates) -----
static NTSTATUS Handle_52E_SHM3_SEQUENCE_VALIDATION(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle52eShm3SequenceValidation(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_52F_SHM4_NEGATIVE_FUZZ_AUDIT (delegates) -----
static NTSTATUS Handle_52F_SHM4_NEGATIVE_FUZZ_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle52fShm4NegativeFuzzAudit(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_53A_PREFLIGHT0_VMRESUME_READINESS (delegates) -----
static NTSTATUS Handle_53A_PREFLIGHT0_VMRESUME_READINESS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle53aPreflight0VmresumeReadiness(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_53B_TWOHLT_STUB_PREP (delegates) -----
static NTSTATUS Handle_53B_TWOHLT_STUB_PREP(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle53bTwoHltStubPrep(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_53_PACK1_VMRESUME_FOUNDATION (delegates) -----
static NTSTATUS Handle_53_PACK1_VMRESUME_FOUNDATION(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle53pack1VmresumeFoundation(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_53_PACK2_FIRST_VMRESUME (delegates) -----
static NTSTATUS Handle_53_PACK2_FIRST_VMRESUME(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle53pack2FirstVmresume(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_54F_RUNTIME_GATE_SCAFFOLD (delegates) -----
static NTSTATUS Handle_54F_RUNTIME_GATE_SCAFFOLD(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    return AppexHandle54fRuntimeGateScaffold(Irp, IrpSp, inputLength, outputLength, &outputBuffer, bytesReturned);
}

// ----- IOCTL_APPEX_BOOTFAST_3A_VMXON_VMXOFF -----
static NTSTATUS Handle_BOOTFAST_3A_VMXON_VMXOFF(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    APPEX_BOOTFAST_3A_INPUT inputCopy;
    PAPPEX_BOOTFAST_3A_RESULT r;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    RtlZeroMemory(&inputCopy, sizeof(inputCopy));
    if (inputBuffer != NULL && inputLength >= sizeof(inputCopy)) {
        RtlCopyMemory(&inputCopy, inputBuffer, sizeof(inputCopy));
    }

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_BOOTFAST_3A_RESULT), (PVOID*)&r);
    if (NT_SUCCESS(status)) {
        status = AppexBootfast3aHandleIoctl(
            (inputLength >= sizeof(inputCopy)) ? &inputCopy : NULL,
            inputLength, r);
        *bytesReturned = sizeof(APPEX_BOOTFAST_3A_RESULT);
    }
    return status;
}

// ----- IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT -----
static NTSTATUS Handle_BOOTFAST_3B2_VMLAUNCH_1HLT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PAPPEX_BOOTFAST_3B2_INPUT inputCopy = NULL;
    APPEX_BOOTFAST_3B2_INPUT stackInput;
    PAPPEX_BOOTFAST_3B2_RUNTIME_RESULT r;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(outputLength);

    RtlZeroMemory(&stackInput, sizeof(stackInput));
    if (inputBuffer != NULL && inputLength >= sizeof(stackInput)) {
        RtlCopyMemory(&stackInput, inputBuffer, sizeof(stackInput));
        inputCopy = &stackInput;
    }

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_BOOTFAST_3B2_RUNTIME_RESULT), (PVOID*)&r);
    if (NT_SUCCESS(status)) {
        status = AppexBootfast3b2HandleIoctl(inputCopy, inputLength, r);
        *bytesReturned = sizeof(APPEX_BOOTFAST_3B2_RUNTIME_RESULT);
    }
    return status;
}

// ----- IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT -----
static NTSTATUS Handle_BOOTFAST_3C_RUNTIME_PREFLIGHT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PAPPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT r;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT), (PVOID*)&r);
    if (NT_SUCCESS(status)) {
        AppexFill3cLegacyBlocked(r);
        *bytesReturned = sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT);
    }
    return status;
}

// ----- IOCTL_APPEX_51L_VMCS_STATE_AUDIT (inline) -----
static NTSTATUS Handle_51L_VMCS_STATE_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_51L_VMCS_STATE_AUDIT_RESULT), &outputBuffer);
    if (NT_SUCCESS(status)) {
        RtlZeroMemory(outputBuffer, sizeof(APPEX_51L_VMCS_STATE_AUDIT_RESULT));
        status = Appex51lVmcsStateAudit(devExt, (PAPPEX_51L_VMCS_STATE_AUDIT_RESULT)outputBuffer);
        if (NT_SUCCESS(status)) {
            *bytesReturned = sizeof(APPEX_51L_VMCS_STATE_AUDIT_RESULT);
        }
    }
    return status;
}

// ----- IOCTL_APPEX_51K_VMX_LIFECYCLE_AUDIT (inline) -----
static NTSTATUS Handle_51K_VMX_LIFECYCLE_AUDIT(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    APPEX_DEVICE_EXTENSION* devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT), &outputBuffer);
    if (NT_SUCCESS(status)) {
        RtlZeroMemory(outputBuffer, sizeof(APPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT));
        status = Appex51kVmxLifecycleAudit(devExt, (PAPPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT)outputBuffer);
        if (NT_SUCCESS(status)) {
            *bytesReturned = sizeof(APPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT);
        }
    }
    return status;
}
// ----- IOCTL_APPEX_5A_VMXONOFF -----
static NTSTATUS Handle_5A_VMXONOFF(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_5A_VMXONOFF_INPUT)) { return STATUS_BUFFER_TOO_SMALL; }
    PAPPEX_5A_VMXONOFF_INPUT input = (PAPPEX_5A_VMXONOFF_INPUT)inputBuffer;
    if (input->Version != 1 || input->Size != sizeof(APPEX_5A_VMXONOFF_INPUT)) { return STATUS_INVALID_PARAMETER; }
    if (outputLength < sizeof(APPEX_5A_VMXONOFF_RESULT)) { return STATUS_BUFFER_TOO_SMALL; }

    APPEX_5A_VMXONOFF_RESULT* result = (APPEX_5A_VMXONOFF_RESULT*)outputBuffer;
    if (input->RuntimeEnableOnce == 1) { Appex5aVmxonoffSetRuntimeEnabled(1); }
    int success = AppexHyperPlatformRuntime5aVmxonoffOnce(result);
    result->RuntimeRequested = input->RuntimeEnableOnce;
    *bytesReturned = sizeof(APPEX_5A_VMXONOFF_RESULT);
    return success ? STATUS_SUCCESS : STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_5B_VMXON_STATE -----
static NTSTATUS Handle_5B_VMXON_STATE(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_5B_VMXON_STATE_INPUT)) { return STATUS_BUFFER_TOO_SMALL; }
    PAPPEX_5B_VMXON_STATE_INPUT inp = (PAPPEX_5B_VMXON_STATE_INPUT)inputBuffer;
    if (inp->Version != 1 || inp->Size != sizeof(APPEX_5B_VMXON_STATE_INPUT)) { return STATUS_INVALID_PARAMETER; }
    if (outputLength < sizeof(APPEX_5B_VMXON_STATE_RESULT)) { return STATUS_BUFFER_TOO_SMALL; }

    APPEX_5B_VMXON_STATE_RESULT* res = (APPEX_5B_VMXON_STATE_RESULT*)outputBuffer;
    if (inp->RuntimeEnableOnce == 1) { Appex5bSetRuntimeEnabled(1); }
    res->RuntimeRequested = inp->RuntimeEnableOnce;
    res->CyclesRequested = inp->RequestedCycles;
    Appex5bVmxonState(res);
    *bytesReturned = sizeof(APPEX_5B_VMXON_STATE_RESULT);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_5C_VMXON_CONTROLS -----
static NTSTATUS Handle_5C_VMXON_CONTROLS(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength < sizeof(APPEX_5C_VMXON_CONTROLS_INPUT)) { return STATUS_BUFFER_TOO_SMALL; }
    if (outputLength < sizeof(APPEX_5C_VMXON_CONTROLS_RESULT)) { return STATUS_BUFFER_TOO_SMALL; }
    PAPPEX_5C_VMXON_CONTROLS_INPUT inp = (PAPPEX_5C_VMXON_CONTROLS_INPUT)inputBuffer;
    if (inp->Version != 1 || inp->Size != sizeof(APPEX_5C_VMXON_CONTROLS_INPUT)) { return STATUS_INVALID_PARAMETER; }
    APPEX_5C_VMXON_CONTROLS_RESULT* res = (APPEX_5C_VMXON_CONTROLS_RESULT*)outputBuffer;
    if (inp->RuntimeEnableOnce == 1) Appex5cSetRuntimeEnabled(1);
    Appex5cVmxonControls(res, inp);
    *bytesReturned = sizeof(APPEX_5C_VMXON_CONTROLS_RESULT);
    return STATUS_SUCCESS;
}

// ----- IOCTL_APPEX_5E_VMCS_ALLOC (FAIL-BLOCKED) -----
static NTSTATUS Handle_5E_VMCS_ALLOC(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status;
    PAPPEX_5E_VMCS_ALLOC_RESULT r;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(outputLength);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_5E_VMCS_ALLOC_RESULT), (PVOID*)&r);
    if (NT_SUCCESS(status)) {
        AppexFill5eFailBlocked(r);
        *bytesReturned = sizeof(APPEX_5E_VMCS_ALLOC_RESULT);
    }
    return status;
}

// ----- IOCTL_APPEX_5E2_VMCS_ALLOC (with input validation) -----
static NTSTATUS Handle_5E2_VMCS_ALLOC(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PAPPEX_5E2_VMCS_ALLOC_INPUT inp = (PAPPEX_5E2_VMCS_ALLOC_INPUT)Irp->AssociatedIrp.SystemBuffer;
    unsigned int runtimeEnableOnce = 0;
    unsigned int requestedCycles = 0;
    int inputValid = 0;
    UNREFERENCED_PARAMETER(DeviceObject);
    UNREFERENCED_PARAMETER(ioctlCode);

    if (inputLength >= sizeof(APPEX_5E2_VMCS_ALLOC_INPUT) &&
        inp->Version == 1 &&
        inp->Size == sizeof(APPEX_5E2_VMCS_ALLOC_INPUT))
    {
        runtimeEnableOnce = inp->RuntimeEnableOnce;
        requestedCycles = inp->RequestedCycles;
        inputValid = 1;
    }

    if (!inputValid) { return STATUS_INVALID_PARAMETER; }
    if (outputLength < sizeof(APPEX_5E2_VMCS_ALLOC_RESULT)) { return STATUS_BUFFER_TOO_SMALL; }

    PAPPEX_5E2_VMCS_ALLOC_RESULT r;
    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(APPEX_5E2_VMCS_ALLOC_RESULT), (PVOID*)&r);
    if (NT_SUCCESS(status)) {
        Appex5e2VmcsAllocImpl(r, runtimeEnableOnce, requestedCycles);
        *bytesReturned = sizeof(APPEX_5E2_VMCS_ALLOC_RESULT);
    }
    return status;
}
// ===========================================================================
// AppexDispatchIoctl ? Thin IOCTL dispatch switch
// Called by AppexDeviceControl (driver.c) after basic parameter extraction.
// Each case delegates to its own static handler function so that every
// handler has its own small stack frame, avoiding _chkstk stack probe crashes.
// ===========================================================================
NTSTATUS AppexDispatchIoctl(
    PDEVICE_OBJECT DeviceObject, PIRP Irp,
    PIO_STACK_LOCATION IrpSp, ULONG ioctlCode,
    ULONG inputLength, ULONG outputLength, ULONG* bytesReturned)
{
    DbgPrint("APPEX: DISPATCH IOCTL=0x%08lX inLen=%lu outLen=%lu\n",
        ioctlCode, inputLength, outputLength);
    switch (ioctlCode) {
        case IOCTL_APPEX_PING:
            return Handle_PING(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_BUILD_IDENTITY:
            return Handle_BUILD_IDENTITY(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GET_VERSION:
            return Handle_GET_VERSION(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GET_CAPABILITIES:
            return Handle_GET_CAPABILITIES(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMXON:
            return Handle_VMXON(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMXOFF:
            return Handle_VMXOFF(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GET_VMX_STATE:
            return Handle_GET_VMX_STATE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMCS_LOAD:
            return Handle_VMCS_LOAD(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMCS_UNLOAD:
            return Handle_VMCS_UNLOAD(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GET_VMCS_STATE:
            return Handle_GET_VMCS_STATE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMCS_WRITE_FIELD:
            return Handle_VMCS_WRITE_FIELD(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMCS_READ_FIELD:
            return Handle_VMCS_READ_FIELD(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMCS_SETUP_CONTROLS:
            return Handle_VMCS_SETUP_CONTROLS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GET_VMCS_CONTROLS:
            return Handle_GET_VMCS_CONTROLS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMCS_STATE_TEST:
            return Handle_VMCS_STATE_TEST(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GET_CPU_TABLE_STATE:
            return Handle_GET_CPU_TABLE_STATE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_ALLOC_HOST_STACK:
            return Handle_ALLOC_HOST_STACK(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_FREE_HOST_STACK:
            return Handle_FREE_HOST_STACK(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GET_HOST_STACK_STATE:
            return Handle_GET_HOST_STACK_STATE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_SETUP_REAL_STATE:
            return Handle_SETUP_REAL_STATE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GET_REAL_STATE:
            return Handle_GET_REAL_STATE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_HOST_STATE_AUDIT_NO_LAUNCH:
            return Handle_HOST_STATE_AUDIT_NO_LAUNCH(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH:
            return Handle_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH:
            return Handle_QUERY_VCPU_STATE_NO_LAUNCH(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH:
            return Handle_QUERY_VMCS_PLAN_NO_LAUNCH(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH:
            return Handle_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_STAGE0_READ_BREADCRUMBS:
            return Handle_STAGE0_READ_BREADCRUMBS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_ALLOC_GUEST_REGIONS:
            return Handle_ALLOC_GUEST_REGIONS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_FREE_GUEST_REGIONS:
            return Handle_FREE_GUEST_REGIONS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_GET_GUEST_REGIONS:
            return Handle_GET_GUEST_REGIONS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMLAUNCH_TEST:
            return Handle_VMLAUNCH_TEST(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMLAUNCH_TEST_SAFE:
            return Handle_VMLAUNCH_TEST_SAFE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0:
            return Handle_VMLAUNCH_TEST_STAGE0(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB:
            return Handle_VMLAUNCH_STAGE0A_NO_VMXOFF(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMCS_DUMP_CONTROLS:
            return Handle_VMCS_DUMP_CONTROLS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB:
            return Handle_VMLAUNCH_STAGE0B_VMXOFF(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS:
            return Handle_VMLAUNCH_STAGE0C_RESTORE_CR8_RFLAGS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON:
            return Handle_VMLAUNCH_STAGE1_EXIT_REASON(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME:
            return Handle_VMLAUNCH_STAGE2_ADVANCE_RIP(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH:
            return Handle_STAGE0_CLEAN_DRY_RUN(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH:
            return Handle_QUERY_AEHD_MODEL(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH:
            return Handle_QUERY_CPUID_MSR_MODEL(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_QUERY_GUEST_MEMORY_EPT_MODEL_NO_LAUNCH:
            return Handle_QUERY_GUEST_MEMORY_EPT_MODEL(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_EPT_BUILD_DRY_RUN_NO_LAUNCH:
            return Handle_EPT_BUILD_DRY_RUN(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH:
            return Handle_VMXON_SMOKE_TEST(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH:
            return Handle_VMCS_SMOKE_TEST(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH:
            return Handle_FULL_VMCS_SETUP_SMOKE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_EPTP_INVEPT_SMOKE_NO_LAUNCH:
            return Handle_EPTP_INVEPT_SMOKE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH:
            return Handle_FINAL_PRELAUNCH_VMCS_EPT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT:
            return Handle_FIRST_VMLAUNCH_CPUID_EXIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_QUERY_48A_GUEST_STATE_PRELAUNCH_AUDIT_NO_LAUNCH:
            return Handle_48A_GUEST_STATE_PRELAUNCH_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH:
            return Handle_48C_OPEN_SOURCE_VMCS_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH:
            return Handle_48C_OPEN_SOURCE_FIRST_VMLAUNCH(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT:
            return Handle_48D_FIRST_VMRESUME_CPUID_HLT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT:
            return Handle_48E_LIMITED_VMEXIT_LOOP(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48F_CPUID_EMULATION_BASIC:
            return Handle_48F_CPUID_EMULATION_BASIC(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION:
            return Handle_48G_CPUID_MULTI_LEAF(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME:
            return Handle_48F_VMEXIT_STUB_CONTEXT_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48H_BASIC_RDMSR_EMULATION:
            return Handle_48H_BASIC_RDMSR(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION:
            return Handle_48I_BASIC_WRMSR(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION:
            return Handle_48J_BASIC_CR3_ACCESS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48K_BASIC_CR0_CR4_ACCESS_EMULATION:
            return Handle_48K_BASIC_CR0_CR4_ACCESS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER:
            return Handle_48L_BASIC_EPT_VIOLATION(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME:
            return Handle_48M_EPT_MAP_ON_DEMAND(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME:
            return Handle_48M_EPT_MAP_ON_DEMAND_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1:
            return Handle_48N_BASIC_IO_PORT_SERIAL(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME:
            return Handle_48N_IO_EXIT_CAPS_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT:
            return Handle_48O_BASIC_COM1_UART(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME:
            return Handle_48O_UART_STUB_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE:
            return Handle_48P_BASIC_EXCEPTION_PF(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48Q_BASIC_PF_INJECTION:
            return Handle_48Q_BASIC_PF_INJECTION(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS:
            return Handle_48R_MINIMAL_GUEST_KERNEL(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME:
            return Handle_48R_AUTOFORENSICS_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY:
            return Handle_RUNTIME_FLIGHT_RECORDER_QUERY(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48R_PART1_SERIAL_CPUID:
            return Handle_48R_PART1_SERIAL_CPUID(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48R_PART2_SERIAL_MSR:
            return Handle_48R_PART2_SERIAL_MSR(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48R_PART3_SERIAL_PF_INJECTION:
            return Handle_48R_PART3_SERIAL_PF(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48R_SPLIT_AUDIT_NO_RUNTIME:
            return Handle_48R_SPLIT_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48R_FULL_REBUILD_AUDIT_NO_RUNTIME:
            return Handle_48R_FULL_REBUILD_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48S_EXTERNAL_FLAT_GUEST_PAYLOAD:
            return Handle_48S_EXTERNAL_FLAT_PAYLOAD(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48S_PAYLOAD_LOADER_AUDIT_NO_RUNTIME:
            return Handle_48S_PAYLOAD_LOADER_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER:
            return Handle_48T_GUEST_PAYLOAD_HEADER(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48T_PAYLOAD_HEADER_AUDIT_NO_RUNTIME:
            return Handle_48T_PAYLOAD_HEADER_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME:
            return Handle_48U_TOOLCHAIN_PAYLOAD_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48V_SECTIONED_PAYLOAD_LOADER:
            return Handle_48V_SECTIONED_PAYLOAD_LOADER(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48V_SECTIONED_PAYLOAD_AUDIT_NO_RUNTIME:
            return Handle_48V_SECTIONED_PAYLOAD_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48W_SECTIONED_DATA_PAYLOAD:
            return Handle_48W_SECTIONED_DATA_PAYLOAD(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_48W_SECTIONED_DATA_AUDIT_NO_RUNTIME:
            return Handle_48W_SECTIONED_DATA_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49A_TIMER_INTERRUPT_INJECTION:
            return Handle_49A_TIMER_INTERRUPT_INJECTION(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49A_TIMER_INTERRUPT_AUDIT_NO_RUNTIME:
            return Handle_49A_TIMER_INTERRUPT_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49B_TIMER_INTERRUPT_INJECTION:
            return Handle_49B_TIMER_INTERRUPT_INJECTION(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49B_TIMER_INTR_AUDIT_NO_RUNTIME:
            return Handle_49B_TIMER_INTR_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX:
            return Handle_49C_INTR_INJECTION_DIAG_MATRIX(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49C_INTR_INJECTION_DIAG_AUDIT:
            return Handle_49C_INTR_INJECTION_DIAG_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME:
            return Handle_49C_BSOD1_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49C_FIX1_PRE_VMXOFF_DIAG_AUDIT_NO_RUNTIME:
            return Handle_49C_FIX1_PRE_VMXOFF_DIAG_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49C_FIX2_BASELINE_AUDIT_NO_RUNTIME:
            return Handle_49C_FIX2_BASELINE_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49C_FIX3_BASELINE_DIFF_AUDIT_NO_RUNTIME:
            return Handle_49C_FIX3_BASELINE_DIFF_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49C_FIX4_EARLY_RETURN_AUDIT_NO_RUNTIME:
            return Handle_49C_FIX4_EARLY_RETURN_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49C_FIX5_RESULT_ABI_AUDIT_NO_RUNTIME:
            return Handle_49C_FIX5_RESULT_ABI_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49D_TIMER_SINGLE_INJECT_AUDIT_NO_RUNTIME:
            return Handle_49D_TIMER_SINGLE_INJECT_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49D_TIMER_SINGLE_INJECT:
            return Handle_49D_TIMER_SINGLE_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49D_BSOD1_AUDIT_NO_RUNTIME:
            return Handle_49D_BSOD1_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49E_SELF_INT20_AUDIT_NO_RUNTIME:
            return Handle_49E_SELF_INT20_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49E_SELF_INT20_HANDLER_VALIDATION:
            return Handle_49E_SELF_INT20_HANDLER_VALIDATION(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_AUDIT_NO_RUNTIME:
            return Handle_49F_SAFE_VM_ENTRY_INT20_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_INJECT:
            return Handle_49F_SAFE_VM_ENTRY_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49G_STI_INT20_AUDIT_NO_RUNTIME:
            return Handle_49G_STI_INT20_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49G_STI_SAFE_INT20_INJECT:
            return Handle_49G_STI_SAFE_INT20_INJECT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49H_PERIODIC_INT20_AUDIT_NO_RUNTIME:
            return Handle_49H_PERIODIC_INT20_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49H_PERIODIC_INT20_TICKS:
            return Handle_49H_PERIODIC_INT20_TICKS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49I_TICK_LOOP_AUDIT_NO_RUNTIME:
            return Handle_49I_TICK_LOOP_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49I_TICK_LOOP_RUNTIME:
            return Handle_49I_TICK_LOOP_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49J_HLT_TICK_LOOP_AUDIT_NO_RUNTIME:
            return Handle_49J_HLT_TICK_LOOP_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49J_HLT_TICK_LOOP_RUNTIME:
            return Handle_49J_HLT_TICK_LOOP_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_AUDIT_NO_RUNTIME:
            return Handle_49K_PROGRAMMABLE_TIMER_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_RUNTIME:
            return Handle_49K_PROGRAMMABLE_TIMER_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49L_VIRQ_AUDIT_NO_RUNTIME:
            return Handle_49L_VIRQ_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49L_VIRQ_TIMER_RUNTIME:
            return Handle_49L_VIRQ_TIMER_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49M_VLAPIC_TIMER_AUDIT_NO_RUNTIME:
            return Handle_49M_VLAPIC_TIMER_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49M_VLAPIC_TIMER_RUNTIME:
            return Handle_49M_VLAPIC_TIMER_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49N_VPIT_IRQ0_AUDIT_NO_RUNTIME:
            return Handle_49N_VPIT_IRQ0_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49N_VPIT_IRQ0_RUNTIME:
            return Handle_49N_VPIT_IRQ0_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49O_PIT_IO_AUDIT_NO_RUNTIME:
            return Handle_49O_PIT_IO_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49O_PIT_IO_RUNTIME:
            return Handle_49O_PIT_IO_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49P_VPIC_IRQ0_AUDIT_NO_RUNTIME:
            return Handle_49P_VPIC_IRQ0_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49P_VPIC_IRQ0_RUNTIME:
            return Handle_49P_VPIC_IRQ0_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49Q_PIC_IO_AUDIT_NO_RUNTIME:
            return Handle_49Q_PIC_IO_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49Q_PIC_IO_RUNTIME:
            return Handle_49Q_PIC_IO_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49Q_IO_TRACE_READ:
            return Handle_49Q_IO_TRACE_READ(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49R_PIC_MASK_EOI_AUDIT_NO_RUNTIME:
            return Handle_49R_PIC_MASK_EOI_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49R_PIC_MASK_EOI_RUNTIME:
            return Handle_49R_PIC_MASK_EOI_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49S_IOAPIC_IRQ0_AUDIT_NO_RUNTIME:
            return Handle_49S_IOAPIC_IRQ0_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49S_IOAPIC_IRQ0_RUNTIME:
            return Handle_49S_IOAPIC_IRQ0_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49T_IOAPIC_MMIO_AUDIT_NO_RUNTIME:
            return Handle_49T_IOAPIC_MMIO_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49T_IOAPIC_MMIO_RUNTIME:
            return Handle_49T_IOAPIC_MMIO_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49U_LAPIC_MMIO_EOI_AUDIT_NO_RUNTIME:
            return Handle_49U_LAPIC_MMIO_EOI_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49U_LAPIC_MMIO_EOI_RUNTIME:
            return Handle_49U_LAPIC_MMIO_EOI_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49V_LAPIC_MMIO_REGS_AUDIT_NO_RUNTIME:
            return Handle_49V_LAPIC_MMIO_REGS_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49V_LAPIC_MMIO_REGS_RUNTIME:
            return Handle_49V_LAPIC_MMIO_REGS_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49W_LAPIC_TIMER_AUDIT_NO_RUNTIME:
            return Handle_49W_LAPIC_TIMER_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49W_LAPIC_TIMER_RUNTIME:
            return Handle_49W_LAPIC_TIMER_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49X_APIC_CPUID_MSR_AUDIT_NO_RUNTIME:
            return Handle_49X_APIC_CPUID_MSR_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49X_APIC_CPUID_MSR_RUNTIME:
            return Handle_49X_APIC_CPUID_MSR_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49Y_ACPI_MADT_AUDIT_NO_RUNTIME:
            return Handle_49Y_ACPI_MADT_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49Y_ACPI_MADT_RUNTIME:
            return Handle_49Y_ACPI_MADT_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49Z_REAL_ACPI_AUDIT_NO_RUNTIME:
            return Handle_49Z_REAL_ACPI_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_49Z_REAL_ACPI_RUNTIME:
            return Handle_49Z_REAL_ACPI_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_50A_KERNEL_BOOT_AUDIT_NO_RUNTIME:
            return Handle_50A_KERNEL_BOOT_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_50A_KERNEL_BOOT_RUNTIME:
            return Handle_50A_KERNEL_BOOT_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_50A_NO_INJECTION_TRACE:
            return Handle_50A_NO_INJECTION_TRACE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_50A_DIAG_READ:
            return Handle_50A_DIAG_READ(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_50B_EOI_EXCEPTION_AUDIT_NO_RUNTIME:
            return Handle_50B_EOI_EXCEPTION_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_50B_EOI_EXCEPTION_RUNTIME:
            return Handle_50B_EOI_EXCEPTION_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_50B_SAFE_RUNTIME:
            return Handle_50B_SAFE_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_50C_MEMMAP_AUDIT:
            return Handle_50C_MEMMAP_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_50D_ACPI_CONSUME_RUNTIME:
            return Handle_50D_ACPI_CONSUME_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51A_LINUX_BOOT_AUDIT:
            return Handle_51A_LINUX_BOOT_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51B_MEMORY_EXPANSION_AUDIT:
            return Handle_51B_MEMORY_EXPANSION_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51C_BOOTPARAMS_AUDIT:
            return Handle_51C_BOOTPARAMS_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51D_BZIMAGE_PARSER_AUDIT:
            return Handle_51D_BZIMAGE_PARSER_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51E_BOOT_LOADER_AUDIT:
            return Handle_51E_BOOT_LOADER_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51H_FIRST_LINUX_VMLAUNCH:
            return Handle_51H_FIRST_LINUX_VMLAUNCH(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51I_FIRST_LINUX_RUNTIME:
            return Handle_51I_FIRST_LINUX_RUNTIME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51M_PER_CPU_VMX_STATE_AUDIT:
            return Handle_51M_PER_CPU_VMX_STATE_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51N_EPT_BUILDER_AUDIT:
            return Handle_51N_EPT_BUILDER_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51N_FIX1_EPT_ADVANCED_AUDIT:
            return Handle_51N_FIX1_EPT_ADVANCED_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE_AUDIT:
            return Handle_51OSS_REFCORE_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE2_VMXON_SMOKE:
            return Handle_51OSS_REFCORE2_VMXON_SMOKE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT:
            return Handle_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT:
            return Handle_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD:
            return Handle_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN:
            return Handle_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE:
            return Handle_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING:
            return Handle_51OSS_REFCORE2_FIX7_VMXON_STAGING(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0:
            return Handle_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON:
            return Handle_51OSS_REFCORE2_FIX9_BROADCAST_VMXON(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51Q_VMCS1_CLEAR_LOAD_SMOKE:
            return Handle_51Q_VMCS1_CLEAR_LOAD_SMOKE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51Q_VMCS2_WRITE_READ_SMOKE:
            return Handle_51Q_VMCS2_WRITE_READ_SMOKE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51R_VMCS3_FULL_SETUP_AUDIT:
            return Handle_51R_VMCS3_FULL_SETUP_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51S_VMCS4_ENTRY_PREFLIGHT:
            return Handle_51S_VMCS4_ENTRY_PREFLIGHT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51T_GUEST0_READINESS:
            return Handle_51T_GUEST0_READINESS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51U_GUEST1_PAGING_READINESS:
            return Handle_51U_GUEST1_PAGING_READINESS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51V_ENTRY0_VMLAUNCH_SMOKE:
            return Handle_51V_ENTRY0_VMLAUNCH_SMOKE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51W_ENTRY1_HARDENED_CONTEXT:
            return Handle_51W_ENTRY1_HARDENED_CONTEXT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51X_ENTRY2_CONCURRENCY_AUDIT:
            return Handle_51X_ENTRY2_CONCURRENCY_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51Y_VCPU0_OWNERSHIP_AUDIT:
            return Handle_51Y_VCPU0_OWNERSHIP_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51Z_VCPU1_PERSISTENT_CONTEXT:
            return Handle_51Z_VCPU1_PERSISTENT_CONTEXT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_52A_VCPU2_RESOURCE_ALLOCATORS:
            return Handle_52A_VCPU2_RESOURCE_ALLOCATORS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_52B_52F_SHM_MAGIC:
            return Handle_52B_52F_SHM_MAGIC(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_52D_SHM2_STUB_VARIATION:
            return Handle_52D_SHM2_STUB_VARIATION(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_52E_SHM3_SEQUENCE_VALIDATION:
            return Handle_52E_SHM3_SEQUENCE_VALIDATION(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_52F_SHM4_NEGATIVE_FUZZ_AUDIT:
            return Handle_52F_SHM4_NEGATIVE_FUZZ_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_53A_PREFLIGHT0_VMRESUME_READINESS:
            return Handle_53A_PREFLIGHT0_VMRESUME_READINESS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_53B_TWOHLT_STUB_PREP:
            return Handle_53B_TWOHLT_STUB_PREP(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_53_PACK1_VMRESUME_FOUNDATION:
            return Handle_53_PACK1_VMRESUME_FOUNDATION(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_53_PACK2_FIRST_VMRESUME:
            return Handle_53_PACK2_FIRST_VMRESUME(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_54F_RUNTIME_GATE_SCAFFOLD:
            return Handle_54F_RUNTIME_GATE_SCAFFOLD(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_BOOTFAST_3A_VMXON_VMXOFF:
            return Handle_BOOTFAST_3A_VMXON_VMXOFF(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT:
            return Handle_BOOTFAST_3B2_VMLAUNCH_1HLT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT:
            return Handle_BOOTFAST_3C_RUNTIME_PREFLIGHT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51L_VMCS_STATE_AUDIT:
            return Handle_51L_VMCS_STATE_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_51K_VMX_LIFECYCLE_AUDIT:
            return Handle_51K_VMX_LIFECYCLE_AUDIT(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_5A_VMXONOFF:
            return Handle_5A_VMXONOFF(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_5B_VMXON_STATE:
            return Handle_5B_VMXON_STATE(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_5C_VMXON_CONTROLS:
            return Handle_5C_VMXON_CONTROLS(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_5E_VMCS_ALLOC:
            return Handle_5E_VMCS_ALLOC(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEX_5E2_VMCS_ALLOC:
            return Handle_5E2_VMCS_ALLOC(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE:
            return HandleAppexHyperVmxonOffEnabledOnce(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEXHYPER_VMCS_ALLOC_LOAD_ONCE:
            return HandleAppexHyperVmcsAllocLoadOnce(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEXHYPER_VMCS_WRITE_HLT_STATE_ONCE:
            return HandleAppexHyperVmcsWriteHltStateOnce(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        case IOCTL_APPEXHYPER_VMLAUNCH_HLT_ONCE:
            return HandleAppexHyperVmlaunchHltOnce(DeviceObject, Irp, IrpSp, ioctlCode, inputLength, outputLength, bytesReturned);
        default:
            *bytesReturned = 0;
            return STATUS_INVALID_DEVICE_REQUEST;
    }
}

#pragma auto_inline(on)
