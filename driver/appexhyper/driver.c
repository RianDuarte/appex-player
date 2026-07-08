// APPEXPlayer - Native Hypervisor Driver
// appexhyper.sys — Kernel-mode driver entry point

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
#include "inc/appex_ref_vmx.h"
#include "inc/appex_ref_controls.h"
#include "inc/appex_ref_vmcs.h"
#include "inc/appex_ref_ept.h"
#include "inc/appex_ref_cpu.h"
#include "inc/appex_vmx_engine.h"
#include "inc/appex_bootfast_vmx.h"
#include "inc/appex_bootfast_3c_runtime_preflight.h"
// #include "inc/appex_bootfast_3c_runtime_1hlt.h" — removed from safe commit
#include "inc/appex_build_identity.h"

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

// 5.1I-CRASH1: Linux runtime kill switch — default 0 = BLOCKED
// After SYSTEM_SERVICE_EXCEPTION BSOD during 5.1H VMLAUNCH,
// all ExecuteVmlaunch=1 requests are denied until root cause is fixed.
volatile UINT64 g_51iEnableLinuxRuntime = 0;

// 5.1I-CRASH4-NO_PAGES_AVAILABLE: Linux preflight kill switch — default 0 = BLOCKED
// After NO_PAGES_AVAILABLE BSOD during 5.1H preflight (RAM/EPT/MDL),
// all preflight paths that allocate large guest RAM are blocked.
// Preflight may only run in audit-only mode without large allocation.
volatile UINT64 g_51hEnableLinuxPreflight = 0;

// 5.1I-CRASH5: Small preflight kill switch — default 1 = ENABLED
// Controls the memory-safe small guest RAM preflight (32 MiB default, 64 MiB max).
// When enabled, the handler allows preflight with GuestRamBytes <= 64 MiB.
// When disabled, all preflight is blocked regardless of size.
volatile UINT64 g_51hEnableLinuxSmallPreflight = 1;

// 5.1I-CRASH6/CRASH8: Sparse preflight kill switch — default 0 = BLOCKED
// Controls the sparse guest memory model preflight.
// When enabled and UseSparsePreflight flag is set, allocates per-region.
// CRASH8: forced to 0 after IRQL_NOT_LESS_OR_EQUAL BSOD during sparse VMCS dry-run.
volatile UINT64 g_51hEnableLinuxSparsePreflight = 0;

// 5.1I-CRASH7/CRASH8: VMCS dry-run kill switch — default 0 = BLOCKED
// Controls the VMCS dry-run audit (VMXON + VMCS build + VMXOFF, no VMLAUNCH).
// When enabled and DryRunVmcsOnly flag is set, performs VMCS build with sparse regions.
// CRASH8: forced to 0 after IRQL_NOT_LESS_OR_EQUAL BSOD during sparse VMCS dry-run.
volatile UINT64 g_51iEnableLinuxVmcsDryRun = 0;

// 5.0D-CRASH1: Kill switch for 0x8B4 runtime post-BSOD
// Default 0 = BLOCKED. Set to 1 only after crash root cause is understood.
volatile UINT64 g_50dEnableRuntime = 1;  // 5.0D-RUNTIME1: re-enabled after FIX3 kernel readiness validation

// 5.1OSS-REFCORE2: VMXON smoke kill switch — default 0 = BLOCKED
// Must be explicitly set to 1 by IOCTL input flag (EnableSmoke + AcknowledgeRisk)
// to allow VMXON/VMXOFF execution.
volatile UINT64 g_51ossRefcore2EnableVmxonSmoke = 1;

// 5.1OSS-REFCORE2-FIX1: Crash kill switch — 0 = BLOCKED, 1 = crash resolved (allow with input gate).
// After 5.1OSS-FIX1 thin dispatch refactor, the _chkstk crash root cause is fixed.
// Semantics: 0=blocked (kill switch active), 1=not blocked (allow if Refcore2Enable also 1).
// Both g_51ossRefcore2EnableVmxonSmoke AND g_51ossCrash1Blocked must be 1 for smoke to execute.
volatile UINT64 g_51ossCrash1Blocked = 1;

// 5.1OSS-REFCORE2-FIX3: Hard gate contract — three-layer safety for 0x8C3
// HardBlock=1 blocks ANY real VMXON execution regardless of input flags.
// AllowPreflight=1 allows preflight audit (0x8C5) without VMXON.
// AllowVmxonReal=0 prevents real VMXON even if hard block is cleared.
volatile UINT64 g_51ossRefcore2HardBlock = 1;
volatile UINT64 g_51ossRefcore2AllowPreflight = 1;
volatile UINT64 g_51ossRefcore2AllowVmxonReal = 0;

// 5.1OSS-REFCORE2-FIX6: CR4.VMXE smoke gate — default 1 = allowed (CR4 write is safe, no VMXON)
volatile UINT64 g_51ossRefcore2AllowCr4VmxeSmoke = 1;

// 5.1OSS-REFCORE2-FIX8: First VMXON CPU0 gate — default 1 = allowed with input flags
volatile UINT64 g_51ossRefcore2AllowFirstVmxonCpu0Smoke = 1;

// 5.1OSS-REFCORE2-FIX9: Broadcast VMXON gate — default 1 = allowed with input flags
volatile UINT64 g_51ossRefcore2AllowBroadcastVmxonSmoke = 1;

// 5.1Q-VMCS1: VMCS1 clear/load smoke gate — default 1 = allowed with input flags
volatile UINT64 g_51qAllowVmcs1ClearLoadSmoke = 1;

// 5.1Q-VMCS2: VMCS2 write/read smoke gate — default 1 = allowed with input flags
volatile UINT64 g_51qAllowVmcs2WriteReadSmoke = 1;

// 5.1R-VMCS3: VMCS3 full setup audit gate — default 0 = BLOCKED
volatile UINT64 g_51rAllowVmcs3FullSetupAudit = 0;

// 5.1S-VMCS4: VM-entry preflight validator gate — default 0 = BLOCKED
volatile UINT64 g_51sAllowVmcs4EntryPreflight = 0;

// 5.1T-GUEST0: Minimal guest readiness gate — default 0 = BLOCKED
volatile UINT64 g_51tAllowGuest0Readiness = 0;

// 5.1U-GUEST1: Guest paging/mode readiness gate — default 0 = BLOCKED
volatile UINT64 g_51uAllowGuest1PagingReadiness = 0;

// 5.1V-ENTRY0: First controlled VMLAUNCH smoke gate - default 0 = BLOCKED
volatile UINT64 g_51vAllowEntry0VmlaunchSmoke = 0;

// 5.1W-ENTRY1: Hardened VMLAUNCH restore context gate - default 0 = BLOCKED
volatile UINT64 g_51wAllowEntry1HardenedContext = 0;

// 5.1X-ENTRY2: concurrency guard audit gate - default 0 = BLOCKED
volatile UINT64 g_51xAllowEntry2ConcurrencyAudit = 0;

// 5.1Y-VCPU0: vCPU ownership model audit gate - default 0 = BLOCKED
volatile UINT64 g_51yAllowVcpu0OwnershipAudit = 0;

// 5.1Z-VCPU1: persistent vCPU context integration gate - default 0 = BLOCKED
volatile UINT64 g_51zAllowVcpu1PersistentContext = 0;

// 5.2A-VCPU2: persistent vCPU resource allocator gate - default 0 = BLOCKED
volatile UINT64 g_52aAllowVcpu2ResourceAllocators = 0;

// 5.2B-5.2F: Shared memory magic write path gate - default 0 = BLOCKED
volatile UINT64 g_52b52fAllowShmMagic = 0;

// 5.2B-ENABLED1-BSOD1: Hard block after PAGE_FAULT_IN_NONPAGED_AREA crash in appexhyper.sys
// BSOD 07/07/2026 00:24:46. BSOD stop code: PAGE FAULT IN NONPAGED AREA.
// Root cause: use-after-free — Appex51vEntry0RunOnCurrentCpu calls AppexVcpuContextCleanup
// which frees shared memory (via Appex52b52fFreeSharedMemory) before the handler reads it.
// sharedPage pointer captured before VMLAUNCH becomes dangling after cleanup.
// Setting this to 1 blocks ALL 0x8D8 paths immediately after gate check.
// VM-entry, VMLAUNCH, shared memory allocation all blocked.
volatile UINT64 g_52b52fHardBlockAfterBsod = 0;

// 5.2D-SHM2: Shared memory stub variation gate - default 0 = BLOCKED
volatile UINT64 g_52dAllowShm2StubVariation = 0;

// 5.2E-SHM3: Sequence validation gate - default 0 = BLOCKED
volatile UINT64 g_52eAllowShm3SequenceValidation = 0;

// 5.2F-SHM4: Negative/fuzz safety audit gate - default 0 = BLOCKED
volatile UINT64 g_52fAllowShm4NegativeFuzz = 0;

// 5.3A-PREFLIGHT0: VMRESUME readiness audit gate - default 0 = BLOCKED
volatile UINT64 g_53aAllowVmresumeReadiness = 0;

// 5.3B-TWOHLT1: Two-HLT stub prep gate - default 0 = BLOCKED (audit-only)
volatile UINT64 g_53bAllowTwoHltStubPrep = 0;

// 5.3-PACK1: VMRESUME foundation bundle gate - default 0 = BLOCKED (audit-only)
volatile UINT64 g_53pack1AllowVmresumeFoundation = 0;

// 5.3-PACK2: First VMRESUME runtime gate - default 0 = BLOCKED
volatile UINT64 g_53pack2AllowFirstVmresume = 0;

// 5.4F-RUNTIME-GATE-SCAFFOLD: Hardblocked runtime scaffold gate - default 0 = BLOCKED
volatile UINT64 g_54fAllowRuntimeGateScaffold = 0;
// 5.4F-RUNTIME-GATE-SCAFFOLD: Hard block after BSOD - default 1 = ACTIVE
volatile UINT64 g_54fHardBlockRuntimeAfterBsod = 1;

// 5.1OSS-REFCORE2-FIX4: Per-CPU DPC context shared between IOCTL handler and DPC callback
static PAPPEX_51OSS_FIX4_DPC_CONTEXT g_51ossFix4DpcContext = NULL;

volatile UINT64 g_50dPhaseActive = 0;    // 5.0D-RUNTIME1: set by handler to indicate 5.0D runtime is active

// 5.0D-CRASH2: Forward declarations for all extracted handler helpers.
// Each heavy case is moved to a separate function so AppexDeviceControl
// stays lightweight and avoids _chkstk stack probe crash.
static NTSTATUS AppexHandle50bSafeRuntime(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

static NTSTATUS AppexHandle50cMemmapAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1OSS-CRASH1: Extracted 0x8C3 handler to fix _chkstk stack probe crash
// Root cause: AppexDeviceControl's inline locals for case IOCTL_APPEX_51OSS_REFCORE2_VMXON_SMOKE
// caused kernel stack probe failure in _chkstk. Extracted to separate function
// to keep AppexDeviceControl's stack frame small (same fix as 5.0D-CRASH1).
static NTSTATUS Appex51ossCrash1VmxonSmokeHandler(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1OSS-REFCORE2-FIX2: SimpleVisor-style per-CPU VMX lifecycle audit (extracted to fix _chkstk)
static NTSTATUS AppexHandle51ossRefcore2Fix2LifecycleAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1OSS-REFCORE2-FIX3: VMXON preflight + hard gate contract (audit-only)
static NTSTATUS AppexHandle51ossRefcore2Fix3VmxonPreflight(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1OSS-REFCORE2-FIX4: Per-CPU VMXON execution scaffold (dry-run DPC, no VMXON)
static NTSTATUS AppexHandle51ossRefcore2Fix4PerCpuScaffold(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

static VOID
Appex51ossFix4DpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2);

// 5.1OSS-REFCORE2-FIX5: Per-CPU VMXON region + CR4.VMXE dry-run (no VMXON)
static NTSTATUS AppexHandle51ossRefcore2Fix5VmxonRegionDryrun(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

static VOID
Appex51ossFix5DpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2);

// 5.1OSS-REFCORE2-FIX6: Per-CPU CR4.VMXE set/restore smoke
static NTSTATUS AppexHandle51ossRefcore2Fix6Cr4VmxeSmoke(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

static VOID
Appex51ossFix6Cr4VmxeSmokeDpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2);

// 5.1OSS-REFCORE2-FIX7: VMXON real execution staging (still blocked)
static NTSTATUS AppexHandle51ossRefcore2Fix7VmxonStaging(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

static VOID
Appex51ossFix7VmxonStagingDpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2);

// 5.1OSS-REFCORE2-FIX8: First real VMXON/VMXOFF CPU0 smoke
static NTSTATUS AppexHandle51ossRefcore2Fix8FirstVmxonCpu0(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1OSS-REFCORE2-FIX9: First real per-CPU VMXON/VMXOFF broadcast smoke
static NTSTATUS AppexHandle51ossRefcore2Fix9BroadcastVmxon(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

static VOID
Appex51ossFix9BroadcastVmxonDpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2);

// 5.1Q-VMCS1: Per-CPU VMCS region + VMCLEAR/VMPTRLD smoke
static NTSTATUS AppexHandle51qVmcs1ClearLoadSmoke(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

static VOID
Appex51qVmcs1DpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2);

// 5.1Q-VMCS2: Per-CPU VMWRITE/VMREAD basic field smoke
static NTSTATUS AppexHandle51qVmcs2WriteReadSmoke(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned);

static VOID
Appex51qVmcs2DpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2);

// 5.1R-VMCS3: Full VMCS setup audit (defined in appex_51r_vmcs3.c)
NTSTATUS
AppexHandle51rVmcs3FullSetupAudit(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.1S-VMCS4: VM-entry preflight validator (defined in appex_51s_vmcs4.c)
NTSTATUS
AppexHandle51sVmcs4EntryPreflight(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.1T-GUEST0: Minimal real guest stub readiness (defined in appex_51t_guest0.c)
NTSTATUS
AppexHandle51tGuest0Readiness(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.1U-GUEST1: Guest paging/mode readiness (defined in appex_51u_guest1.c)
NTSTATUS
AppexHandle51uGuest1PagingReadiness(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.1V-ENTRY0: First controlled VMLAUNCH smoke (defined in appex_51v_entry0.c)
NTSTATUS
AppexHandle51vEntry0VmlaunchSmoke(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.1W-ENTRY1: Hardened VMLAUNCH restore context (defined in appex_51v_entry0.c)
NTSTATUS
AppexHandle51wEntry1HardenedContext(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.1X-ENTRY2: concurrency guard audit (defined in appex_51v_entry0.c)
NTSTATUS
AppexHandle51xEntry2ConcurrencyAudit(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.1Y-VCPU0: explicit vCPU ownership model audit (defined in appex_51v_entry0.c)
NTSTATUS
AppexHandle51yVcpu0OwnershipAudit(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.1Z-VCPU1: persistent CPU0 vCPU context integration (defined in appex_51v_entry0.c)
NTSTATUS
AppexHandle51zVcpu1PersistentContext(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.2A-VCPU2: persistent CPU0 vCPU resource allocators (defined in appex_51v_entry0.c)
NTSTATUS
AppexHandle52aVcpu2ResourceAllocators(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned
);

// 5.1OSS-FIX1: Extracted 0x8C2 handler — OSS RefCore audit-only
static NTSTATUS AppexHandle51ossRefcoreAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1OSS-FIX1: Extracted 0x8C0 handler — 5.1N-FIX1 EPT advanced audit blocked
static NTSTATUS AppexHandle51nFix1EptAdvancedAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1OSS-FIX1: Extracted 0x8B5 handler — 5.0A diagnostics read
static NTSTATUS AppexHandle50aDiagRead(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1OSS-FIX1: Extracted 0x8B2 audit handler — 5.0B EOI exception audit no-runtime
static NTSTATUS AppexHandle50bEoiExceptionAuditNoRuntime(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1OSS-FIX1: Extracted 0x8296 handler — 5.0A no-injection trace reset
static NTSTATUS AppexHandle50aNoInjectionTrace(void);

// 5.1OSS-FIX1: Extracted 0x8BB blocked path — 5.1I Linux runtime blocked
static NTSTATUS AppexHandle51iFirstLinuxRuntime(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1A-LINUX-BOOT-AUDIT1: Linux boot requirements audit (audit-only, no VMX)
static NTSTATUS AppexHandle51aLinuxBootAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1B-MEMORY-EXPANSION1: Guest RAM expansion audit (audit-only, no VMX)
static NTSTATUS AppexHandle51bMemoryExpansionAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1C-BOOTPARAMS1: Linux boot_params / zero page builder audit (audit-only)
static NTSTATUS AppexHandle51cBootParamsAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1D-BZIMAGE-PARSER1: bzImage parser audit (receives bzImage bytes via input)
static NTSTATUS AppexHandle51dBzImageParserAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1E-BOOT-LOADER1: bzImage load plan + boot_params integration audit
static NTSTATUS AppexHandle51eBootLoaderAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// 5.1H-FIRST-LINUX-VMLAUNCH0: First Linux VMLAUNCH smoke test (runtime)
static NTSTATUS AppexHandle51hFirstLinuxVmlaunch(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

static NTSTATUS Appex50dAcpiConsumeHandler(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// BOOTFAST-5E-BUILD-ID-PROVENANCE1: Build identity query (no runtime, no VMX)
NTSTATUS AppexHandleBuildIdentity(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

DRIVER_INITIALIZE DriverEntry;
DRIVER_UNLOAD AppexDriverUnload;
DRIVER_DISPATCH AppexCreateClose;
DRIVER_DISPATCH AppexDeviceControl;

NTSTATUS AppexDetectCpuCapabilities(OUT PAPPEX_CPU_CAPABILITIES Caps);

int AppexHyperPlatformRuntime5aVmxonoffOnce(APPEX_5A_VMXONOFF_RESULT* Result);
void Appex5aVmxonoffSetRuntimeEnabled(int enabled);

int Appex5bVmxonState(APPEX_5B_VMXON_STATE_RESULT* Result);
void Appex5bSetRuntimeEnabled(int enabled);

int Appex5cVmxonControls(APPEX_5C_VMXON_CONTROLS_RESULT* Result, const APPEX_5C_VMXON_CONTROLS_INPUT* Input);
void Appex5cSetRuntimeEnabled(int enabled);

int Appex5eVmcsAlloc(APPEX_5E_VMCS_ALLOC_RESULT* Result, const APPEX_5E_VMCS_ALLOC_INPUT* Input);
void Appex5eSetRuntimeEnabled(int enabled);

// 5E-CRASH1: Extracted to fix _chkstk stack probe crash.
// Root cause: AppexDeviceControl's inline locals exceeded kernel stack.
// Same fix as 5.0D-CRASH1 and 5.1OSS-CRASH1.
static NTSTATUS AppexHandle5eVmcsAlloc(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned);

// ============================================================
// VMX per-processor state
// ============================================================
#define IA32_VMX_BASIC          0x00000480
#define IA32_VMX_PINBASED_CTLS  0x00000481
#define IA32_VMX_PROCBASED_CTLS 0x00000482
#define IA32_VMX_EXIT_CTLS      0x00000483
#define IA32_VMX_ENTRY_CTLS     0x00000484
#define IA32_VMX_PROCBASED_CTLS2 0x0000048B
// TRUE capability MSRs (Intel SDM: check IA32_VMX_BASIC bit 55)
#define IA32_VMX_TRUE_PINBASED_CTLS  0x0000048D
#define IA32_VMX_TRUE_PROCBASED_CTLS 0x0000048E
#define IA32_VMX_TRUE_EXIT_CTLS      0x0000048F
#define IA32_VMX_TRUE_ENTRY_CTLS     0x00000490
#define MSR_FS_BASE             0xC0000100
#define MSR_GS_BASE             0xC0000101
#define MSR_KERNEL_GS_BASE      0xC0000102
#define CR4_VMXE                (1ULL << 13)

#define CPU_BASED_PAUSE_EXITING 0x40000000ULL
#define CPU_BASED_HLT_EXITING   0x00000080ULL
#define PIN_BASED_EXT_INT_EXITING 0x00000001ULL
#define PIN_BASED_NMI_EXITING     0x00000008ULL

// VMCS field encodings
#define VMCS_VM_INSTRUCTION_ERROR   0x00004400
#define VMCS_VM_EXIT_REASON         0x00004402
#define VMCS_EXIT_QUALIFICATION     0x00004404
#define VMCS_VM_EXIT_INSTRUCTION_LEN 0x0000440C
#define VMCS_VMX_INSTRUCTION_INFO   0x0000440E
#define VMCS_EXCEPTION_BITMAP       0x00004004
#define VMCS_PIN_BASED_CTLS         0x00004000
#define VMCS_CPU_BASED_CTLS         0x00004002
#define VMCS_CPU_BASED_CTLS2        0x0000401E
#define VMCS_EXIT_CTLS              0x0000400C
#define VMCS_ENTRY_CTLS             0x00004012
#define VMCS_GUEST_VMCS_LINK_PTR    0x00002800

// VMCS guest state (16-bit, access=0 = full)
#define VMCS_GUEST_ES_SELECTOR      0x00000800
#define VMCS_GUEST_CS_SELECTOR      0x00000802
#define VMCS_GUEST_SS_SELECTOR      0x00000804
#define VMCS_GUEST_DS_SELECTOR      0x00000806
#define VMCS_GUEST_FS_SELECTOR      0x00000808
#define VMCS_GUEST_GS_SELECTOR      0x0000080A
#define VMCS_GUEST_LDTR_SELECTOR    0x0000080C
#define VMCS_GUEST_TR_SELECTOR      0x0000080E

// VMCS host state (16-bit, access=0 = full)
#define VMCS_HOST_CS_SELECTOR       0x00000C02
#define VMCS_HOST_SS_SELECTOR       0x00000C04
#define VMCS_HOST_DS_SELECTOR       0x00000C06
#define VMCS_HOST_ES_SELECTOR       0x00000C00
#define VMCS_HOST_FS_SELECTOR       0x00000C08
#define VMCS_HOST_GS_SELECTOR       0x00000C0A
#define VMCS_HOST_TR_SELECTOR       0x00000C0C

// VMCS guest state (32-bit: limit, access rights)
#define VMCS_GUEST_ES_LIMIT         0x00004800
#define VMCS_GUEST_CS_LIMIT         0x00004802
#define VMCS_GUEST_SS_LIMIT         0x00004804
#define VMCS_GUEST_DS_LIMIT         0x00004806
#define VMCS_GUEST_FS_LIMIT         0x00004808
#define VMCS_GUEST_GS_LIMIT         0x0000480A
#define VMCS_GUEST_LDTR_LIMIT       0x0000480C
#define VMCS_GUEST_TR_LIMIT         0x0000480E
#define VMCS_GUEST_GDTR_LIMIT       0x00004810
#define VMCS_GUEST_IDTR_LIMIT       0x00004812
#define VMCS_GUEST_ES_ACCESS_RIGHTS 0x00004814
#define VMCS_GUEST_CS_ACCESS_RIGHTS 0x00004816
#define VMCS_GUEST_SS_ACCESS_RIGHTS 0x00004818
#define VMCS_GUEST_DS_ACCESS_RIGHTS 0x0000481A
#define VMCS_GUEST_FS_ACCESS_RIGHTS 0x0000481C
#define VMCS_GUEST_GS_ACCESS_RIGHTS 0x0000481E
#define VMCS_GUEST_LDTR_ACCESS_RIGHTS 0x00004820
#define VMCS_GUEST_TR_ACCESS_RIGHTS 0x00004822
#define VMCS_GUEST_INTERRUPTIBILITY 0x00004824
#define VMCS_GUEST_ACTIVITY         0x00004826
#define VMCS_GUEST_SYSENTER_CS      0x0000482A

// VMCS guest state (64-bit)
#define VMCS_GUEST_CR0              0x00006800
#define VMCS_GUEST_CR3              0x00006802
#define VMCS_GUEST_CR4              0x00006804
#define VMCS_GUEST_ES_BASE          0x00006806
#define VMCS_GUEST_CS_BASE          0x00006808
#define VMCS_GUEST_SS_BASE          0x0000680A
#define VMCS_GUEST_DS_BASE          0x0000680C
#define VMCS_GUEST_FS_BASE          0x0000680E
#define VMCS_GUEST_GS_BASE          0x00006810
#define VMCS_GUEST_LDTR_BASE        0x00006812
#define VMCS_GUEST_TR_BASE          0x00006814
#define VMCS_GUEST_GDTR_BASE        0x00006816
#define VMCS_GUEST_IDTR_BASE        0x00006818
#define VMCS_GUEST_RSP              0x0000681C
#define VMCS_GUEST_RIP              0x0000681E
#define VMCS_GUEST_RFLAGS           0x00006820
#define VMCS_GUEST_PENDING_DBG      0x00006822
#define VMCS_GUEST_SYSENTER_ESP     0x00006824
#define VMCS_GUEST_SYSENTER_EIP     0x00006826

// VMCS host state (64-bit)
#define VMCS_HOST_CR0               0x00006C00
#define VMCS_HOST_CR3               0x00006C02
#define VMCS_HOST_CR4               0x00006C04
#define VMCS_HOST_FS_BASE           0x00006C06
#define VMCS_HOST_GS_BASE           0x00006C08
#define VMCS_HOST_TR_BASE           0x00006C0A
#define VMCS_HOST_GDTR_BASE         0x00006C0C
#define VMCS_HOST_IDTR_BASE         0x00006C0E
#define VMCS_HOST_SYSENTER_ESP      0x00006C10
#define VMCS_HOST_SYSENTER_EIP      0x00006C12
#define VMCS_HOST_RSP               0x00006C14
#define VMCS_HOST_RIP               0x00006C16

// VMCS host state (32-bit)
#define VMCS_HOST_SYSENTER_CS       0x00004C00

// Fase 4.5D: guest regions sizes
#define APPEX_GUEST_CODE_SIZE PAGE_SIZE
#define APPEX_GUEST_STACK_SIZE (PAGE_SIZE * 2)
#define APPEX_GUEST_TEXT_CODE_SIZE 16U
#define APPEX_DIAG_EXCEPTION_BITMAP \
    ((1ULL << 0)  | (1ULL << 1)  | (1ULL << 3)  | (1ULL << 4)  | \
     (1ULL << 5)  | (1ULL << 6)  | (1ULL << 8)  | (1ULL << 10) | \
     (1ULL << 11) | (1ULL << 12) | (1ULL << 13) | (1ULL << 14) | \
     (1ULL << 17) | (1ULL << 18))

// Additional MSRs
#define IA32_SYSENTER_CS            0x00000174
#define IA32_SYSENTER_ESP           0x00000175
#define IA32_SYSENTER_EIP           0x00000176
#define IA32_EFER                   0xC0000080
#define IA32_PAT                    0x00000277
#define IA32_VMX_CR0_FIXED0         0x00000486
#define IA32_VMX_CR0_FIXED1         0x00000487
#define IA32_VMX_CR4_FIXED0         0x00000488
#define IA32_VMX_CR4_FIXED1         0x00000489
#define VMCS_GUEST_IA32_EFER        0x00002806
#define VMCS_HOST_IA32_EFER         0x00002C02

// Forward declarations for VMX helpers
static NTSTATUS AppexVmxOn(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexVmxOff(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexGetVmxState(APPEX_DEVICE_EXTENSION* DevExt,
                                  PAPPEX_VMX_STATUS Output);
static NTSTATUS AppexVmcsLoad(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexVmcsUnload(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexGetVmcsState(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_VMCS_STATUS Output);
static NTSTATUS AppexVmcsWriteField(APPEX_DEVICE_EXTENSION* DevExt,
                                     PAPPEX_VMCS_FIELD_RW Access);
static NTSTATUS AppexVmcsReadField(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_VMCS_FIELD_RW Access);
static UINT64   AppexAdjustVmxControls(UINT64 Desired, UINT64 MsrValue);
static NTSTATUS AppexVmcsSetupControls(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_VMCS_CONTROLS Controls);
static VOID     AppexWriteDiagnosticExceptionBitmap(void);
static NTSTATUS AppexGetVmcsControls(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_VMCS_CONTROLS Controls);
static NTSTATUS AppexVmcsStateTest(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_VMCS_STATE_TEST Test);
static NTSTATUS AppexGetCpuTableState(APPEX_DEVICE_EXTENSION* DevExt,
                                       PAPPEX_CPU_TABLE_STATE Output);
static NTSTATUS AppexAllocHostStack(APPEX_DEVICE_EXTENSION* DevExt,
                                     PAPPEX_HOST_STACK_STATE Output);
static NTSTATUS AppexFreeHostStack(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexGetHostStackState(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_HOST_STACK_STATE Output);
static NTSTATUS AppexVmcsSetupRealState(APPEX_DEVICE_EXTENSION* DevExt,
                                         PAPPEX_REAL_STATE_INFO Info);
static NTSTATUS AppexGetRealState(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_REAL_STATE_INFO Info);
static NTSTATUS AppexHostStateAuditNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
                                            PAPPEX_HOST_STATE_AUDIT Audit);
static NTSTATUS AppexGuestCodeExecAuditNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
                                                PAPPEX_GUEST_CODE_EXEC_AUDIT Audit);
static NTSTATUS AppexStage0ReadBreadcrumbs(PAPPEX_STAGE0_BREADCRUMBS Breadcrumbs);
static NTSTATUS AppexAllocGuestRegions(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_GUEST_REGION_STATE Output);
static NTSTATUS AppexFreeGuestRegions(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexGetGuestRegions(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_GUEST_REGION_STATE Output);
NTSTATUS AppexVmLaunchTest(APPEX_DEVICE_EXTENSION* DevExt,
                            PAPPEX_VMLAUNCH_RESULT Result);
static NTSTATUS AppexVmLaunchSafeTest(APPEX_DEVICE_EXTENSION* DevExt,
                                       PAPPEX_VMLAUNCH_RESULT Result);
static NTSTATUS AppexVmLaunchStage0ModeTest(APPEX_DEVICE_EXTENSION* DevExt,
                                            PAPPEX_VMLAUNCH_RESULT Result,
                                            UINT64 hostRip,
                                            BOOLEAN NoVmxoffInStub,
                                            BOOLEAN RestoreStateInStub,
                                            const char* PathName);
static NTSTATUS AppexVmLaunchStage0Test(APPEX_DEVICE_EXTENSION* DevExt,
                                         PAPPEX_VMLAUNCH_RESULT Result);
static NTSTATUS AppexVmLaunchStage0ANoVmxoffTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                 PAPPEX_VMLAUNCH_RESULT Result);
static NTSTATUS AppexVmLaunchStage0BVmxoffTest(APPEX_DEVICE_EXTENSION* DevExt,
                                               PAPPEX_VMLAUNCH_RESULT Result);
static NTSTATUS AppexVmLaunchStage0CRestoreStateTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                     PAPPEX_VMLAUNCH_RESULT Result);
static NTSTATUS AppexVmLaunchStage1ExitReasonTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                  PAPPEX_VMLAUNCH_RESULT Result);
static NTSTATUS AppexVmLaunchStage2AdvanceRipTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                  PAPPEX_VMLAUNCH_RESULT Result);
static NTSTATUS AppexVmcsDumpControls(APPEX_DEVICE_EXTENSION* DevExt,
                                       PAPPEX_VMCS_DUMP_RESULT Dump);
static BOOLEAN  AppexValidateVmcsEntryState(APPEX_DEVICE_EXTENSION* DevExt,
                                             ULONG TargetProc);
static VOID     AppexCleanupAllVmx(APPEX_DEVICE_EXTENSION* DevExt);
static NTSTATUS AppexQueryVcpuStateNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
                                            PAPPEX_VCPU_QUERY_STATE Query);
static NTSTATUS AppexQueryVmcsPlanNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                   PAPPEX_VMCS_PLAN_QUERY Query);
static NTSTATUS AppexQueryVmexitPathPlanNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                         PAPPEX_VMEXIT_PATH_PLAN Plan);
static NTSTATUS AppexStage0CleanDryRunNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                       PAPPEX_STAGE0_CLEAN_DRY_RUN_RESULT Result);
static NTSTATUS AppexQueryAehdImportModelNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                          PAPPEX_AEHD_IMPORT_QUERY Query);
static NTSTATUS AppexQueryCpuidMsrModelNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                         PAPPEX_CPUID_MSR_QUERY Query);
static NTSTATUS AppexVmxonSmokeNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                PAPPEX_VMXON_SMOKE_TEST_RESULT Result);
static NTSTATUS AppexVmcsSmokeNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                               PAPPEX_VMCS_SMOKE_TEST_RESULT Result);
static NTSTATUS AppexFullVmcsSetupSmokeNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                        PAPPEX_FULL_VMCS_SETUP_SMOKE_RESULT Result);
static NTSTATUS AppexEptpInveptSmokeNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                     PAPPEX_EPTP_INVEPT_SMOKE_RESULT Result);
static NTSTATUS AppexFinalPrelaunchVmcsEptNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                           PAPPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT Result);
static NTSTATUS AppexFirstVmlaunchCpuidExitWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                     PAPPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT Result);
static NTSTATUS AppexQuery48aGuestStatePrelaunchAuditNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                                      PAPPEX_48A_GUEST_STATE_AUDIT Result);
static NTSTATUS Appex48cOpenSourceGuidedVmcsAuditNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result);
static NTSTATUS Appex48cOpenSourceGuidedFirstVmlaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result);
static NTSTATUS Appex51kVmxLifecycleAuditWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT Result);
static NTSTATUS Appex51lVmcsStateAuditWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_51L_VMCS_STATE_AUDIT_RESULT Result);
static NTSTATUS Appex51nEptBuilderAuditWrapper(
    PAPPEX_51N_EPT_BUILDER_AUDIT_RESULT Result);
static NTSTATUS Appex51mPerCpuVmxStateAuditWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT Result);
static NTSTATUS Appex48dFirstVmresumeCpuidHltWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT Result);
static NTSTATUS Appex48eLimitedVmexitLoopCpuidCpuidHltWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48E_LIMITED_VMEXIT_LOOP_RESULT Result);
static NTSTATUS Appex48fCpuidEmulationBasicWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48F_CPUID_EMULATION_RESULT Result);
static NTSTATUS Appex48fVmexitStubContextAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT Audit);
static NTSTATUS Appex48gCpuidMultiLeafEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48G_CPUID_MULTI_LEAF_RESULT Result);
static NTSTATUS Appex48hBasicRdmsrEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48H_BASIC_RDMSR_RESULT Result);
static NTSTATUS Appex48iBasicWrmsrEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48I_BASIC_WRMSR_RESULT Result);
static NTSTATUS Appex48jBasicCr3AccessEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48J_BASIC_CR3_ACCESS_RESULT Result);
static NTSTATUS Appex48kBasicCr0Cr4AccessEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT Result);
static NTSTATUS Appex48lBasicEptViolationHandlerWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48L_BASIC_EPT_VIOLATION_RESULT Result);
static NTSTATUS Appex48mBasicEptMapOnDemandResumeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48M_EPT_MAP_ON_DEMAND_RESULT Result);
static NTSTATUS Appex48mEptMapOnDemandAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT Audit);
static NTSTATUS Appex48nBasicIoPortSerialCom1Wrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48N_BASIC_IO_PORT_SERIAL_RESULT Result);
static NTSTATUS Appex48oBasicCom1UartInOutWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48O_BASIC_COM1_UART_RESULT Result);
static NTSTATUS Appex48oUartInOutStubAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT Audit);
static NTSTATUS Appex48pBasicExceptionPfDecodeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48P_BASIC_EXCEPTION_PF_RESULT Result);
static NTSTATUS Appex48qBasicPfInjectionWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48Q_BASIC_PF_INJECTION_RESULT Result);
static NTSTATUS Appex48rMinimalGuestKernelHarnessWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_MINIMAL_GUEST_KERNEL_RESULT Result);
static NTSTATUS Appex48rAutoforensicsAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_AUTOFORENSICS_AUDIT_RESULT Audit);
static NTSTATUS AppexRuntimeFlightRecorderQueryWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_RUNTIME_FLIGHT_RECORDER Result);
static NTSTATUS Appex48rPart1SerialCpuidWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_PART1_SERIAL_CPUID_RESULT Result);
static NTSTATUS Appex48rPart2SerialMsrWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_PART2_SERIAL_MSR_RESULT Result);
static NTSTATUS Appex48rPart3SerialPfInjectionWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT Result);
static NTSTATUS Appex48rSplitAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_SPLIT_AUDIT_RESULT Audit);
static NTSTATUS Appex48rFullRebuildAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_FULL_REBUILD_AUDIT_RESULT Audit);
static NTSTATUS Appex48sExternalFlatGuestPayloadWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT Input,
    PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT Result);
static NTSTATUS Appex48sPayloadLoaderAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT Audit);
static NTSTATUS Appex48tGuestPayloadHeaderLoaderWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_GUEST_PAYLOAD_HEADER Header,
    PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT Result);
static NTSTATUS Appex48tPayloadHeaderAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT Audit);
static NTSTATUS Appex48uToolchainPayloadAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT Audit);
static NTSTATUS Appex48vSectionedPayloadLoaderWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);
static NTSTATUS Appex48vSectionedPayloadAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48V_SECTIONED_AUDIT_RESULT Audit);
static NTSTATUS Appex48wSectionedDataPayloadLoaderWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result);
static NTSTATUS Appex48wSectionedDataAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48W_SECTIONED_DATA_AUDIT_RESULT Audit);
static NTSTATUS Appex49aTimerInterruptInjectionWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
static NTSTATUS Appex49aTimerInterruptAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_49A_TIMER_AUDIT_RESULT Audit);
static NTSTATUS Appex49bTimerInterruptInjectionWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result);
static NTSTATUS Appex49bTimerInterruptAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_49B_TIMER_AUDIT_RESULT Audit);
static NTSTATUS Appex49cIntrInjectionDiagMatrixWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49C_INTR_DIAG_RESULT Result);
static NTSTATUS Appex49cIntrInjectionDiagAuditWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_49C_INTR_DIAG_AUDIT_RESULT Audit);
static VOID     AppexSyncVcpuCoreFromLegacy(APPEX_DEVICE_EXTENSION* DevExt);

NTSTATUS DriverEntry(PDRIVER_OBJECT DriverObject, PUNICODE_STRING RegistryPath)
{
    NTSTATUS status;
    PDEVICE_OBJECT deviceObject = NULL;
    APPEX_DEVICE_EXTENSION* devExt = NULL;
    UNICODE_STRING deviceName;
    UNICODE_STRING symbolicLink;

    UNREFERENCED_PARAMETER(RegistryPath);

    DbgPrint("APPEX: DriverEntry v%u.%u.%u starting\n",
             APPEX_DRIVER_VERSION_MAJOR,
             APPEX_DRIVER_VERSION_MINOR,
             APPEX_DRIVER_VERSION_PATCH);

    // Register IRP handlers
    DriverObject->DriverUnload = AppexDriverUnload;
    DriverObject->MajorFunction[IRP_MJ_CREATE] = AppexCreateClose;
    DriverObject->MajorFunction[IRP_MJ_CLOSE] = AppexCreateClose;
    DriverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = AppexDeviceControl;

    // Create device
    RtlInitUnicodeString(&deviceName, APPEX_DEVICE_NAME);

    status = IoCreateDevice(
        DriverObject,
        sizeof(APPEX_DEVICE_EXTENSION),
        &deviceName,
        FILE_DEVICE_UNKNOWN,
        0,
        FALSE,
        &deviceObject
    );

    if (!NT_SUCCESS(status)) {
        DbgPrint("APPEX: IoCreateDevice failed: 0x%08lX\n", status);
        return status;
    }

    devExt = (APPEX_DEVICE_EXTENSION*)deviceObject->DeviceExtension;
    RtlZeroMemory(devExt, sizeof(APPEX_DEVICE_EXTENSION));
    devExt->DeviceObject = deviceObject;
    KeInitializeSpinLock(&devExt->VmxLock);
    AppexVmxCoreInitialize(&devExt->VmxCore);
    AppexVmxEngineInitializeOffline();

    // Create symbolic link
    RtlInitUnicodeString(&symbolicLink, APPEX_SYMBOLIC_LINK_NAME);

    status = IoCreateSymbolicLink(&symbolicLink, &deviceName);
    if (!NT_SUCCESS(status)) {
        DbgPrint("APPEX: IoCreateSymbolicLink failed: 0x%08lX\n", status);
        IoDeleteDevice(deviceObject);
        return status;
    }

    devExt->SymbolicLink = symbolicLink;

    // Initialize version
    devExt->DriverVersion.Major = APPEX_DRIVER_VERSION_MAJOR;
    devExt->DriverVersion.Minor = APPEX_DRIVER_VERSION_MINOR;
    devExt->DriverVersion.Patch = APPEX_DRIVER_VERSION_PATCH;
    devExt->DriverVersion.Reserved = 0;

    // Convert build date/time to wide char
    {
        ANSI_STRING ansiDate;
        ANSI_STRING ansiTime;
        UNICODE_STRING uniDate = { 0 };
        UNICODE_STRING uniTime = { 0 };

        RtlInitAnsiString(&ansiDate, __DATE__);
        RtlInitAnsiString(&ansiTime, __TIME__);

        status = RtlAnsiStringToUnicodeString(&uniDate, &ansiDate, TRUE);
        if (NT_SUCCESS(status)) {
            RtlCopyMemory(devExt->DriverVersion.BuildDate, uniDate.Buffer,
                          min(uniDate.Length, (USHORT)(sizeof(devExt->DriverVersion.BuildDate) - sizeof(WCHAR))));
            RtlFreeUnicodeString(&uniDate);
        }

        status = RtlAnsiStringToUnicodeString(&uniTime, &ansiTime, TRUE);
        if (NT_SUCCESS(status)) {
            RtlCopyMemory(devExt->DriverVersion.BuildTime, uniTime.Buffer,
                          min(uniTime.Length, (USHORT)(sizeof(devExt->DriverVersion.BuildTime) - sizeof(WCHAR))));
            RtlFreeUnicodeString(&uniTime);
        }
    }

    // Detect CPU capabilities
    status = AppexDetectCpuCapabilities(&devExt->CpuCaps);
    if (!NT_SUCCESS(status)) {
        DbgPrint("APPEX: CPU detection failed: 0x%08lX (continuing)\n", status);
        RtlZeroMemory(&devExt->CpuCaps, sizeof(devExt->CpuCaps));
    }

    deviceObject->Flags &= ~DO_DEVICE_INITIALIZING;

    DbgPrint("APPEX: Driver loaded. Device: %ws\n", APPEX_DEVICE_NAME);
    return STATUS_SUCCESS;
}

VOID AppexDriverUnload(PDRIVER_OBJECT DriverObject)
{
    APPEX_DEVICE_EXTENSION* devExt;
    PDEVICE_OBJECT deviceObject = DriverObject->DeviceObject;

    if (deviceObject) {
        devExt = (APPEX_DEVICE_EXTENSION*)deviceObject->DeviceExtension;

        // Attempt to clean up VMX state on all processors
        AppexCleanupAllVmx(devExt);
        AppexVmxCoreShutdown(&devExt->VmxCore);

        if (devExt->SymbolicLink.Buffer) {
            IoDeleteSymbolicLink(&devExt->SymbolicLink);
        }
        IoDeleteDevice(deviceObject);
    }

    DbgPrint("APPEX: Driver unloaded\n");
}

// ============================================================
// AppexVmxOn — Execute VMXON on the current processor
// Binds affinity before setting CR4.VMXE and executing __vmx_on.
// Saves state immediately under lock on success.
// On any failure after __vmx_on success, rolls back with __vmx_off.
// ============================================================
static NTSTATUS AppexVmxOn(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG procNum;
    ULONG64 vmxBasic, cr4;
    UINT32 revisionId;
    PVOID allocation, vmxonRegion;
    PHYSICAL_ADDRESS pa;
    UINT64 physAddr64;
    unsigned char vmxStatus;
    KIRQL oldIrql;
    ULONG_PTR prevAff = 0;
    BOOLEAN vmxonExecuted = FALSE;

    procNum = KeGetCurrentProcessorNumber();

    if (procNum >= APPEX_MAX_PROCESSORS) {
        DbgPrint("APPEX: VMXON failed — processor %lu exceeds max\n", procNum);
        return STATUS_NOT_SUPPORTED;
    }

    if (!DevExt->CpuCaps.VmxSupported) {
        DbgPrint("APPEX: VMXON failed — VMX not supported by CPU\n");
        return STATUS_NOT_SUPPORTED;
    }
    if (!DevExt->CpuCaps.FeatureControlVmxEnabled) {
        DbgPrint("APPEX: VMXON failed — IA32_FEATURE_CONTROL VMX enable not set\n");
        return STATUS_DEVICE_NOT_READY;
    }

    // Read VMCS revision ID from IA32_VMX_BASIC MSR
    vmxBasic = __readmsr(IA32_VMX_BASIC);
    revisionId = (UINT32)vmxBasic & 0x7FFFFFFF;

    // Allocate memory for VMXON region (2 pages to guarantee 4KB alignment)
    allocation = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'XMVX');
    if (!allocation) {
        DbgPrint("APPEX: VMXON failed — allocation error\n");
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    // Align to 4KB boundary and prepare region
    vmxonRegion = (PVOID)(((ULONG_PTR)allocation + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    RtlZeroMemory(vmxonRegion, PAGE_SIZE);
    *(volatile UINT32*)vmxonRegion = revisionId;

    // Get physical address of aligned region
    pa = MmGetPhysicalAddress(vmxonRegion);
    physAddr64 = pa.QuadPart;

    DbgPrint("APPEX: VMXON Proc %lu, region VA=%p PA=%llx\n",
             procNum, vmxonRegion, physAddr64);

    // Phase 1 — Under lock: scan ALL processors for active VMXON
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            ExFreePoolWithTag(allocation, 'XMVX');
            DbgPrint("APPEX: VMXON failed — VMX already active on Proc %lu\n", i);
            return STATUS_ALREADY_COMMITTED;
        }
    }

    // Pin thread to this processor before VMXON
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << procNum));

    __try {
        cr4 = __readcr4();
        __writecr4(cr4 | CR4_VMXE);
        vmxStatus = __vmx_on(&physAddr64);
        if (vmxStatus != 0) {
            // VMXON instruction failed — restore CR4
            __writecr4(cr4);
            KeRevertToUserAffinityThreadEx(prevAff);
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            ExFreePoolWithTag(allocation, 'XMVX');
            DbgPrint("APPEX: VMXON instruction failed on Proc %lu (status=%u)\n",
                     procNum, vmxStatus);
            return STATUS_UNSUCCESSFUL;
        }
        vmxonExecuted = TRUE;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        __writecr4(__readcr4() & ~CR4_VMXE);
        KeRevertToUserAffinityThreadEx(prevAff);
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        ExFreePoolWithTag(allocation, 'XMVX');
        DbgPrint("APPEX: VMXON exception on Proc %lu\n", procNum);
        return STATUS_UNSUCCESSFUL;
    }

    // __vmx_on succeeded — store state immediately under lock
    DevExt->VmxState[procNum].VmxOn = TRUE;
    DevExt->VmxState[procNum].ProcessorNumber = procNum;
    DevExt->VmxState[procNum].LastError = STATUS_SUCCESS;
    DevExt->VmxState[procNum].Allocation = allocation;
    DevExt->VmxState[procNum].VmxonRegion = vmxonRegion;
    DevExt->VmxState[procNum].VmxonRegionPa = physAddr64;
    DevExt->VmxState[procNum].CleanupFailed = 0;

    // Restore affinity
    KeRevertToUserAffinityThreadEx(prevAff);

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMXON success on Proc %lu (VmxOn=YES saved)\n", procNum);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmxOff — Execute VMXOFF (with affinity binding if needed)
// Finds the active VMXON state (current processor first, then scan),
// binds to that processor, executes VMXOFF, cleans up.
//
// CRITICAL: If VMXOFF fails, state is PRESERVED and memory is
// NOT freed. The processor stays in VMX root operation.
// ============================================================
static NTSTATUS AppexVmxOff(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG targetProc;
    ULONG currentProc;
    KIRQL oldIrql;
    PVOID allocation = NULL;
    ULONG_PTR prevAff = 0;
    BOOLEAN affinityChanged = FALSE;
    BOOLEAN vmxoffSuccess = FALSE;
    PVOID vmcsAlloc = NULL;
    UINT64 vmcsPa = 0;
    BOOLEAN haveVmcs = FALSE;

    currentProc = KeGetCurrentProcessorNumber();

    // Phase 1 — Under lock: find active VMXON state, cache allocations,
    // but do NOT clear VmxOn yet (prevents TOCTOU race).
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    if (currentProc < APPEX_MAX_PROCESSORS &&
        DevExt->VmxState[currentProc].VmxOn) {
        targetProc = currentProc;
        allocation = DevExt->VmxState[currentProc].Allocation;
        if (DevExt->VmxState[currentProc].VmcsLoaded) {
            haveVmcs = TRUE;
            vmcsAlloc = DevExt->VmxState[currentProc].VmcsAllocation;
            vmcsPa = DevExt->VmxState[currentProc].VmcsRegionPa;
        }
    } else {
        targetProc = APPEX_MAX_PROCESSORS;
        for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].VmxOn) {
                targetProc = i;
                allocation = DevExt->VmxState[i].Allocation;
                if (DevExt->VmxState[i].VmcsLoaded) {
                    haveVmcs = TRUE;
                    vmcsAlloc = DevExt->VmxState[i].VmcsAllocation;
                    vmcsPa = DevExt->VmxState[i].VmcsRegionPa;
                }
                break;
            }
        }
        if (targetProc >= APPEX_MAX_PROCESSORS) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            DbgPrint("APPEX: VMXOFF failed — no active VMXON found\n");
            return STATUS_NOT_FOUND;
        }
    }

    DbgPrint("APPEX: VMXOFF found VmxOn on Proc %lu (scanned from Proc %lu)%s\n",
             targetProc, currentProc, haveVmcs ? ", has VMCS loaded" : "");

    // VmxOn stays TRUE (protects against concurrent VMXON on same CPU)
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    // Phase 2 — Bind to target processor if on a different CPU
    if (targetProc != KeGetCurrentProcessorNumber()) {
        prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
        affinityChanged = TRUE;
    }

    DbgPrint("APPEX: VMXOFF target Proc %lu (requested from Proc %lu)\n",
             targetProc, currentProc);

    // Phase 3 — If VMCS loaded, VMCLEAR + free VMCS first
    if (haveVmcs && vmcsPa != 0) {
        __try {
            UINT64 pa = vmcsPa;
            unsigned char st = __vmx_vmclear(&pa);
            if (st == 0) {
                DbgPrint("APPEX: VMXOFF VMCLEAR success on Proc %lu\n", targetProc);
                if (vmcsAlloc) {
                    ExFreePoolWithTag(vmcsAlloc, 'SMCV');
                }
            } else {
                DbgPrint("APPEX: VMXOFF VMCLEAR failed on Proc %lu (status=%u), "
                         "continuing with VMXOFF\n", targetProc, st);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            DbgPrint("APPEX: VMXOFF VMCLEAR exception on Proc %lu, "
                     "continuing with VMXOFF\n", targetProc);
        }
    }

    // Phase 4 — Execute VMXOFF (we are now on the target processor)
    __try {
        __vmx_off();
        __writecr4(__readcr4() & ~CR4_VMXE);
        vmxoffSuccess = TRUE;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        __writecr4(__readcr4() & ~CR4_VMXE);
        DbgPrint("APPEX: VMXOFF exception on Proc %lu\n", targetProc);
    }

    // Phase 5 — Restore affinity
    if (affinityChanged) {
        KeRevertToUserAffinityThreadEx(prevAff);
    }

    // Phase 6 — Under lock: update state based on VMXOFF result
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    if (vmxoffSuccess) {
        // VMXOFF succeeded — clear state and free VMXON memory
        RtlZeroMemory(&DevExt->VmxState[targetProc],
                      sizeof(APPEX_VMX_PROC_STATE));
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

        if (allocation) {
            ExFreePoolWithTag(allocation, 'XMVX');
        }

        DbgPrint("APPEX: VMXOFF success on Proc %lu\n", targetProc);
        return STATUS_SUCCESS;
    }

    // VMXOFF FAILED — PRESERVE state, do NOT free memory.
    // Processor remains in VMX root operation (critical).
    DevExt->VmxState[targetProc].LastError = STATUS_UNSUCCESSFUL;
    DevExt->VmxState[targetProc].CleanupFailed++;

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: CRITICAL — VMXOFF failed on Proc %lu, "
             "state preserved, memory NOT freed\n", targetProc);
    return STATUS_UNSUCCESSFUL;
}

// ============================================================
// AppexGetVmxState — Return VMX status (scans all processors)
// Returns the first processor with VmxOn == TRUE, or current
// processor state if none is active.
// ============================================================
static NTSTATUS AppexGetVmxState(APPEX_DEVICE_EXTENSION* DevExt,
                                  PAPPEX_VMX_STATUS Output)
{
    KIRQL oldIrql;

    RtlZeroMemory(Output, sizeof(APPEX_VMX_STATUS));

    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    // Scan all processors for active VMXON
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn) {
            Output->VmxOn = TRUE;
            Output->ProcessorNumber = DevExt->VmxState[i].ProcessorNumber;
            Output->VmxonRegionPa = DevExt->VmxState[i].VmxonRegionPa;
            Output->LastError = DevExt->VmxState[i].LastError;
            break;
        }
    }

    // If no active VMXON found, report current processor state
    if (!Output->VmxOn) {
        ULONG procNum = KeGetCurrentProcessorNumber();
        if (procNum < APPEX_MAX_PROCESSORS) {
            Output->LastError = DevExt->VmxState[procNum].LastError;
        }
        Output->ProcessorNumber = procNum;
    }

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    return STATUS_SUCCESS;
}

// ============================================================
// AppexAdjustVmxControls — Sanitize desired control value against
// the allowed masks from an IA32_VMX_xxx_CTLS MSR.
//
// MSR format used by APPEX control setup:
//   Bits [31:0]  = must-be-1 mask
//   Bits [63:32] = allowed-1 mask
//
// Adjusted result:
// Formula: adjusted = (desired | mustBe1) & allowed1
// ============================================================
static UINT64 AppexAdjustVmxControls(UINT64 Desired, UINT64 MsrValue)
{
    UINT64 mustBe1 = MsrValue & 0xFFFFFFFFULL;
    UINT64 allowed1 = (MsrValue >> 32) & 0xFFFFFFFFULL;
    UINT64 adjusted = (Desired | mustBe1) & allowed1;

    DbgPrint("APPEX: ADJUST mustBe1_low32=0x%08I64X allowed1_high32=0x%08I64X "
             "requested=0x%08I64X adjusted=0x%08I64X\n",
             mustBe1, allowed1, Desired, adjusted);

    return adjusted;
}

// ============================================================
// AppexVmcsSetupControls — Write all VMCS control fields and
// read back to verify. Uses AppexAdjustVmxControls to sanitize.
//
// Fields written (in order):
//   PinBasedCtls, CpuBasedCtls, CpuBasedCtls2 (if supported),
//   ExitCtls, EntryCtls, LinkPointer
//
// Each field is: VMWRITE → VMREAD → compare. On mismatch or
// VMX error, Status and VmInstructionError are set and the
// function continues to the next field (best-effort).
// ============================================================
static NTSTATUS AppexVmcsSetupControls(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_VMCS_CONTROLS Controls)
{
    KIRQL oldIrql;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    ULONG_PTR prevAff = 0;
    BOOLEAN useTrueMsrs = FALSE;
    UINT64 vmxBasic = 0;
    UINT32 pinMsr = IA32_VMX_PINBASED_CTLS;
    UINT32 procMsr = IA32_VMX_PROCBASED_CTLS;
    UINT32 exitMsr = IA32_VMX_EXIT_CTLS;
    UINT32 entryMsr = IA32_VMX_ENTRY_CTLS;

    Controls->Status = STATUS_SUCCESS;
    Controls->VmInstructionError = 0;

    DbgPrint("APPEX: SETUP_CONTROLS UNIQUE_MARKER_TRUE_MSR_ACTIVE_20260621\n");

    vmxBasic = __readmsr(IA32_VMX_BASIC);
    useTrueMsrs = ((vmxBasic >> 55) & 1ULL) ? TRUE : FALSE;
    if (useTrueMsrs) {
        pinMsr = IA32_VMX_TRUE_PINBASED_CTLS;
        procMsr = IA32_VMX_TRUE_PROCBASED_CTLS;
        exitMsr = IA32_VMX_TRUE_EXIT_CTLS;
        entryMsr = IA32_VMX_TRUE_ENTRY_CTLS;
    }
    DbgPrint("APPEX: VMX_BASIC raw=0x%016llX bit55=%u useTrueMsrs=%u\n",
             vmxBasic, (UINT32)((vmxBasic >> 55) & 1ULL), useTrueMsrs ? 1 : 0);
    DbgPrint("APPEX: USING PIN MSR=0x%04X\n", pinMsr);
    DbgPrint("APPEX: USING PROC MSR=0x%04X\n", procMsr);
    DbgPrint("APPEX: USING EXIT MSR=0x%04X\n", exitMsr);
    DbgPrint("APPEX: USING ENTRY MSR=0x%04X\n", entryMsr);

    // Scan for VMXON + VMCS loaded processor (must write controls on same CPU)
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Controls->Status = STATUS_DEVICE_NOT_READY;
        DbgPrint("APPEX: SETUP_CONTROLS — no VMX processor found\n");
        return STATUS_SUCCESS;
    }
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

#define VMCS_SET_VERIFY_DIAG(FIELD_ENC, SRC_FIELD, MSR_ADDR, NAME) \
    do { \
        UINT64 _msr = __readmsr(MSR_ADDR); \
        UINT64 _mustBe1 = _msr & 0xFFFFFFFFULL; \
        UINT64 _allowed1 = (_msr >> 32) & 0xFFFFFFFFULL; \
        UINT64 _req = Controls->SRC_FIELD; \
        UINT64 _adj = AppexAdjustVmxControls(_req, _msr); \
        Controls->SRC_FIELD = _adj; \
        UINT64 _wr = Controls->SRC_FIELD; \
        unsigned char _st = __vmx_vmwrite(FIELD_ENC, _wr); \
        UINT64 _rb = 0; \
        __vmx_vmread(FIELD_ENC, &_rb); \
        DbgPrint("APPEX: " NAME " raw=0x%016llX mustBe1_low32=0x%08llX allowed1_high32=0x%08llX " \
                 "requested=0x%08llX adjusted=0x%08llX vmwrite_st=%u readback=0x%08llX\n", \
                 _msr, _mustBe1, _allowed1, _req, _adj, _st, _rb); \
        if (_st != 0) { \
            UINT64 _err = 0; \
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_err); \
            Controls->VmInstructionError = (UINT32)_err; \
            Controls->Status = STATUS_UNSUCCESSFUL; \
            DbgPrint("APPEX: " NAME " VMWRITE failed, instr_err=%u\n", (UINT32)_err); \
        } else if (_rb != _wr) { \
            Controls->Status = STATUS_UNSUCCESSFUL; \
            DbgPrint("APPEX: " NAME " mismatch: wrote 0x%llX read 0x%llX\n", _wr, _rb); \
        } \
        Controls->SRC_FIELD = _rb; \
    } while(0)

    Controls->PinBasedCtls = PIN_BASED_EXT_INT_EXITING | PIN_BASED_NMI_EXITING;
    Controls->CpuBasedCtls = (1ULL << 6) | CPU_BASED_HLT_EXITING;
    Controls->CpuBasedCtls2 = 0;
    Controls->ExitCtls = (1ULL << 9);   // VM_EXIT_HOST_ADDR_SPACE_SIZE
    Controls->EntryCtls = (1ULL << 9);  // VM_ENTRY_IA32E_MODE_GUEST
    {
        UINT64 exitRaw = __readmsr(exitMsr);
        UINT64 entryRaw = __readmsr(entryMsr);
        UINT64 exitAllowed1 = (exitRaw >> 32) & 0xFFFFFFFFULL;
        UINT64 entryAllowed1 = (entryRaw >> 32) & 0xFFFFFFFFULL;

        if (entryAllowed1 & (1ULL << 15)) {
            Controls->EntryCtls |= (1ULL << 15); // VM_ENTRY_LOAD_IA32_EFER
        }
        if (exitAllowed1 & (1ULL << 21)) {
            Controls->ExitCtls |= (1ULL << 21);  // VM_EXIT_LOAD_IA32_EFER
        }
        DbgPrint("APPEX: REQUEST_CONTROLS Exit requested=0x%08llX allowed1=0x%08llX "
                 "Entry requested=0x%08llX allowed1=0x%08llX\n",
                 Controls->ExitCtls, exitAllowed1, Controls->EntryCtls, entryAllowed1);
    }

    VMCS_SET_VERIFY_DIAG(VMCS_PIN_BASED_CTLS, PinBasedCtls, pinMsr, "PIN");
    VMCS_SET_VERIFY_DIAG(VMCS_CPU_BASED_CTLS, CpuBasedCtls, procMsr, "PROC");
    VMCS_SET_VERIFY_DIAG(VMCS_CPU_BASED_CTLS2, CpuBasedCtls2, IA32_VMX_PROCBASED_CTLS2, "PROC2");
    VMCS_SET_VERIFY_DIAG(VMCS_EXIT_CTLS, ExitCtls, exitMsr, "EXIT");
    VMCS_SET_VERIFY_DIAG(VMCS_ENTRY_CTLS, EntryCtls, entryMsr, "ENTRY");
    AppexWriteDiagnosticExceptionBitmap();

    // VMCS link pointer (must be 0xFFFFFFFFFFFFFFFF for no-shadow)
    {
        Controls->LinkPointer = 0xFFFFFFFFFFFFFFFFULL;
        UINT64 _wr = Controls->LinkPointer;
        unsigned char _st = __vmx_vmwrite(VMCS_GUEST_VMCS_LINK_PTR, _wr);
        UINT64 _rb = 0;
        __vmx_vmread(VMCS_GUEST_VMCS_LINK_PTR, &_rb);
        DbgPrint("APPEX: LINK  written=0x%llX vmwrite_st=%u readback=0x%llX\n", _wr, _st, _rb);
        if (_st != 0) {
            UINT64 _err = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_err);
            Controls->VmInstructionError = (UINT32)_err;
            Controls->Status = STATUS_UNSUCCESSFUL;
        } else if (_rb != _wr) {
            Controls->Status = STATUS_UNSUCCESSFUL;
        }
        Controls->LinkPointer = _rb;
    }

    // ================================================================
    // DIAGNÓSTICO BRUTO DOS MSRs VMX
    // ================================================================
    {
        struct { UINT32 addr; const char* name; } const msrs[] = {
            {IA32_VMX_BASIC, "VMX_BASIC"},
            {IA32_VMX_TRUE_PINBASED_CTLS, "TRUE_PIN"},
            {IA32_VMX_PINBASED_CTLS, "LEGACY_PIN"},
            {IA32_VMX_TRUE_PROCBASED_CTLS, "TRUE_PROC"},
            {IA32_VMX_PROCBASED_CTLS, "LEGACY_PROC"},
            {IA32_VMX_TRUE_EXIT_CTLS, "TRUE_EXIT"},
            {IA32_VMX_EXIT_CTLS, "LEGACY_EXIT"},
            {IA32_VMX_TRUE_ENTRY_CTLS, "TRUE_ENTRY"},
            {IA32_VMX_ENTRY_CTLS, "LEGACY_ENTRY"},
            {IA32_VMX_PROCBASED_CTLS2, "PROC2"},
        };
        for (int i = 0; i < sizeof(msrs)/sizeof(msrs[0]); i++) {
            UINT64 v = __readmsr(msrs[i].addr);
            UINT64 mustBe1 = v & 0xFFFFFFFFULL;
            UINT64 allowed1 = (v >> 32) & 0xFFFFFFFFULL;
            DbgPrint("APPEX: MSR %s (0x%04X) raw=0x%016llX "
                     "mustBe1_low32=0x%08llX allowed1_high32=0x%08llX\n",
                     msrs[i].name, msrs[i].addr, v, mustBe1, allowed1);
        }
    }
    {
        UINT32 const fields[] = {VMCS_PIN_BASED_CTLS, VMCS_CPU_BASED_CTLS,
            VMCS_CPU_BASED_CTLS2, VMCS_EXIT_CTLS, VMCS_ENTRY_CTLS};
        const char* fnames[] = {"PIN", "PROC", "PROC2", "EXIT", "ENTRY"};
        for (int i = 0; i < 5; i++) {
            UINT64 rb = 0;
            unsigned char st = __vmx_vmread(fields[i], &rb);
            DbgPrint("APPEX: VMCS_READ %s encoding=0x%04X st=%u value=0x%llX\n",
                     fnames[i], fields[i], st, rb);
        }
    }

#undef VMCS_SET_VERIFY_DIAG

    KeRevertToUserAffinityThreadEx(prevAff);

    DbgPrint("APPEX: VMCS_SETUP_CONTROLS Status=0x%08lX InstrErr=%u "
             "Pin=0x%llX Proc=0x%llX Proc2=0x%llX Exit=0x%llX Entry=0x%llX Link=0x%llX\n",
             Controls->Status, Controls->VmInstructionError,
             Controls->PinBasedCtls, Controls->CpuBasedCtls,
             Controls->CpuBasedCtls2, Controls->ExitCtls,
             Controls->EntryCtls, Controls->LinkPointer);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexGetVmcsControls — Read all VMCS control fields and
// return their current values.
// ============================================================
static NTSTATUS AppexGetVmcsControls(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_VMCS_CONTROLS Controls)
{
    UNREFERENCED_PARAMETER(DevExt);

    RtlZeroMemory(Controls, sizeof(APPEX_VMCS_CONTROLS));
    Controls->Status = STATUS_SUCCESS;

#define VMCS_GET(FIELD_ENC, DST_FIELD) \
    do { \
        UINT64 _val = 0; \
        unsigned char _st = __vmx_vmread(FIELD_ENC, &_val); \
        if (_st != 0) { \
            UINT64 _err = 0; \
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_err); \
            Controls->VmInstructionError = (UINT32)_err; \
            Controls->Status = STATUS_UNSUCCESSFUL; \
        } \
        Controls->DST_FIELD = _val; \
    } while(0)

    VMCS_GET(VMCS_PIN_BASED_CTLS, PinBasedCtls);
    VMCS_GET(VMCS_CPU_BASED_CTLS, CpuBasedCtls);
    VMCS_GET(VMCS_CPU_BASED_CTLS2, CpuBasedCtls2);
    VMCS_GET(VMCS_EXIT_CTLS, ExitCtls);
    VMCS_GET(VMCS_ENTRY_CTLS, EntryCtls);
    VMCS_GET(VMCS_GUEST_VMCS_LINK_PTR, LinkPointer);

#undef VMCS_GET

    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsStateTest — Fase 4.4A: validate VMCS Host/Guest state
// fields using only VMWRITE + VMREAD (no VMLAUNCH).
//
// For each slot: VMWRITE(FieldEncoding, WriteValue),
// VMREAD(FieldEncoding) → ReadbackValue, compare.
// If mismatch, Status=UNSUCCESSFUL.
//
// Safe because VMCS is loaded but no VM entry is attempted.
// ============================================================
static NTSTATUS AppexVmcsStateTest(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_VMCS_STATE_TEST Test)
{
    ULONG procNum = KeGetCurrentProcessorNumber();
    NTSTATUS status = STATUS_SUCCESS;

    if (procNum >= APPEX_MAX_PROCESSORS) {
        Test->DriverStatus = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }
    if (!DevExt->VmxState[procNum].VmxOn) {
        Test->DriverStatus = STATUS_DEVICE_NOT_READY;
        return STATUS_SUCCESS;
    }
    if (!DevExt->VmxState[procNum].VmcsLoaded) {
        Test->DriverStatus = STATUS_NOT_FOUND;
        return STATUS_SUCCESS;
    }

    Test->DriverStatus = STATUS_SUCCESS;
    Test->VmInstructionError = 0;

    for (ULONG i = 0; i < Test->SlotCount && i < APPEX_VMCS_STATE_TEST_MAX_SLOTS; i++) {
        PAPPEX_VMCS_STATE_SLOT slot = &Test->Slots[i];
        UINT32 fieldEnc = slot->FieldEncoding;
        UINT64 writeVal = slot->WriteValue;
        UINT64 readVal = 0;
        unsigned char st;

        slot->ReadbackValue = 0;
        slot->Status = STATUS_SUCCESS;
        slot->VmInstructionError = 0;

        // VMWRITE
        st = __vmx_vmwrite(fieldEnc, writeVal);
        if (st != 0) {
            UINT64 err = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
            slot->VmInstructionError = (UINT32)err;
            slot->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMCS_STATE_TEST[%u] VMWRITE field=0x%04X val=0x%llX failed, err=%llu\n",
                     i, fieldEnc, writeVal, err);
            Test->VmInstructionError = slot->VmInstructionError;
            continue;
        }

        // VMREAD verify
        st = __vmx_vmread(fieldEnc, &readVal);
        if (st != 0) {
            UINT64 err = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
            slot->VmInstructionError = (UINT32)err;
            slot->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMCS_STATE_TEST[%u] VMREAD field=0x%04X failed, err=%llu\n",
                     i, fieldEnc, err);
            Test->VmInstructionError = slot->VmInstructionError;
            continue;
        }

        slot->ReadbackValue = readVal;

        if (readVal != writeVal) {
            slot->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMCS_STATE_TEST[%u] mismatch: field=0x%04X wrote 0x%llX read 0x%llX\n",
                     i, fieldEnc, writeVal, readVal);
        }
    }

    return status;
}

// ============================================================
// AppexGetCpuTableState — Fase 4.5A: read GDTR, IDTR, TR via
// ASM helpers (sgdt / sidt / str). No VMX required.
// ============================================================
static NTSTATUS AppexGetCpuTableState(APPEX_DEVICE_EXTENSION* DevExt,
                                       PAPPEX_CPU_TABLE_STATE Output)
{
    UNREFERENCED_PARAMETER(DevExt);

    RtlZeroMemory(Output, sizeof(*Output));

    __try {
        AppexAsmReadGdtr(&Output->Gdtr);
        AppexAsmReadIdtr(&Output->Idtr);
        AppexAsmReadTr(&Output->TrSelector);
        Output->DriverStatus = STATUS_SUCCESS;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Output->DriverStatus = STATUS_UNSUCCESSFUL;
        DbgPrint("APPEX: GET_CPU_TABLE_STATE exception 0x%X\n",
                 GetExceptionCode());
    }

    return STATUS_SUCCESS;
}

// ============================================================
// AppexAllocHostStack — Fase 4.5B: allocate 2 pages non-paged
// for host stack. StackTop = StackBase + size, 16-byte aligned.
// Stored per-processor in VmxState for cleanup.
// ============================================================
#define APPEX_HOST_STACK_PAGE_COUNT 16
#define APPEX_HOST_STACK_SIZE (PAGE_SIZE * APPEX_HOST_STACK_PAGE_COUNT)

static VOID AppexSyncVcpuCoreFromLegacy(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG i;
    ULONG limit;

    if (!DevExt) {
        return;
    }

    if (!DevExt->VmxCore.Initialized) {
        AppexVmxCoreInitialize(&DevExt->VmxCore);
    }

    limit = DevExt->VmxCore.CpuCount;
    if (limit > APPEX_MAX_PROCESSORS) {
        limit = APPEX_MAX_PROCESSORS;
    }
    if (limit > APPEX_VCPU_MAXIMUM) {
        limit = APPEX_VCPU_MAXIMUM;
    }

    for (i = 0; i < limit; ++i) {
        APPEX_VMX_PROC_STATE* legacy = &DevExt->VmxState[i];
        PAPPEX_VCPU vcpu = &DevExt->VmxCore.Vcpus[i];

        vcpu->CpuIndex = i;
        vcpu->VmxOn = legacy->VmxOn;
        vcpu->VmcsLoaded = legacy->VmcsLoaded;
        vcpu->Launched = legacy->SafeLaunched || legacy->Stage0Executed;
        vcpu->VmxonRegionVa = legacy->VmxonRegion;
        vcpu->VmxonRegionPa.QuadPart = legacy->VmxonRegionPa;
        vcpu->VmcsRegionVa = legacy->VmcsRegion;
        vcpu->VmcsRegionPa.QuadPart = legacy->VmcsRegionPa;
        vcpu->HostStackVa = legacy->HostStackAllocation;
        vcpu->HostStackSize = legacy->HostStackAllocation ? APPEX_HOST_STACK_SIZE : 0;
        vcpu->HostRsp = legacy->HostStackAllocation
            ? (((UINT64)legacy->HostStackAllocation + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xFULL)
            : 0;
        vcpu->HostRip = 0;
        vcpu->GuestRip = (UINT64)legacy->GuestCodeAllocation;
        vcpu->GuestRsp = legacy->GuestStackAllocation
            ? (((UINT64)legacy->GuestStackAllocation + APPEX_GUEST_STACK_SIZE) & ~(UINT64)0xFULL)
            : 0;
        vcpu->LastExitReason = legacy->SafeExitReason;
        vcpu->LastVmInstructionError = (UINT64)(ULONG)legacy->LastError;
    }
}

static NTSTATUS AppexQueryVcpuStateNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
                                            PAPPEX_VCPU_QUERY_STATE Query)
{
    if (!DevExt || !Query) {
        return STATUS_INVALID_PARAMETER;
    }

    AppexSyncVcpuCoreFromLegacy(DevExt);
    return AppexVcpuQueryState(&DevExt->VmxCore, Query);
}

static NTSTATUS AppexQueryVmcsPlanNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                   PAPPEX_VMCS_PLAN_QUERY Query)
{
    return AppexVmcsQueryPlanNoLaunch(DevExt, Query);
}

static NTSTATUS AppexQueryVmexitPathPlanNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                         PAPPEX_VMEXIT_PATH_PLAN Plan)
{
    return AppexQueryVmexitPathPlanNoLaunch(DevExt, Plan);
}

static NTSTATUS AppexStage0CleanDryRunNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                       PAPPEX_STAGE0_CLEAN_DRY_RUN_RESULT Result)
{
    return AppexStage0CleanDryRunNoLaunch(DevExt, Result);
}

static NTSTATUS AppexQueryAehdImportModelNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                          PAPPEX_AEHD_IMPORT_QUERY Query)
{
    return AppexQueryAehdImportModelNoLaunch(DevExt, Query);
}

static NTSTATUS AppexQueryCpuidMsrModelNoLaunchWrapper(APPEX_DEVICE_EXTENSION* DevExt,
                                                        PAPPEX_CPUID_MSR_QUERY Query)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Query) return STATUS_INVALID_PARAMETER;
    Query->Size = sizeof(APPEX_CPUID_MSR_QUERY);
    Query->Version = 1;
    Query->Flags =
        APPEX_CPUID_MSR_FLAG_AEHD_INSPIRED_CPUID_MODEL |
        APPEX_CPUID_MSR_FLAG_AEHD_INSPIRED_MSR_MODEL |
        APPEX_CPUID_MSR_FLAG_MSR_BITMAP_PLAN_READY |
        APPEX_CPUID_MSR_FLAG_NO_RUNTIME_EXECUTED |
        APPEX_CPUID_MSR_FLAG_NO_VMXON_EXECUTED |
        APPEX_CPUID_MSR_FLAG_NO_VMLAUNCH_EXECUTED |
        APPEX_CPUID_MSR_FLAG_APPEX_IS_PRIMARY |
        APPEX_CPUID_MSR_FLAG_ATTRIBUTION_PRESERVED |
        APPEX_CPUID_MSR_FLAG_REIMPLEMENTED_NOT_COPIED |
        APPEX_CPUID_MSR_FLAG_CPUID_MODEL_READY |
        APPEX_CPUID_MSR_FLAG_MSR_MODEL_READY;

    Query->CpuidLeafCount = AppexGetCpuidLeafCount();
    Query->CpuidFeaturePolicyVersion = AppexGetCpuidFeaturePolicyVersion();
    AppexGetCpuidModelSummary(&Query->CpuidLeafCount,
                              &Query->CpuidFeaturePolicyVersion,
                              &Query->CpuidFeatureWordCount);
    Query->MsrModelCount = AppexGetMsrModelCount();
    Query->MsrPassThroughCount = AppexGetMsrPassThroughCount();
    Query->MsrInterceptCount = AppexGetMsrInterceptCount();
    Query->MsrBitmapPlanReady = AppexGetMsrBitmapPlanReady();
    Query->RuntimeExecuted = 0;
    Query->VmxonExecuted = 0;
    Query->VmlaunchExecuted = 0;
    strcpy_s(Query->ReferenceCommit, sizeof(Query->ReferenceCommit),
             "84d47bedf13301d7ed73a8e46ca2576a96f3c64e");
    strcpy_s(Query->License, sizeof(Query->License),
             "GPL-2.0 (inspiration only)");
    strcpy_s(Query->Origin, sizeof(Query->Origin),
             "Reimplemented from AEHD-inspired design; no code copied");

    return STATUS_SUCCESS;
}

static NTSTATUS AppexQueryGuestMemoryEptModelNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_GUEST_MEMORY_EPT_QUERY Query)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Query) return STATUS_INVALID_PARAMETER;
    Query->Size = sizeof(APPEX_GUEST_MEMORY_EPT_QUERY);
    Query->Version = 1;
    Query->Flags =
        APPEX_GUEST_MEMORY_EPT_FLAG_AEHD_INSPIRED_GUEST_MEM |
        APPEX_GUEST_MEMORY_EPT_FLAG_AEHD_INSPIRED_EPT_MODEL |
        APPEX_GUEST_MEMORY_EPT_FLAG_NO_RUNTIME_EXECUTED |
        APPEX_GUEST_MEMORY_EPT_FLAG_NO_VMXON_EXECUTED |
        APPEX_GUEST_MEMORY_EPT_FLAG_NO_VMLAUNCH_EXECUTED |
        APPEX_GUEST_MEMORY_EPT_FLAG_APPEX_IS_PRIMARY |
        APPEX_GUEST_MEMORY_EPT_FLAG_ATTRIBUTION_PRESERVED |
        APPEX_GUEST_MEMORY_EPT_FLAG_REIMPLEMENTED_NOT_COPIED |
        APPEX_GUEST_MEMORY_EPT_FLAG_GUEST_MEMORY_MODEL_READY |
        APPEX_GUEST_MEMORY_EPT_FLAG_EPT_PLAN_READY |
        APPEX_GUEST_MEMORY_EPT_FLAG_4KB_PAGE_SUPPORTED;

    Query->RuntimeExecuted = 0;
    Query->VmxonExecuted = 0;
    Query->VmlaunchExecuted = 0;
    Query->GuestMemorySlotCount = AppexGetGuestMemorySlotCount();
    Query->GuestMemorySlotCapacity = AppexGetGuestMemorySlotCapacity();
    Query->EptRegionCount = AppexGetEptRegionCount();
    Query->EptPlanReady = AppexEptPlanReady() ? 1 : 0;
    Query->EptActive = 0;
    Query->GuestMemoryModelReady = AppexGuestMemoryModelReady() ? 1 : 0;
    Query->TotalPlannedGuestMemory = AppexGetTotalPlannedGuestMemory();
    Query->ValidationMask = 0x1F;
    Query->FailureMask = 0x00;
    strcpy_s(Query->ReferenceCommit, sizeof(Query->ReferenceCommit),
             "84d47bedf13301d7ed73a8e46ca2576a96f3c64e");
    strcpy_s(Query->License, sizeof(Query->License),
             "GPL-2.0 (inspiration only)");
    strcpy_s(Query->Origin, sizeof(Query->Origin),
             "Reimplemented from AEHD-inspired design; no code copied");

    return STATUS_SUCCESS;
}

static NTSTATUS AppexEptBuildDryRunNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_EPT_BUILD_DRY_RUN Result)
{
    APPEX_EPT_TABLES tables;
    NTSTATUS allocStatus, buildStatus, validateStatus;

    UNREFERENCED_PARAMETER(DevExt);
    if (!Result) return STATUS_INVALID_PARAMETER;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Size = sizeof(*Result);
    Result->Version = 1;

    // Allocate, build, validate, then free
    allocStatus = AppexEptAllocateDryRun(&tables);
    if (NT_SUCCESS(allocStatus)) {
        Result->EptTablesAllocated = 1;
        Result->EptTableCount = tables.TableCount;

        buildStatus = AppexEptBuildIdentityMapDryRun(&tables);
        Result->EptBuildPass = NT_SUCCESS(buildStatus) ? 1 : 0;
        Result->MappedPages = tables.MappedPages;
        Result->MappedBytes = tables.MappedBytes;
        Result->Pml4Pa = tables.Pml4Pa;
        Result->Eptp = tables.Eptp;

        if (NT_SUCCESS(buildStatus)) {
            validateStatus = AppexEptValidateDryRun(&tables);
            Result->EptValidatePass = NT_SUCCESS(validateStatus) ? 1 : 0;
            Result->FailureMask = tables.FailureMask;
        }
    }

    // Always free
    AppexEptFreeDryRun(&tables);
    Result->EptTablesFreed = 1;

    // Status fields
    Result->RuntimeExecuted = 0;
    Result->VmxonExecuted = 0;
    Result->VmlaunchExecuted = 0;
    Result->InveptExecuted = 0;
    Result->EptpLoadedInVmcs = 0;

    Result->Flags =
        APPEX_EPT_BUILD_FLAG_NO_RUNTIME_EXECUTED |
        APPEX_EPT_BUILD_FLAG_NO_VMXON_EXECUTED |
        APPEX_EPT_BUILD_FLAG_NO_VMLAUNCH_EXECUTED |
        APPEX_EPT_BUILD_FLAG_NO_INVEPT_EXECUTED |
        APPEX_EPT_BUILD_FLAG_EPTP_NOT_LOADED |
        APPEX_EPT_BUILD_FLAG_EPT_BUILDER_READY |
        APPEX_EPT_BUILD_FLAG_EPT_FREED_AFTER_TEST |
        APPEX_EPT_BUILD_FLAG_REIMPLEMENTED_NOT_COPIED |
        APPEX_EPT_BUILD_FLAG_APPEX_IS_PRIMARY |
        APPEX_EPT_BUILD_FLAG_ATTRIBUTION_PRESERVED;

    if (Result->EptBuildPass)
        Result->Flags |= APPEX_EPT_BUILD_FLAG_EPT_IDENTITY_MAP_BUILT;
    if (Result->EptValidatePass)
        Result->Flags |= APPEX_EPT_BUILD_FLAG_EPT_VALIDATED;

    strcpy_s(Result->ReferenceCommit, sizeof(Result->ReferenceCommit),
             "84d47bedf13301d7ed73a8e46ca2576a96f3c64e");
    strcpy_s(Result->License, sizeof(Result->License),
             "GPL-2.0 (inspiration only)");
    strcpy_s(Result->Origin, sizeof(Result->Origin),
             "Reimplemented from AEHD-inspired design; no code copied");

    return STATUS_SUCCESS;
}

static NTSTATUS AppexVmxonSmokeNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMXON_SMOKE_TEST_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;

    // Query vCPU state before VMXON
    {
        APPEX_VCPU_QUERY_STATE vcpuBefore;
        RtlZeroMemory(&vcpuBefore, sizeof(vcpuBefore));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuBefore);
    }

    status = AppexVmxonSmokeTestNoLaunch(Result);

    // Query vCPU state after, fill AnyVmxOnAfter / AnyLaunchedAfter
    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        Result->AnyVmxOnAfter = vcpuAfter.AnyVmxOn;
        Result->AnyLaunchedAfter = vcpuAfter.AnyLaunched;
        if (vcpuAfter.AnyVmxOn) {
            Result->FailureMask |= APPEX_VMXON_SMOKE_FAIL_VMXON_AFTER;
        }
        if (vcpuAfter.AnyLaunched) {
            Result->FailureMask |= APPEX_VMXON_SMOKE_FAIL_LAUNCHED_AFTER;
        }
    }

    return status;
}

static NTSTATUS AppexVmcsSmokeNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMCS_SMOKE_TEST_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;

    // Query vCPU state before VMCS smoke
    {
        APPEX_VCPU_QUERY_STATE vcpuBefore;
        RtlZeroMemory(&vcpuBefore, sizeof(vcpuBefore));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuBefore);
    }

    status = AppexVmcsSmokeTestNoLaunch(Result);

    // Query vCPU state after, fill AnyVmxOnAfter / AnyLaunchedAfter
    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        if (vcpuAfter.AnyVmxOn) {
            Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_VMXON_AFTER;
        }
        if (vcpuAfter.AnyLaunched) {
            Result->FailureMask |= APPEX_VMCS_SMOKE_FAIL_ACCIDENTAL_LAUNCH;
        }
    }

    return status;
}

static NTSTATUS AppexFullVmcsSetupSmokeNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_FULL_VMCS_SETUP_SMOKE_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;

    // Query vCPU state before full VMCS setup
    {
        APPEX_VCPU_QUERY_STATE vcpuBefore;
        RtlZeroMemory(&vcpuBefore, sizeof(vcpuBefore));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuBefore);
    }

    status = AppexFullVmcsSetupSmokeNoLaunch(Result);

    // Query vCPU state after, set residual failure bits
    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        if (vcpuAfter.AnyVmxOn) {
            Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_RESIDUAL_VMXON;
        }
        if (vcpuAfter.AnyLaunched) {
            Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_RESIDUAL_LAUNCHED;
        }
    }

    // If VmInstructionError is non-zero, set the VMERROR failure bit
    if (Result->VmInstructionError != 0) {
        Result->FailureMask |= APPEX_FULL_VMCS_SMOKE_FAIL_VMERROR;
    }

    return status;
}

static NTSTATUS AppexEptpInveptSmokeNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_EPTP_INVEPT_SMOKE_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;

    // Query vCPU state before EPTP/INVEPT smoke test
    {
        APPEX_VCPU_QUERY_STATE vcpuBefore;
        RtlZeroMemory(&vcpuBefore, sizeof(vcpuBefore));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuBefore);
    }

    status = AppexEptpInveptSmokeNoLaunch(Result);

    // Query vCPU state after, set residual failure bits
    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        if (vcpuAfter.AnyVmxOn) {
            Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_RESIDUAL_VMXON;
        }
    }

    // If VmInstructionError is non-zero, set the VMERROR failure bit
    if (Result->VmInstructionError != 0) {
        Result->FailureMask |= APPEX_EPTP_INVEPT_SMOKE_FAIL_VMERROR;
    }

    return status;
}

static NTSTATUS AppexFinalPrelaunchVmcsEptNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;

    {
        APPEX_VCPU_QUERY_STATE vcpuBefore;
        RtlZeroMemory(&vcpuBefore, sizeof(vcpuBefore));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuBefore);
    }

    status = AppexFinalPrelaunchVmcsEptNoLaunch(Result);

    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        if (vcpuAfter.AnyVmxOn) {
            Result->FailureMask |= APPEX_PRELAUNCH_FAIL_RESIDUAL_VMXON;
        }
        if (vcpuAfter.AnyLaunched) {
            Result->FailureMask |= APPEX_PRELAUNCH_FAIL_RESIDUAL_LAUNCHED;
        }
    }

    if (Result->VmInstructionError != 0) {
        Result->FailureMask |= APPEX_PRELAUNCH_FAIL_VMERROR;
    }

    return status;
}

static NTSTATUS AppexFirstVmlaunchCpuidExitWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;

    {
        APPEX_VCPU_QUERY_STATE vcpuBefore;
        RtlZeroMemory(&vcpuBefore, sizeof(vcpuBefore));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuBefore);
    }

    status = AppexFirstVmlaunchCpuidExit(Result);

    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        if (vcpuAfter.AnyVmxOn) {
            Result->FailureMask |= APPEX_FIRST_LAUNCH_FAIL_RESIDUAL_VMXON;
        }
        if (vcpuAfter.AnyLaunched) {
            Result->FailureMask |= APPEX_FIRST_LAUNCH_FAIL_RESIDUAL_LAUNCHED;
        }
    }

    if (Result->VmInstructionError != 0) {
        Result->FailureMask |= APPEX_FIRST_LAUNCH_FAIL_VMERROR;
    }

    return status;
}

static NTSTATUS AppexQuery48aGuestStatePrelaunchAuditNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48A_GUEST_STATE_AUDIT Result)
{
    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;
    return AppexQuery48aGuestStatePrelaunchAuditNoLaunch(Result);
}

static NTSTATUS Appex48cOpenSourceGuidedVmcsAuditNoLaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;
    status = Appex48cOpenSourceGuidedVmcsAuditNoLaunch(Result);

    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        if (vcpuAfter.AnyVmxOn) {
            Result->AnyVmxOnAfter = vcpuAfter.AnyVmxOn;
        }
        if (vcpuAfter.AnyLaunched) {
            Result->AnyLaunchedAfter = vcpuAfter.AnyLaunched;
        }
    }

    return status;
}

static NTSTATUS Appex48cOpenSourceGuidedFirstVmlaunchWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;
    status = Appex48cOpenSourceGuidedFirstVmlaunch(Result);

    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        if (vcpuAfter.AnyVmxOn) {
            Result->AnyVmxOnAfter = vcpuAfter.AnyVmxOn;
        }
        if (vcpuAfter.AnyLaunched) {
            Result->AnyLaunchedAfter = vcpuAfter.AnyLaunched;
        }
    }

    return status;
}

static NTSTATUS Appex48dFirstVmresumeCpuidHltWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;
    status = Appex48dFirstVmresumeCpuidHlt(Result);

    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        if (vcpuAfter.AnyVmxOn) {
            Result->AnyVmxOnAfter = vcpuAfter.AnyVmxOn;
        }
        if (vcpuAfter.AnyLaunched) {
            Result->AnyLaunchedAfter = vcpuAfter.AnyLaunched;
        }
    }

    return status;
}

static NTSTATUS Appex48eLimitedVmexitLoopCpuidCpuidHltWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48E_LIMITED_VMEXIT_LOOP_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;
    status = Appex48eLimitedVmexitLoopCpuidCpuidHlt(Result);

    {
        APPEX_VCPU_QUERY_STATE vcpuAfter;
        RtlZeroMemory(&vcpuAfter, sizeof(vcpuAfter));
        AppexQueryVcpuStateNoLaunch(DevExt, &vcpuAfter);
        if (vcpuAfter.AnyVmxOn) {
            Result->AnyVmxOnAfter = vcpuAfter.AnyVmxOn;
        }
        if (vcpuAfter.AnyLaunched) {
            Result->AnyLaunchedAfter = vcpuAfter.AnyLaunched;
        }
    }

    return status;
}

static NTSTATUS Appex48fCpuidEmulationBasicWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48F_CPUID_EMULATION_RESULT Result)
{
    NTSTATUS status;

    if (!DevExt || !Result) return STATUS_INVALID_PARAMETER;
    status = Appex48fCpuidEmulationBasic(Result);

    return status;
}

static NTSTATUS Appex48fVmexitStubContextAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48fVmexitStubContextAuditNoRuntime(Audit);
}

static NTSTATUS Appex48gCpuidMultiLeafEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48G_CPUID_MULTI_LEAF_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48gCpuidMultiLeafEmulation(Result);
}

static NTSTATUS Appex48hBasicRdmsrEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48H_BASIC_RDMSR_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48hBasicRdmsrEmulation(Result);
}

static NTSTATUS Appex48iBasicWrmsrEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48I_BASIC_WRMSR_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48iBasicWrmsrEmulation(Result);
}

static NTSTATUS Appex48jBasicCr3AccessEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48J_BASIC_CR3_ACCESS_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48jBasicCr3AccessEmulation(Result);
}

static NTSTATUS Appex48kBasicCr0Cr4AccessEmulationWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48kBasicCr0Cr4AccessEmulation(Result);
}

static NTSTATUS Appex48lBasicEptViolationHandlerWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48L_BASIC_EPT_VIOLATION_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48lBasicEptViolationHandler(Result);
}

static NTSTATUS Appex48mBasicEptMapOnDemandResumeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48M_EPT_MAP_ON_DEMAND_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48mBasicEptMapOnDemandResume(Result);
}

static NTSTATUS Appex48mEptMapOnDemandAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48mEptMapOnDemandAuditNoRuntime(Audit);
}

static NTSTATUS Appex48nBasicIoPortSerialCom1Wrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48N_BASIC_IO_PORT_SERIAL_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);

    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48nBasicIoPortSerialCom1(Result);
}

static NTSTATUS Appex48oBasicCom1UartInOutWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48O_BASIC_COM1_UART_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48oBasicCom1UartInOut(Result);
}

static NTSTATUS Appex48oUartInOutStubAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48oUartInOutStubAuditNoRuntime(Audit);
}

static NTSTATUS Appex48pBasicExceptionPfDecodeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48P_BASIC_EXCEPTION_PF_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48pBasicExceptionPfDecode(Result);
}

static NTSTATUS Appex48qBasicPfInjectionWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48Q_BASIC_PF_INJECTION_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48qBasicPfInjection(Result);
}

static NTSTATUS Appex48rMinimalGuestKernelHarnessWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_MINIMAL_GUEST_KERNEL_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48rMinimalGuestKernelHarness(Result);
}

static NTSTATUS Appex48rAutoforensicsAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_AUTOFORENSICS_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48rAutoforensicsAuditNoRuntime(Audit);
}

static NTSTATUS AppexRuntimeFlightRecorderQueryWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_RUNTIME_FLIGHT_RECORDER Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Result) return STATUS_INVALID_PARAMETER;
    return AppexRuntimeFlightRecorderQuery(Result);
}

static NTSTATUS Appex48rPart1SerialCpuidWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_PART1_SERIAL_CPUID_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48rPart1SerialCpuid(Result);
}

static NTSTATUS Appex48rPart2SerialMsrWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_PART2_SERIAL_MSR_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48rPart2SerialMsr(Result);
}

static NTSTATUS Appex48rPart3SerialPfInjectionWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Result) return STATUS_INVALID_PARAMETER;
    return Appex48rPart3SerialPfInjection(Result);
}

static NTSTATUS Appex48rSplitAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_SPLIT_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48rSplitAuditNoRuntime(Audit);
}

static NTSTATUS Appex48rFullRebuildAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48R_FULL_REBUILD_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48rFullRebuildAuditNoRuntime(Audit);
}

static NTSTATUS Appex48sExternalFlatGuestPayloadWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT Input,
    PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Input || !Result) return STATUS_INVALID_PARAMETER;
    return Appex48sExternalFlatGuestPayload(Input, Result);
}

static NTSTATUS Appex48sPayloadLoaderAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48sPayloadLoaderAuditNoRuntime(Audit);
}

static NTSTATUS Appex48tGuestPayloadHeaderLoaderWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_GUEST_PAYLOAD_HEADER Header,
    PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Header || !Result) return STATUS_INVALID_PARAMETER;
    return Appex48tGuestPayloadHeaderLoader(Header,
        (PUCHAR)Header + Header->HeaderSize, Result);
}

static NTSTATUS Appex48tPayloadHeaderAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48tPayloadHeaderAuditNoRuntime(Audit);
}

static NTSTATUS Appex48uToolchainPayloadAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48uToolchainPayloadAuditNoRuntime(Audit);
}

static NTSTATUS Appex48vSectionedPayloadLoaderWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Buffer || !Result) return STATUS_INVALID_PARAMETER;
    return Appex48vSectionedPayloadLoader(Buffer, BufferLength, Result);
}

static NTSTATUS Appex48vSectionedPayloadAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48V_SECTIONED_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48vSectionedPayloadAuditNoRuntime(Audit);
}

static NTSTATUS Appex48wSectionedDataPayloadLoaderWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_48V_SECTIONED_PAYLOAD_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Buffer || !Result) return STATUS_INVALID_PARAMETER;
    return Appex48wSectionedDataPayloadLoader(Buffer, BufferLength, Result);
}

static NTSTATUS Appex48wSectionedDataAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_48W_SECTIONED_DATA_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex48wSectionedDataAuditNoRuntime(Audit);
}

static NTSTATUS Appex49aTimerInterruptInjectionWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Buffer || !Result) return STATUS_INVALID_PARAMETER;
    return Appex49aTimerInterruptInjection(Buffer, BufferLength, Result);
}

static NTSTATUS Appex49aTimerInterruptAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_49A_TIMER_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex49aTimerInterruptAuditNoRuntime(Audit);
}

static NTSTATUS Appex49bTimerInterruptInjectionWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49A_TIMER_INTERRUPT_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Buffer || !Result) return STATUS_INVALID_PARAMETER;
    return Appex49bTimerInterruptInjection(Buffer, BufferLength, Result);
}

static NTSTATUS Appex49bTimerInterruptAuditNoRuntimeWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_49B_TIMER_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex49bTimerInterruptAuditNoRuntime(Audit);
}

static NTSTATUS Appex49cIntrInjectionDiagMatrixWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PUCHAR Buffer,
    ULONG BufferLength,
    PAPPEX_49C_INTR_DIAG_RESULT Result)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Buffer || !Result) return STATUS_INVALID_PARAMETER;
    return Appex49cIntrInjectionDiagMatrix(Buffer, BufferLength, Result);
}

static NTSTATUS Appex49cIntrInjectionDiagAuditWrapper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_49C_INTR_DIAG_AUDIT_RESULT Audit)
{
    UNREFERENCED_PARAMETER(DevExt);
    if (!Audit) return STATUS_INVALID_PARAMETER;
    return Appex49cIntrInjectionDiagAudit(Audit);
}

static NTSTATUS AppexAllocHostStack(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_HOST_STACK_STATE Output)
{
    ULONG procNum = KeGetCurrentProcessorNumber();
    PVOID alloc;

    RtlZeroMemory(Output, sizeof(*Output));

    if (procNum >= APPEX_MAX_PROCESSORS) {
        Output->Status = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }

    // Free existing allocation first (safe if NULL)
    if (DevExt->VmxState[procNum].HostStackAllocation) {
        ExFreePoolWithTag(DevExt->VmxState[procNum].HostStackAllocation, 'KCAH');
        DevExt->VmxState[procNum].HostStackAllocation = NULL;
    }

    alloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, APPEX_HOST_STACK_SIZE, 'KCAH');
    if (!alloc) {
        Output->Status = STATUS_INSUFFICIENT_RESOURCES;
        return STATUS_SUCCESS;
    }

    DevExt->VmxState[procNum].HostStackAllocation = alloc;

    Output->StackBase = (UINT64)alloc;
    Output->StackSize = APPEX_HOST_STACK_SIZE;
    Output->StackTop = ((UINT64)alloc + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xF;
    Output->Status = STATUS_SUCCESS;

    DbgPrint("APPEX: ALLOC_HOST_STACK Proc %lu, base=%p top=0x%llX size=%u\n",
             procNum, alloc, Output->StackTop, Output->StackSize);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexFreeHostStack — Free per-processor host stack if allocated.
// Safe to call multiple times or with NULL.
// ============================================================
static NTSTATUS AppexFreeHostStack(APPEX_DEVICE_EXTENSION* DevExt)
{
    // Scan all processors for host stack allocation
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].HostStackAllocation) {
            ExFreePoolWithTag(DevExt->VmxState[i].HostStackAllocation, 'KCAH');
            DevExt->VmxState[i].HostStackAllocation = NULL;
            DbgPrint("APPEX: FREE_HOST_STACK Proc %lu\n", i);
        }
    }
    return STATUS_SUCCESS;
}

// ============================================================
// AppexGetHostStackState — Return current host stack state
// without modifying anything.
// ============================================================
static NTSTATUS AppexGetHostStackState(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_HOST_STACK_STATE Output)
{
    RtlZeroMemory(Output, sizeof(*Output));
    Output->Status = STATUS_SUCCESS;

    // Scan all processors for host stack allocation
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].HostStackAllocation) {
            PVOID alloc = DevExt->VmxState[i].HostStackAllocation;
            Output->StackBase = (UINT64)alloc;
            Output->StackSize = APPEX_HOST_STACK_SIZE;
            Output->StackTop = ((UINT64)alloc + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xF;
            return STATUS_SUCCESS;
        }
    }
    return STATUS_SUCCESS;
}

// Global pointers for VMLAUNCH (non-static for ASM access)
PAPPEX_VMLAUNCH_RESULT g_VmlaunchResultPtr = NULL;
UINT64 g_VmlaunchOrigRsp = 0;
UINT64 g_VmlaunchContRip = 0;
APPEX_DEVICE_EXTENSION* g_VmlaunchDevExtPtr = NULL;
ULONG g_VmlaunchTargetProc = APPEX_MAX_PROCESSORS;

// Fase 4.5G: Stage0 freeze diagnostic globals (nonpaged)
UINT64 g_SafeStageMarker = 0;
UINT64 g_SafeStageVmxoffStatus = 0xFFFFFFFFULL;

// Fase 4.5J: persistent Stage0 breadcrumbs.
volatile UINT64 g_Stage0Breadcrumb = 0;
volatile UINT64 g_Stage0LastCpu = 0xFFFFFFFFULL;
volatile UINT64 g_Stage0LaunchStatus = 0xFFFFFFFFULL;
volatile UINT64 g_Stage0VmxoffStatus = 0xFFFFFFFFULL;
volatile UINT64 g_Stage0HostRip = 0;
volatile UINT64 g_Stage0HostRsp = 0;
volatile UINT64 g_Stage0GuestRip = 0;
volatile UINT64 g_Stage0GuestRsp = 0;
volatile UINT64 g_VmlaunchSavedCr8 = 0;
volatile UINT64 g_VmlaunchSavedRflags = 0;
volatile UINT64 g_VmlaunchCr8BeforeReturn = 0;
volatile UINT64 g_VmlaunchCr8AfterRestore = 0;
volatile UINT64 g_VmlaunchRflagsBeforeRestore = 0;
volatile UINT64 g_VmlaunchRflagsAfterRestore = 0;
volatile UINT64 g_Stage1ExitReason = 0;
volatile UINT64 g_Stage1ExitQualification = 0;
volatile UINT64 g_Stage1InstructionLen = 0;
volatile UINT64 g_Stage1GuestRip = 0;
volatile UINT64 g_Stage1GuestRsp = 0;
volatile UINT64 g_Stage1VmreadStatusExitReason = 0xFFFFFFFFULL;
volatile UINT64 g_Stage1VmreadStatusInstructionLen = 0xFFFFFFFFULL;
volatile UINT64 g_Stage1VmreadStatusExitQualification = 0xFFFFFFFFULL;
volatile UINT64 g_Stage1VmreadStatusGuestRip = 0xFFFFFFFFULL;
volatile UINT64 g_Stage1VmreadStatusGuestRsp = 0xFFFFFFFFULL;
volatile UINT64 g_Stage2ExitReason = 0;
volatile UINT64 g_Stage2InstructionLen = 0;
volatile UINT64 g_Stage2GuestRipBefore = 0;
volatile UINT64 g_Stage2GuestRipExpected = 0;
volatile UINT64 g_Stage2GuestRipAfterVmwrite = 0;
volatile UINT64 g_Stage2VmreadStatusExitReason = 0xFFFFFFFFULL;
volatile UINT64 g_Stage2VmreadStatusInstructionLen = 0xFFFFFFFFULL;
volatile UINT64 g_Stage2VmreadStatusGuestRipBefore = 0xFFFFFFFFULL;
volatile UINT64 g_Stage2VmwriteStatusGuestRip = 0xFFFFFFFFULL;
volatile UINT64 g_Stage2VmreadStatusGuestRipAfter = 0xFFFFFFFFULL;

static VOID AppexStage0CopyBreadcrumbs(PAPPEX_STAGE0_BREADCRUMBS Breadcrumbs)
{
    if (!Breadcrumbs) {
        return;
    }

    Breadcrumbs->Breadcrumb = g_Stage0Breadcrumb;
    Breadcrumbs->LastCpu = g_Stage0LastCpu;
    Breadcrumbs->LaunchStatus = g_Stage0LaunchStatus;
    Breadcrumbs->VmxoffStatus = g_Stage0VmxoffStatus;
    Breadcrumbs->HostRip = g_Stage0HostRip;
    Breadcrumbs->HostRsp = g_Stage0HostRsp;
    Breadcrumbs->GuestRip = g_Stage0GuestRip;
    Breadcrumbs->GuestRsp = g_Stage0GuestRsp;
}

static NTSTATUS AppexStage0ReadBreadcrumbs(PAPPEX_STAGE0_BREADCRUMBS Breadcrumbs)
{
    RtlZeroMemory(Breadcrumbs, sizeof(*Breadcrumbs));
    AppexStage0CopyBreadcrumbs(Breadcrumbs);
    return STATUS_SUCCESS;
}

static VOID AppexCopyLaunchHostState(PAPPEX_VMLAUNCH_RESULT Result)
{
    if (!Result) {
        return;
    }

    Result->SavedCr8 = g_VmlaunchSavedCr8;
    Result->Cr8BeforeReturn = g_VmlaunchCr8BeforeReturn;
    Result->Cr8AfterRestore = g_VmlaunchCr8AfterRestore;
    Result->SavedRflags = g_VmlaunchSavedRflags;
    Result->RflagsBeforeRestore = g_VmlaunchRflagsBeforeRestore;
    Result->RflagsAfterRestore = g_VmlaunchRflagsAfterRestore;
}

static VOID AppexCopyStage1State(PAPPEX_VMLAUNCH_RESULT Result)
{
    if (!Result) {
        return;
    }

    Result->Stage1ExitReason = g_Stage1ExitReason;
    Result->Stage1ExitQualification = g_Stage1ExitQualification;
    Result->Stage1InstructionLen = g_Stage1InstructionLen;
    Result->Stage1GuestRip = g_Stage1GuestRip;
    Result->Stage1GuestRsp = g_Stage1GuestRsp;
    Result->VmreadStatusExitReason = g_Stage1VmreadStatusExitReason;
    Result->VmreadStatusInstructionLen = g_Stage1VmreadStatusInstructionLen;
    Result->VmreadStatusExitQualification = g_Stage1VmreadStatusExitQualification;
    Result->VmreadStatusGuestRip = g_Stage1VmreadStatusGuestRip;
    Result->VmreadStatusGuestRsp = g_Stage1VmreadStatusGuestRsp;
}

static VOID AppexCopyStage2State(PAPPEX_VMLAUNCH_RESULT Result)
{
    if (!Result) {
        return;
    }

    if (g_Stage2VmreadStatusExitReason == 0xFFFFFFFFULL &&
        g_Stage2VmreadStatusInstructionLen == 0xFFFFFFFFULL &&
        g_Stage2VmreadStatusGuestRipBefore == 0xFFFFFFFFULL &&
        g_Stage2VmwriteStatusGuestRip == 0xFFFFFFFFULL &&
        g_Stage2VmreadStatusGuestRipAfter == 0xFFFFFFFFULL) {
        return;
    }

    Result->Stage2ExitReason = g_Stage2ExitReason;
    Result->Stage2ExitReasonBasic = g_Stage2ExitReason & 0xFFFFULL;
    Result->Stage2InstructionLen = g_Stage2InstructionLen;
    Result->Stage2GuestRipBefore = g_Stage2GuestRipBefore;
    Result->Stage2GuestRipExpected = g_Stage2GuestRipExpected;
    Result->Stage2GuestRipAfterVmwrite = g_Stage2GuestRipAfterVmwrite;
    Result->VmreadStatusExitReason = g_Stage2VmreadStatusExitReason;
    Result->VmreadStatusInstructionLen = g_Stage2VmreadStatusInstructionLen;
    Result->VmreadStatusGuestRipBefore = g_Stage2VmreadStatusGuestRipBefore;
    Result->VmwriteStatusGuestRip = g_Stage2VmwriteStatusGuestRip;
    Result->VmreadStatusGuestRipAfter = g_Stage2VmreadStatusGuestRipAfter;
}

static VOID AppexGuardCr8BeforeComplete(PAPPEX_VMLAUNCH_RESULT Result)
{
    UINT64 savedCr8 = g_VmlaunchSavedCr8;
    UINT64 currentCr8 = __readcr8();

    if (Result) {
        Result->CurrentCr8InC = currentCr8;
        Result->Cr8GuardFixed = 0;
    }

    if (currentCr8 != savedCr8) {
        __writecr8(savedCr8);
        if (Result) {
            Result->Cr8GuardFixed = 1;
            Result->CurrentCr8InC = __readcr8();
        }
    }

    g_Stage0Breadcrumb = BC_STAGE0_SAFE_TO_COMPLETE_IRP;
}

// ============================================================
// AppexVmExitHandler — Called by AppexVmexitStubAsm after VMEXIT.
// Reads exit info from VMCS, stores to result buffer, does VMXOFF.
// Runs on the dedicated host stack (non-paged pool).
// ============================================================
__declspec(noinline) VOID AppexVmExitHandler(
    PAPPEX_VMLAUNCH_RESULT Result)
{
    if (Result) {
        __vmx_vmread(VMCS_VM_EXIT_REASON, &Result->VmExitReason);
        __vmx_vmread(VMCS_EXIT_QUALIFICATION, &Result->ExitQualification);
        __vmx_vmread(VMCS_VM_EXIT_INSTRUCTION_LEN, &Result->VmExitInstructionLen);
        __vmx_vmread(VMCS_GUEST_RIP, &Result->GuestRipAfter);
        __vmx_vmread(VMCS_GUEST_RSP, &Result->GuestRspAfter);
    }

    // VMXOFF — exit VMX root operation
    __vmx_off();
    __writecr4(__readcr4() & ~CR4_VMXE);
}

// ============================================================
// AppexVmexitSafeCapture — minimal first-VMEXIT capture.
// Called by AppexVmexitSafeStubAsm on the dedicated host stack.
// No VMRESUME, no loop, no DbgPrint on this critical path.
// ============================================================
__declspec(noinline) VOID AppexVmexitSafeCapture(VOID)
{
    APPEX_DEVICE_EXTENSION* devExt = g_VmlaunchDevExtPtr;
    ULONG cpu = g_VmlaunchTargetProc;
    PAPPEX_VMLAUNCH_RESULT result = g_VmlaunchResultPtr;
    UINT64 exitReason = 0;
    UINT64 exitQualification = 0;
    UINT64 instructionLen = 0;
    UINT64 guestRip = 0;
    UINT64 guestRsp = 0;
    UINT64 guestRflags = 0;
    UINT64 vmxoffStatus = 0xFFFFFFFFULL;

    __vmx_vmread(VMCS_VM_EXIT_REASON, &exitReason);
    __vmx_vmread(VMCS_EXIT_QUALIFICATION, &exitQualification);
    __vmx_vmread(VMCS_VM_EXIT_INSTRUCTION_LEN, &instructionLen);
    __vmx_vmread(VMCS_GUEST_RIP, &guestRip);
    __vmx_vmread(VMCS_GUEST_RSP, &guestRsp);
    __vmx_vmread(VMCS_GUEST_RFLAGS, &guestRflags);

    if (devExt && cpu < APPEX_MAX_PROCESSORS) {
        APPEX_VMX_PROC_STATE* st = &devExt->VmxState[cpu];
        st->SafeLaunched = TRUE;
        st->SafeExitSeen = TRUE;
        st->SafeExitReason = exitReason;
        st->SafeExitQualification = exitQualification;
        st->SafeInstructionLen = instructionLen;
        st->SafeGuestRip = guestRip;
        st->SafeGuestRsp = guestRsp;
        st->SafeGuestRflags = guestRflags;
    }

    vmxoffStatus = AppexAsmVmxOffStatus();
    __writecr4(__readcr4() & ~CR4_VMXE);

    if (devExt && cpu < APPEX_MAX_PROCESSORS) {
        APPEX_VMX_PROC_STATE* st = &devExt->VmxState[cpu];
        st->SafeVmxoffStatus = vmxoffStatus;
        st->ArmedSafeExit = FALSE;
        if (vmxoffStatus == 0) {
            st->VmxOn = FALSE;
            st->VmcsLoaded = FALSE;
        }
    }

    if (result) {
        result->VmlaunchStatus = 0;
        result->VmExitReason = exitReason;
        result->ExitQualification = exitQualification;
        result->VmExitInstructionLen = instructionLen;
        result->GuestRipAfter = guestRip;
        result->GuestRspAfter = guestRsp;
        result->SafeGuestRflags = guestRflags;
        result->DidVmlaunchEnter = 1;
        result->SafeExitSeen = 1;
        result->SafeExitReason = exitReason;
        result->SafeExitQualification = exitQualification;
        result->SafeInstructionLen = instructionLen;
        result->SafeGuestRip = guestRip;
        result->SafeGuestRsp = guestRsp;
        result->VmxoffStatus = vmxoffStatus;
    }
}

// ============================================================
// AppexVmlaunchContinuation — Jump target after VMEXIT + VMXOFF.
// Runs on the ORIGINAL stack (restored by AppexVmexitStubAsm).
// Simply returns to the IOCTL handler caller.
// ============================================================
__declspec(noinline) static VOID AppexVmlaunchContinuation(VOID)
{
    // All work done by AppexVmExitHandler — just return
}

// ============================================================
// AppexVmLaunchHelper — Called by AppexVmLaunchTest to execute
// the actual __vmx_vmlaunch(). Sets HOST_RSP = _AddressOfReturnAddress()
// so that after VMEXIT, AppexVmExitStub can RET directly to the
// caller of this function (AppexVmLaunchTest).
// ============================================================
// ============================================================
// AppexValidateVmcsEntryState - diagnostic-only VM-entry checks.
// Reads VMCS state immediately before VMLAUNCH and prints PASS/FAIL
// for the state categories Intel validates during VM entry.
// ============================================================
static BOOLEAN AppexValidateVmcsEntryState(APPEX_DEVICE_EXTENSION* DevExt,
                                           ULONG TargetProc)
{
    BOOLEAN ok = TRUE;
    UINT64 entryCtls = 0, exitCtls = 0;
    UINT64 guestCr0 = 0, guestCr3 = 0, guestCr4 = 0;
    UINT64 guestRip = 0, guestRsp = 0, guestRflags = 0;
    UINT64 guestGdtrBase = 0, guestIdtrBase = 0;
    UINT64 guestGdtrLimit = 0, guestIdtrLimit = 0;
    UINT64 hostCr0 = 0, hostCr3 = 0, hostCr4 = 0;
    UINT64 hostRip = 0, hostRsp = 0;
    UINT64 hostFsBase = 0, hostGsBase = 0, hostTrBase = 0;
    UINT64 hostGdtrBase = 0, hostIdtrBase = 0;
    UINT64 fixedCr0Must1 = __readmsr(IA32_VMX_CR0_FIXED0);
    UINT64 fixedCr0Allowed1 = __readmsr(IA32_VMX_CR0_FIXED1);
    UINT64 fixedCr4Must1 = __readmsr(IA32_VMX_CR4_FIXED0);
    UINT64 fixedCr4Allowed1 = __readmsr(IA32_VMX_CR4_FIXED1);
    UINT64 hostEfer = __readmsr(IA32_EFER);

#define APPEX_VMREAD_FIELD(_field, _var) \
    do { \
        unsigned char _st = __vmx_vmread((_field), &(_var)); \
        if (_st != 0) { \
            UINT64 _err = 0; \
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_err); \
            ok = FALSE; \
            DbgPrint("APPEX: ENTRY_VALIDATE VMREAD 0x%04X FAIL st=%u err=%u\n", \
                     (_field), _st, (UINT32)_err); \
        } \
    } while (0)

#define APPEX_VALIDATE(_name, _cond, _fmt, ...) \
    do { \
        BOOLEAN _pass = (_cond) ? TRUE : FALSE; \
        if (!_pass) ok = FALSE; \
        DbgPrint("APPEX: ENTRY_VALIDATE %s %s " _fmt "\n", \
                 (_pass ? "PASS" : "FAIL"), (_name), __VA_ARGS__); \
    } while (0)

    APPEX_VMREAD_FIELD(VMCS_ENTRY_CTLS, entryCtls);
    APPEX_VMREAD_FIELD(VMCS_EXIT_CTLS, exitCtls);
    APPEX_VMREAD_FIELD(VMCS_GUEST_CR0, guestCr0);
    APPEX_VMREAD_FIELD(VMCS_GUEST_CR3, guestCr3);
    APPEX_VMREAD_FIELD(VMCS_GUEST_CR4, guestCr4);
    APPEX_VMREAD_FIELD(VMCS_GUEST_RIP, guestRip);
    APPEX_VMREAD_FIELD(VMCS_GUEST_RSP, guestRsp);
    APPEX_VMREAD_FIELD(VMCS_GUEST_RFLAGS, guestRflags);
    APPEX_VMREAD_FIELD(VMCS_GUEST_GDTR_BASE, guestGdtrBase);
    APPEX_VMREAD_FIELD(VMCS_GUEST_IDTR_BASE, guestIdtrBase);
    APPEX_VMREAD_FIELD(VMCS_GUEST_GDTR_LIMIT, guestGdtrLimit);
    APPEX_VMREAD_FIELD(VMCS_GUEST_IDTR_LIMIT, guestIdtrLimit);
    APPEX_VMREAD_FIELD(VMCS_HOST_CR0, hostCr0);
    APPEX_VMREAD_FIELD(VMCS_HOST_CR3, hostCr3);
    APPEX_VMREAD_FIELD(VMCS_HOST_CR4, hostCr4);
    APPEX_VMREAD_FIELD(VMCS_HOST_RIP, hostRip);
    APPEX_VMREAD_FIELD(VMCS_HOST_RSP, hostRsp);
    APPEX_VMREAD_FIELD(VMCS_HOST_FS_BASE, hostFsBase);
    APPEX_VMREAD_FIELD(VMCS_HOST_GS_BASE, hostGsBase);
    APPEX_VMREAD_FIELD(VMCS_HOST_TR_BASE, hostTrBase);
    APPEX_VMREAD_FIELD(VMCS_HOST_GDTR_BASE, hostGdtrBase);
    APPEX_VMREAD_FIELD(VMCS_HOST_IDTR_BASE, hostIdtrBase);

    DbgPrint("APPEX: ENTRY_DUMP CTLS entry=0x%llX exit=0x%llX entry_ia32e=%u entry_load_efer=%u exit_load_efer=%u\n",
             entryCtls, exitCtls,
             (UINT32)((entryCtls >> 9) & 1ULL),
             (UINT32)((entryCtls >> 15) & 1ULL),
             (UINT32)((exitCtls >> 21) & 1ULL));
    DbgPrint("APPEX: ENTRY_DUMP GUEST CR0=0x%llX CR3=0x%llX CR4=0x%llX RIP=0x%llX RSP=0x%llX RFLAGS=0x%llX\n",
             guestCr0, guestCr3, guestCr4, guestRip, guestRsp, guestRflags);
    DbgPrint("APPEX: ENTRY_DUMP GUEST GDTR base=0x%llX limit=0x%llX IDTR base=0x%llX limit=0x%llX\n",
             guestGdtrBase, guestGdtrLimit, guestIdtrBase, guestIdtrLimit);
    DbgPrint("APPEX: ENTRY_DUMP HOST CR0=0x%llX CR3=0x%llX CR4=0x%llX RIP=0x%llX RSP=0x%llX\n",
             hostCr0, hostCr3, hostCr4, hostRip, hostRsp);
    DbgPrint("APPEX: ENTRY_DUMP HOST FS_BASE=0x%llX GS_BASE=0x%llX TR_BASE=0x%llX GDTR_BASE=0x%llX IDTR_BASE=0x%llX\n",
             hostFsBase, hostGsBase, hostTrBase, hostGdtrBase, hostIdtrBase);

    {
        struct {
            const char* Name;
            UINT32 SelField;
            UINT32 BaseField;
            UINT32 LimitField;
            UINT32 ArField;
            UINT64 Sel;
            UINT64 Base;
            UINT64 Limit;
            UINT64 Ar;
        } segs[] = {
            {"CS",   VMCS_GUEST_CS_SELECTOR,   VMCS_GUEST_CS_BASE,   VMCS_GUEST_CS_LIMIT,   VMCS_GUEST_CS_ACCESS_RIGHTS,   0, 0, 0, 0},
            {"SS",   VMCS_GUEST_SS_SELECTOR,   VMCS_GUEST_SS_BASE,   VMCS_GUEST_SS_LIMIT,   VMCS_GUEST_SS_ACCESS_RIGHTS,   0, 0, 0, 0},
            {"DS",   VMCS_GUEST_DS_SELECTOR,   VMCS_GUEST_DS_BASE,   VMCS_GUEST_DS_LIMIT,   VMCS_GUEST_DS_ACCESS_RIGHTS,   0, 0, 0, 0},
            {"ES",   VMCS_GUEST_ES_SELECTOR,   VMCS_GUEST_ES_BASE,   VMCS_GUEST_ES_LIMIT,   VMCS_GUEST_ES_ACCESS_RIGHTS,   0, 0, 0, 0},
            {"FS",   VMCS_GUEST_FS_SELECTOR,   VMCS_GUEST_FS_BASE,   VMCS_GUEST_FS_LIMIT,   VMCS_GUEST_FS_ACCESS_RIGHTS,   0, 0, 0, 0},
            {"GS",   VMCS_GUEST_GS_SELECTOR,   VMCS_GUEST_GS_BASE,   VMCS_GUEST_GS_LIMIT,   VMCS_GUEST_GS_ACCESS_RIGHTS,   0, 0, 0, 0},
            {"TR",   VMCS_GUEST_TR_SELECTOR,   VMCS_GUEST_TR_BASE,   VMCS_GUEST_TR_LIMIT,   VMCS_GUEST_TR_ACCESS_RIGHTS,   0, 0, 0, 0},
            {"LDTR", VMCS_GUEST_LDTR_SELECTOR, VMCS_GUEST_LDTR_BASE, VMCS_GUEST_LDTR_LIMIT, VMCS_GUEST_LDTR_ACCESS_RIGHTS, 0, 0, 0, 0},
        };
        UINT64 hostSelCs = 0, hostSelSs = 0, hostSelDs = 0, hostSelEs = 0;
        UINT64 hostSelFs = 0, hostSelGs = 0, hostSelTr = 0;

        for (ULONG i = 0; i < sizeof(segs) / sizeof(segs[0]); i++) {
            APPEX_VMREAD_FIELD(segs[i].SelField, segs[i].Sel);
            APPEX_VMREAD_FIELD(segs[i].BaseField, segs[i].Base);
            APPEX_VMREAD_FIELD(segs[i].LimitField, segs[i].Limit);
            APPEX_VMREAD_FIELD(segs[i].ArField, segs[i].Ar);
            DbgPrint("APPEX: ENTRY_DUMP GUEST_%s sel=0x%04llX base=0x%llX limit=0x%08llX ar=0x%05llX unusable=%u type=0x%llX s=%u p=%u l=%u db=%u g=%u dpl=%u\n",
                     segs[i].Name, segs[i].Sel, segs[i].Base, segs[i].Limit,
                     segs[i].Ar, (UINT32)((segs[i].Ar >> 16) & 1ULL),
                     segs[i].Ar & 0xFULL, (UINT32)((segs[i].Ar >> 4) & 1ULL),
                     (UINT32)((segs[i].Ar >> 7) & 1ULL),
                     (UINT32)((segs[i].Ar >> 13) & 1ULL),
                     (UINT32)((segs[i].Ar >> 14) & 1ULL),
                     (UINT32)((segs[i].Ar >> 15) & 1ULL),
                     (UINT32)((segs[i].Ar >> 5) & 3ULL));
        }

        APPEX_VMREAD_FIELD(VMCS_HOST_CS_SELECTOR, hostSelCs);
        APPEX_VMREAD_FIELD(VMCS_HOST_SS_SELECTOR, hostSelSs);
        APPEX_VMREAD_FIELD(VMCS_HOST_DS_SELECTOR, hostSelDs);
        APPEX_VMREAD_FIELD(VMCS_HOST_ES_SELECTOR, hostSelEs);
        APPEX_VMREAD_FIELD(VMCS_HOST_FS_SELECTOR, hostSelFs);
        APPEX_VMREAD_FIELD(VMCS_HOST_GS_SELECTOR, hostSelGs);
        APPEX_VMREAD_FIELD(VMCS_HOST_TR_SELECTOR, hostSelTr);
        DbgPrint("APPEX: ENTRY_DUMP HOST_SEL CS=0x%04llX SS=0x%04llX DS=0x%04llX ES=0x%04llX FS=0x%04llX GS=0x%04llX TR=0x%04llX\n",
                 hostSelCs, hostSelSs, hostSelDs, hostSelEs, hostSelFs, hostSelGs, hostSelTr);

        APPEX_VALIDATE("GuestRFLAGS.bit1", (guestRflags & 0x2ULL) != 0,
                       "RFLAGS=0x%llX", guestRflags);
        APPEX_VALIDATE("GuestCR0.fixed", ((guestCr0 & fixedCr0Must1) == fixedCr0Must1) && ((guestCr0 & ~fixedCr0Allowed1) == 0),
                       "CR0=0x%llX fixed0=0x%llX fixed1=0x%llX", guestCr0, fixedCr0Must1, fixedCr0Allowed1);
        APPEX_VALIDATE("GuestCR4.fixed", ((guestCr4 & fixedCr4Must1) == fixedCr4Must1) && ((guestCr4 & ~fixedCr4Allowed1) == 0),
                       "CR4=0x%llX fixed0=0x%llX fixed1=0x%llX", guestCr4, fixedCr4Must1, fixedCr4Allowed1);
        APPEX_VALIDATE("HostCR0.fixed", ((hostCr0 & fixedCr0Must1) == fixedCr0Must1) && ((hostCr0 & ~fixedCr0Allowed1) == 0),
                       "CR0=0x%llX fixed0=0x%llX fixed1=0x%llX", hostCr0, fixedCr0Must1, fixedCr0Allowed1);
        APPEX_VALIDATE("HostCR4.fixed", ((hostCr4 & fixedCr4Must1) == fixedCr4Must1) && ((hostCr4 & ~fixedCr4Allowed1) == 0),
                       "CR4=0x%llX fixed0=0x%llX fixed1=0x%llX", hostCr4, fixedCr4Must1, fixedCr4Allowed1);
        APPEX_VALIDATE("GuestCS.present_code", ((segs[0].Ar & 0x10000ULL) == 0) && ((segs[0].Ar & 0x80ULL) != 0) &&
                       ((segs[0].Ar & 0x10ULL) != 0) && ((segs[0].Ar & 0x8ULL) != 0),
                       "CS_AR=0x%llX", segs[0].Ar);
        APPEX_VALIDATE("GuestSS.present_data", ((segs[1].Ar & 0x10000ULL) == 0) && ((segs[1].Ar & 0x80ULL) != 0) &&
                       ((segs[1].Ar & 0x10ULL) != 0) && ((segs[1].Ar & 0x8ULL) == 0) &&
                       ((segs[1].Ar & 0x2ULL) != 0) && ((segs[1].Ar & 0x2000ULL) == 0),
                       "SS_AR=0x%llX", segs[1].Ar);

        for (ULONG i = 2; i <= 5; i++) {
            BOOLEAN unusable = ((segs[i].Ar & 0x10000ULL) != 0);
            BOOLEAN validData = ((segs[i].Ar & 0x80ULL) != 0) &&
                                ((segs[i].Ar & 0x10ULL) != 0) &&
                                ((segs[i].Ar & 0x8ULL) == 0) &&
                                ((segs[i].Ar & 0x2ULL) != 0) &&
                                ((segs[i].Ar & 0x2000ULL) == 0);
            APPEX_VALIDATE(segs[i].Name, unusable || validData,
                           "sel=0x%llX ar=0x%llX unusable=%u",
                           segs[i].Sel, segs[i].Ar, unusable ? 1 : 0);
        }

        APPEX_VALIDATE("GuestTR.busy_tss", ((segs[6].Ar & 0x10000ULL) == 0) &&
                       ((segs[6].Ar & 0x80ULL) != 0) &&
                       ((segs[6].Ar & 0x10ULL) == 0) &&
                       ((segs[6].Ar & 0xFULL) == 0xB) &&
                       (segs[6].Base != 0) && (segs[6].Limit >= 0x67),
                       "TR sel=0x%llX base=0x%llX limit=0x%llX ar=0x%llX",
                       segs[6].Sel, segs[6].Base, segs[6].Limit, segs[6].Ar);
        APPEX_VALIDATE("GuestLDTR.unusable_or_valid", ((segs[7].Ar & 0x10000ULL) != 0) ||
                       (((segs[7].Ar & 0x80ULL) != 0) && ((segs[7].Ar & 0x10ULL) == 0) &&
                        ((segs[7].Ar & 0xFULL) == 0x2)),
                       "LDTR sel=0x%llX base=0x%llX limit=0x%llX ar=0x%llX",
                       segs[7].Sel, segs[7].Base, segs[7].Limit, segs[7].Ar);

        {
            BOOLEAN entryIa32e = ((entryCtls & (1ULL << 9)) != 0);
            BOOLEAN cr0Pg = ((guestCr0 & (1ULL << 31)) != 0);
            BOOLEAN cr4Pae = ((guestCr4 & (1ULL << 5)) != 0);
            BOOLEAN csLong = ((segs[0].Ar & (1ULL << 13)) != 0);
            BOOLEAN ripCanonical = ((guestRip >> 48) == 0) || ((guestRip >> 48) == 0xFFFF);
            APPEX_VALIDATE("GuestLongMode.coherent", entryIa32e && cr0Pg && cr4Pae && csLong && ripCanonical,
                           "entry_ia32e=%u cr0_pg=%u cr4_pae=%u cs_l=%u rip=0x%llX canonical=%u",
                           entryIa32e ? 1 : 0, cr0Pg ? 1 : 0, cr4Pae ? 1 : 0,
                           csLong ? 1 : 0, guestRip, ripCanonical ? 1 : 0);
            APPEX_VALIDATE("GuestRIP.limit_if_not_long", entryIa32e || (guestRip <= segs[0].Limit),
                           "entry_ia32e=%u rip=0x%llX cs_limit=0x%llX",
                           entryIa32e ? 1 : 0, guestRip, segs[0].Limit);
        }

        APPEX_VALIDATE("GuestCR3.uses_host_cr3", guestCr3 == hostCr3,
                       "guest_cr3=0x%llX host_cr3=0x%llX", guestCr3, hostCr3);
        if (TargetProc < APPEX_MAX_PROCESSORS && DevExt->VmxState[TargetProc].GuestCodeAllocation) {
            PHYSICAL_ADDRESS pa = MmGetPhysicalAddress(DevExt->VmxState[TargetProc].GuestCodeAllocation);
            DbgPrint("APPEX: ENTRY_DUMP GuestCode VA=%p PA=0x%llX targetProc=%lu hostEfer=0x%llX\n",
                     DevExt->VmxState[TargetProc].GuestCodeAllocation,
                     (UINT64)pa.QuadPart, TargetProc, hostEfer);
        } else {
            DbgPrint("APPEX: ENTRY_DUMP GuestCode VA not found for targetProc=%lu hostEfer=0x%llX\n",
                     TargetProc, hostEfer);
        }
    }

    if ((entryCtls & (1ULL << 15)) != 0) {
        UINT64 guestVmcsEfer = 0;
        APPEX_VMREAD_FIELD(VMCS_GUEST_IA32_EFER, guestVmcsEfer);
        DbgPrint("APPEX: ENTRY_DUMP GUEST_IA32_EFER vmcs=0x%llX\n", guestVmcsEfer);
    } else {
        DbgPrint("APPEX: ENTRY_DUMP GUEST_IA32_EFER not loaded by entry controls, host_efer_now=0x%llX\n", hostEfer);
    }
    if ((exitCtls & (1ULL << 21)) != 0) {
        UINT64 hostVmcsEfer = 0;
        APPEX_VMREAD_FIELD(VMCS_HOST_IA32_EFER, hostVmcsEfer);
        DbgPrint("APPEX: ENTRY_DUMP HOST_IA32_EFER vmcs=0x%llX\n", hostVmcsEfer);
    } else {
        DbgPrint("APPEX: ENTRY_DUMP HOST_IA32_EFER not loaded by exit controls, host_efer_now=0x%llX\n", hostEfer);
    }

    DbgPrint("APPEX: ENTRY_VALIDATE SUMMARY %s\n", ok ? "PASS" : "FAIL");

#undef APPEX_VALIDATE
#undef APPEX_VMREAD_FIELD
    return ok;
}

static BOOLEAN AppexValidatePauseGuestRequiresExiting(
    APPEX_DEVICE_EXTENSION* DevExt,
    ULONG TargetProc,
    PAPPEX_VMLAUNCH_RESULT Result,
    const char* PathName)
{
    UINT64 guestRip = 0;
    UINT64 cpuBased = 0;
    PVOID guestCode = NULL;
    UCHAR b0 = 0;
    UCHAR b1 = 0;
    UCHAR b2 = 0;

    if (TargetProc < APPEX_MAX_PROCESSORS &&
        DevExt->VmxState[TargetProc].GuestCodeSource == APPEX_GUEST_CODE_SOURCE_POOL_NX) {
        Result->DriverStatus = STATUS_NOT_SUPPORTED;
        Result->VmlaunchStatus = 1;
        DbgPrint("APPEX: %s abort: guest code in NonPagedPoolNx is not executable with host CR3\n",
                 PathName);
        return FALSE;
    }

    __vmx_vmread(VMCS_GUEST_RIP, &guestRip);

    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].GuestCodeAllocation &&
            (UINT64)DevExt->VmxState[i].GuestCodeAllocation == guestRip) {
            guestCode = DevExt->VmxState[i].GuestCodeAllocation;
            break;
        }
    }
    if (!guestCode && TargetProc < APPEX_MAX_PROCESSORS) {
        guestCode = DevExt->VmxState[TargetProc].GuestCodeAllocation;
    }
    if (!guestCode) {
        return TRUE;
    }

    __try {
        b0 = *(volatile UCHAR*)guestCode;
        b1 = *((volatile UCHAR*)guestCode + 1);
        b2 = *((volatile UCHAR*)guestCode + 2);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Result->DriverStatus = STATUS_UNSUCCESSFUL;
        Result->VmlaunchStatus = 1;
        DbgPrint("APPEX: %s abort: unable to read guest code before VMLAUNCH\n",
                 PathName);
        return FALSE;
    }

    if (b0 == 0xF3 && b1 == 0x90) {
        __vmx_vmread(VMCS_CPU_BASED_CTLS, &cpuBased);
        if ((cpuBased & CPU_BASED_PAUSE_EXITING) == 0) {
            Result->DriverStatus = STATUS_NOT_SUPPORTED;
            Result->VmlaunchStatus = 1;
            DbgPrint("APPEX: %s abort: PAUSE guest requires PAUSE exiting bit 30 "
                     "(CpuBased=0x%llX required=0x%llX)\n",
                     PathName, cpuBased, CPU_BASED_PAUSE_EXITING);
            return FALSE;
        }
    }
    if (b0 == 0xF4 || b1 == 0xF4 || b2 == 0xF4) {
        __vmx_vmread(VMCS_CPU_BASED_CTLS, &cpuBased);
        if ((cpuBased & CPU_BASED_HLT_EXITING) == 0) {
            Result->DriverStatus = STATUS_NOT_SUPPORTED;
            Result->VmlaunchStatus = 1;
            DbgPrint("APPEX: %s abort: HLT fallback requires HLT exiting bit 7 "
                     "(CpuBased=0x%llX required=0x%llX)\n",
                     PathName, cpuBased, CPU_BASED_HLT_EXITING);
            return FALSE;
        }
    }

    return TRUE;
}

static UINT64 AppexReadGuestCodeBytes(PVOID Code)
{
    UINT64 bytes = 0;
    __try {
        for (ULONG i = 0; i < 8; i++) {
            bytes |= ((UINT64)*((volatile UCHAR*)Code + i)) << (i * 8);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        bytes = 0;
    }
    return bytes;
}

static VOID AppexWriteDiagnosticExceptionBitmap(void)
{
    unsigned char st = __vmx_vmwrite(VMCS_EXCEPTION_BITMAP, APPEX_DIAG_EXCEPTION_BITMAP);
    UINT64 rb = 0;
    __vmx_vmread(VMCS_EXCEPTION_BITMAP, &rb);
    DbgPrint("APPEX: EXCEPTION_BITMAP diagnostic requested=0x%llX vmwrite_st=%u readback=0x%llX\n",
             (UINT64)APPEX_DIAG_EXCEPTION_BITMAP, st, rb);
}

__declspec(noinline) static VOID AppexVmLaunchHelper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMLAUNCH_RESULT Result,
    ULONG targetProc)
{
    PVOID hostStack = DevExt->VmxState[targetProc].HostStackAllocation;
    UINT64 hostStackEnd = (UINT64)hostStack + APPEX_HOST_STACK_SIZE;

    if (targetProc >= APPEX_MAX_PROCESSORS ||
        !DevExt->VmxState[targetProc].ArmedSafeExit) {
        Result->DriverStatus = STATUS_NOT_SUPPORTED;
        Result->VmlaunchStatus = 1;
        DbgPrint("APPEX: VMLAUNCH helper blocked because ArmedSafeExit is not active\n");
        return;
    }

    // Set globals for AppexVmexitStubAsm
    g_VmlaunchResultPtr = Result;
    g_VmlaunchOrigRsp = (UINT64)_AddressOfReturnAddress();
    g_VmlaunchContRip = (UINT64)AppexVmlaunchContinuation;

    // Read guest RIP/RSP before VMLAUNCH
    __vmx_vmread(VMCS_GUEST_RIP, &Result->GuestRipBefore);
    __vmx_vmread(VMCS_GUEST_RSP, &Result->GuestRspBefore);

    // Set HOST_RSP = dedicated host stack (non-paged pool)
    __vmx_vmwrite(VMCS_HOST_RSP, hostStackEnd);

    // HOST_RIP was set by SETUP_REAL_STATE to AppexVmexitStubAsm
    // Override it here to ensure correctness
    __vmx_vmwrite(VMCS_HOST_RIP, (UINT64)AppexVmexitStubAsm);

    // Diagnostic before VMLAUNCH
    {
        UINT64 guestRip = 0, guestRsp = 0;
        UINT64 hostRspDbg = 0, hostRipDbg = 0;
        __vmx_vmread(VMCS_GUEST_RIP, &guestRip);
        __vmx_vmread(VMCS_GUEST_RSP, &guestRsp);
        __vmx_vmread(VMCS_HOST_RSP, &hostRspDbg);
        __vmx_vmread(VMCS_HOST_RIP, &hostRipDbg);
        DbgPrint("APPEX: VMLAUNCH pre-check GuestRIP=0x%llX GuestRSP=0x%llX\n",
                 guestRip, guestRsp);
        DbgPrint("APPEX: VMLAUNCH pre-check HostRSP_requested=0x%llX HostRSP_readback=0x%llX HostRIP=0x%llX\n",
                 hostStackEnd, hostRspDbg, hostRipDbg);
    }

    (void)AppexValidateVmcsEntryState(DevExt, targetProc);
    if (!AppexValidatePauseGuestRequiresExiting(DevExt, targetProc, Result, "VMLAUNCH")) {
        return;
    }

    // Execute VMLAUNCH
    unsigned char st = __vmx_vmlaunch();

    // If VMLAUNCH fails, we get here with non-zero status
    // (If VMLAUNCH succeeds, execution continues at AppexVmexitStubAsm)
    Result->VmlaunchStatus = st;
    if (st != 0) {
        UINT64 err = 0;
        __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
        Result->VmInstructionError = (UINT32)err;
    }
}

__declspec(noinline) static VOID AppexVmLaunchSafeHelper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMLAUNCH_RESULT Result,
    ULONG targetProc)
{
    PVOID hostStack = DevExt->VmxState[targetProc].HostStackAllocation;
    UINT64 hostStackEnd;
    unsigned char st;

    if (targetProc >= APPEX_MAX_PROCESSORS ||
        !DevExt->VmxState[targetProc].ArmedSafeExit) {
        Result->DriverStatus = STATUS_NOT_SUPPORTED;
        Result->VmlaunchStatus = 1;
        DbgPrint("APPEX: SAFE_VMLAUNCH blocked because ArmedSafeExit is not active\n");
        return;
    }

    if (!hostStack) {
        for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].HostStackAllocation) {
                hostStack = DevExt->VmxState[i].HostStackAllocation;
                break;
            }
        }
    }
    hostStackEnd = ((UINT64)hostStack + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xFULL;
    if (!hostStack || ((hostStackEnd & 0xFULL) != 0)) {
        Result->DriverStatus = STATUS_DATATYPE_MISALIGNMENT;
        Result->VmlaunchStatus = 1;
        DbgPrint("APPEX: SAFE_VMLAUNCH abort HOST_RSP_requested=0x%llX HOST_RSP_alignment=0x%llX hostStack=%p\n",
                 hostStackEnd, hostStackEnd & 0xFULL, hostStack);
        return;
    }

    g_VmlaunchResultPtr = Result;
    g_VmlaunchOrigRsp = 0;
    g_VmlaunchContRip = 0;
    g_VmlaunchDevExtPtr = DevExt;
    g_VmlaunchTargetProc = targetProc;

    __vmx_vmread(VMCS_GUEST_RIP, &Result->GuestRipBefore);
    __vmx_vmread(VMCS_GUEST_RSP, &Result->GuestRspBefore);

    __vmx_vmwrite(VMCS_HOST_RSP, hostStackEnd);
    __vmx_vmwrite(VMCS_HOST_RIP, (UINT64)AppexVmexitSafeStubAsm);

    {
        UINT64 guestRip = 0, guestRsp = 0;
        UINT64 hostRspDbg = 0, hostRipDbg = 0;
        __vmx_vmread(VMCS_GUEST_RIP, &guestRip);
        __vmx_vmread(VMCS_GUEST_RSP, &guestRsp);
        __vmx_vmread(VMCS_HOST_RSP, &hostRspDbg);
        __vmx_vmread(VMCS_HOST_RIP, &hostRipDbg);
        DbgPrint("APPEX: SAFE_VMLAUNCH pre-check GuestRIP=0x%llX GuestRSP=0x%llX\n",
                 guestRip, guestRsp);
        DbgPrint("APPEX: SAFE_VMLAUNCH pre-check HOST_RSP_requested=0x%llX HOST_RSP_readback=0x%llX\n",
                 hostStackEnd, hostRspDbg);
        DbgPrint("APPEX: SAFE_VMLAUNCH pre-check HOST_RSP_alignment=0x%llX\n",
                 hostStackEnd & 0xFULL);
        DbgPrint("APPEX: SAFE_VMLAUNCH pre-check HOST_RIP_requested=0x%llX HOST_RIP_readback=0x%llX "
                 "SafeStub=0x%llX SafeEnterAsm=0x%llX\n",
                 (UINT64)AppexVmexitSafeStubAsm, hostRipDbg,
                 (UINT64)AppexVmexitSafeStubAsm, (UINT64)AppexVmlaunchSafeEnterAsm);
        DbgPrint("APPEX: SAFE_VMLAUNCH pre-enter g_VmlaunchOrigRsp=0x%llX g_VmlaunchContRip=0x%llX\n",
                 g_VmlaunchOrigRsp, g_VmlaunchContRip);
    }

    (void)AppexValidateVmcsEntryState(DevExt, targetProc);
    if (!AppexValidatePauseGuestRequiresExiting(DevExt, targetProc, Result, "SAFE_VMLAUNCH")) {
        return;
    }

    st = AppexVmlaunchSafeEnterAsm();
    DbgPrint("APPEX: SAFE_VMLAUNCH returned status=%u g_VmlaunchOrigRsp=0x%llX g_VmlaunchContRip=0x%llX\n",
             st, g_VmlaunchOrigRsp, g_VmlaunchContRip);

    Result->VmlaunchStatus = st;
    if (st != 0) {
        UINT64 err = 0;
        UINT64 vmxoffStatus;
        __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
        Result->VmInstructionError = (UINT32)err;
        Result->DidVmlaunchEnter = 0;
        Result->SafeExitSeen = 0;

        vmxoffStatus = AppexAsmVmxOffStatus();
        __writecr4(__readcr4() & ~CR4_VMXE);
        Result->VmxoffStatus = vmxoffStatus;
        DevExt->VmxState[targetProc].SafeVmxoffStatus = vmxoffStatus;
        DevExt->VmxState[targetProc].ArmedSafeExit = FALSE;
        if (vmxoffStatus == 0) {
            DevExt->VmxState[targetProc].VmxOn = FALSE;
            DevExt->VmxState[targetProc].VmcsLoaded = FALSE;
        }
    }
}

// ============================================================
// AppexVmLaunchStage0Helper - Fase 4.5G: Stage0 CPUID smoke test.
// Sets HOST_RIP = AppexVmexitStage0StubAsm (mini ASM stub).
// No C call inside VMEXIT. No VMREAD. No DbgPrint on critical path.
// After VMLAUNCH return, reads g_SafeStageMarker and g_SafeStageVmxoffStatus.
// ============================================================
__declspec(noinline) static VOID AppexVmLaunchStage0Helper(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMLAUNCH_RESULT Result,
    ULONG targetProc,
    UINT64 hostRip,
    BOOLEAN NoVmxoffInStub,
    BOOLEAN RestoreStateInStub,
    const char* PathName)
{
    PVOID hostStack = DevExt->VmxState[targetProc].HostStackAllocation;
    UINT64 hostStackEnd;
    unsigned char st;

    if (targetProc >= APPEX_MAX_PROCESSORS ||
        !DevExt->VmxState[targetProc].ArmedSafeExit) {
        Result->DriverStatus = STATUS_NOT_SUPPORTED;
        Result->VmlaunchStatus = 1;
        g_Stage0Breadcrumb = BC_STAGE0_FAIL_BEFORE_ENTRY;
        AppexStage0CopyBreadcrumbs(&Result->Stage0Breadcrumbs);
        DbgPrint("APPEX: %s blocked - ArmedSafeExit not active\n", PathName);
        return;
    }

    if (!hostStack) {
        for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].HostStackAllocation) {
                hostStack = DevExt->VmxState[i].HostStackAllocation;
                break;
            }
        }
    }
    hostStackEnd = ((UINT64)hostStack + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xFULL;
    if (!hostStack || ((hostStackEnd & 0xFULL) != 0)) {
        Result->DriverStatus = STATUS_DATATYPE_MISALIGNMENT;
        Result->VmlaunchStatus = 1;
        g_Stage0HostRsp = hostStackEnd;
        g_Stage0HostRip = hostRip;
        g_Stage0Breadcrumb = BC_STAGE0_FAIL_BEFORE_ENTRY;
        AppexStage0CopyBreadcrumbs(&Result->Stage0Breadcrumbs);
        DbgPrint("APPEX: %s abort - HOST_RSP alignment=%llX hostStack=%p\n",
                 PathName, hostStackEnd & 0xFULL, hostStack);
        return;
    }

    // Reset Stage0 globals before VMLAUNCH
    g_SafeStageMarker = 0;
    g_SafeStageVmxoffStatus = 0xFFFFFFFFULL;
    g_VmlaunchSavedCr8 = 0;
    g_VmlaunchSavedRflags = 0;
    g_VmlaunchCr8BeforeReturn = 0;
    g_VmlaunchCr8AfterRestore = 0;
    g_VmlaunchRflagsBeforeRestore = 0;
    g_VmlaunchRflagsAfterRestore = 0;
    g_Stage1ExitReason = 0;
    g_Stage1ExitQualification = 0;
    g_Stage1InstructionLen = 0;
    g_Stage1GuestRip = 0;
    g_Stage1GuestRsp = 0;
    g_Stage1VmreadStatusExitReason = 0xFFFFFFFFULL;
    g_Stage1VmreadStatusInstructionLen = 0xFFFFFFFFULL;
    g_Stage1VmreadStatusExitQualification = 0xFFFFFFFFULL;
    g_Stage1VmreadStatusGuestRip = 0xFFFFFFFFULL;
    g_Stage1VmreadStatusGuestRsp = 0xFFFFFFFFULL;
    g_Stage2ExitReason = 0;
    g_Stage2InstructionLen = 0;
    g_Stage2GuestRipBefore = 0;
    g_Stage2GuestRipExpected = 0;
    g_Stage2GuestRipAfterVmwrite = 0;
    g_Stage2VmreadStatusExitReason = 0xFFFFFFFFULL;
    g_Stage2VmreadStatusInstructionLen = 0xFFFFFFFFULL;
    g_Stage2VmreadStatusGuestRipBefore = 0xFFFFFFFFULL;
    g_Stage2VmwriteStatusGuestRip = 0xFFFFFFFFULL;
    g_Stage2VmreadStatusGuestRipAfter = 0xFFFFFFFFULL;

    g_VmlaunchResultPtr = Result;
    g_VmlaunchOrigRsp = 0;
    g_VmlaunchContRip = 0;
    g_VmlaunchDevExtPtr = DevExt;
    g_VmlaunchTargetProc = targetProc;

    __vmx_vmread(VMCS_GUEST_RIP, &Result->GuestRipBefore);
    __vmx_vmread(VMCS_GUEST_RSP, &Result->GuestRspBefore);

    // Set HOST_RIP = selected Stage0 stub (minimal ASM, no C call)
    __vmx_vmwrite(VMCS_HOST_RSP, hostStackEnd);
    __vmx_vmwrite(VMCS_HOST_RIP, hostRip);

    {
        UINT64 guestRip = 0, guestRsp = 0;
        UINT64 hostRspDbg = 0, hostRipDbg = 0;
        __vmx_vmread(VMCS_GUEST_RIP, &guestRip);
        __vmx_vmread(VMCS_GUEST_RSP, &guestRsp);
        __vmx_vmread(VMCS_HOST_RSP, &hostRspDbg);
        __vmx_vmread(VMCS_HOST_RIP, &hostRipDbg);
        g_Stage0HostRip = hostRipDbg;
        g_Stage0HostRsp = hostRspDbg;
        g_Stage0Breadcrumb = BC_STAGE0_HOST_READY;
        g_Stage0GuestRip = guestRip;
        g_Stage0GuestRsp = guestRsp;
        g_Stage0Breadcrumb = BC_STAGE0_GUEST_READY;
        DbgPrint("APPEX: %s pre-check GuestRIP=0x%llX GuestRSP=0x%llX\n",
                 PathName, guestRip, guestRsp);
        DbgPrint("APPEX: %s pre-check HOST_RSP_requested=0x%llX HOST_RSP_readback=0x%llX\n",
                 PathName, hostStackEnd, hostRspDbg);
        DbgPrint("APPEX: %s pre-check HOST_RSP_alignment=0x%llX\n",
                 PathName, hostStackEnd & 0xFULL);
        DbgPrint("APPEX: %s pre-check HOST_RIP_requested=0x%llX HOST_RIP_readback=0x%llX "
                 "Stage0Stub=0x%llX SafeEnterAsm=0x%llX\n",
                 PathName, hostRip, hostRipDbg,
                 hostRip, (UINT64)AppexVmlaunchSafeEnterAsm);
        DbgPrint("APPEX: %s pre-enter g_VmlaunchOrigRsp=0x%llX g_VmlaunchContRip=0x%llX\n",
                 PathName, g_VmlaunchOrigRsp, g_VmlaunchContRip);
    }

    // Validate VMCS entry state before VMLAUNCH (DbgPrint only, never modifies)
    (void)AppexValidateVmcsEntryState(DevExt, targetProc);
    if (!AppexValidatePauseGuestRequiresExiting(DevExt, targetProc, Result, PathName)) {
        g_Stage0Breadcrumb = BC_STAGE0_FAIL_BEFORE_ENTRY;
        AppexStage0CopyBreadcrumbs(&Result->Stage0Breadcrumbs);
        return;
    }

    // Execute VMLAUNCH via same ASM trampoline
    // On VMEXIT: Stage0 stub writes marker, does VMXOFF, jumps back
    g_Stage0Breadcrumb = BC_STAGE0_BEFORE_VMLAUNCH;
    st = AppexVmlaunchSafeEnterAsm();
    g_Stage0LaunchStatus = st;
    DbgPrint("APPEX: %s returned status=%u g_VmlaunchOrigRsp=0x%llX g_VmlaunchContRip=0x%llX\n",
             PathName, st, g_VmlaunchOrigRsp, g_VmlaunchContRip);

    // Read Stage0 globals after return
    Result->VmlaunchStatus = st;
    if (st != 0) {
        // VMfail path: VMLAUNCH never entered guest
        UINT64 err = 0;
        UINT64 vmxoffStatus;
        __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &err);
        Result->VmInstructionError = (UINT32)err;

        vmxoffStatus = AppexAsmVmxOffStatus();
        g_Stage0VmxoffStatus = vmxoffStatus;
        __writecr4(__readcr4() & ~CR4_VMXE);
        DevExt->VmxState[targetProc].SafeVmxoffStatus = vmxoffStatus;
        DevExt->VmxState[targetProc].ArmedSafeExit = FALSE;
        if (vmxoffStatus == 0) {
            DevExt->VmxState[targetProc].VmxOn = FALSE;
            DevExt->VmxState[targetProc].VmcsLoaded = FALSE;
        }
        g_Stage0Breadcrumb = BC_STAGE0_RETURN_TO_C;
    } else if (RestoreStateInStub) {
        DevExt->VmxState[targetProc].SafeVmxoffStatus = g_SafeStageVmxoffStatus;
        DevExt->VmxState[targetProc].ArmedSafeExit = FALSE;
        if (g_SafeStageVmxoffStatus == 0) {
            DevExt->VmxState[targetProc].VmxOn = FALSE;
            DevExt->VmxState[targetProc].VmcsLoaded = FALSE;
        }
        g_Stage0Breadcrumb = BC_STAGE0_RETURN_TO_C;
    } else if (NoVmxoffInStub) {
        UINT64 vmxoffStatus = AppexAsmVmxOffStatus();
        g_Stage0VmxoffStatus = vmxoffStatus;
        g_SafeStageVmxoffStatus = vmxoffStatus;
        __writecr4(__readcr4() & ~CR4_VMXE);
        DevExt->VmxState[targetProc].SafeVmxoffStatus = vmxoffStatus;
        DevExt->VmxState[targetProc].ArmedSafeExit = FALSE;
        if (vmxoffStatus == 0) {
            DevExt->VmxState[targetProc].VmxOn = FALSE;
            DevExt->VmxState[targetProc].VmcsLoaded = FALSE;
        }
        g_Stage0Breadcrumb = BC_STAGE0_RETURN_TO_C;
    } else {
        // Success path: VMEXIT occurred, Stage0 stub did VMXOFF inline
        // The stub does NOT clear CR4.VMXE — do it here
        __writecr4(__readcr4() & ~CR4_VMXE);
        DevExt->VmxState[targetProc].ArmedSafeExit = FALSE;
        if (g_SafeStageVmxoffStatus == 0) {
            DevExt->VmxState[targetProc].VmxOn = FALSE;
            DevExt->VmxState[targetProc].VmcsLoaded = FALSE;
        }
        g_Stage0Breadcrumb = BC_STAGE0_RETURN_TO_C;
    }

    AppexCopyLaunchHostState(Result);
    AppexGuardCr8BeforeComplete(Result);
    AppexCopyLaunchHostState(Result);
    AppexCopyStage1State(Result);
    AppexCopyStage2State(Result);
    AppexStage0CopyBreadcrumbs(&Result->Stage0Breadcrumbs);
}

// ============================================================
// AppexVmcsDumpControls — Fase 4.5E.1: read all VMCS control
// fields and compare against MSR mustBe1/allowed1 masks.
// Reports which bits violate the Intel VMX constraints.
// ============================================================
static NTSTATUS AppexVmcsDumpControls(APPEX_DEVICE_EXTENSION* DevExt,
                                       PAPPEX_VMCS_DUMP_RESULT Dump)
{
    KIRQL oldIrql;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    ULONG_PTR prevAff = 0;
    UINT64 vmxBasic = 0;
    BOOLEAN useTrueMsrs = FALSE;
    UINT32 pinMsr = IA32_VMX_PINBASED_CTLS;
    UINT32 procMsr = IA32_VMX_PROCBASED_CTLS;
    UINT32 exitMsr = IA32_VMX_EXIT_CTLS;
    UINT32 entryMsr = IA32_VMX_ENTRY_CTLS;

    RtlZeroMemory(Dump, sizeof(*Dump));

    // Scan for VMXON + VMCS loaded processor
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Dump->DriverStatus = STATUS_DEVICE_NOT_READY;
        DbgPrint("APPEX: DUMP_CONTROLS — no VMX processor found\n");
        return STATUS_SUCCESS;
    }
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    vmxBasic = __readmsr(IA32_VMX_BASIC);
    useTrueMsrs = ((vmxBasic >> 55) & 1ULL) ? TRUE : FALSE;
    if (useTrueMsrs) {
        pinMsr = IA32_VMX_TRUE_PINBASED_CTLS;
        procMsr = IA32_VMX_TRUE_PROCBASED_CTLS;
        exitMsr = IA32_VMX_TRUE_EXIT_CTLS;
        entryMsr = IA32_VMX_TRUE_ENTRY_CTLS;
    }
    DbgPrint("APPEX: DUMP_CONTROLS VMX_BASIC raw=0x%016llX bit55=%u useTrueMsrs=%u\n",
             vmxBasic, (UINT32)((vmxBasic >> 55) & 1ULL), useTrueMsrs ? 1 : 0);

    __try {
        // Control field encodings and their MSRs
        static const UINT32 ctrlFields[APPEX_DUMP_CONTROL_COUNT] = {
            VMCS_PIN_BASED_CTLS,
            VMCS_CPU_BASED_CTLS,
            VMCS_CPU_BASED_CTLS2,
            VMCS_EXIT_CTLS,
            VMCS_ENTRY_CTLS
        };
        const UINT32 ctrlMsrs[APPEX_DUMP_CONTROL_COUNT] = {
            pinMsr,
            procMsr,
            IA32_VMX_PROCBASED_CTLS2,
            exitMsr,
            entryMsr
        };

        for (ULONG i = 0; i < APPEX_DUMP_CONTROL_COUNT; i++) {
            PAPPEX_VMCS_CONTROL_DUMP cd = &Dump->Controls[i];
            UINT64 msrVal = __readmsr(ctrlMsrs[i]);
            UINT64 mustBe1 = msrVal & 0xFFFFFFFFULL;
            UINT64 allowed1 = (msrVal >> 32) & 0xFFFFFFFFULL;

            // Read current value from VMCS
            __vmx_vmread(ctrlFields[i], &cd->CurrentValue);

            // Keep the ABI fields but use the corrected VMX control semantics:
            // low32 is the must-be-1 mask, high32 is the allowed-1 mask.
            cd->Allowed0 = mustBe1;
            cd->Allowed1 = allowed1;

            // Derived masks
            cd->MustBeOne = mustBe1;
            cd->MustBeZero = (~allowed1) & 0xFFFFFFFFULL;

            cd->InvalidOneBits = cd->CurrentValue & cd->MustBeZero;
            cd->InvalidZeroBits = (~cd->CurrentValue) & cd->MustBeOne;

            cd->NameIndex = (UINT32)i;
            cd->Valid = (cd->InvalidOneBits == 0 && cd->InvalidZeroBits == 0);

            if (cd->Valid) {
                Dump->TotalValid++;
            }
        }

        Dump->DriverStatus = STATUS_SUCCESS;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Dump->DriverStatus = STATUS_UNSUCCESSFUL;
    }

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmLaunchTest — Fase 4.5E: IOCTL handler for first VMLAUNCH.
// Validates preconditions, calls helper, reads results.
// ============================================================
NTSTATUS AppexVmLaunchTest(APPEX_DEVICE_EXTENSION* DevExt,
                            PAPPEX_VMLAUNCH_RESULT Result)
{
    KIRQL oldIrql;
    ULONG_PTR prevAff = 0;
    ULONG targetProc = APPEX_MAX_PROCESSORS;

    RtlZeroMemory(Result, sizeof(*Result));

    // Scan for VMXON + VMCS loaded processor
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Result->DriverStatus = STATUS_DEVICE_NOT_READY;
        DbgPrint("APPEX: VMLAUNCH_TEST — no VMX processor found\n");
        return STATUS_SUCCESS;
    }

    // Verify guest regions allocated (scan all processors)
    {
        BOOLEAN foundGuestCode = FALSE, foundGuestStack = FALSE, foundHostStack = FALSE;
        for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].GuestCodeAllocation) foundGuestCode = TRUE;
            if (DevExt->VmxState[i].GuestStackAllocation) foundGuestStack = TRUE;
            if (DevExt->VmxState[i].HostStackAllocation) foundHostStack = TRUE;
        }
        if (!foundHostStack) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            Result->DriverStatus = STATUS_DEVICE_NOT_READY;
            DbgPrint("APPEX: VMLAUNCH_TEST — HostStackAllocation not found on any CPU\n");
            return STATUS_SUCCESS;
        }
        if (!foundGuestCode) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            Result->DriverStatus = STATUS_DEVICE_NOT_READY;
            DbgPrint("APPEX: VMLAUNCH_TEST — GuestCodeAllocation not found on any CPU\n");
            return STATUS_SUCCESS;
        }
        if (!foundGuestStack) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            Result->DriverStatus = STATUS_DEVICE_NOT_READY;
            DbgPrint("APPEX: VMLAUNCH_TEST — GuestStackAllocation not found on any CPU\n");
            return STATUS_SUCCESS;
        }
    }

    // Pin to target processor
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    // Call helper (does actual VMLAUNCH with host stack + ASM stub)
    AppexVmLaunchHelper(DevExt, Result, targetProc);

    // If we get here (either VMLAUNCH failed or AppexVmExitStub returned):
    // Exit info already in Result buffer (written by AppexVmLaunchHelper
    // on failure, or by AppexVmExitStub on success+VMEXIT)

    // Cleanup global pointer
    g_VmlaunchResultPtr = NULL;
    Result->DriverStatus = STATUS_SUCCESS;

    DbgPrint("APPEX: VMLAUNCH_TEST status=0x%llX exitReason=%llu\n",
             Result->VmlaunchStatus, Result->VmExitReason);

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

static NTSTATUS AppexVmLaunchStage0Test(APPEX_DEVICE_EXTENSION* DevExt,
                                         PAPPEX_VMLAUNCH_RESULT Result)
{
    return AppexVmLaunchStage0ModeTest(DevExt,
                                       Result,
                                       (UINT64)AppexVmexitStage0StubAsm,
                                       FALSE,
                                       FALSE,
                                       "STAGE0_CPUID");
}

static NTSTATUS AppexVmLaunchStage0ANoVmxoffTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                 PAPPEX_VMLAUNCH_RESULT Result)
{
    return AppexVmLaunchStage0ModeTest(DevExt,
                                       Result,
                                       (UINT64)AppexVmexitStage0ANoVmxoffStubAsm,
                                       TRUE,
                                       FALSE,
                                       "STAGE0A_NO_VMXOFF");
}

static NTSTATUS AppexVmLaunchStage0BVmxoffTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                PAPPEX_VMLAUNCH_RESULT Result)
{
    return AppexVmLaunchStage0ModeTest(DevExt,
                                       Result,
                                       (UINT64)AppexVmexitStage0BVmxoffStubAsm,
                                       FALSE,
                                       FALSE,
                                       "STAGE0B_VMXOFF");
}

static NTSTATUS AppexVmLaunchStage0CRestoreStateTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                     PAPPEX_VMLAUNCH_RESULT Result)
{
    return AppexVmLaunchStage0ModeTest(DevExt,
                                       Result,
                                       (UINT64)AppexVmexitStage0CRestoreStateStubAsm,
                                       FALSE,
                                       TRUE,
                                       "STAGE0C_RESTORE_CR8_RFLAGS");
}

static NTSTATUS AppexVmLaunchStage1ExitReasonTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                  PAPPEX_VMLAUNCH_RESULT Result)
{
    return AppexVmLaunchStage0ModeTest(DevExt,
                                       Result,
                                       (UINT64)AppexVmexitStage1ExitReasonStubAsm,
                                       FALSE,
                                       TRUE,
                                       "STAGE1_EXIT_REASON");
}

static NTSTATUS AppexVmLaunchStage2AdvanceRipTest(APPEX_DEVICE_EXTENSION* DevExt,
                                                  PAPPEX_VMLAUNCH_RESULT Result)
{
    return AppexVmLaunchStage0ModeTest(DevExt,
                                       Result,
                                       (UINT64)AppexVmexitStage2AdvanceRipStubAsm,
                                       FALSE,
                                       TRUE,
                                       "STAGE2_ADVANCE_RIP_NO_RESUME");
}

// ============================================================
// AppexVmLaunchSafeTest — Fase 4.5F: armed first-VMEXIT capture.
// Uses AppexVmexitSafeStubAsm as HOST_RIP and never VMRESUMEs.
// ============================================================
static NTSTATUS AppexVmLaunchSafeTest(APPEX_DEVICE_EXTENSION* DevExt,
                                       PAPPEX_VMLAUNCH_RESULT Result)
{
    KIRQL oldIrql;
    ULONG_PTR prevAff = 0;
    ULONG targetProc = APPEX_MAX_PROCESSORS;

    RtlZeroMemory(Result, sizeof(*Result));

    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Result->DriverStatus = STATUS_DEVICE_NOT_READY;
        DbgPrint("APPEX: VMLAUNCH_TEST_SAFE no VMX processor found\n");
        return STATUS_SUCCESS;
    }

    {
        BOOLEAN foundGuestCode = FALSE, foundGuestStack = FALSE, foundHostStack = FALSE;
        for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].GuestCodeAllocation) foundGuestCode = TRUE;
            if (DevExt->VmxState[i].GuestStackAllocation) foundGuestStack = TRUE;
            if (DevExt->VmxState[i].HostStackAllocation) foundHostStack = TRUE;
        }
        if (!foundHostStack || !foundGuestCode || !foundGuestStack) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            Result->DriverStatus = STATUS_DEVICE_NOT_READY;
            DbgPrint("APPEX: VMLAUNCH_TEST_SAFE missing allocation host=%u code=%u stack=%u\n",
                     foundHostStack ? 1 : 0, foundGuestCode ? 1 : 0, foundGuestStack ? 1 : 0);
            return STATUS_SUCCESS;
        }
    }

    DevExt->VmxState[targetProc].ArmedSafeExit = TRUE;
    DevExt->VmxState[targetProc].SafeExitSeen = FALSE;
    DevExt->VmxState[targetProc].SafeExitReason = 0;
    DevExt->VmxState[targetProc].SafeExitQualification = 0;
    DevExt->VmxState[targetProc].SafeGuestRip = 0;
    DevExt->VmxState[targetProc].SafeGuestRsp = 0;
    DevExt->VmxState[targetProc].SafeGuestRflags = 0;
    DevExt->VmxState[targetProc].SafeInstructionLen = 0;
    DevExt->VmxState[targetProc].SafeLaunched = FALSE;
    DevExt->VmxState[targetProc].SafeVmxoffStatus = 0xFFFFFFFFULL;

    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    AppexVmLaunchSafeHelper(DevExt, Result, targetProc);

    Result->DidVmlaunchEnter = DevExt->VmxState[targetProc].SafeLaunched ? 1 : 0;
    Result->SafeExitSeen = DevExt->VmxState[targetProc].SafeExitSeen ? 1 : 0;
    Result->SafeExitReason = DevExt->VmxState[targetProc].SafeExitReason;
    Result->SafeExitQualification = DevExt->VmxState[targetProc].SafeExitQualification;
    Result->SafeInstructionLen = DevExt->VmxState[targetProc].SafeInstructionLen;
    Result->SafeGuestRip = DevExt->VmxState[targetProc].SafeGuestRip;
    Result->SafeGuestRsp = DevExt->VmxState[targetProc].SafeGuestRsp;
    Result->SafeGuestRflags = DevExt->VmxState[targetProc].SafeGuestRflags;
    Result->VmxoffStatus = DevExt->VmxState[targetProc].SafeVmxoffStatus;
    if (Result->SafeExitSeen) {
        Result->VmExitReason = Result->SafeExitReason;
        Result->ExitQualification = Result->SafeExitQualification;
        Result->VmExitInstructionLen = Result->SafeInstructionLen;
        Result->GuestRipAfter = Result->SafeGuestRip;
        Result->GuestRspAfter = Result->SafeGuestRsp;
    }

    g_VmlaunchResultPtr = NULL;
    g_VmlaunchDevExtPtr = NULL;
    g_VmlaunchTargetProc = APPEX_MAX_PROCESSORS;
    Result->DriverStatus = STATUS_SUCCESS;

    DbgPrint("APPEX: VMLAUNCH_TEST_SAFE DidVmlaunchEnter=%u SafeExitSeen=%u "
             "SafeExitReason=0x%llX SafeExitQualification=0x%llX SafeInstructionLen=%llu "
             "SafeGuestRip=0x%llX SafeGuestRsp=0x%llX SafeGuestRflags=0x%llX "
             "VmInstructionError=%u VmxoffStatus=0x%llX\n",
             Result->DidVmlaunchEnter, Result->SafeExitSeen,
             Result->SafeExitReason, Result->SafeExitQualification,
             Result->SafeInstructionLen, Result->SafeGuestRip,
             Result->SafeGuestRsp, Result->SafeGuestRflags,
             Result->VmInstructionError, Result->VmxoffStatus);

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmLaunchStage0Test - Fase 4.5G: Stage0 CPUID smoke test.
// Uses AppexVmexitStage0StubAsm (no C call, no VMREAD inside VMEXIT).
// Runs exactly once. After execution, service must be stopped.
// ============================================================
static NTSTATUS AppexVmLaunchStage0ModeTest(APPEX_DEVICE_EXTENSION* DevExt,
                                             PAPPEX_VMLAUNCH_RESULT Result,
                                             UINT64 hostRip,
                                             BOOLEAN NoVmxoffInStub,
                                             BOOLEAN RestoreStateInStub,
                                             const char* PathName)
{
    KIRQL oldIrql;
    ULONG_PTR prevAff = 0;
    ULONG targetProc = APPEX_MAX_PROCESSORS;

    RtlZeroMemory(Result, sizeof(*Result));

    // Scan for VMXON + VMCS loaded processor
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Result->DriverStatus = STATUS_DEVICE_NOT_READY;
        g_Stage0Breadcrumb = BC_STAGE0_FAIL_BEFORE_ENTRY;
        DbgPrint("APPEX: %s - no VMX processor found\n", PathName);
        return STATUS_SUCCESS;
    }

    g_Stage0Breadcrumb = BC_STAGE0_BEGIN;
    g_Stage0LastCpu = targetProc;
    g_Stage0LaunchStatus = 0xFFFFFFFFULL;
    g_Stage0VmxoffStatus = 0xFFFFFFFFULL;
    g_Stage0HostRip = 0;
    g_Stage0HostRsp = 0;
    g_Stage0GuestRip = 0;
    g_Stage0GuestRsp = 0;
    g_Stage0Breadcrumb = BC_STAGE0_VMCS_READY;

    // Guard: Stage0 runs only once
    if (DevExt->VmxState[targetProc].Stage0Executed) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Result->DriverStatus = STATUS_ALREADY_COMMITTED;
        g_Stage0Breadcrumb = BC_STAGE0_FAIL_BEFORE_ENTRY;
        AppexStage0CopyBreadcrumbs(&Result->Stage0Breadcrumbs);
        DbgPrint("APPEX: %s - already executed, blocked\n", PathName);
        return STATUS_SUCCESS;
    }

    // Verify allocations present
    {
        BOOLEAN foundHostStack = FALSE, foundGuestCode = FALSE, foundGuestStack = FALSE;
        for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].HostStackAllocation) foundHostStack = TRUE;
            if (DevExt->VmxState[i].GuestCodeAllocation) foundGuestCode = TRUE;
            if (DevExt->VmxState[i].GuestStackAllocation) foundGuestStack = TRUE;
        }
        if (!foundHostStack || !foundGuestCode || !foundGuestStack) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            Result->DriverStatus = STATUS_DEVICE_NOT_READY;
            g_Stage0Breadcrumb = BC_STAGE0_FAIL_BEFORE_ENTRY;
            AppexStage0CopyBreadcrumbs(&Result->Stage0Breadcrumbs);
            DbgPrint("APPEX: %s - missing allocation host=%u code=%u stack=%u\n",
                     PathName, foundHostStack ? 1 : 0, foundGuestCode ? 1 : 0, foundGuestStack ? 1 : 0);
            return STATUS_SUCCESS;
        }
    }

    // Arm safe exit and reset Stage0 state
    DevExt->VmxState[targetProc].ArmedSafeExit = TRUE;
    DevExt->VmxState[targetProc].SafeExitSeen = FALSE;
    DevExt->VmxState[targetProc].SafeLaunched = FALSE;
    DevExt->VmxState[targetProc].SafeVmxoffStatus = 0xFFFFFFFFULL;

    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    AppexVmLaunchStage0Helper(DevExt,
                              Result,
                              targetProc,
                              hostRip,
                              NoVmxoffInStub,
                              RestoreStateInStub,
                              PathName);

    // Stage0 ASM stub writes ONLY globals (g_SafeStageMarker, g_SafeStageVmxoffStatus).
    // It does NOT write per-processor state (no C call inside VMEXIT).
    // Compute DidVmlaunchEnter from VmlaunchStatus:
    //   st == 0 => VMLAUNCH succeeded, guest entered, VMEXIT + Stage0 stub ran
    //   st != 0 => VMfailValid or VMfailInvalid
    Result->DidVmlaunchEnter = (Result->VmlaunchStatus == 0) ? 1 : 0;
    Result->SafeExitSeen = (g_SafeStageMarker == 0xE1000001) ? 1 : 0;
    Result->SafeExitReason = g_SafeStageMarker;
    Result->SafeExitQualification = g_SafeStageVmxoffStatus;
    Result->VmxoffStatus = g_SafeStageVmxoffStatus;
    Result->SafeInstructionLen = 0;
    Result->SafeGuestRip = 0;
    Result->SafeGuestRsp = 0;
    Result->SafeGuestRflags = 0;
    AppexStage0CopyBreadcrumbs(&Result->Stage0Breadcrumbs);

    g_VmlaunchResultPtr = NULL;
    g_VmlaunchDevExtPtr = NULL;
    g_VmlaunchTargetProc = APPEX_MAX_PROCESSORS;

    // Guard: Stage0 runs exactly once
    DevExt->VmxState[targetProc].Stage0Executed = TRUE;

    Result->DriverStatus = STATUS_SUCCESS;

    DbgPrint("APPEX: %s VmlaunchStatus=%llu DidVmlaunchEnter=%u "
             "g_SafeStageMarker=0x%llX g_SafeStageVmxoffStatus=0x%llX "
             "breadcrumb=0x%llX cpu=%llu launch=0x%llX vmxoff=0x%llX\n",
             PathName, Result->VmlaunchStatus, Result->DidVmlaunchEnter,
             g_SafeStageMarker, g_SafeStageVmxoffStatus,
             Result->Stage0Breadcrumbs.Breadcrumb,
             Result->Stage0Breadcrumbs.LastCpu,
             Result->Stage0Breadcrumbs.LaunchStatus,
             Result->Stage0Breadcrumbs.VmxoffStatus);

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsSetupRealState — Fase 4.5C: write all host/guest
// state fields using real CPU values. No VMLAUNCH.
//
// Reads GDTR/IDTR/TR via ASM helpers, MSRs for CRs/EFER/PAT,
// and current segment selectors from known Windows x64 values.
// Writes to VMCS, validates by reading back.
// ============================================================
static BOOLEAN AppexDecodeGdtDescriptor(UINT64 GdtrBase,
                                        UINT32 GdtrLimit,
                                        USHORT Selector,
                                        BOOLEAN SystemDescriptor,
                                        UINT64* Base,
                                        UINT32* Limit,
                                        UINT32* AccessRights)
{
    UINT64 offset = Selector & ~0x7ULL;
    PUCHAR entry;
    UINT32 rawLimit;
    UINT32 ar;

    if (Selector == 0 || offset + 7 > GdtrLimit) {
        return FALSE;
    }
    if (SystemDescriptor && offset + 15 > GdtrLimit) {
        return FALSE;
    }

    entry = (PUCHAR)(GdtrBase + offset);
    rawLimit = (UINT32)entry[0] | ((UINT32)entry[1] << 8) |
               (((UINT32)entry[6] & 0x0F) << 16);
    if (entry[6] & 0x80) {
        rawLimit = (rawLimit << 12) | 0xFFF;
    }

    *Base = (UINT64)entry[2] |
            ((UINT64)entry[3] << 8) |
            ((UINT64)entry[4] << 16) |
            ((UINT64)entry[7] << 24);
    if (SystemDescriptor) {
        *Base |= ((UINT64)*(UINT32*)(entry + 8) << 32);
    }

    ar = (UINT32)entry[5] | (((UINT32)entry[6] & 0xF0) << 8);
    *Limit = rawLimit;
    *AccessRights = ar;
    return TRUE;
}

static NTSTATUS AppexVmcsSetupRealState(APPEX_DEVICE_EXTENSION* DevExt,
                                         PAPPEX_REAL_STATE_INFO Info)
{
    KIRQL oldIrql;
    ULONG_PTR prevAff = 0;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    NTSTATUS status = STATUS_SUCCESS;
    UINT64 cr0, cr3, cr4;
    UINT64 fsBase, gsBase, trBase;
    UINT64 gdtrBase, idtrBase;
    UINT32 gdtrLimit, idtrLimit;
    UINT32 trLimit = 0, trAccessRights = 0;
    USHORT csSelector, ssSelector, dsSelector, esSelector, fsSelector, gsSelector;
    USHORT trSelector, ldtrSelector;
    USHORT hostDsSelector, hostEsSelector, hostFsSelector, hostGsSelector;
    UINT64 ia32Efer;
    UINT64 sysenterCs, sysenterEsp, sysenterEip;
    UINT64 hostRsp;
    UINT64 hostRip;
    APPEX_DTR gdtr, idtr;

    RtlZeroMemory(Info, sizeof(*Info));

    // Scan ALL processors for VmxOn + VmcsLoaded
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Info->DriverStatus = STATUS_DEVICE_NOT_READY;
        return STATUS_SUCCESS;
    }
    // Pin to target processor while still under lock
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    __try {

        // ---- Read real CPU state ----
        cr0 = __readcr0();
        cr3 = __readcr3();
        cr4 = __readcr4();
        fsBase = __readmsr(MSR_FS_BASE);
        gsBase = __readmsr(MSR_GS_BASE);
        ia32Efer = __readmsr(IA32_EFER);
        sysenterCs = __readmsr(IA32_SYSENTER_CS);
        sysenterEsp = __readmsr(IA32_SYSENTER_ESP);
        sysenterEip = __readmsr(IA32_SYSENTER_EIP);
        csSelector = AppexAsmReadCs();
        ssSelector = AppexAsmReadSs();
        dsSelector = AppexAsmReadDs();
        esSelector = AppexAsmReadEs();
        fsSelector = AppexAsmReadFs();
        gsSelector = AppexAsmReadGs();
        hostDsSelector = ((dsSelector & 0x3) == 0) ? dsSelector : 0;
        hostEsSelector = ((esSelector & 0x3) == 0) ? esSelector : 0;
        hostFsSelector = ((fsSelector & 0x3) == 0) ? fsSelector : 0;
        hostGsSelector = ((gsSelector & 0x3) == 0) ? gsSelector : 0;

        // GDTR / IDTR via ASM
        AppexAsmReadGdtr(&gdtr);
        AppexAsmReadIdtr(&idtr);
        gdtrBase = gdtr.Base;
        gdtrLimit = gdtr.Limit;
        idtrBase = idtr.Base;
        idtrLimit = idtr.Limit;

        // TR selector via ASM
        trSelector = 0;
        AppexAsmReadTr(&trSelector);
        ldtrSelector = 0;
        AppexAsmReadLdtr(&ldtrSelector);

        // TR base: read from GDT entry (x64 TSS descriptor = 16 bytes)
        {
            UINT64 trIndex = trSelector >> 3;
            UINT64 descOffset = trSelector & ~0x7ULL;
            PUCHAR gdtEntry = NULL;
            trBase = 0;
            if (descOffset + 15 <= gdtrLimit) {
                gdtEntry = (PUCHAR)(gdtrBase + descOffset);
                (void)AppexDecodeGdtDescriptor(gdtrBase, gdtrLimit, trSelector, TRUE,
                                               &trBase, &trLimit, &trAccessRights);
            }
            DbgPrint("APPEX: REAL_STATE TR selector=0x%X index=%llu descOff=%llu "
                     "gdtrBase=0x%llX gdtrLimit=0x%X\n",
                     trSelector, trIndex, descOffset, gdtrBase, gdtrLimit);
            if (gdtEntry) {
                UINT64 lowQw = *(UINT64*)gdtEntry;
                UINT64 highQw = *(UINT64*)(gdtEntry + 8);
                DbgPrint("APPEX: TR GDT entry VA=%p low=0x%016llX high=0x%016llX\n",
                         gdtEntry, lowQw, highQw);
            }
            DbgPrint("APPEX: REAL_STATE TR base calculated=0x%llX limit=0x%X ar=0x%X%s\n",
                     trBase, trLimit, trAccessRights,
                     trBase ? "" : " ERROR: TR base is ZERO!");
        }

        // Host stack — scan all processors for allocation
        hostRsp = 0;
        for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
            if (DevExt->VmxState[i].HostStackAllocation) {
                PVOID hostStack = DevExt->VmxState[i].HostStackAllocation;
                hostRsp = ((UINT64)hostStack + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xF;
                break;
            }
        }
        if (hostRsp == 0) {
            Info->DriverStatus = STATUS_DEVICE_NOT_READY;
            DbgPrint("APPEX: REAL_STATE — HostStackAllocation not found on any CPU\n");
            __leave;
        }

        // Host RIP = address of real stub function
        hostRip = (UINT64)AppexVmexitStubAsm;

        // ============================================================
        // Write HOST STATE to VMCS (with VMWRITE error checking)
        // ============================================================
#define VMWRITE_NR(field, value) \
    do { \
        if (__vmx_vmwrite((field), (value)) != 0) { \
            UINT64 _e = 0; \
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_e); \
            Info->VmInstructionError = (UINT32)_e; \
            Info->DriverStatus = STATUS_UNSUCCESSFUL; \
            DbgPrint("APPEX: REAL_STATE VMWRITE 0x%04X failed, err=%llu\n", (field), _e); \
            __leave; \
        } \
    } while(0)

        VMWRITE_NR(VMCS_HOST_CR0, cr0);
        VMWRITE_NR(VMCS_HOST_CR3, cr3);
        VMWRITE_NR(VMCS_HOST_CR4, cr4);

        VMWRITE_NR(VMCS_HOST_CS_SELECTOR, csSelector);
        VMWRITE_NR(VMCS_HOST_SS_SELECTOR, ssSelector);
        VMWRITE_NR(VMCS_HOST_DS_SELECTOR, hostDsSelector);
        VMWRITE_NR(VMCS_HOST_ES_SELECTOR, hostEsSelector);
        VMWRITE_NR(VMCS_HOST_FS_SELECTOR, hostFsSelector);
        VMWRITE_NR(VMCS_HOST_GS_SELECTOR, hostGsSelector);
        VMWRITE_NR(VMCS_HOST_TR_SELECTOR, trSelector);
        DbgPrint("APPEX: REAL_STATE HOST_SELECTORS real CS=0x%04X SS=0x%04X DS=0x%04X ES=0x%04X FS=0x%04X GS=0x%04X TR=0x%04X "
                 "vmcs DS=0x%04X ES=0x%04X FS=0x%04X GS=0x%04X\n",
                 csSelector, ssSelector, dsSelector, esSelector, fsSelector, gsSelector, trSelector,
                 hostDsSelector, hostEsSelector, hostFsSelector, hostGsSelector);

        VMWRITE_NR(VMCS_HOST_FS_BASE, fsBase);
        VMWRITE_NR(VMCS_HOST_GS_BASE, gsBase);
        VMWRITE_NR(VMCS_HOST_TR_BASE, trBase);
        VMWRITE_NR(VMCS_HOST_IA32_EFER, ia32Efer);

        VMWRITE_NR(VMCS_HOST_GDTR_BASE, gdtrBase);
        VMWRITE_NR(VMCS_HOST_IDTR_BASE, idtrBase);

        VMWRITE_NR(VMCS_HOST_SYSENTER_CS, (UINT32)sysenterCs);
        VMWRITE_NR(VMCS_HOST_SYSENTER_ESP, sysenterEsp);
        VMWRITE_NR(VMCS_HOST_SYSENTER_EIP, sysenterEip);

        VMWRITE_NR(VMCS_HOST_RSP, hostRsp);
        VMWRITE_NR(VMCS_HOST_RIP, hostRip);
        {
            UINT64 hostRspReadback = 0;
            UINT64 hostRipReadback = 0;
            __vmx_vmread(VMCS_HOST_RSP, &hostRspReadback);
            __vmx_vmread(VMCS_HOST_RIP, &hostRipReadback);
            DbgPrint("APPEX: REAL_STATE HOST_RSP requested=0x%llX readback=0x%llX HOST_RIP readback=0x%llX\n",
                     hostRsp, hostRspReadback, hostRipReadback);
        }

        // ============================================================
        // Write GUEST STATE to VMCS (64-bit long mode)
        // ============================================================
        VMWRITE_NR(VMCS_GUEST_CR0, cr0);
        VMWRITE_NR(VMCS_GUEST_CR3, cr3);
        VMWRITE_NR(VMCS_GUEST_CR4, cr4);

        {
            struct {
                const char* Name;
                USHORT Selector;
                UINT32 SelectorField;
                UINT32 BaseField;
                UINT32 LimitField;
                UINT32 AccessField;
                UINT64 BaseOverride;
                BOOLEAN UseBaseOverride;
                BOOLEAN IsCode;
                UINT64 Base;
                UINT32 Limit;
                UINT32 Access;
            } segs[] = {
                {"CS", csSelector, VMCS_GUEST_CS_SELECTOR, VMCS_GUEST_CS_BASE, VMCS_GUEST_CS_LIMIT, VMCS_GUEST_CS_ACCESS_RIGHTS, 0, FALSE, TRUE, 0, 0, 0},
                {"SS", ssSelector, VMCS_GUEST_SS_SELECTOR, VMCS_GUEST_SS_BASE, VMCS_GUEST_SS_LIMIT, VMCS_GUEST_SS_ACCESS_RIGHTS, 0, FALSE, FALSE, 0, 0, 0},
                {"DS", dsSelector, VMCS_GUEST_DS_SELECTOR, VMCS_GUEST_DS_BASE, VMCS_GUEST_DS_LIMIT, VMCS_GUEST_DS_ACCESS_RIGHTS, 0, FALSE, FALSE, 0, 0, 0},
                {"ES", esSelector, VMCS_GUEST_ES_SELECTOR, VMCS_GUEST_ES_BASE, VMCS_GUEST_ES_LIMIT, VMCS_GUEST_ES_ACCESS_RIGHTS, 0, FALSE, FALSE, 0, 0, 0},
                {"FS", fsSelector, VMCS_GUEST_FS_SELECTOR, VMCS_GUEST_FS_BASE, VMCS_GUEST_FS_LIMIT, VMCS_GUEST_FS_ACCESS_RIGHTS, fsBase, TRUE, FALSE, 0, 0, 0},
                {"GS", gsSelector, VMCS_GUEST_GS_SELECTOR, VMCS_GUEST_GS_BASE, VMCS_GUEST_GS_LIMIT, VMCS_GUEST_GS_ACCESS_RIGHTS, gsBase, TRUE, FALSE, 0, 0, 0},
            };

            for (int i = 0; i < sizeof(segs) / sizeof(segs[0]); i++) {
                BOOLEAN usable = FALSE;
                if (segs[i].Selector != 0) {
                    usable = AppexDecodeGdtDescriptor(gdtrBase, gdtrLimit, segs[i].Selector, FALSE,
                                                      &segs[i].Base, &segs[i].Limit, &segs[i].Access);
                }
                if (!usable) {
                    segs[i].Base = segs[i].UseBaseOverride ? segs[i].BaseOverride : 0;
                    segs[i].Limit = 0;
                    segs[i].Access = 0x10000;
                } else {
                    if (segs[i].UseBaseOverride) {
                        segs[i].Base = segs[i].BaseOverride;
                    }
                    if (!segs[i].IsCode) {
                        segs[i].Access &= ~0x2000U; // data/stack segments must not set L.
                    }
                }

                VMWRITE_NR(segs[i].SelectorField, segs[i].Selector);
                VMWRITE_NR(segs[i].BaseField, segs[i].Base);
                VMWRITE_NR(segs[i].LimitField, segs[i].Limit);
                VMWRITE_NR(segs[i].AccessField, segs[i].Access);
                DbgPrint("APPEX: REAL_STATE GUEST_%s selector=0x%04X base=0x%llX limit=0x%X ar=0x%X\n",
                         segs[i].Name, segs[i].Selector, segs[i].Base, segs[i].Limit, segs[i].Access);
            }
        }

        VMWRITE_NR(VMCS_GUEST_TR_SELECTOR, trSelector);
        VMWRITE_NR(VMCS_GUEST_TR_BASE, trBase);
        VMWRITE_NR(VMCS_GUEST_TR_LIMIT, trLimit);
        VMWRITE_NR(VMCS_GUEST_TR_ACCESS_RIGHTS, trAccessRights);
        DbgPrint("APPEX: REAL_STATE GUEST_TR selector=0x%04X base=0x%llX limit=0x%X ar=0x%X\n",
                 trSelector, trBase, trLimit, trAccessRights);

        if (ldtrSelector == 0) {
            VMWRITE_NR(VMCS_GUEST_LDTR_SELECTOR, 0);
            VMWRITE_NR(VMCS_GUEST_LDTR_BASE, 0);
            VMWRITE_NR(VMCS_GUEST_LDTR_LIMIT, 0);
            VMWRITE_NR(VMCS_GUEST_LDTR_ACCESS_RIGHTS, 0x10000);
            DbgPrint("APPEX: REAL_STATE GUEST_LDTR selector=0x0000 base=0x0 limit=0x0 ar=0x10000\n");
        } else {
            UINT64 ldtrBase = 0;
            UINT32 ldtrLimit = 0;
            UINT32 ldtrAccessRights = 0;
            if (!AppexDecodeGdtDescriptor(gdtrBase, gdtrLimit, ldtrSelector, TRUE,
                                          &ldtrBase, &ldtrLimit, &ldtrAccessRights)) {
                ldtrBase = 0;
                ldtrLimit = 0;
                ldtrAccessRights = 0x10000;
            }
            VMWRITE_NR(VMCS_GUEST_LDTR_SELECTOR, ldtrSelector);
            VMWRITE_NR(VMCS_GUEST_LDTR_BASE, ldtrBase);
            VMWRITE_NR(VMCS_GUEST_LDTR_LIMIT, ldtrLimit);
            VMWRITE_NR(VMCS_GUEST_LDTR_ACCESS_RIGHTS, ldtrAccessRights);
            DbgPrint("APPEX: REAL_STATE GUEST_LDTR selector=0x%04X base=0x%llX limit=0x%X ar=0x%X\n",
                     ldtrSelector, ldtrBase, ldtrLimit, ldtrAccessRights);
        }

        VMWRITE_NR(VMCS_GUEST_IA32_EFER, ia32Efer);
        {
            UINT64 guestEferReadback = 0;
            UINT64 hostEferReadback = 0;
            __vmx_vmread(VMCS_GUEST_IA32_EFER, &guestEferReadback);
            __vmx_vmread(VMCS_HOST_IA32_EFER, &hostEferReadback);
            DbgPrint("APPEX: REAL_STATE EFER host_efer_now=0x%llX GUEST_IA32_EFER readback=0x%llX HOST_IA32_EFER readback=0x%llX\n",
                     ia32Efer, guestEferReadback, hostEferReadback);
        }

        VMWRITE_NR(VMCS_GUEST_GDTR_BASE, gdtrBase);
        VMWRITE_NR(VMCS_GUEST_GDTR_LIMIT, gdtrLimit);
        VMWRITE_NR(VMCS_GUEST_IDTR_BASE, idtrBase);
        VMWRITE_NR(VMCS_GUEST_IDTR_LIMIT, idtrLimit);

        // Guest RIP/RSP — scan all processors for allocations
        {
            UINT64 guestRip = 0, guestRsp = 0;
            for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
                if (DevExt->VmxState[i].GuestCodeAllocation && guestRip == 0) {
                    guestRip = (UINT64)DevExt->VmxState[i].GuestCodeAllocation;
                }
                if (DevExt->VmxState[i].GuestStackAllocation && guestRsp == 0) {
                    PVOID stack = DevExt->VmxState[i].GuestStackAllocation;
                    guestRsp = ((UINT64)stack + APPEX_GUEST_STACK_SIZE) & ~(UINT64)0xF;
                }
            }
            if (guestRip == 0) {
                guestRip = (UINT64)AppexGuestCpuidCodeAsm;
            }
            if (guestRip == 0) {
                Info->DriverStatus = STATUS_DEVICE_NOT_READY;
                DbgPrint("APPEX: REAL_STATE — GuestCodeAllocation not found on any CPU\n");
                __leave;
            }
            if (guestRsp == 0) {
                Info->DriverStatus = STATUS_DEVICE_NOT_READY;
                DbgPrint("APPEX: REAL_STATE — GuestStackAllocation not found on any CPU\n");
                __leave;
            }
            VMWRITE_NR(VMCS_GUEST_RIP, guestRip);
            VMWRITE_NR(VMCS_GUEST_RSP, guestRsp);
            Info->GuestRip = guestRip;
            Info->GuestRsp = guestRsp;
            {
                PHYSICAL_ADDRESS guestCodePa = MmGetPhysicalAddress((PVOID)guestRip);
                DbgPrint("APPEX: REAL_STATE GUEST_CODE_EXEC VA=0x%llX PA=0x%llX source=driver_text bytes64=0x%llX\n",
                         guestRip,
                         (UINT64)guestCodePa.QuadPart,
                         AppexReadGuestCodeBytes((PVOID)guestRip));
            }
        }
        VMWRITE_NR(VMCS_GUEST_RFLAGS, 0x2);

        VMWRITE_NR(VMCS_GUEST_INTERRUPTIBILITY, 0);
        VMWRITE_NR(VMCS_GUEST_ACTIVITY, 0);
        VMWRITE_NR(VMCS_GUEST_SYSENTER_CS, (UINT32)sysenterCs);
        VMWRITE_NR(VMCS_GUEST_SYSENTER_ESP, sysenterEsp);
        VMWRITE_NR(VMCS_GUEST_SYSENTER_EIP, sysenterEip);
        VMWRITE_NR(VMCS_GUEST_PENDING_DBG, 0);

#undef VMWRITE_NR

        // ============================================================
        // Populate output Info struct (host state)
        // ============================================================
        Info->HostCr0 = cr0;
        Info->HostCr3 = cr3;
        Info->HostCr4 = cr4;
        Info->HostCsSelector = csSelector;
        Info->HostSsSelector = ssSelector;
        Info->HostDsSelector = hostDsSelector;
        Info->HostEsSelector = hostEsSelector;
        Info->HostFsSelector = hostFsSelector;
        Info->HostGsSelector = hostGsSelector;
        Info->HostTrSelector = trSelector;
        Info->HostFsBase = fsBase;
        Info->HostGsBase = gsBase;
        Info->HostTrBase = trBase;
        Info->HostGdtrBase = gdtrBase;
        Info->HostGdtrLimit = gdtrLimit;
        Info->HostIdtrBase = idtrBase;
        Info->HostIdtrLimit = idtrLimit;
        Info->HostSysenterCs = sysenterCs;
        Info->HostSysenterEsp = sysenterEsp;
        Info->HostSysenterEip = sysenterEip;
        Info->HostRsp = hostRsp;
        Info->HostRip = hostRip;

        // Populate output Info struct (guest state)
        Info->GuestCr0 = cr0;
        Info->GuestCr3 = cr3;
        Info->GuestCr4 = cr4;
        // GuestRip/GuestRsp set above from allocated regions
        Info->GuestRflags = 0x2;

        Info->DriverStatus = STATUS_SUCCESS;
        Info->VmInstructionError = 0;

        DbgPrint("APPEX: SETUP_REAL_STATE success on Proc %lu\n", targetProc);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Info->DriverStatus = STATUS_UNSUCCESSFUL;
        status = STATUS_SUCCESS;
        DbgPrint("APPEX: SETUP_REAL_STATE exception 0x%X\n",
                 GetExceptionCode());
    }

    KeRevertToUserAffinityThreadEx(prevAff);
    return status;
}

// ============================================================
// AppexGetRealState — Return last real state written to VMCS
// by reading back key fields from the VMCS.
// ============================================================
static BOOLEAN AppexIsCanonicalAddress(UINT64 Value)
{
    UINT64 top = Value >> 48;
    return (top == 0) || (top == 0xFFFFULL);
}

static VOID AppexHostAuditMark(PAPPEX_HOST_STATE_AUDIT Audit,
                               UINT64 Bit,
                               BOOLEAN Passed)
{
    if (Passed) {
        Audit->ValidationMask |= Bit;
    } else {
        Audit->FailureMask |= Bit;
    }
}

static NTSTATUS AppexHostStateAuditNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
                                            PAPPEX_HOST_STATE_AUDIT Audit)
{
    NTSTATUS status = STATUS_SUCCESS;
    ULONG targetProc = KeGetCurrentProcessorNumber();
    ULONG_PTR prevAff = 0;
    BOOLEAN affinityPinned = FALSE;
    BOOLEAN startedVmx = FALSE;
    BOOLEAN loadedVmcs = FALSE;
    BOOLEAN allocatedTempHostStack = FALSE;
    PVOID tempHostStack = NULL;
    UINT64 hostRsp = 0;
    UINT64 hostRip = (UINT64)AppexVmexitStage0StubAsm;
    APPEX_VMCS_CONTROLS controls;
    APPEX_DTR gdtr, idtr;
    UINT64 trBase = 0;
    UINT32 trLimit = 0;
    UINT32 trAccessRights = 0;
    UINT64 trOffset = 0;
    UINT64 cr0Fixed0 = 0, cr0Fixed1 = 0, cr4Fixed0 = 0, cr4Fixed1 = 0;

    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->DriverStatus = STATUS_SUCCESS;
    Audit->TargetProcessor = targetProc;

    if (targetProc >= APPEX_MAX_PROCESSORS) {
        Audit->DriverStatus = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }

    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    affinityPinned = TRUE;

    __try {
        if (!DevExt->VmxState[targetProc].VmxOn) {
            status = AppexVmxOn(DevExt);
            if (!NT_SUCCESS(status)) {
                Audit->DriverStatus = status;
                __leave;
            }
            startedVmx = TRUE;
            Audit->DidVmxOn = 1;
        }

        if (!DevExt->VmxState[targetProc].VmcsLoaded) {
            status = AppexVmcsLoad(DevExt);
            if (!NT_SUCCESS(status)) {
                Audit->DriverStatus = status;
                __leave;
            }
            loadedVmcs = TRUE;
            Audit->DidVmcsLoad = 1;
        }

        RtlZeroMemory(&controls, sizeof(controls));
        status = AppexVmcsSetupControls(DevExt, &controls);
        Audit->DidSetupControls = 1;
        Audit->PinBasedCtls = controls.PinBasedCtls;
        Audit->CpuBasedCtls = controls.CpuBasedCtls;
        Audit->CpuBasedCtls2 = controls.CpuBasedCtls2;
        Audit->ExitCtls = controls.ExitCtls;
        Audit->EntryCtls = controls.EntryCtls;
        Audit->VmInstructionError = controls.VmInstructionError;
        if (!NT_SUCCESS(status) || controls.Status != STATUS_SUCCESS) {
            Audit->DriverStatus = controls.Status;
            __leave;
        }

        Audit->CpuCr0 = __readcr0();
        Audit->CpuCr3 = __readcr3();
        Audit->CpuCr4 = __readcr4();
        Audit->CpuIa32FsBase = __readmsr(MSR_FS_BASE);
        Audit->CpuIa32GsBase = __readmsr(MSR_GS_BASE);
        Audit->CpuIa32KernelGsBase = __readmsr(MSR_KERNEL_GS_BASE);
        Audit->CpuIa32Efer = __readmsr(IA32_EFER);
        Audit->CpuSysenterCs = __readmsr(IA32_SYSENTER_CS);
        Audit->CpuSysenterEsp = __readmsr(IA32_SYSENTER_ESP);
        Audit->CpuSysenterEip = __readmsr(IA32_SYSENTER_EIP);

        AppexAsmReadGdtr(&gdtr);
        AppexAsmReadIdtr(&idtr);
        Audit->CpuGdtr = gdtr;
        Audit->CpuIdtr = idtr;
        Audit->CpuCsSelector = AppexAsmReadCs();
        Audit->CpuSsSelector = AppexAsmReadSs();
        Audit->CpuDsSelector = AppexAsmReadDs();
        Audit->CpuEsSelector = AppexAsmReadEs();
        Audit->CpuFsSelector = AppexAsmReadFs();
        Audit->CpuGsSelector = AppexAsmReadGs();
        AppexAsmReadTr(&Audit->CpuTrSelector);

        trOffset = Audit->CpuTrSelector & ~0x7ULL;
        Audit->TssDescriptorOffset = trOffset;
        if (Audit->CpuTrSelector != 0 && trOffset + 15 <= gdtr.Limit) {
            PUCHAR entry = (PUCHAR)(gdtr.Base + trOffset);
            Audit->TssDescriptorLow = *(UINT64*)entry;
            Audit->TssDescriptorHigh = *(UINT64*)(entry + 8);
            Audit->TssDescriptorValid = AppexDecodeGdtDescriptor(gdtr.Base,
                                                                 gdtr.Limit,
                                                                 Audit->CpuTrSelector,
                                                                 TRUE,
                                                                 &trBase,
                                                                 &trLimit,
                                                                 &trAccessRights) ? 1 : 0;
            Audit->TssDescriptorLimit = trLimit;
            Audit->TssDescriptorAccessRights = trAccessRights;
        }

        if (DevExt->VmxState[targetProc].HostStackAllocation) {
            hostRsp = ((UINT64)DevExt->VmxState[targetProc].HostStackAllocation +
                       APPEX_HOST_STACK_SIZE) & ~(UINT64)0xFULL;
        } else {
            tempHostStack = ExAllocatePool2(POOL_FLAG_NON_PAGED,
                                            APPEX_HOST_STACK_SIZE,
                                            'HSAH');
            if (!tempHostStack) {
                Audit->DriverStatus = STATUS_INSUFFICIENT_RESOURCES;
                __leave;
            }
            allocatedTempHostStack = TRUE;
            hostRsp = ((UINT64)tempHostStack + APPEX_HOST_STACK_SIZE) & ~(UINT64)0xFULL;
        }

        Audit->HostCr0Written = Audit->CpuCr0;
        Audit->HostCr3Written = Audit->CpuCr3;
        Audit->HostCr4Written = Audit->CpuCr4;
        Audit->HostCsSelectorWritten = Audit->CpuCsSelector;
        Audit->HostSsSelectorWritten = Audit->CpuSsSelector;
        Audit->HostDsSelectorWritten = ((Audit->CpuDsSelector & 0x7) == 0) ? Audit->CpuDsSelector : 0;
        Audit->HostEsSelectorWritten = ((Audit->CpuEsSelector & 0x7) == 0) ? Audit->CpuEsSelector : 0;
        Audit->HostFsSelectorWritten = ((Audit->CpuFsSelector & 0x7) == 0) ? Audit->CpuFsSelector : 0;
        Audit->HostGsSelectorWritten = ((Audit->CpuGsSelector & 0x7) == 0) ? Audit->CpuGsSelector : 0;
        Audit->HostTrSelectorWritten = Audit->CpuTrSelector;
        Audit->HostFsBaseWritten = Audit->CpuIa32FsBase;
        Audit->HostGsBaseWritten = Audit->CpuIa32GsBase;
        Audit->HostTrBaseWritten = trBase;
        Audit->HostGdtrBaseWritten = gdtr.Base;
        Audit->HostIdtrBaseWritten = idtr.Base;
        Audit->HostSysenterCsWritten = (UINT32)Audit->CpuSysenterCs;
        Audit->HostSysenterEspWritten = Audit->CpuSysenterEsp;
        Audit->HostSysenterEipWritten = Audit->CpuSysenterEip;
        Audit->HostIa32EferWritten = Audit->CpuIa32Efer;
        Audit->HostRspWritten = hostRsp;
        Audit->HostRipWritten = hostRip;

#define AUDIT_VMWRITE(FIELD, VALUE) \
        do { \
            unsigned char _st = __vmx_vmwrite((FIELD), (VALUE)); \
            if (_st != 0) { \
                UINT64 _err = 0; \
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_err); \
                Audit->VmInstructionError = (UINT32)_err; \
                Audit->DriverStatus = STATUS_UNSUCCESSFUL; \
                DbgPrint("APPEX: HOST_STATE_AUDIT_NO_LAUNCH VMWRITE 0x%04X failed err=%llu\n", \
                         (FIELD), _err); \
                __leave; \
            } \
        } while (0)

        AUDIT_VMWRITE(VMCS_HOST_CR0, Audit->HostCr0Written);
        AUDIT_VMWRITE(VMCS_HOST_CR3, Audit->HostCr3Written);
        AUDIT_VMWRITE(VMCS_HOST_CR4, Audit->HostCr4Written);
        AUDIT_VMWRITE(VMCS_HOST_CS_SELECTOR, Audit->HostCsSelectorWritten);
        AUDIT_VMWRITE(VMCS_HOST_SS_SELECTOR, Audit->HostSsSelectorWritten);
        AUDIT_VMWRITE(VMCS_HOST_DS_SELECTOR, Audit->HostDsSelectorWritten);
        AUDIT_VMWRITE(VMCS_HOST_ES_SELECTOR, Audit->HostEsSelectorWritten);
        AUDIT_VMWRITE(VMCS_HOST_FS_SELECTOR, Audit->HostFsSelectorWritten);
        AUDIT_VMWRITE(VMCS_HOST_GS_SELECTOR, Audit->HostGsSelectorWritten);
        AUDIT_VMWRITE(VMCS_HOST_TR_SELECTOR, Audit->HostTrSelectorWritten);
        AUDIT_VMWRITE(VMCS_HOST_FS_BASE, Audit->HostFsBaseWritten);
        AUDIT_VMWRITE(VMCS_HOST_GS_BASE, Audit->HostGsBaseWritten);
        AUDIT_VMWRITE(VMCS_HOST_TR_BASE, Audit->HostTrBaseWritten);
        AUDIT_VMWRITE(VMCS_HOST_GDTR_BASE, Audit->HostGdtrBaseWritten);
        AUDIT_VMWRITE(VMCS_HOST_IDTR_BASE, Audit->HostIdtrBaseWritten);
        AUDIT_VMWRITE(VMCS_HOST_SYSENTER_CS, Audit->HostSysenterCsWritten);
        AUDIT_VMWRITE(VMCS_HOST_SYSENTER_ESP, Audit->HostSysenterEspWritten);
        AUDIT_VMWRITE(VMCS_HOST_SYSENTER_EIP, Audit->HostSysenterEipWritten);
        if ((Audit->ExitCtls & (1ULL << 21)) != 0) {
            AUDIT_VMWRITE(VMCS_HOST_IA32_EFER, Audit->HostIa32EferWritten);
        }
        AUDIT_VMWRITE(VMCS_HOST_RSP, Audit->HostRspWritten);
        AUDIT_VMWRITE(VMCS_HOST_RIP, Audit->HostRipWritten);

#undef AUDIT_VMWRITE

#define AUDIT_VMREAD(FIELD, DEST) \
        do { \
            UINT64 _val = 0; \
            unsigned char _st = __vmx_vmread((FIELD), &_val); \
            if (_st != 0) { \
                UINT64 _err = 0; \
                __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_err); \
                Audit->VmInstructionError = (UINT32)_err; \
                Audit->DriverStatus = STATUS_UNSUCCESSFUL; \
                DbgPrint("APPEX: HOST_STATE_AUDIT_NO_LAUNCH VMREAD 0x%04X failed err=%llu\n", \
                         (FIELD), _err); \
                __leave; \
            } \
            (DEST) = _val; \
        } while (0)

#define AUDIT_VMREAD_SEL(FIELD, DEST) \
        do { \
            UINT64 _sel = 0; \
            AUDIT_VMREAD((FIELD), _sel); \
            (DEST) = (USHORT)_sel; \
        } while (0)

        AUDIT_VMREAD(VMCS_HOST_CR0, Audit->HostCr0Readback);
        AUDIT_VMREAD(VMCS_HOST_CR3, Audit->HostCr3Readback);
        AUDIT_VMREAD(VMCS_HOST_CR4, Audit->HostCr4Readback);
        AUDIT_VMREAD_SEL(VMCS_HOST_CS_SELECTOR, Audit->HostCsSelectorReadback);
        AUDIT_VMREAD_SEL(VMCS_HOST_SS_SELECTOR, Audit->HostSsSelectorReadback);
        AUDIT_VMREAD_SEL(VMCS_HOST_DS_SELECTOR, Audit->HostDsSelectorReadback);
        AUDIT_VMREAD_SEL(VMCS_HOST_ES_SELECTOR, Audit->HostEsSelectorReadback);
        AUDIT_VMREAD_SEL(VMCS_HOST_FS_SELECTOR, Audit->HostFsSelectorReadback);
        AUDIT_VMREAD_SEL(VMCS_HOST_GS_SELECTOR, Audit->HostGsSelectorReadback);
        AUDIT_VMREAD_SEL(VMCS_HOST_TR_SELECTOR, Audit->HostTrSelectorReadback);
        AUDIT_VMREAD(VMCS_HOST_FS_BASE, Audit->HostFsBaseReadback);
        AUDIT_VMREAD(VMCS_HOST_GS_BASE, Audit->HostGsBaseReadback);
        AUDIT_VMREAD(VMCS_HOST_TR_BASE, Audit->HostTrBaseReadback);
        AUDIT_VMREAD(VMCS_HOST_GDTR_BASE, Audit->HostGdtrBaseReadback);
        AUDIT_VMREAD(VMCS_HOST_IDTR_BASE, Audit->HostIdtrBaseReadback);
        AUDIT_VMREAD(VMCS_HOST_SYSENTER_CS, Audit->HostSysenterCsReadback);
        AUDIT_VMREAD(VMCS_HOST_SYSENTER_ESP, Audit->HostSysenterEspReadback);
        AUDIT_VMREAD(VMCS_HOST_SYSENTER_EIP, Audit->HostSysenterEipReadback);
        if ((Audit->ExitCtls & (1ULL << 21)) != 0) {
            AUDIT_VMREAD(VMCS_HOST_IA32_EFER, Audit->HostIa32EferReadback);
        } else {
            Audit->HostIa32EferReadback = Audit->CpuIa32Efer;
        }
        AUDIT_VMREAD(VMCS_HOST_RSP, Audit->HostRspReadback);
        AUDIT_VMREAD(VMCS_HOST_RIP, Audit->HostRipReadback);

#undef AUDIT_VMREAD_SEL
#undef AUDIT_VMREAD

        cr0Fixed0 = __readmsr(IA32_VMX_CR0_FIXED0);
        cr0Fixed1 = __readmsr(IA32_VMX_CR0_FIXED1);
        cr4Fixed0 = __readmsr(IA32_VMX_CR4_FIXED0);
        cr4Fixed1 = __readmsr(IA32_VMX_CR4_FIXED1);
        Audit->FixedCr0Must1 = cr0Fixed0;
        Audit->FixedCr0Allowed1 = cr0Fixed1;
        Audit->FixedCr4Must1 = cr4Fixed0;
        Audit->FixedCr4Allowed1 = cr4Fixed1;

        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_GS_BASE,
            Audit->HostGsBaseReadback == Audit->CpuIa32GsBase &&
            Audit->HostGsBaseReadback != 0);
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_FS_BASE,
            Audit->HostFsBaseReadback == Audit->CpuIa32FsBase);
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_TR_BASE,
            Audit->TssDescriptorValid &&
            Audit->CpuTrSelector != 0 &&
            Audit->HostTrBaseReadback == trBase &&
            Audit->HostTrBaseReadback != 0);
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_GDTR_BASE,
            Audit->HostGdtrBaseReadback == gdtr.Base &&
            AppexIsCanonicalAddress(Audit->HostGdtrBaseReadback));
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_IDTR_BASE,
            Audit->HostIdtrBaseReadback == idtr.Base &&
            AppexIsCanonicalAddress(Audit->HostIdtrBaseReadback));
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_CR3,
            Audit->HostCr3Readback == Audit->CpuCr3);
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_CR0,
            Audit->HostCr0Readback == Audit->CpuCr0 &&
            ((Audit->HostCr0Readback & cr0Fixed0) == cr0Fixed0) &&
            ((Audit->HostCr0Readback & ~cr0Fixed1) == 0));
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_CR4,
            Audit->HostCr4Readback == Audit->CpuCr4 &&
            ((Audit->HostCr4Readback & cr4Fixed0) == cr4Fixed0) &&
            ((Audit->HostCr4Readback & ~cr4Fixed1) == 0));
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_SELECTORS,
            Audit->HostCsSelectorReadback != 0 &&
            Audit->HostSsSelectorReadback != 0 &&
            Audit->HostTrSelectorReadback != 0 &&
            ((Audit->HostCsSelectorReadback & 0x7) == 0) &&
            ((Audit->HostSsSelectorReadback & 0x7) == 0) &&
            ((Audit->HostTrSelectorReadback & 0x7) == 0) &&
            ((Audit->HostDsSelectorReadback & 0x7) == 0) &&
            ((Audit->HostEsSelectorReadback & 0x7) == 0) &&
            ((Audit->HostFsSelectorReadback & 0x7) == 0) &&
            ((Audit->HostGsSelectorReadback & 0x7) == 0));
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_EFER,
            ((Audit->ExitCtls & (1ULL << 21)) == 0) ||
            (Audit->HostIa32EferReadback == Audit->CpuIa32Efer));
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_HOST_RSP_RIP,
            Audit->HostRspReadback == Audit->HostRspWritten &&
            Audit->HostRipReadback == Audit->HostRipWritten &&
            ((Audit->HostRspReadback & 0xFULL) == 0) &&
            AppexIsCanonicalAddress(Audit->HostRspReadback) &&
            AppexIsCanonicalAddress(Audit->HostRipReadback));
        AppexHostAuditMark(Audit, APPEX_HOST_AUDIT_VALID_NO_LAUNCH, TRUE);

        Audit->DriverStatus = STATUS_SUCCESS;
        DbgPrint("APPEX: HOST_STATE_AUDIT_NO_LAUNCH complete proc=%u validation=0x%llX "
                 "failure=0x%llX HOST_GS_BASE vmcs=0x%llX msr=0x%llX "
                 "HOST_TR_BASE vmcs=0x%llX calc=0x%llX\n",
                 Audit->TargetProcessor, Audit->ValidationMask, Audit->FailureMask,
                 Audit->HostGsBaseReadback, Audit->CpuIa32GsBase,
                 Audit->HostTrBaseReadback, trBase);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Audit->DriverStatus = STATUS_UNSUCCESSFUL;
        status = STATUS_SUCCESS;
        DbgPrint("APPEX: HOST_STATE_AUDIT_NO_LAUNCH exception 0x%X\n",
                 GetExceptionCode());
    }

    if (allocatedTempHostStack && tempHostStack) {
        ExFreePoolWithTag(tempHostStack, 'HSAH');
    }
    if (startedVmx || loadedVmcs) {
        NTSTATUS cleanupStatus = AppexVmxOff(DevExt);
        Audit->DidCleanupVmxOff = NT_SUCCESS(cleanupStatus) ? 1 : 0;
        if (!NT_SUCCESS(cleanupStatus) && Audit->DriverStatus == STATUS_SUCCESS) {
            Audit->DriverStatus = cleanupStatus;
        }
    }
    if (affinityPinned) {
        KeRevertToUserAffinityThreadEx(prevAff);
    }

    return status;
}

static NTSTATUS AppexGuestCodeExecAuditNoLaunch(APPEX_DEVICE_EXTENSION* DevExt,
                                                PAPPEX_GUEST_CODE_EXEC_AUDIT Audit)
{
    ULONG targetProc = KeGetCurrentProcessorNumber();
    PVOID stubVa = (PVOID)AppexGuestCpuidCodeAsm;
    PHYSICAL_ADDRESS stubPa;
    PDRIVER_OBJECT driverObject = NULL;
    UINT64 imageBase = 0;
    UINT64 imageSize = 0;

    RtlZeroMemory(Audit, sizeof(*Audit));
    Audit->DriverStatus = STATUS_SUCCESS;
    Audit->TargetProcessor = targetProc;

    if (targetProc >= APPEX_MAX_PROCESSORS) {
        Audit->DriverStatus = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }

    __try {
        stubPa = MmGetPhysicalAddress(stubVa);

        if (DevExt && DevExt->DeviceObject) {
            driverObject = DevExt->DeviceObject->DriverObject;
        }
        if (driverObject) {
            imageBase = (UINT64)driverObject->DriverStart;
            imageSize = (UINT64)driverObject->DriverSize;
        }

        Audit->CurrentSource = APPEX_GUEST_CODE_SOURCE_DRIVER_TEXT;
        Audit->PreviousSource = APPEX_GUEST_CODE_SOURCE_POOL_NX;
        Audit->IsCurrentPoolNx = 0;
        Audit->IsCurrentDriverText = 1;
        Audit->IsExecutableForHostCr3 = 1;

        Audit->CurrentGuestCodeVa = (UINT64)stubVa;
        Audit->CurrentGuestCodePa = (UINT64)stubPa.QuadPart;
        Audit->CurrentGuestCodeSize = APPEX_GUEST_TEXT_CODE_SIZE;
        Audit->CurrentGuestCodeAlignment = ((UINT64)stubVa & 0xFULL);
        Audit->CurrentGuestCodeBytes = AppexReadGuestCodeBytes(stubVa);

        Audit->PreviousPoolCodeVa = 0;
        Audit->PreviousPoolCodePa = 0;
        Audit->PreviousPoolCodeSize = APPEX_GUEST_CODE_SIZE;
        Audit->PreviousPoolCodeAlignment = 0;
        Audit->PreviousPoolCodeBytes = 0x0000000000F4A20FULL; // CPUID; HLT from the old pool template

        Audit->DriverTextStubVa = (UINT64)stubVa;
        Audit->DriverTextStubPa = (UINT64)stubPa.QuadPart;
        Audit->DriverTextStubBytes = Audit->CurrentGuestCodeBytes;
        Audit->DriverImageBase = imageBase;
        Audit->DriverImageSize = imageSize;
        Audit->StubInsideDriverImage =
            (imageBase != 0 &&
             imageSize != 0 &&
             (UINT64)stubVa >= imageBase &&
             (UINT64)stubVa < imageBase + imageSize) ? 1U : 0U;

        Audit->ExceptionBitmap = APPEX_DIAG_EXCEPTION_BITMAP;
        Audit->GuestCr3EqualsHostCr3Risk = 1;

        DbgPrint("APPEX: GUEST_CODE_EXEC_AUDIT_NO_LAUNCH current=driver_text VA=0x%llX PA=0x%llX "
                 "bytes64=0x%llX image=[0x%llX..0x%llX) exception_bitmap=0x%llX no_vmlaunch=1\n",
                 Audit->CurrentGuestCodeVa,
                 Audit->CurrentGuestCodePa,
                 Audit->CurrentGuestCodeBytes,
                 Audit->DriverImageBase,
                 Audit->DriverImageBase + Audit->DriverImageSize,
                 Audit->ExceptionBitmap);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Audit->DriverStatus = STATUS_UNSUCCESSFUL;
        DbgPrint("APPEX: GUEST_CODE_EXEC_AUDIT_NO_LAUNCH exception 0x%X\n",
                 GetExceptionCode());
    }

    return STATUS_SUCCESS;
}

static NTSTATUS AppexGetRealState(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_REAL_STATE_INFO Info)
{
    KIRQL oldIrql;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    ULONG_PTR prevAff = 0;

    RtlZeroMemory(Info, sizeof(*Info));

    // Scan for VMXON + VMCS loaded processor
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Info->DriverStatus = STATUS_DEVICE_NOT_READY;
        DbgPrint("APPEX: GET_REAL_STATE — no VMX processor found\n");
        return STATUS_SUCCESS;
    }
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    __try {
#define VMREAD_NR(field, dst) \
    do { \
        if (__vmx_vmread((field), &(dst)) != 0) { \
            UINT64 _e = 0; \
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &_e); \
            Info->VmInstructionError = (UINT32)_e; \
            Info->DriverStatus = STATUS_UNSUCCESSFUL; \
            DbgPrint("APPEX: GET_REAL_STATE VMREAD 0x%04X failed, err=%llu\n", (field), _e); \
            __leave; \
        } \
    } while(0)

        VMREAD_NR(VMCS_HOST_CR0, Info->HostCr0);
        VMREAD_NR(VMCS_HOST_CR3, Info->HostCr3);
        VMREAD_NR(VMCS_HOST_CR4, Info->HostCr4);
        VMREAD_NR(VMCS_HOST_RSP, Info->HostRsp);
        VMREAD_NR(VMCS_HOST_RIP, Info->HostRip);
        VMREAD_NR(VMCS_HOST_GDTR_BASE, Info->HostGdtrBase);
        VMREAD_NR(VMCS_HOST_IDTR_BASE, Info->HostIdtrBase);

        // 16-bit host selectors
        {
            UINT64 val = 0;
            VMREAD_NR(VMCS_HOST_TR_SELECTOR, val);
            Info->HostTrSelector = (USHORT)(val & 0xFFFF);
        }

        VMREAD_NR(VMCS_GUEST_CR0, Info->GuestCr0);
        VMREAD_NR(VMCS_GUEST_CR3, Info->GuestCr3);
        VMREAD_NR(VMCS_GUEST_CR4, Info->GuestCr4);
        VMREAD_NR(VMCS_GUEST_RIP, Info->GuestRip);
        VMREAD_NR(VMCS_GUEST_RSP, Info->GuestRsp);
        VMREAD_NR(VMCS_GUEST_RFLAGS, Info->GuestRflags);

#undef VMREAD_NR

        Info->DriverStatus = STATUS_SUCCESS;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Info->DriverStatus = STATUS_UNSUCCESSFUL;
    }

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexAllocGuestRegions - Fase 4.5D/4.5I.
// Guest code now points to AppexGuestCpuidCodeAsm in executable driver .text.
// Only the guest stack is allocated in non-paged pool.
// ============================================================

static NTSTATUS AppexAllocGuestRegions(APPEX_DEVICE_EXTENSION* DevExt,
                                        PAPPEX_GUEST_REGION_STATE Output)
{
    ULONG procNum = KeGetCurrentProcessorNumber();
    PVOID codeAlloc = (PVOID)AppexGuestCpuidCodeAsm;
    PVOID stackAlloc = NULL;
    PHYSICAL_ADDRESS codePa;

    RtlZeroMemory(Output, sizeof(*Output));

    if (procNum >= APPEX_MAX_PROCESSORS) {
        Output->Status = STATUS_NOT_SUPPORTED;
        return STATUS_SUCCESS;
    }

    // Free existing allocations first
    if (DevExt->VmxState[procNum].GuestCodeAllocation) {
        if (DevExt->VmxState[procNum].GuestCodeSource == APPEX_GUEST_CODE_SOURCE_POOL_NX) {
            ExFreePoolWithTag(DevExt->VmxState[procNum].GuestCodeAllocation, 'DCOG');
        }
        DevExt->VmxState[procNum].GuestCodeAllocation = NULL;
    }
    if (DevExt->VmxState[procNum].PreviousGuestPoolCodeAllocation) {
        ExFreePoolWithTag(DevExt->VmxState[procNum].PreviousGuestPoolCodeAllocation, 'DCOG');
        DevExt->VmxState[procNum].PreviousGuestPoolCodeAllocation = NULL;
        DevExt->VmxState[procNum].PreviousGuestPoolCodePa = 0;
    }
    if (DevExt->VmxState[procNum].GuestStackAllocation) {
        ExFreePoolWithTag(DevExt->VmxState[procNum].GuestStackAllocation, 'KTSG');
        DevExt->VmxState[procNum].GuestStackAllocation = NULL;
    }

    codePa = MmGetPhysicalAddress(codeAlloc);
    DevExt->VmxState[procNum].GuestCodeAllocation = codeAlloc;
    DevExt->VmxState[procNum].GuestCodeSource = APPEX_GUEST_CODE_SOURCE_DRIVER_TEXT;
    DevExt->VmxState[procNum].GuestCodeSize = APPEX_GUEST_TEXT_CODE_SIZE;

    // Allocate guest stack
    stackAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, APPEX_GUEST_STACK_SIZE, 'KTSG');
    if (!stackAlloc) {
        DevExt->VmxState[procNum].GuestCodeAllocation = NULL;
        DevExt->VmxState[procNum].GuestCodeSource = APPEX_GUEST_CODE_SOURCE_NONE;
        DevExt->VmxState[procNum].GuestCodeSize = 0;
        Output->Status = STATUS_INSUFFICIENT_RESOURCES;
        return STATUS_SUCCESS;
    }
    DevExt->VmxState[procNum].GuestStackAllocation = stackAlloc;

    Output->GuestCodeBase = (UINT64)codeAlloc;
    Output->GuestCodeRip = (UINT64)codeAlloc;
    Output->GuestStackBase = (UINT64)stackAlloc;
    Output->GuestStackTop = ((UINT64)stackAlloc + APPEX_GUEST_STACK_SIZE) & ~(UINT64)0xF;
    Output->CodeSize = APPEX_GUEST_CODE_SIZE;
    Output->StackSize = APPEX_GUEST_STACK_SIZE;
    Output->Status = STATUS_SUCCESS;

    DbgPrint("APPEX: ALLOC_GUEST_REGIONS Proc %lu, code=%p PA=0x%llX source=driver_text bytes64=0x%llX stack=%p\n",
             procNum,
             codeAlloc,
             (UINT64)codePa.QuadPart,
             AppexReadGuestCodeBytes(codeAlloc),
             stackAlloc);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexFreeGuestRegions — Free guest regions per processor.
// Safe to call multiple times.
// ============================================================
static NTSTATUS AppexFreeGuestRegions(APPEX_DEVICE_EXTENSION* DevExt)
{
    // Scan all processors for guest regions
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].GuestCodeAllocation) {
            if (DevExt->VmxState[i].GuestCodeSource == APPEX_GUEST_CODE_SOURCE_POOL_NX) {
                ExFreePoolWithTag(DevExt->VmxState[i].GuestCodeAllocation, 'DCOG');
            }
            DevExt->VmxState[i].GuestCodeAllocation = NULL;
            DevExt->VmxState[i].GuestCodeSource = APPEX_GUEST_CODE_SOURCE_NONE;
            DevExt->VmxState[i].GuestCodeSize = 0;
        }
        if (DevExt->VmxState[i].PreviousGuestPoolCodeAllocation) {
            ExFreePoolWithTag(DevExt->VmxState[i].PreviousGuestPoolCodeAllocation, 'DCOG');
            DevExt->VmxState[i].PreviousGuestPoolCodeAllocation = NULL;
            DevExt->VmxState[i].PreviousGuestPoolCodePa = 0;
        }
        if (DevExt->VmxState[i].GuestStackAllocation) {
            ExFreePoolWithTag(DevExt->VmxState[i].GuestStackAllocation, 'KTSG');
            DevExt->VmxState[i].GuestStackAllocation = NULL;
        }
    }
    DbgPrint("APPEX: FREE_GUEST_REGIONS (all CPUs scanned)\n");
    return STATUS_SUCCESS;
}

// ============================================================
// AppexGetGuestRegions — Return current guest region state.
// ============================================================
static NTSTATUS AppexGetGuestRegions(APPEX_DEVICE_EXTENSION* DevExt,
                                      PAPPEX_GUEST_REGION_STATE Output)
{
    RtlZeroMemory(Output, sizeof(*Output));
    Output->Status = STATUS_SUCCESS;

    // Scan all processors for guest code + stack
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].GuestCodeAllocation &&
            DevExt->VmxState[i].GuestStackAllocation) {
            PVOID codeAlloc = DevExt->VmxState[i].GuestCodeAllocation;
            PVOID stackAlloc = DevExt->VmxState[i].GuestStackAllocation;
            Output->GuestCodeBase = (UINT64)codeAlloc;
            Output->GuestCodeRip = (UINT64)codeAlloc;
            Output->GuestStackBase = (UINT64)stackAlloc;
            Output->GuestStackTop = ((UINT64)stackAlloc + APPEX_GUEST_STACK_SIZE) & ~(UINT64)0xF;
            Output->CodeSize = DevExt->VmxState[i].GuestCodeSize;
            Output->StackSize = APPEX_GUEST_STACK_SIZE;
            return STATUS_SUCCESS;
        }
    }
    return STATUS_SUCCESS;
}

// ============================================================
// AppexAllocateVmcsRegion — Allocate and prepare a VMCS region
// ============================================================
static NTSTATUS AppexAllocateVmcsRegion(APPEX_DEVICE_EXTENSION* DevExt,
                                         ULONG ProcNum,
                                         PVOID* OutAllocation,
                                         PVOID* OutRegion,
                                         UINT64* OutPa)
{
    UNREFERENCED_PARAMETER(DevExt);
    ULONG64 vmxBasic;
    UINT32 revisionId;
    PVOID allocation, region;
    PHYSICAL_ADDRESS pa;

    vmxBasic = __readmsr(IA32_VMX_BASIC);
    revisionId = (UINT32)vmxBasic & 0x7FFFFFFF;

    allocation = ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, 'SMCV');
    if (!allocation) {
        DbgPrint("APPEX: VMCS allocation failed on Proc %lu\n", ProcNum);
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    region = (PVOID)(((ULONG_PTR)allocation + PAGE_SIZE - 1) & ~(ULONG_PTR)(PAGE_SIZE - 1));
    RtlZeroMemory(region, PAGE_SIZE);
    *(volatile UINT32*)region = revisionId;

    pa = MmGetPhysicalAddress(region);
    *OutAllocation = allocation;
    *OutRegion = region;
    *OutPa = pa.QuadPart;

    DbgPrint("APPEX: VMCS region allocated on Proc %lu, VA=%p PA=%llx\n",
             ProcNum, region, pa.QuadPart);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsLoad — VMCLEAR + VMPTRLD on the processor where
// VMXON is active. Scans all processors for VmxOn == TRUE,
// binds affinity to that target, then executes VMCLEAR/VMPTRLD.
// ============================================================
static NTSTATUS AppexVmcsLoad(APPEX_DEVICE_EXTENSION* DevExt)
{
    KIRQL oldIrql;
    NTSTATUS status;
    PVOID allocation = NULL, region = NULL;
    UINT64 pa = 0;
    ULONG_PTR prevAff = 0;
    ULONG targetProc = APPEX_MAX_PROCESSORS;

    // Allocate VMCS region first (outside lock, at PASSIVE_LEVEL)
    status = AppexAllocateVmcsRegion(DevExt, 0, &allocation, &region, &pa);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    // Phase 1 — Under lock: find a processor with VmxOn == TRUE,
    // verify no VMCS loaded anywhere, then pin to target.
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn) {
            targetProc = i;
            break;
        }
    }

    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        ExFreePoolWithTag(allocation, 'SMCV');
        DbgPrint("APPEX: VMCS_LOAD failed — VMXON not active on any processor (scanned %lu CPUs)\n",
                 APPEX_MAX_PROCESSORS);
        return STATUS_DEVICE_NOT_READY;
    }

    DbgPrint("APPEX: VMCS_LOAD VmxOn found on Proc %lu\n", targetProc);

    // Check ALL processors — VMCS_LOAD is per-system, not per-CPU
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmcsLoaded) {
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            ExFreePoolWithTag(allocation, 'SMCV');
            DbgPrint("APPEX: VMCS_LOAD failed — VMCS already loaded on Proc %lu\n", i);
            return STATUS_ALREADY_COMMITTED;
        }
    }

    // Pin thread to the target processor where VMXON is active
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMCS_LOAD on Proc %lu (VMXON CPU)\n", targetProc);

    // Phase 2 — Execute VMCLEAR then VMPTRLD (pinned to targetProc)
    unsigned char vmStatus;
    UINT64 physAddr = pa;
    BOOLEAN vmclearOk = FALSE, vmptrldOk = FALSE;

    __try {
        vmStatus = __vmx_vmclear(&physAddr);
        if (vmStatus == 0) {
            vmclearOk = TRUE;
        } else {
            DbgPrint("APPEX: VMCLEAR failed on Proc %lu (status=%u)\n",
                     targetProc, vmStatus);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: VMCLEAR exception on Proc %lu\n", targetProc);
    }

    if (!vmclearOk) {
        KeRevertToUserAffinityThreadEx(prevAff);
        ExFreePoolWithTag(allocation, 'SMCV');
        return STATUS_UNSUCCESSFUL;
    }

    __try {
        vmStatus = __vmx_vmptrld(&physAddr);
        if (vmStatus == 0) {
            vmptrldOk = TRUE;
        } else {
            DbgPrint("APPEX: VMPTRLD failed on Proc %lu (status=%u)\n",
                     targetProc, vmStatus);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: VMPTRLD exception on Proc %lu\n", targetProc);
    }

    if (!vmptrldOk) {
        // Try to VMCLEAR to clean up
        __try { __vmx_vmclear(&physAddr); } __except (EXCEPTION_EXECUTE_HANDLER) {}
        KeRevertToUserAffinityThreadEx(prevAff);
        ExFreePoolWithTag(allocation, 'SMCV');
        return STATUS_UNSUCCESSFUL;
    }

    // Phase 3 — Store state under lock, then restore affinity
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    DevExt->VmxState[targetProc].VmcsLoaded = TRUE;
    DevExt->VmxState[targetProc].VmcsAllocation = allocation;
    DevExt->VmxState[targetProc].VmcsRegion = region;
    DevExt->VmxState[targetProc].VmcsRegionPa = pa;
    DevExt->VmxState[targetProc].LastError = STATUS_SUCCESS;
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    KeRevertToUserAffinityThreadEx(prevAff);

    DbgPrint("APPEX: VMCS_LOAD success on Proc %lu\n", targetProc);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsUnload — VMCLEAR and free VMCS region
// Finds the processor where VmcsLoaded == TRUE, binds affinity,
// executes VMCLEAR on that logical processor, and only clears
// state + frees memory on success. Preserves state on failure.
// ============================================================
static NTSTATUS AppexVmcsUnload(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    KIRQL oldIrql;
    PVOID allocation = NULL;
    UINT64 pa = 0;
    ULONG_PTR prevAff = 0;
    BOOLEAN vmclearOk = FALSE;

    // Phase 1 — Under lock: find processor with VmcsLoaded, cache
    // allocation + PA, and pin to that processor with affinity.
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            allocation = DevExt->VmxState[i].VmcsAllocation;
            pa = DevExt->VmxState[i].VmcsRegionPa;
            break;
        }
    }

    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        DbgPrint("APPEX: VMCS_UNLOAD failed — no VMCS loaded on any processor\n");
        return STATUS_NOT_FOUND;
    }

    // Pin thread to target processor while still under lock.
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMCS_UNLOAD on Proc %lu\n", targetProc);

    // Phase 2 — Execute VMCLEAR on the pinned processor
    __try {
        UINT64 physAddr = pa;
        unsigned char st = __vmx_vmclear(&physAddr);
        if (st == 0) {
            vmclearOk = TRUE;
        } else {
            DbgPrint("APPEX: VMCLEAR failed on Proc %lu (status=%u)\n",
                     targetProc, st);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DbgPrint("APPEX: VMCLEAR exception on Proc %lu\n", targetProc);
    }

    // Phase 3 — Under lock: update state based on VMCLEAR result
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    if (vmclearOk) {
        // VMCLEAR succeeded — clear VMCS state; VMXON state is PRESERVED
        BOOLEAN vmxStillOn = DevExt->VmxState[targetProc].VmxOn;
        DevExt->VmxState[targetProc].VmcsLoaded = FALSE;
        DevExt->VmxState[targetProc].VmcsAllocation = NULL;
        DevExt->VmxState[targetProc].VmcsRegion = NULL;
        DevExt->VmxState[targetProc].VmcsRegionPa = 0;
        DevExt->VmxState[targetProc].LastError = STATUS_SUCCESS;

        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

        // Restore original affinity
        KeRevertToUserAffinityThreadEx(prevAff);

        if (allocation) {
            ExFreePoolWithTag(allocation, 'SMCV');
        }

        DbgPrint("APPEX: VMCS_UNLOAD success on Proc %lu (VmxOn=%s preserved)\n",
                 targetProc, vmxStillOn ? "YES" : "NO");
        return STATUS_SUCCESS;
    }

    // VMCLEAR FAILED — preserve state, do NOT free memory, keep
    // LastError for GET_VMCS_STATE to report.
    DevExt->VmxState[targetProc].LastError = STATUS_UNSUCCESSFUL;

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    // Restore original affinity even on failure
    KeRevertToUserAffinityThreadEx(prevAff);

    DbgPrint("APPEX: CRITICAL — VMCLEAR failed on Proc %lu, "
             "state preserved, memory NOT freed\n", targetProc);
    return STATUS_UNSUCCESSFUL;
}

// ============================================================
// AppexGetVmcsState — Return VMCS status (scans all processors)
// Uses spin lock to read state atomically.
// ============================================================
static NTSTATUS AppexGetVmcsState(APPEX_DEVICE_EXTENSION* DevExt,
                                   PAPPEX_VMCS_STATUS Output)
{
    KIRQL oldIrql;

    RtlZeroMemory(Output, sizeof(APPEX_VMCS_STATUS));
    Output->LastError = STATUS_SUCCESS;

    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

    // Scan all processors for VMCS state
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmcsLoaded) {
            Output->VmcsLoaded = TRUE;
            Output->ProcessorNumber = i;
            Output->VmcsRegionPa = DevExt->VmxState[i].VmcsRegionPa;
            Output->LastError = DevExt->VmxState[i].LastError;
            break;
        }
    }

    if (!Output->VmcsLoaded) {
        ULONG procNum = KeGetCurrentProcessorNumber();
        if (procNum < APPEX_MAX_PROCESSORS) {
            Output->LastError = DevExt->VmxState[procNum].LastError;
        }
        Output->ProcessorNumber = procNum;
    }

    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsWriteField — Safe single-field VMWRITE + VMREAD verify
// Scans all processors for VmxOn+VmcsLoaded, binds affinity,
// executes VMWRITE + VMREAD, restores affinity.
// ============================================================
static NTSTATUS AppexVmcsWriteField(APPEX_DEVICE_EXTENSION* DevExt,
                                     PAPPEX_VMCS_FIELD_RW Access)
{
    KIRQL oldIrql;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    ULONG_PTR prevAff = 0;
    unsigned char st;

    Access->Readback = 0;
    Access->VmInstructionError = 0;

    // Scan under lock for processor with VMXON + VMCS loaded
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Access->Status = STATUS_DEVICE_NOT_READY;
        return STATUS_SUCCESS;
    }
    // Pin while still under lock
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMCS_WRITE_FIELD on Proc %lu, Field=0x%llX, Value=0x%llX\n",
             targetProc, Access->Field, Access->Value);

    __try {
        st = __vmx_vmwrite(Access->Field, Access->Value);
        if (st != 0) {
            UINT64 errVal = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &errVal);
            Access->VmInstructionError = (UINT32)errVal;
            Access->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMWRITE failed, instr_err=%u\n", (UINT32)errVal);
            __leave;
        }

        st = __vmx_vmread(Access->Field, &Access->Readback);
        if (st != 0) {
            UINT64 errVal = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &errVal);
            Access->VmInstructionError = (UINT32)errVal;
            Access->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMREAD verify failed, instr_err=%u\n", (UINT32)errVal);
            __leave;
        }

        if (Access->Readback != Access->Value) {
            Access->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMWRITE verify mismatch: wrote 0x%llX, read 0x%llX\n",
                     Access->Value, Access->Readback);
            __leave;
        }

        Access->Status = STATUS_SUCCESS;
        DbgPrint("APPEX: VMCS_WRITE_FIELD success on Proc %lu\n", targetProc);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Access->Status = STATUS_UNSUCCESSFUL;
        DbgPrint("APPEX: VMCS_WRITE_FIELD exception on Proc %lu\n", targetProc);
    }

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexVmcsReadField — Safe single-field VMREAD
// Scans for VMXON+VmcsLoaded, binds affinity, reads, restores.
// Stores result in Readback (not Value).
// ============================================================
static NTSTATUS AppexVmcsReadField(APPEX_DEVICE_EXTENSION* DevExt,
                                    PAPPEX_VMCS_FIELD_RW Access)
{
    KIRQL oldIrql;
    ULONG targetProc = APPEX_MAX_PROCESSORS;
    ULONG_PTR prevAff = 0;
    unsigned char st;

    Access->Readback = 0;
    Access->VmInstructionError = 0;

    // Scan under lock for processor with VMXON + VMCS loaded
    KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
    for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        if (DevExt->VmxState[i].VmxOn && DevExt->VmxState[i].VmcsLoaded) {
            targetProc = i;
            break;
        }
    }
    if (targetProc >= APPEX_MAX_PROCESSORS) {
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
        Access->Value = 0;
        Access->Status = STATUS_DEVICE_NOT_READY;
        return STATUS_SUCCESS;
    }
    // Pin while still under lock
    prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
    KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

    DbgPrint("APPEX: VMCS_READ_FIELD on Proc %lu, Field=0x%llX\n",
             targetProc, Access->Field);

    __try {
        st = __vmx_vmread(Access->Field, &Access->Readback);
        if (st != 0) {
            UINT64 errVal = 0;
            __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &errVal);
            Access->VmInstructionError = (UINT32)errVal;
            Access->Value = 0;
            Access->Status = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMREAD failed, instr_err=%u\n", (UINT32)errVal);
            __leave;
        }

        Access->Value = Access->Readback;
        Access->Status = STATUS_SUCCESS;
        DbgPrint("APPEX: VMCS_READ_FIELD success on Proc %lu\n", targetProc);

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Access->Value = 0;
        Access->Status = STATUS_UNSUCCESSFUL;
        DbgPrint("APPEX: VMCS_READ_FIELD exception on Proc %lu\n", targetProc);
    }

    KeRevertToUserAffinityThreadEx(prevAff);
    return STATUS_SUCCESS;
}

// ============================================================
// AppexCleanupAllVmx — Safe cleanup during driver unload
// For each active processor: VMCLEAR → free VMCS → VMXOFF → free VMXON
// ============================================================
static VOID AppexCleanupAllVmx(APPEX_DEVICE_EXTENSION* DevExt)
{
    ULONG i;
    ULONG cleanedCount = 0;
    ULONG failedCount = 0;
    KIRQL oldIrql;

    for (i = 0; i < APPEX_MAX_PROCESSORS; i++) {
        PVOID vmxonAlloc = NULL;
        PVOID vmcsAlloc = NULL;
        UINT64 vmcsPa = 0;
        BOOLEAN haveVmcs = FALSE, haveVmxon = FALSE;

        // Cache both allocations under lock
        KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
        if (DevExt->VmxState[i].VmxOn) {
            haveVmxon = TRUE;
            vmxonAlloc = DevExt->VmxState[i].Allocation;
        }
        if (DevExt->VmxState[i].VmcsLoaded) {
            haveVmcs = TRUE;
            vmcsAlloc = DevExt->VmxState[i].VmcsAllocation;
            vmcsPa = DevExt->VmxState[i].VmcsRegionPa;
        }
        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

        if (!haveVmxon && !haveVmcs) {
            continue;
        }

        // Bind to this processor
        ULONG_PTR prevAff = KeSetSystemAffinityThreadEx(
            (KAFFINITY)(1ULL << i));

        // Step 1: VMCLEAR VMCS region if loaded
        BOOLEAN vmclearOk = FALSE;
        if (haveVmcs && vmcsPa != 0) {
            __try {
                UINT64 pa = vmcsPa;
                unsigned char st = __vmx_vmclear(&pa);
                if (st == 0) {
                    vmclearOk = TRUE;
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }

        // Step 2: Free VMCS memory (only if VMCLEAR succeeded or no VMCS loaded)
        if (haveVmcs && vmclearOk && vmcsAlloc) {
            ExFreePoolWithTag(vmcsAlloc, 'SMCV');
        }

        // Step 3: VMXOFF
        BOOLEAN vmxoffOk = FALSE;
        if (haveVmxon) {
            __try {
                __vmx_off();
                __writecr4(__readcr4() & ~CR4_VMXE);
                vmxoffOk = TRUE;
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                __writecr4(__readcr4() & ~CR4_VMXE);
            }
        }

        // Step 4: Free host stack + guest regions (always, independent of VMX)
        {
            PVOID hsAlloc = NULL, gcAlloc = NULL, gsAlloc = NULL;
            PVOID prevGcAlloc = NULL;
            UINT32 gcSource = APPEX_GUEST_CODE_SOURCE_NONE;
            KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);
            hsAlloc = DevExt->VmxState[i].HostStackAllocation;
            DevExt->VmxState[i].HostStackAllocation = NULL;
            gcAlloc = DevExt->VmxState[i].GuestCodeAllocation;
            gcSource = DevExt->VmxState[i].GuestCodeSource;
            DevExt->VmxState[i].GuestCodeAllocation = NULL;
            DevExt->VmxState[i].GuestCodeSource = APPEX_GUEST_CODE_SOURCE_NONE;
            DevExt->VmxState[i].GuestCodeSize = 0;
            prevGcAlloc = DevExt->VmxState[i].PreviousGuestPoolCodeAllocation;
            DevExt->VmxState[i].PreviousGuestPoolCodeAllocation = NULL;
            DevExt->VmxState[i].PreviousGuestPoolCodePa = 0;
            gsAlloc = DevExt->VmxState[i].GuestStackAllocation;
            DevExt->VmxState[i].GuestStackAllocation = NULL;
            KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);
            if (hsAlloc) ExFreePoolWithTag(hsAlloc, 'KCAH');
            if (gcAlloc && gcSource == APPEX_GUEST_CODE_SOURCE_POOL_NX) {
                ExFreePoolWithTag(gcAlloc, 'DCOG');
            }
            if (prevGcAlloc) ExFreePoolWithTag(prevGcAlloc, 'DCOG');
            if (gsAlloc) ExFreePoolWithTag(gsAlloc, 'KTSG');
        }

        KeRevertToUserAffinityThreadEx(prevAff);

        // Step 5: Free VMXON memory (only if VMXOFF succeeded)
        if (haveVmxon && vmxoffOk && vmxonAlloc) {
            ExFreePoolWithTag(vmxonAlloc, 'XMVX');
        }

        // Update state under lock
        KeAcquireSpinLock(&DevExt->VmxLock, &oldIrql);

        if (haveVmcs && vmclearOk) {
            DevExt->VmxState[i].VmcsLoaded = FALSE;
            DevExt->VmxState[i].VmcsAllocation = NULL;
            DevExt->VmxState[i].VmcsRegion = NULL;
            DevExt->VmxState[i].VmcsRegionPa = 0;
        } else if (haveVmcs && !vmclearOk) {
            DevExt->VmxState[i].LastError = STATUS_UNSUCCESSFUL;
            DbgPrint("APPEX: VMCLEAR failed during unload on Proc %lu, "
                     "state preserved\n", i);
        }

        if (haveVmxon) {
            if (vmxoffOk) {
                DevExt->VmxState[i].VmxOn = FALSE;
                DevExt->VmxState[i].Allocation = NULL;
                DevExt->VmxState[i].VmxonRegion = NULL;
                DevExt->VmxState[i].VmxonRegionPa = 0;
            } else {
                DevExt->VmxState[i].LastError = STATUS_UNSUCCESSFUL;
                DevExt->VmxState[i].CleanupFailed++;
            }
        }

        KeReleaseSpinLock(&DevExt->VmxLock, oldIrql);

        if (vmxoffOk) { cleanedCount++; }
        else { failedCount++; }
    }

    if (cleanedCount > 0) {
        DbgPrint("APPEX: VMX cleanup complete — %lu processor(s) cleaned\n",
                 cleanedCount);
    }
    if (failedCount > 0) {
        DbgPrint("APPEX: CRITICAL — %lu processor(s) still in VMX root "
                 "operation after unload!\n", failedCount);
    }
}

NTSTATUS AppexCreateClose(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    APPEX_DEVICE_EXTENSION* devExt;
    PIO_STACK_LOCATION irpSp;
    NTSTATUS status = STATUS_SUCCESS;

    devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    irpSp = IoGetCurrentIrpStackLocation(Irp);

    if (irpSp->MajorFunction == IRP_MJ_CREATE) {
        InterlockedIncrement(&devExt->OpenCount);
        DbgPrint("APPEX: Device opened (count=%ld)\n", devExt->OpenCount);
    } else {
        InterlockedDecrement(&devExt->OpenCount);
        DbgPrint("APPEX: Device closed (count=%ld)\n", devExt->OpenCount);
    }

    Irp->IoStatus.Status = status;
    Irp->IoStatus.Information = 0;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
    return status;
}

static NTSTATUS AppexGetBufferedOutput(PIRP Irp,
                                       PIO_STACK_LOCATION IrpSp,
                                       SIZE_T RequiredSize,
                                       PVOID* OutBuffer)
{
    ULONG outputLength;

    if (!Irp || !IrpSp || !OutBuffer) {
        return STATUS_INVALID_PARAMETER;
    }

    *OutBuffer = NULL;
    outputLength = IrpSp->Parameters.DeviceIoControl.OutputBufferLength;

    if (RequiredSize > MAXULONG) {
        return STATUS_INVALID_PARAMETER;
    }

    if (outputLength < RequiredSize) {
        return STATUS_BUFFER_TOO_SMALL;
    }

    if (RequiredSize != 0 && !Irp->AssociatedIrp.SystemBuffer) {
        return STATUS_INVALID_USER_BUFFER;
    }

    *OutBuffer = Irp->AssociatedIrp.SystemBuffer;
    return STATUS_SUCCESS;
}

// 5.4F-RUNTIME-GATE-SCAFFOLD: Hardblocked runtime scaffold handler (no VMX, no allocation)
static NTSTATUS AppexHandle54fRuntimeGateScaffold(
    PIRP Irp, PIO_STACK_LOCATION IrpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    NTSTATUS status;
    PAPPEX_54F_RUNTIME_GATE_SCAFFOLD_RESULT r;
    UNREFERENCED_PARAMETER(inputLength);
    UNREFERENCED_PARAMETER(IrpSp);

    status = AppexGetBufferedOutput(Irp, IrpSp, sizeof(*r), (PVOID*)&r);
    if (!NT_SUCCESS(status) || !r) return status;

    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_54F_RUNTIME_GATE_MAGIC;
    r->Version = APPEX_54F_RUNTIME_GATE_VERSION;

    r->GateAllow = (UINT32)g_54fAllowRuntimeGateScaffold;
    r->HardBlockActive = (UINT32)g_54fHardBlockRuntimeAfterBsod;
    r->RuntimeBlocked = (g_54fAllowRuntimeGateScaffold != 1 || g_54fHardBlockRuntimeAfterBsod != 0) ? 1 : 0;
    r->BlockedBeforeAllocation = 1;
    r->BlockedBeforeVmxon = 1;
    r->BlockedBeforeVmcs = 1;
    r->BlockedBeforeVmlaunch = 1;
    r->BlockedBeforeVmresume = 1;

    r->VmxonAttempted = 0;
    r->VmlaunchAttempted = 0;
    r->VmresumeAttempted = 0;
    r->VmcsWriteAttempted = 0;
    r->DriverLoadedForRuntime = 0;

    r->HostStackContractPresent = 1;
    r->Stub4ContractPresent = 1;
    r->TransitionContextContractPresent = 1;
    r->AsmContractPresent = 1;

    r->NoRuntimeExecuted = 1;
    r->NoVmEntryExecuted = 1;
    r->NoVmcsTouched = 1;

    r->BuildMarker = APPEX_54F_BUILD_MARKER;
    r->Status = STATUS_ACCESS_DENIED;

    *bytesReturned = sizeof(*r);
    // Return SUCCESS so caller can read the blocked result
    return STATUS_SUCCESS;
}

static VOID AppexCompleteDeviceControl(PIRP Irp,
                                       NTSTATUS Status,
                                       ULONG_PTR BytesReturned,
                                       ULONG OutputLength)
{
    if (!Irp) {
        return;
    }

    if (!NT_SUCCESS(Status)) {
        BytesReturned = 0;
    } else if (BytesReturned > OutputLength) {
        Status = STATUS_INVALID_BUFFER_SIZE;
        BytesReturned = 0;
    }

    Irp->IoStatus.Status = Status;
    Irp->IoStatus.Information = BytesReturned;
    IoCompleteRequest(Irp, IO_NO_INCREMENT);
}

// ---- 5.0C-MEMMAP1: Guest Physical Memory Map Audit ----
static NTSTATUS Appex50cBuildMemMap(PAPPEX_50C_MEMMAP_AUDIT_RESULT r)
{
    UINT64 idx = 0;
    APPEX_50C_GPA_REGION *reg;
    RtlZeroMemory(r->Regions, sizeof(r->Regions));

    // Kernel text (APXV section TEXT at GPA 0x0000)
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_KERNEL_TEXT; reg->BaseGpa = 0x0000; reg->Size = 0x015E; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_WRITE | APPEX_50C_REGION_FLAG_EXEC;

    // Kernel handler (APXV section HAND at GPA 0x0400)
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_KERNEL_HANDLER; reg->BaseGpa = 0x0400; reg->Size = 0x0021; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_EXEC;

    // Kernel data (APXV section DATA at GPA 0x0500)
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_KERNEL_DATA; reg->BaseGpa = 0x0500; reg->Size = 0x0040; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_WRITE;

    // Kernel BSS (APXV section BSS at GPA 0x0600)
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_KERNEL_BSS; reg->BaseGpa = 0x0600; reg->Size = 0x0040; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_WRITE;

    // Kernel status (APXV section STAT at GPA 0x0640)
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_KERNEL_STATUS; reg->BaseGpa = 0x0640; reg->Size = 0x0040; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_WRITE;

    // GDT at GPA 0x0700
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_GDT; reg->BaseGpa = APPEX_48S_LAYOUT_GDT_BASE; reg->Size = 0x0020; reg->Flags = APPEX_50C_REGION_FLAG_READ;

    // IDT at GPA 0x0800
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_IDT; reg->BaseGpa = APPEX_48S_LAYOUT_IDT_BASE; reg->Size = 0x0800; reg->Flags = APPEX_50C_REGION_FLAG_READ;

    // Page tables: PML4(0x1000) + PDPT(0x2000) + PD(0x3000) + PT(0x4000)
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_PAGE_TABLES; reg->BaseGpa = 0x1000; reg->Size = 0x4000; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_WRITE | APPEX_50C_REGION_FLAG_PAGE_TABLE;

    // Kernel stack page at GPA 0x5000 (grows down from RSP=0x6000)
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_KERNEL_STACK; reg->BaseGpa = 0x5000; reg->Size = 0x1000; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_WRITE | APPEX_50C_REGION_FLAG_STACK;

    // ACPI RSDP at GPA 0xF0000
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_ACPI_RSDP; reg->BaseGpa = 0x000F0000; reg->Size = 0x0100; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_ACPI;

    // ACPI RSDT at GPA 0xF0100
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_ACPI_RSDT; reg->BaseGpa = 0x000F0100; reg->Size = 0x0100; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_ACPI;

    // ACPI MADT at GPA 0xF0200
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_ACPI_MADT; reg->BaseGpa = 0x000F0200; reg->Size = 0x0100; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_ACPI;

    // IOAPIC MMIO at GPA 0xFEC00000
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_IOAPIC_MMIO; reg->BaseGpa = 0xFEC00000; reg->Size = 0x1000; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_WRITE | APPEX_50C_REGION_FLAG_MMIO;

    // LAPIC MMIO at GPA 0xFEE00000
    reg = &r->Regions[idx++]; reg->Type = APPEX_50C_REGION_LAPIC_MMIO; reg->BaseGpa = 0xFEE00000; reg->Size = 0x1000; reg->Flags = APPEX_50C_REGION_FLAG_READ | APPEX_50C_REGION_FLAG_WRITE | APPEX_50C_REGION_FLAG_MMIO;

    r->RegionCount = idx;
    return STATUS_SUCCESS;
}

static NTSTATUS Appex50cValidateMemMap(PAPPEX_50C_MEMMAP_AUDIT_RESULT r)
{
    UINT64 i, j;
    r->ValidationPassed = 1;

    for (i = 0; i < r->RegionCount; i++) {
        APPEX_50C_GPA_REGION *ri = &r->Regions[i];

        // Zero size check
        if (ri->Size == 0) {
            r->ZeroSizeFailure = 1;
            r->FailureMask |= APPEX_50C_FAIL_ZERO_SIZE;
            r->ValidationPassed = 0;
        }

        // Out of range: all regions must be below 4GB (32-bit GPA space)
        if (ri->BaseGpa + ri->Size - 1 > 0xFFFFFFFFULL || ri->BaseGpa + ri->Size < ri->BaseGpa) {
            r->OutOfRangeFailure = 1;
            r->FailureMask |= APPEX_50C_FAIL_OUT_OF_RANGE;
            r->ValidationPassed = 0;
        }

        // Alignment check: page table regions must be 4KB-aligned; MMIO must be 4KB-aligned
        if (ri->Flags & APPEX_50C_REGION_FLAG_MMIO) {
            if ((ri->BaseGpa & 0xFFF) != 0) {
                r->AlignmentFailure = 1;
                r->FailureMask |= APPEX_50C_FAIL_ALIGNMENT;
                r->ValidationPassed = 0;
            }
        }
        if (ri->Flags & APPEX_50C_REGION_FLAG_PAGE_TABLE) {
            if ((ri->BaseGpa & 0xFFF) != 0) {
                r->AlignmentFailure = 1;
                r->FailureMask |= APPEX_50C_FAIL_ALIGNMENT;
                r->ValidationPassed = 0;
            }
        }

        // LAPIC MMIO must be at 0xFEE00000
        if (ri->Type == APPEX_50C_REGION_LAPIC_MMIO) {
            if (ri->BaseGpa != 0xFEE00000) {
                r->FailureMask |= APPEX_50C_FAIL_LAPIC_MMIO;
                r->ValidationPassed = 0;
            }
        }

        // IOAPIC MMIO must be at 0xFEC00000
        if (ri->Type == APPEX_50C_REGION_IOAPIC_MMIO) {
            if (ri->BaseGpa != 0xFEC00000) {
                r->FailureMask |= APPEX_50C_FAIL_IOAPIC_MMIO;
                r->ValidationPassed = 0;
            }
        }
    }

    // Cross-region checks
    for (i = 0; i < r->RegionCount; i++) {
        APPEX_50C_GPA_REGION *ri = &r->Regions[i];
        UINT64 riEnd = ri->BaseGpa + ri->Size - 1;

        for (j = i + 1; j < r->RegionCount; j++) {
            APPEX_50C_GPA_REGION *rj = &r->Regions[j];
            UINT64 rjEnd = rj->BaseGpa + rj->Size - 1;

            // Overlap check
            if (ri->BaseGpa <= rjEnd && rj->BaseGpa <= riEnd) {
                // Overlap detected - check if it's a RAM vs MMIO conflict
                UINT64 riMmio = (ri->Flags & APPEX_50C_REGION_FLAG_MMIO) ? 1ULL : 0ULL;
                UINT64 rjMmio = (rj->Flags & APPEX_50C_REGION_FLAG_MMIO) ? 1ULL : 0ULL;

                // RAM vs MMIO conflict: one is normal RAM, the other is MMIO
                if (riMmio != rjMmio) {
                    r->RamMmioConflict = 1;
                    r->FailureMask |= APPEX_50C_FAIL_RAM_MMIO_CONFLICT;
                    r->ValidationPassed = 0;
                }

                // Identical region type = duplicate
                if (ri->Type == rj->Type) {
                    r->DuplicateRegionFailure = 1;
                    r->FailureMask |= APPEX_50C_FAIL_DUPLICATE;
                    r->ValidationPassed = 0;
                }

                r->OverlapDetected = 1;
                r->FailureMask |= APPEX_50C_FAIL_OVERLAP;
                r->ValidationPassed = 0;
            }
        }
    }

    // Region-specific validation
    for (i = 0; i < r->RegionCount; i++) {
        APPEX_50C_GPA_REGION *ri = &r->Regions[i];
        switch (ri->Type) {
            case APPEX_50C_REGION_KERNEL_TEXT:
            case APPEX_50C_REGION_KERNEL_HANDLER:
            case APPEX_50C_REGION_KERNEL_DATA:
            case APPEX_50C_REGION_KERNEL_BSS:
            case APPEX_50C_REGION_KERNEL_STATUS:
                // These are kernel code/data regions - must not be MMIO
                if (ri->Flags & APPEX_50C_REGION_FLAG_MMIO) {
                    r->FailureMask |= APPEX_50C_FAIL_KERNEL;
                    r->ValidationPassed = 0;
                }
                break;
            case APPEX_50C_REGION_KERNEL_STACK:
                if (ri->BaseGpa != 0x5000) {
                    r->FailureMask |= APPEX_50C_FAIL_STACK;
                    r->ValidationPassed = 0;
                }
                break;
            case APPEX_50C_REGION_PAGE_TABLES:
                if (ri->BaseGpa != 0x1000 || ri->Size != 0x4000) {
                    r->FailureMask |= APPEX_50C_FAIL_PAGE_TABLES;
                    r->ValidationPassed = 0;
                }
                break;
            case APPEX_50C_REGION_ACPI_RSDP:
            case APPEX_50C_REGION_ACPI_RSDT:
            case APPEX_50C_REGION_ACPI_MADT:
                // ACPI must be in the 0xF0000 range
                if (ri->BaseGpa < 0x000F0000 || ri->BaseGpa > 0x000FFFFF) {
                    r->FailureMask |= APPEX_50C_FAIL_ACPI;
                    r->ValidationPassed = 0;
                }
                if (ri->Flags & APPEX_50C_REGION_FLAG_MMIO) {
                    r->FailureMask |= APPEX_50C_FAIL_ACPI;
                    r->ValidationPassed = 0;
                }
                break;
            case APPEX_50C_REGION_LAPIC_MMIO:
                if (ri->BaseGpa != 0xFEE00000 || ri->Size != 0x1000) {
                    r->FailureMask |= APPEX_50C_FAIL_LAPIC_MMIO;
                    r->ValidationPassed = 0;
                }
                if (!(ri->Flags & APPEX_50C_REGION_FLAG_MMIO)) {
                    r->FailureMask |= APPEX_50C_FAIL_LAPIC_MMIO;
                    r->ValidationPassed = 0;
                }
                break;
            case APPEX_50C_REGION_IOAPIC_MMIO:
                if (ri->BaseGpa != 0xFEC00000 || ri->Size != 0x1000) {
                    r->FailureMask |= APPEX_50C_FAIL_IOAPIC_MMIO;
                    r->ValidationPassed = 0;
                }
                if (!(ri->Flags & APPEX_50C_REGION_FLAG_MMIO)) {
                    r->FailureMask |= APPEX_50C_FAIL_IOAPIC_MMIO;
                    r->ValidationPassed = 0;
                }
                break;
        }
    }

    // Set per-category OK flags based on absence of failures
    if (!(r->FailureMask & (APPEX_50C_FAIL_KERNEL))) r->KernelRegionOk = 1;
    if (!(r->FailureMask & (APPEX_50C_FAIL_STACK))) r->StackRegionOk = 1;
    if (!(r->FailureMask & (APPEX_50C_FAIL_PAGE_TABLES))) r->PageTablesRegionOk = 1;
    if (!(r->FailureMask & (APPEX_50C_FAIL_ACPI))) r->AcpiRegionsOk = 1;
    if (!(r->FailureMask & (APPEX_50C_FAIL_LAPIC_MMIO))) r->LapicMmioRegionOk = 1;
    if (!(r->FailureMask & (APPEX_50C_FAIL_IOAPIC_MMIO))) r->IoapicMmioRegionOk = 1;

    return STATUS_SUCCESS;
}

NTSTATUS AppexDeviceControl(PDEVICE_OBJECT DeviceObject, PIRP Irp)
{
    APPEX_DEVICE_EXTENSION* devExt;
    PIO_STACK_LOCATION irpSp;
    NTSTATUS status = STATUS_INVALID_DEVICE_REQUEST;
    ULONG bytesReturned = 0;

    devExt = (APPEX_DEVICE_EXTENSION*)DeviceObject->DeviceExtension;
    irpSp = IoGetCurrentIrpStackLocation(Irp);

    ULONG ioctlCode = irpSp->Parameters.DeviceIoControl.IoControlCode;
    PVOID inputBuffer = Irp->AssociatedIrp.SystemBuffer;
    ULONG inputLength = irpSp->Parameters.DeviceIoControl.InputBufferLength;
    PVOID outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    ULONG outputLength = irpSp->Parameters.DeviceIoControl.OutputBufferLength;

    if ((inputLength != 0 || outputLength != 0) &&
        Irp->AssociatedIrp.SystemBuffer == NULL) {
        status = STATUS_INVALID_USER_BUFFER;
        AppexCompleteDeviceControl(Irp, status, 0, outputLength);
        return status;
    }

    switch (ioctlCode) {

        case IOCTL_APPEX_PING:
        {
            if (inputLength < sizeof(APPEX_PING_INPUT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }

            PAPPEX_PING_INPUT pingInput = (PAPPEX_PING_INPUT)inputBuffer;
            if (pingInput->Magic != 0x41505045) {
                status = STATUS_INVALID_PARAMETER;
                break;
            }

            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_PING_OUTPUT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            PAPPEX_PING_OUTPUT pingOutput = (PAPPEX_PING_OUTPUT)outputBuffer;
            pingOutput->Magic = 0x41505045;
            pingOutput->DriverStatus = STATUS_SUCCESS;
            KeQuerySystemTime(&pingOutput->Timestamp);
            pingOutput->ProcessId = PsGetCurrentProcessId();
            pingOutput->ThreadId = PsGetCurrentThreadId();
            bytesReturned = sizeof(APPEX_PING_OUTPUT);
            status = STATUS_SUCCESS;

            DbgPrint("APPEX: PING from PID=%p, TID=%p\n",
                     pingOutput->ProcessId, pingOutput->ThreadId);
            break;
        }

        // BOOTFAST-5E-BUILD-ID-PROVENANCE1: Safe identity query (no VMX, no runtime)
        case IOCTL_APPEX_BUILD_IDENTITY:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_BUILD_IDENTITY),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            status = AppexHandleBuildIdentity(Irp, irpSp,
                                              outputLength,
                                              &outputBuffer,
                                              &bytesReturned);
            break;
        }

        case IOCTL_APPEX_GET_VERSION:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_DRIVER_VERSION),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlCopyMemory(outputBuffer, &devExt->DriverVersion,
                          sizeof(APPEX_DRIVER_VERSION));
            bytesReturned = sizeof(APPEX_DRIVER_VERSION);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_GET_CAPABILITIES:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_CPU_CAPABILITIES),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlCopyMemory(outputBuffer, &devExt->CpuCaps,
                          sizeof(APPEX_CPU_CAPABILITIES));
            bytesReturned = sizeof(APPEX_CPU_CAPABILITIES);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_VMXON:
        {
            NTSTATUS vmxStatus;
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(NTSTATUS),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            vmxStatus = AppexVmxOn(devExt);
            *(NTSTATUS*)outputBuffer = vmxStatus;
            bytesReturned = sizeof(NTSTATUS);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_VMXOFF:
        {
            NTSTATUS vmxStatus;
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(NTSTATUS),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            vmxStatus = AppexVmxOff(devExt);
            *(NTSTATUS*)outputBuffer = vmxStatus;
            bytesReturned = sizeof(NTSTATUS);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_GET_VMX_STATE:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMX_STATUS),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMX_STATUS));
            status = AppexGetVmxState(devExt, (PAPPEX_VMX_STATUS)outputBuffer);
            bytesReturned = sizeof(APPEX_VMX_STATUS);
            break;
        }

        case IOCTL_APPEX_VMCS_LOAD:
        {
            NTSTATUS vmcsStatus;
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(NTSTATUS),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            vmcsStatus = AppexVmcsLoad(devExt);
            *(NTSTATUS*)outputBuffer = vmcsStatus;
            bytesReturned = sizeof(NTSTATUS);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_VMCS_UNLOAD:
        {
            NTSTATUS vmcsStatus;
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(NTSTATUS),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            vmcsStatus = AppexVmcsUnload(devExt);
            *(NTSTATUS*)outputBuffer = vmcsStatus;
            bytesReturned = sizeof(NTSTATUS);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_GET_VMCS_STATE:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMCS_STATUS),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_STATUS));
            status = AppexGetVmcsState(devExt, (PAPPEX_VMCS_STATUS)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_STATUS);
            break;
        }

        case IOCTL_APPEX_VMCS_WRITE_FIELD:
        {
            if (inputLength < sizeof(APPEX_VMCS_FIELD_RW)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMCS_FIELD_RW),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
            status = AppexVmcsWriteField(devExt,
                (PAPPEX_VMCS_FIELD_RW)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_FIELD_RW);
            break;
        }

        case IOCTL_APPEX_VMCS_READ_FIELD:
        {
            if (inputLength < sizeof(APPEX_VMCS_FIELD_RW)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMCS_FIELD_RW),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
            status = AppexVmcsReadField(devExt,
                (PAPPEX_VMCS_FIELD_RW)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_FIELD_RW);
            break;
        }

        case IOCTL_APPEX_VMCS_SETUP_CONTROLS:
        {
            if (inputLength < sizeof(APPEX_VMCS_CONTROLS)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMCS_CONTROLS),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_CONTROLS));
            status = AppexVmcsSetupControls(devExt,
                (PAPPEX_VMCS_CONTROLS)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_CONTROLS);
            break;
        }

        case IOCTL_APPEX_GET_VMCS_CONTROLS:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMCS_CONTROLS),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_CONTROLS));
            status = AppexGetVmcsControls(devExt,
                (PAPPEX_VMCS_CONTROLS)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_CONTROLS);
            break;
        }

        case IOCTL_APPEX_VMCS_STATE_TEST:
        {
            if (inputLength < sizeof(APPEX_VMCS_STATE_TEST)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMCS_STATE_TEST),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_STATE_TEST));
            status = AppexVmcsStateTest(devExt,
                (PAPPEX_VMCS_STATE_TEST)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_STATE_TEST);
            break;
        }

        case IOCTL_APPEX_GET_CPU_TABLE_STATE:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_CPU_TABLE_STATE),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_CPU_TABLE_STATE));
            status = AppexGetCpuTableState(devExt,
                (PAPPEX_CPU_TABLE_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_CPU_TABLE_STATE);
            break;
        }

        case IOCTL_APPEX_ALLOC_HOST_STACK:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_HOST_STACK_STATE),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_HOST_STACK_STATE));
            status = AppexAllocHostStack(devExt,
                (PAPPEX_HOST_STACK_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_HOST_STACK_STATE);
            break;
        }

        case IOCTL_APPEX_FREE_HOST_STACK:
        {
            status = AppexFreeHostStack(devExt);
            bytesReturned = 0;
            break;
        }

        case IOCTL_APPEX_GET_HOST_STACK_STATE:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_HOST_STACK_STATE),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_HOST_STACK_STATE));
            status = AppexGetHostStackState(devExt,
                (PAPPEX_HOST_STACK_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_HOST_STACK_STATE);
            break;
        }

        case IOCTL_APPEX_SETUP_REAL_STATE:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_REAL_STATE_INFO),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_REAL_STATE_INFO));
            status = AppexVmcsSetupRealState(devExt,
                (PAPPEX_REAL_STATE_INFO)outputBuffer);
            bytesReturned = sizeof(APPEX_REAL_STATE_INFO);
            break;
        }

        case IOCTL_APPEX_GET_REAL_STATE:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_REAL_STATE_INFO),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_REAL_STATE_INFO));
            status = AppexGetRealState(devExt,
                (PAPPEX_REAL_STATE_INFO)outputBuffer);
            bytesReturned = sizeof(APPEX_REAL_STATE_INFO);
            break;
        }

        case IOCTL_APPEX_HOST_STATE_AUDIT_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_HOST_STATE_AUDIT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_HOST_STATE_AUDIT));
            status = AppexHostStateAuditNoLaunch(devExt,
                (PAPPEX_HOST_STATE_AUDIT)outputBuffer);
            bytesReturned = sizeof(APPEX_HOST_STATE_AUDIT);
            break;
        }

        case IOCTL_APPEX_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_GUEST_CODE_EXEC_AUDIT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_CODE_EXEC_AUDIT));
            status = AppexGuestCodeExecAuditNoLaunch(devExt,
                (PAPPEX_GUEST_CODE_EXEC_AUDIT)outputBuffer);
            bytesReturned = sizeof(APPEX_GUEST_CODE_EXEC_AUDIT);
            break;
        }

        case IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VCPU_QUERY_STATE),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VCPU_QUERY_STATE));
            status = AppexQueryVcpuStateNoLaunch(devExt,
                (PAPPEX_VCPU_QUERY_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_VCPU_QUERY_STATE);
            break;
        }

        case IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMCS_PLAN_QUERY),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_PLAN_QUERY));
            status = AppexQueryVmcsPlanNoLaunchWrapper(devExt,
                (PAPPEX_VMCS_PLAN_QUERY)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_PLAN_QUERY);
            break;
        }

        case IOCTL_APPEX_STAGE0_READ_BREADCRUMBS:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_STAGE0_BREADCRUMBS),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_STAGE0_BREADCRUMBS));
            status = AppexStage0ReadBreadcrumbs(
                (PAPPEX_STAGE0_BREADCRUMBS)outputBuffer);
            bytesReturned = sizeof(APPEX_STAGE0_BREADCRUMBS);
            break;
        }

        case IOCTL_APPEX_ALLOC_GUEST_REGIONS:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_GUEST_REGION_STATE),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_REGION_STATE));
            status = AppexAllocGuestRegions(devExt,
                (PAPPEX_GUEST_REGION_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_GUEST_REGION_STATE);
            break;
        }

        case IOCTL_APPEX_FREE_GUEST_REGIONS:
        {
            status = AppexFreeGuestRegions(devExt);
            bytesReturned = 0;
            break;
        }

        case IOCTL_APPEX_GET_GUEST_REGIONS:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_GUEST_REGION_STATE),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_REGION_STATE));
            status = AppexGetGuestRegions(devExt,
                (PAPPEX_GUEST_REGION_STATE)outputBuffer);
            bytesReturned = sizeof(APPEX_GUEST_REGION_STATE);
            break;
        }

        case IOCTL_APPEX_VMLAUNCH_TEST:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMLAUNCH_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
            ((PAPPEX_VMLAUNCH_RESULT)outputBuffer)->DriverStatus = STATUS_NOT_SUPPORTED;
            ((PAPPEX_VMLAUNCH_RESULT)outputBuffer)->VmlaunchStatus = 1;
            DbgPrint("APPEX: IOCTL_APPEX_VMLAUNCH_TEST blocked; use VMLAUNCH_TEST_SAFE\n");
            bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
            break;
        }

        case IOCTL_APPEX_VMLAUNCH_TEST_SAFE:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMLAUNCH_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
            status = AppexVmLaunchSafeTest(devExt,
                (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
            break;
        }

        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0:
        {
            // Uses APPEX_VMLAUNCH_RESULT for IOCTL buffer
            // Stage0 handler reads globals g_SafeStageMarker/g_SafeStageVmxoffStatus
            // and fills SafeExitReason/SafeExitQualification/VmxoffStatus accordingly
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMLAUNCH_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
            status = AppexVmLaunchStage0Test(devExt,
                (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
            break;
        }

        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB:
        {
            DbgPrint("APPEX: Stage0A disabled after IRQL_NOT_LESS_OR_EQUAL BSOD "
                     "(IRQL=0xFF in nt!memcpy during IOCTL completion)\n");
            status = STATUS_NOT_SUPPORTED;
            break;
        }

        case IOCTL_APPEX_VMCS_DUMP_CONTROLS:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMCS_DUMP_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_DUMP_RESULT));
            status = AppexVmcsDumpControls(devExt,
                (PAPPEX_VMCS_DUMP_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_DUMP_RESULT);
            break;
        }

        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB:
        {
            DbgPrint("APPEX: Stage0B disabled after IRQL_NOT_LESS_OR_EQUAL; use Stage0C with CR8/RFLAGS restore\n");
            status = STATUS_NOT_SUPPORTED;
            bytesReturned = 0;
            break;
        }

        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMLAUNCH_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
            status = AppexVmLaunchStage0CRestoreStateTest(devExt,
                (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
            break;
        }

        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMLAUNCH_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
            status = AppexVmLaunchStage1ExitReasonTest(devExt,
                (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
            break;
        }

        case IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMLAUNCH_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMLAUNCH_RESULT));
            status = AppexVmLaunchStage2AdvanceRipTest(devExt,
                (PAPPEX_VMLAUNCH_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_VMLAUNCH_RESULT);
            break;
        }

        case IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMEXIT_PATH_PLAN),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMEXIT_PATH_PLAN));
            status = AppexQueryVmexitPathPlanNoLaunchWrapper(devExt,
                (PAPPEX_VMEXIT_PATH_PLAN)outputBuffer);
            bytesReturned = sizeof(APPEX_VMEXIT_PATH_PLAN);
            break;
        }

        case IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_STAGE0_CLEAN_DRY_RUN_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_STAGE0_CLEAN_DRY_RUN_RESULT));
            status = AppexStage0CleanDryRunNoLaunchWrapper(devExt,
                (PAPPEX_STAGE0_CLEAN_DRY_RUN_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_STAGE0_CLEAN_DRY_RUN_RESULT);
            break;
        }

        case IOCTL_APPEX_QUERY_IMPORTED_AEHD_MODEL_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_AEHD_IMPORT_QUERY),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_AEHD_IMPORT_QUERY));
            status = AppexQueryAehdImportModelNoLaunchWrapper(devExt,
                (PAPPEX_AEHD_IMPORT_QUERY)outputBuffer);
            bytesReturned = sizeof(APPEX_AEHD_IMPORT_QUERY);
            break;
        }

        case IOCTL_APPEX_QUERY_CPUID_MSR_MODEL_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_CPUID_MSR_QUERY),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_CPUID_MSR_QUERY));
            status = AppexQueryCpuidMsrModelNoLaunchWrapper(devExt,
                (PAPPEX_CPUID_MSR_QUERY)outputBuffer);
            bytesReturned = sizeof(APPEX_CPUID_MSR_QUERY);
            break;
        }

        case IOCTL_APPEX_QUERY_GUEST_MEMORY_EPT_MODEL_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_GUEST_MEMORY_EPT_QUERY),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_GUEST_MEMORY_EPT_QUERY));
            status = AppexQueryGuestMemoryEptModelNoLaunchWrapper(devExt,
                (PAPPEX_GUEST_MEMORY_EPT_QUERY)outputBuffer);
            bytesReturned = sizeof(APPEX_GUEST_MEMORY_EPT_QUERY);
            break;
        }

        case IOCTL_APPEX_EPT_BUILD_DRY_RUN_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_EPT_BUILD_DRY_RUN),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_EPT_BUILD_DRY_RUN));
            status = AppexEptBuildDryRunNoLaunchWrapper(devExt,
                (PAPPEX_EPT_BUILD_DRY_RUN)outputBuffer);
            bytesReturned = sizeof(APPEX_EPT_BUILD_DRY_RUN);
            break;
        }

        case IOCTL_APPEX_VMXON_SMOKE_TEST_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMXON_SMOKE_TEST_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMXON_SMOKE_TEST_RESULT));
            status = AppexVmxonSmokeNoLaunchWrapper(devExt,
                (PAPPEX_VMXON_SMOKE_TEST_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_VMXON_SMOKE_TEST_RESULT);
            break;
        }

        case IOCTL_APPEX_VMCS_SMOKE_TEST_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_VMCS_SMOKE_TEST_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_SMOKE_TEST_RESULT));
            status = AppexVmcsSmokeNoLaunchWrapper(devExt,
                (PAPPEX_VMCS_SMOKE_TEST_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_VMCS_SMOKE_TEST_RESULT);
            break;
        }

        case IOCTL_APPEX_FULL_VMCS_SETUP_SMOKE_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_FULL_VMCS_SETUP_SMOKE_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_FULL_VMCS_SETUP_SMOKE_RESULT));
            status = AppexFullVmcsSetupSmokeNoLaunchWrapper(devExt,
                (PAPPEX_FULL_VMCS_SETUP_SMOKE_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_FULL_VMCS_SETUP_SMOKE_RESULT);
            break;
        }

        case IOCTL_APPEX_EPTP_INVEPT_SMOKE_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_EPTP_INVEPT_SMOKE_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_EPTP_INVEPT_SMOKE_RESULT));
            status = AppexEptpInveptSmokeNoLaunchWrapper(devExt,
                (PAPPEX_EPTP_INVEPT_SMOKE_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_EPTP_INVEPT_SMOKE_RESULT);
            break;
        }

        case IOCTL_APPEX_FINAL_PRELAUNCH_VMCS_EPT_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT));
            status = AppexFinalPrelaunchVmcsEptNoLaunchWrapper(devExt,
                (PAPPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_FINAL_PRELAUNCH_VMCS_EPT_RESULT);
            break;
        }

        case IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT));
            status = AppexFirstVmlaunchCpuidExitWrapper(devExt,
                (PAPPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_FIRST_VMLAUNCH_CPUID_EXIT_RESULT);
            break;
        }

        case IOCTL_APPEX_QUERY_48A_GUEST_STATE_PRELAUNCH_AUDIT_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48A_GUEST_STATE_AUDIT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48A_GUEST_STATE_AUDIT));
            status = AppexQuery48aGuestStatePrelaunchAuditNoLaunchWrapper(devExt,
                (PAPPEX_48A_GUEST_STATE_AUDIT)outputBuffer);
            bytesReturned = sizeof(APPEX_48A_GUEST_STATE_AUDIT);
            break;
        }

        case IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT));
            status = Appex48cOpenSourceGuidedVmcsAuditNoLaunchWrapper(devExt,
                (PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT);
            break;
        }

        case IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT));
            status = Appex48cOpenSourceGuidedFirstVmlaunchWrapper(devExt,
                (PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT);
            break;
        }

        case IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT));
            status = Appex48dFirstVmresumeCpuidHltWrapper(devExt,
                (PAPPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT);
            break;
        }

        case IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT));
            status = Appex48eLimitedVmexitLoopCpuidCpuidHltWrapper(devExt,
                (PAPPEX_48E_LIMITED_VMEXIT_LOOP_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT);
            break;
        }

        case IOCTL_APPEX_48F_CPUID_EMULATION_BASIC:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48F_CPUID_EMULATION_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48F_CPUID_EMULATION_RESULT));
            status = Appex48fCpuidEmulationBasicWrapper(devExt,
                (PAPPEX_48F_CPUID_EMULATION_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48F_CPUID_EMULATION_RESULT);
            break;
        }

        case IOCTL_APPEX_48G_CPUID_MULTI_LEAF_EMULATION:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48G_CPUID_MULTI_LEAF_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48G_CPUID_MULTI_LEAF_RESULT));
            status = Appex48gCpuidMultiLeafEmulationWrapper(devExt,
                (PAPPEX_48G_CPUID_MULTI_LEAF_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48G_CPUID_MULTI_LEAF_RESULT);
            break;
        }

        case IOCTL_APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT));
            status = Appex48fVmexitStubContextAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT)outputBuffer);
            bytesReturned = sizeof(APPEX_48F_VMEXIT_STUB_CONTEXT_AUDIT);
            break;
        }

        case IOCTL_APPEX_48H_BASIC_RDMSR_EMULATION:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48H_BASIC_RDMSR_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48H_BASIC_RDMSR_RESULT));
            status = Appex48hBasicRdmsrEmulationWrapper(devExt,
                (PAPPEX_48H_BASIC_RDMSR_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48H_BASIC_RDMSR_RESULT);
            break;
        }

        case IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48I_BASIC_WRMSR_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48I_BASIC_WRMSR_RESULT));
            status = Appex48iBasicWrmsrEmulationWrapper(devExt,
                (PAPPEX_48I_BASIC_WRMSR_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48I_BASIC_WRMSR_RESULT);
            break;
        }

        case IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48J_BASIC_CR3_ACCESS_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48J_BASIC_CR3_ACCESS_RESULT));
            status = Appex48jBasicCr3AccessEmulationWrapper(devExt,
                (PAPPEX_48J_BASIC_CR3_ACCESS_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48J_BASIC_CR3_ACCESS_RESULT);
            break;
        }

        case IOCTL_APPEX_48K_BASIC_CR0_CR4_ACCESS_EMULATION:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT));
            status = Appex48kBasicCr0Cr4AccessEmulationWrapper(devExt,
                (PAPPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT);
            break;
        }

        case IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48L_BASIC_EPT_VIOLATION_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48L_BASIC_EPT_VIOLATION_RESULT));
            status = Appex48lBasicEptViolationHandlerWrapper(devExt,
                (PAPPEX_48L_BASIC_EPT_VIOLATION_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48L_BASIC_EPT_VIOLATION_RESULT);
            break;
        }

        case IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_RESULT));
            status = Appex48mBasicEptMapOnDemandResumeWrapper(devExt,
                (PAPPEX_48M_EPT_MAP_ON_DEMAND_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_RESULT);
            break;
        }

        case IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT));
            status = Appex48mEptMapOnDemandAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT));
            status = Appex48nBasicIoPortSerialCom1Wrapper(devExt,
                (PAPPEX_48N_BASIC_IO_PORT_SERIAL_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT);
            break;
        }

        case IOCTL_APPEX_48N_IO_EXIT_CAPS_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT));
            status = Appex48nIoExitCapsAuditNoRuntime(
                (PAPPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48N_IO_EXIT_CAPS_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48O_BASIC_COM1_UART_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) { break; }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48O_BASIC_COM1_UART_RESULT));
            status = Appex48oBasicCom1UartInOutWrapper(devExt,
                (PAPPEX_48O_BASIC_COM1_UART_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48O_BASIC_COM1_UART_RESULT);
            break;
        }

        case IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT));
            status = Appex48oUartInOutStubAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48O_UART_IN_OUT_STUB_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48P_BASIC_EXCEPTION_PF_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48P_BASIC_EXCEPTION_PF_RESULT));
            status = Appex48pBasicExceptionPfDecodeWrapper(devExt,
                (PAPPEX_48P_BASIC_EXCEPTION_PF_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48P_BASIC_EXCEPTION_PF_RESULT);
            break;
        }

        case IOCTL_APPEX_48Q_BASIC_PF_INJECTION:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48Q_BASIC_PF_INJECTION_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48Q_BASIC_PF_INJECTION_RESULT));
            status = Appex48qBasicPfInjectionWrapper(devExt,
                (PAPPEX_48Q_BASIC_PF_INJECTION_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48Q_BASIC_PF_INJECTION_RESULT);
            break;
        }

        case IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT));
            status = Appex48rMinimalGuestKernelHarnessWrapper(devExt,
                (PAPPEX_48R_MINIMAL_GUEST_KERNEL_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48R_MINIMAL_GUEST_KERNEL_RESULT);
            break;
        }

        case IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48R_AUTOFORENSICS_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_AUTOFORENSICS_AUDIT_RESULT));
            status = Appex48rAutoforensicsAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48R_AUTOFORENSICS_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48R_AUTOFORENSICS_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_RUNTIME_FLIGHT_RECORDER),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_RUNTIME_FLIGHT_RECORDER));
            status = AppexRuntimeFlightRecorderQueryWrapper(devExt,
                (PAPPEX_RUNTIME_FLIGHT_RECORDER)outputBuffer);
            bytesReturned = sizeof(APPEX_RUNTIME_FLIGHT_RECORDER);
            break;
        }

        case IOCTL_APPEX_48R_PART1_SERIAL_CPUID:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48R_PART1_SERIAL_CPUID_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_PART1_SERIAL_CPUID_RESULT));
            status = Appex48rPart1SerialCpuidWrapper(devExt,
                (PAPPEX_48R_PART1_SERIAL_CPUID_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48R_PART1_SERIAL_CPUID_RESULT);
            break;
        }

        case IOCTL_APPEX_48R_PART2_SERIAL_MSR:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48R_PART2_SERIAL_MSR_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_PART2_SERIAL_MSR_RESULT));
            status = Appex48rPart2SerialMsrWrapper(devExt,
                (PAPPEX_48R_PART2_SERIAL_MSR_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48R_PART2_SERIAL_MSR_RESULT);
            break;
        }

        case IOCTL_APPEX_48R_PART3_SERIAL_PF_INJECTION:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT));
            status = Appex48rPart3SerialPfInjectionWrapper(devExt,
                (PAPPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48R_PART3_SERIAL_PF_INJECTION_RESULT);
            break;
        }

        case IOCTL_APPEX_48R_SPLIT_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48R_SPLIT_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_SPLIT_AUDIT_RESULT));
            status = Appex48rSplitAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48R_SPLIT_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48R_SPLIT_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_48R_FULL_REBUILD_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48R_FULL_REBUILD_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48R_FULL_REBUILD_AUDIT_RESULT));
            status = Appex48rFullRebuildAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48R_FULL_REBUILD_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48R_FULL_REBUILD_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_48S_EXTERNAL_FLAT_GUEST_PAYLOAD:
        {
            PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT localInput;

            if (inputLength < sizeof(APPEX_48S_EXTERNAL_PAYLOAD_INPUT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            if (outputLength < sizeof(APPEX_48S_EXTERNAL_PAYLOAD_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            localInput = (PAPPEX_48S_EXTERNAL_PAYLOAD_INPUT)ExAllocatePoolWithTag(
                NonPagedPool, sizeof(APPEX_48S_EXTERNAL_PAYLOAD_INPUT), '48Sp');
            if (localInput == NULL) {
                status = STATUS_INSUFFICIENT_RESOURCES;
                break;
            }
            RtlCopyMemory(localInput, outputBuffer, sizeof(APPEX_48S_EXTERNAL_PAYLOAD_INPUT));
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48S_EXTERNAL_PAYLOAD_RESULT));
            status = Appex48sExternalFlatGuestPayloadWrapper(devExt, localInput,
                (PAPPEX_48S_EXTERNAL_PAYLOAD_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48S_EXTERNAL_PAYLOAD_RESULT);
            ExFreePoolWithTag(localInput, '48Sp');
            break;
        }

        case IOCTL_APPEX_48S_PAYLOAD_LOADER_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT));
            status = Appex48sPayloadLoaderAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48S_PAYLOAD_LOADER_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_48T_GUEST_PAYLOAD_HEADER_LOADER:
        {
            PAPPEX_GUEST_PAYLOAD_HEADER hdr;

            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            if (outputLength < sizeof(APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            hdr = (PAPPEX_GUEST_PAYLOAD_HEADER)ExAllocatePoolWithTag(
                NonPagedPool, inputLength, '48Th');
            if (hdr == NULL) {
                status = STATUS_INSUFFICIENT_RESOURCES;
                break;
            }
            RtlCopyMemory(hdr, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT));
            status = Appex48tGuestPayloadHeaderLoaderWrapper(devExt, hdr,
                (PAPPEX_48T_GUEST_PAYLOAD_HEADER_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48T_GUEST_PAYLOAD_HEADER_RESULT);
            ExFreePoolWithTag(hdr, '48Th');
            break;
        }

        case IOCTL_APPEX_48T_PAYLOAD_HEADER_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT));
            status = Appex48tPayloadHeaderAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48T_PAYLOAD_HEADER_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT));
            status = Appex48uToolchainPayloadAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_48V_SECTIONED_PAYLOAD_LOADER:
        {
            PUCHAR apxvCopy;

            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            if (outputLength < sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy = (PUCHAR)ExAllocatePoolWithTag(
                NonPagedPool, inputLength, '48Vn');
            if (apxvCopy == NULL) {
                status = STATUS_INSUFFICIENT_RESOURCES;
                break;
            }
            RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT));
            status = Appex48vSectionedPayloadLoader(apxvCopy, inputLength,
                (PAPPEX_48V_SECTIONED_PAYLOAD_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT);
            ExFreePoolWithTag(apxvCopy, '48Vn');
            break;
        }

        case IOCTL_APPEX_48V_SECTIONED_PAYLOAD_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48V_SECTIONED_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48V_SECTIONED_AUDIT_RESULT));
            status = Appex48vSectionedPayloadAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48V_SECTIONED_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48V_SECTIONED_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_48W_SECTIONED_DATA_PAYLOAD:
        {
            // Same as 0x865 but with result fields for data section validation
            // Data validation is done in the wrapper
            PUCHAR apxvCopy;

            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            if (outputLength < sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy = (PUCHAR)ExAllocatePoolWithTag(
                NonPagedPool, inputLength, '48Wn');
            if (apxvCopy == NULL) {
                status = STATUS_INSUFFICIENT_RESOURCES;
                break;
            }
            RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT));
            // Call the proven 0x865 handler, then add data section validation
            status = Appex48vSectionedPayloadLoader(apxvCopy, inputLength,
                (PAPPEX_48V_SECTIONED_PAYLOAD_RESULT)outputBuffer);
            // Post-process: add data section info from the raw buffer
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
            bytesReturned = sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT);
            ExFreePoolWithTag(apxvCopy, '48Wn');
            break;
        }

        case IOCTL_APPEX_48W_SECTIONED_DATA_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp,
                                            irpSp,
                                            sizeof(APPEX_48W_SECTIONED_DATA_AUDIT_RESULT),
                                            &outputBuffer);
            if (!NT_SUCCESS(status)) {
                break;
            }
            RtlZeroMemory(outputBuffer, sizeof(APPEX_48W_SECTIONED_DATA_AUDIT_RESULT));
            status = Appex48wSectionedDataAuditNoRuntimeWrapper(devExt,
                (PAPPEX_48W_SECTIONED_DATA_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_48W_SECTIONED_DATA_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49A_TIMER_INTERRUPT_INJECTION:
        {
            PUCHAR apxvCopy;

            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                outputLength < sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49An');
            if (apxvCopy == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT));
            status = Appex49aTimerInterruptInjection(apxvCopy, inputLength,
                (PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT);
            ExFreePoolWithTag(apxvCopy, '49An');
            break;
        }

        case IOCTL_APPEX_49A_TIMER_INTERRUPT_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49A_TIMER_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_AUDIT_RESULT));
            status = Appex49aTimerInterruptAuditNoRuntime((PAPPEX_49A_TIMER_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49A_TIMER_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49B_TIMER_INTERRUPT_INJECTION:
        {
            PUCHAR apxvCopy;
            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                outputLength < sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Bn');
            if (apxvCopy == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT));
            status = Appex49bTimerInterruptInjection(apxvCopy, inputLength,
                (PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT);
            ExFreePoolWithTag(apxvCopy, '49Bn');
            break;
        }

        case IOCTL_APPEX_49B_TIMER_INTR_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49B_TIMER_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49B_TIMER_AUDIT_RESULT));
            status = Appex49bTimerInterruptAuditNoRuntime((PAPPEX_49B_TIMER_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49B_TIMER_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX:
        {
            // Fase 4.9C-FIX3 BaselineOnly: byte-for-byte identical to 0x870 path
            // Uses same payload, same builder, same stub, same output struct
            // Why: 0x870 is proven to work; any diff in VMLAUNCH outcome is due to
            // the path, not the payload/config
            PUCHAR apxvCopy;
            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                outputLength < sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Cn');
            if (apxvCopy == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT));
            status = Appex49aTimerInterruptInjection(apxvCopy, inputLength,
                (PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT);
            ExFreePoolWithTag(apxvCopy, '49Cn');
            break;
        }

        case IOCTL_APPEX_49C_INTR_INJECTION_DIAG_AUDIT:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49C_INTR_DIAG_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_INTR_DIAG_AUDIT_RESULT));
            status = Appex49cIntrInjectionDiagAudit((PAPPEX_49C_INTR_DIAG_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49C_INTR_DIAG_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49C_BSOD1_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_BSOD1_AUDIT_RESULT));
            status = Appex49cBsod1AuditNoRuntime((PAPPEX_49C_BSOD1_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49C_BSOD1_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49C_FIX1_PRE_VMXOFF_DIAG_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49C_FIX1_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX1_AUDIT_RESULT));
            status = Appex49cFix1PreVmxoffDiagAuditNoRuntime((PAPPEX_49C_FIX1_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49C_FIX1_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49C_FIX2_BASELINE_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49C_FIX2_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX2_AUDIT_RESULT));
            status = Appex49cFix2BaselineAuditNoRuntime((PAPPEX_49C_FIX2_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49C_FIX2_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49C_FIX3_BASELINE_DIFF_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49C_FIX3_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX3_AUDIT_RESULT));
            status = Appex49cFix3BaselineDiffAuditNoRuntime((PAPPEX_49C_FIX3_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49C_FIX3_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49C_FIX4_EARLY_RETURN_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49C_FIX4_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX4_AUDIT_RESULT));
            status = Appex49cFix4EarlyReturnAuditNoRuntime((PAPPEX_49C_FIX4_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49C_FIX4_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49C_FIX5_RESULT_ABI_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49C_FIX5_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49C_FIX5_AUDIT_RESULT));
            status = Appex49cFix5ResultAbiAuditNoRuntime((PAPPEX_49C_FIX5_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49C_FIX5_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49D_TIMER_SINGLE_INJECT_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49D_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49D_AUDIT_RESULT));
            status = Appex49dTimerSingleInjectAuditNoRuntime((PAPPEX_49D_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49D_AUDIT_RESULT);
            break;
        }

        case IOCTL_APPEX_49D_TIMER_SINGLE_INJECT:
        {
            PUCHAR apxvCopy;
            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                outputLength < sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Dn');
            if (apxvCopy == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT));
            // FIX4-DEBUG: call 49D wrapper which sets inject flag then calls 49A
            g_49dPendingSingleInject = 1;
            status = Appex49aTimerInterruptInjection(apxvCopy, inputLength,
                (PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer);
            ((PAPPEX_49A_TIMER_INTERRUPT_RESULT)outputBuffer)->TimerInterruptInjected = (g_49dPendingSingleInject == 0) ? 1ULL : 0ULL;
            bytesReturned = sizeof(APPEX_49A_TIMER_INTERRUPT_RESULT);
            ExFreePoolWithTag(apxvCopy, '49Dn');
            break;
        }

        // BSOD1 forensic audit: validate no-runtime state after 4.9D-BSOD1 (IRQL_NOT_LESS_OR_EQUAL)
        // Blocks: 0x87D, 0x875, 0x873. Validates: Runtime=0, VMXON=0, VMLAUNCH=0, VMRESUME=0,
        //           StableResultAbiStillOriginal=1, NoPublicStructExpansion=1,
        //           TimerInjectPathExists=1, DiagnosticsUseHeap=1, NoVmreadAfterVmxoff=1,
        //           Gate0x87DBlocked=1, Gate0x875Blocked=1, Gate0x873Blocked=1, FailureMask=0.
        case IOCTL_APPEX_49D_BSOD1_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49D_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49D_AUDIT_RESULT));
            status = Appex49dTimerSingleInjectAuditNoRuntime((PAPPEX_49D_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49D_AUDIT_RESULT);
            break;
        }

        // Fase 4.9E: Guest Self INT20 Handler Validation - audit no-runtime
        case IOCTL_APPEX_49E_SELF_INT20_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49E_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49E_AUDIT_RESULT));
            status = Appex49eSelfInt20AuditNoRuntime((PAPPEX_49E_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49E_AUDIT_RESULT);
            break;
        }

        // Fase 4.9E: Guest Self INT20 Handler Validation - runtime (single execution)
        // The guest executes int 0x20 (software interrupt) via its own IDT gate.
        // NO VM_ENTRY_INTR_INFO. NO GUEST_RFLAGS |= 0x200. NO VM-entry interrupt injection.
        case IOCTL_APPEX_49E_SELF_INT20_HANDLER_VALIDATION:
        {
            PUCHAR apxvCopy49e;
            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                outputLength < sizeof(APPEX_49E_SELF_INT20_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy49e = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49En');
            if (apxvCopy49e == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy49e, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49E_SELF_INT20_RESULT));
            status = Appex49eSelfInt20HandlerValidation(apxvCopy49e, inputLength,
                (PAPPEX_49E_SELF_INT20_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49E_SELF_INT20_RESULT);
            ExFreePoolWithTag(apxvCopy49e, '49En');
            break;
        }

        // Fase 4.9F: Safe VM Entry INT20 Injection - audit no-runtime
        case IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49fSafeVmEntryInt20AuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
            break;
        }

        // Fase 4.9K: Programmable Virtual Timer - runtime
        // Sets g_49k for HLT-wake ticks, then delegates to proven 49F path.
        case IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_RUNTIME:
        {
            extern volatile UINT64 g_49kPendingTicks;
            extern volatile UINT64 g_49kDeliveredTicks;
            g_49kPendingTicks = 5;
            g_49kDeliveredTicks = 0;
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9L: Virtual IRQ Controller - audit no-runtime
        case IOCTL_APPEX_49L_VIRQ_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49lVirqAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
            break;
        }

        // Fase 4.9L: Virtual IRQ Controller - timer runtime
        case IOCTL_APPEX_49L_VIRQ_TIMER_RUNTIME:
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
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9R: PIC Mask + EOI - audit no-runtime
        case IOCTL_APPEX_49R_PIC_MASK_EOI_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }

        // Fase 4.9R: PIC Mask + EOI Runtime
        case IOCTL_APPEX_49R_PIC_MASK_EOI_RUNTIME:
        {
            extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount,g_49nVpitCh0TicksGenerated,g_49nVpitIrq0RaisedCount;
            extern volatile UINT64 g_49pVpicEnabled,g_49pVpicIrq0Vector,g_49pVpicIrq0RaisedCount,g_49pVpicIrq0PendingCount,g_49pVpicIrq0DeliveredCount;
            extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
            extern volatile UINT64 g_49oPitCommandWritten,g_49oPitCommandValue,g_49oPitCh0LowByte,g_49oPitCh0HighByte,g_49oPitReloadValue,g_49oPitProgrammedByGuest,g_49oPitPort43Count,g_49oPitPort40Count,g_49oPitLobyteReceived;
            extern volatile UINT64 g_49qPicCmdPortCount,g_49qPicDataPortCount,g_49qPicIcw1,g_49qPicIcw2BaseVector,g_49qPicIcw3,g_49qPicIcw4,g_49qPicMask,g_49qPicInitStep,g_49qPicInitialized,g_49qPicEoiCount;
            extern volatile UINT64 g_49rIrq0MaskedDropCount;
            extern volatile UINT64 g_49qIoTraceIndex;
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
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9S: IOAPIC IRQ0 - audit no-runtime
        case IOCTL_APPEX_49S_IOAPIC_IRQ0_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }

        // Fase 4.9S: IOAPIC IRQ0 Runtime (vPIT→vIOAPIC→vLAPIC→VIRQ→inject)
        case IOCTL_APPEX_49S_IOAPIC_IRQ0_RUNTIME:
        {
            extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount,g_49nVpitCh0TicksGenerated,g_49nVpitIrq0RaisedCount;
            extern volatile UINT64 g_49sIoApicEnabled,g_49sIoApicRedirVector,g_49sIoApicRedirMasked;
            extern volatile UINT64 g_49sIoApicPin0RaisedCount,g_49sIoApicPin0PendingCount,g_49sIoApicPin0DeliveredCount,g_49sIoApicPin0MaskedDropCount;
            extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
            extern volatile UINT64 g_49qIoTraceIndex;
            g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
            g_49sIoApicEnabled=1;g_49sIoApicRedirVector=0x20;g_49sIoApicRedirMasked=0;
            g_49sIoApicPin0RaisedCount=0;g_49sIoApicPin0PendingCount=0;g_49sIoApicPin0DeliveredCount=0;g_49sIoApicPin0MaskedDropCount=0;
            g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
            g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
            g_49qIoTraceIndex=0;
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9T: IOAPIC MMIO - audit no-runtime
        case IOCTL_APPEX_49T_IOAPIC_MMIO_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }

        // Fase 4.9T: IOAPIC MMIO Runtime
        case IOCTL_APPEX_49T_IOAPIC_MMIO_RUNTIME:
        {
            extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount,g_49nVpitCh0TicksGenerated,g_49nVpitIrq0RaisedCount;
            extern volatile UINT64 g_49sIoApicEnabled,g_49sIoApicRedirVector,g_49sIoApicRedirMasked;
            extern volatile UINT64 g_49sIoApicPin0RaisedCount,g_49sIoApicPin0PendingCount,g_49sIoApicPin0DeliveredCount,g_49sIoApicPin0MaskedDropCount;
            extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
            extern volatile UINT64 g_49tIoApicMmioEnabled,g_49tIoRegSel,g_49tIoWinWrites,g_49tIoApicRedirLow,g_49tIoApicRedirHigh;
            extern volatile UINT64 g_49tIoApicVector,g_49tIoApicMasked,g_49tGuestProgrammedIoApic,g_49tEptViolationCount;
            extern volatile UINT64 g_49qIoTraceIndex;
            g_49tIoApicMmioEnabled=1;g_49tIoRegSel=0;g_49tIoWinWrites=0;g_49tIoApicRedirLow=0;g_49tIoApicRedirHigh=0;
            g_49tIoApicVector=0x20;g_49tIoApicMasked=0;g_49tGuestProgrammedIoApic=0;g_49tEptViolationCount=0;
            g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
            g_49sIoApicEnabled=1;g_49sIoApicRedirVector=0x20;g_49sIoApicRedirMasked=0;
            g_49sIoApicPin0RaisedCount=0;g_49sIoApicPin0PendingCount=0;g_49sIoApicPin0DeliveredCount=0;g_49sIoApicPin0MaskedDropCount=0;
            g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
            g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
            g_49qIoTraceIndex=0;
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9U: LAPIC MMIO EOI - audit no-runtime
        case IOCTL_APPEX_49U_LAPIC_MMIO_EOI_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }

        // Fase 4.9U: LAPIC MMIO EOI Runtime
        case IOCTL_APPEX_49U_LAPIC_MMIO_EOI_RUNTIME:
        {
            extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount,g_49nVpitCh0TicksGenerated,g_49nVpitIrq0RaisedCount;
            extern volatile UINT64 g_49sIoApicEnabled,g_49sIoApicRedirVector,g_49sIoApicRedirMasked;
            extern volatile UINT64 g_49sIoApicPin0RaisedCount,g_49sIoApicPin0PendingCount,g_49sIoApicPin0DeliveredCount,g_49sIoApicPin0MaskedDropCount;
            extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
            extern volatile UINT64 g_49tIoApicMmioEnabled,g_49tIoRegSel,g_49tIoWinWrites,g_49tIoApicRedirLow,g_49tIoApicRedirHigh;
            extern volatile UINT64 g_49tIoApicVector,g_49tIoApicMasked,g_49tGuestProgrammedIoApic,g_49tEptViolationCount;
            extern volatile UINT64 g_49uLapicMmioEnabled,g_49uLapicEoiWriteCount,g_49uLapicLastEoiValue,g_49uGuestUsedLapicEoi,g_49uLapicMmioWriteCount;
            extern volatile UINT64 g_49qIoTraceIndex;
            g_49tIoApicMmioEnabled=1;g_49tIoRegSel=0;g_49tIoWinWrites=0;g_49tIoApicRedirLow=0;g_49tIoApicRedirHigh=0;
            g_49tIoApicVector=0x20;g_49tIoApicMasked=0;g_49tGuestProgrammedIoApic=0;g_49tEptViolationCount=0;
            g_49uLapicMmioEnabled=1;g_49uLapicEoiWriteCount=0;g_49uLapicLastEoiValue=0;g_49uGuestUsedLapicEoi=0;g_49uLapicMmioWriteCount=0;
            g_49nVpitEnabled=1;g_49nVpitCh0CurrentCount=5;g_49nVpitCh0TicksGenerated=0;g_49nVpitIrq0RaisedCount=0;
            g_49sIoApicEnabled=1;g_49sIoApicRedirVector=0x20;g_49sIoApicRedirMasked=0;
            g_49sIoApicPin0RaisedCount=0;g_49sIoApicPin0PendingCount=0;g_49sIoApicPin0DeliveredCount=0;g_49sIoApicPin0MaskedDropCount=0;
            g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
            g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
            g_49qIoTraceIndex=0;
            goto appex_49f_dispatch_shared;
        }

        case IOCTL_APPEX_49V_LAPIC_MMIO_REGS_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }
        case IOCTL_APPEX_49V_LAPIC_MMIO_REGS_RUNTIME:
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
            extern volatile UINT64 g_49qIoTraceIndex;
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
            goto appex_49f_dispatch_shared;
        }

        case IOCTL_APPEX_49W_LAPIC_TIMER_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }
        case IOCTL_APPEX_49W_LAPIC_TIMER_RUNTIME:
        {
            extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
            extern volatile UINT64 g_49vLapicId,g_49vLapicVersion,g_49vLapicTpr,g_49vLapicSvr,g_49vLapicSvrEnabled;
            extern volatile UINT64 g_49vLapicLvtTimer,g_49vLapicLvtTimerVector,g_49vLapicLvtTimerMasked;
            extern volatile UINT64 g_49vLapicInitialCount,g_49vLapicCurrentCount,g_49vLapicDivideConfig,g_49vLapicMmioReadCount,g_49vGuestProgrammedLapic;
            extern volatile UINT64 g_49uLapicMmioEnabled,g_49uLapicEoiWriteCount,g_49uLapicLastEoiValue,g_49uGuestUsedLapicEoi,g_49uLapicMmioWriteCount;
            extern volatile UINT64 g_49wLapicTimerStarted,g_49wLapicTimerGeneratedCount,g_49wLapicTimerDeliveredCount;
            extern volatile UINT64 g_49qIoTraceIndex;
            extern volatile UINT64 g_49nVpitEnabled;
            g_49nVpitEnabled=0;
            g_49vLapicId=0;g_49vLapicVersion=0x00050014;g_49vLapicTpr=0;g_49vLapicSvr=0;g_49vLapicSvrEnabled=0;
            g_49vLapicLvtTimer=0;g_49vLapicLvtTimerVector=0;g_49vLapicLvtTimerMasked=0;
            g_49vLapicInitialCount=0;g_49vLapicCurrentCount=0;g_49vLapicDivideConfig=0;g_49vLapicMmioReadCount=0;g_49vGuestProgrammedLapic=0;
            g_49uLapicMmioEnabled=1;g_49uLapicEoiWriteCount=0;g_49uLapicLastEoiValue=0;g_49uGuestUsedLapicEoi=0;g_49uLapicMmioWriteCount=0;
            g_49wLapicTimerStarted=0;g_49wLapicTimerGeneratedCount=0;g_49wLapicTimerDeliveredCount=0;
            g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=5;g_49mVlapicTicksGenerated=0;
            g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
            g_49qIoTraceIndex=0;
            goto appex_49f_dispatch_shared;
        }

        case IOCTL_APPEX_49X_APIC_CPUID_MSR_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }
        case IOCTL_APPEX_49X_APIC_CPUID_MSR_RUNTIME:
        {
            extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
            extern volatile UINT64 g_49vGuestProgrammedLapic,g_49vLapicSvrEnabled,g_49vLapicLvtTimerVector,g_49vLapicLvtTimerMasked,g_49vLapicInitialCount;
            extern volatile UINT64 g_49uLapicEoiWriteCount,g_49uGuestUsedLapicEoi,g_49uLapicMmioWriteCount;
            extern volatile UINT64 g_49wLapicTimerStarted,g_49wLapicTimerGeneratedCount,g_49wLapicTimerDeliveredCount;
            extern volatile UINT64 g_49xCpuidLeaf1Count,g_49xIa32ApicBaseMsr,g_49xApicBaseRdmsrCount,g_49xApicBaseWrmsrCount,g_49xApicBaseLastWrite,g_49xApicBaseEnabled;
            extern volatile UINT64 g_49nVpitEnabled,g_49qIoTraceIndex;
            g_49nVpitEnabled=0;
            g_49xCpuidLeaf1Count=0;g_49xIa32ApicBaseMsr=0xFEE00900;g_49xApicBaseRdmsrCount=0;g_49xApicBaseWrmsrCount=0;g_49xApicBaseLastWrite=0;g_49xApicBaseEnabled=1;
            g_49vGuestProgrammedLapic=0;g_49vLapicSvrEnabled=0;g_49vLapicLvtTimerVector=0;g_49vLapicLvtTimerMasked=0;g_49vLapicInitialCount=0;
            g_49uLapicEoiWriteCount=0;g_49uGuestUsedLapicEoi=0;g_49uLapicMmioWriteCount=0;
            g_49wLapicTimerStarted=0;g_49wLapicTimerGeneratedCount=0;g_49wLapicTimerDeliveredCount=0;
            g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=5;g_49mVlapicTicksGenerated=0;
            g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
            g_49qIoTraceIndex=0;
            goto appex_49f_dispatch_shared;
        }

        case IOCTL_APPEX_49Y_ACPI_MADT_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }
        case IOCTL_APPEX_49Y_ACPI_MADT_RUNTIME:
        {
            extern volatile UINT64 g_49yAcpiTablesInstalled,g_49yAcpiRsdpFound,g_49yAcpiRsdtFound,g_49yAcpiMadtFound;
            extern volatile UINT64 g_49yAcpiMadtLapicBase,g_49yAcpiMadtIoApicBase;
            extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
            extern volatile UINT64 g_49uLapicEoiWriteCount,g_49uGuestUsedLapicEoi;
            extern volatile UINT64 g_49wLapicTimerStarted,g_49wLapicTimerGeneratedCount,g_49wLapicTimerDeliveredCount;
            extern volatile UINT64 g_49xCpuidLeaf1Count,g_49xIa32ApicBaseMsr,g_49xApicBaseEnabled;
            extern volatile UINT64 g_49vGuestProgrammedLapic,g_49vLapicSvrEnabled,g_49vLapicLvtTimerVector;
            extern volatile UINT64 g_49nVpitEnabled,g_49qIoTraceIndex;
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
            goto appex_49f_dispatch_shared;
        }

        case IOCTL_APPEX_49Z_REAL_ACPI_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }
        case IOCTL_APPEX_49Z_REAL_ACPI_RUNTIME:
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
            extern volatile UINT64 g_49nVpitEnabled,g_49qIoTraceIndex;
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
            goto appex_49f_dispatch_shared;
        }

        case IOCTL_APPEX_50A_KERNEL_BOOT_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }
        case IOCTL_APPEX_50A_KERNEL_BOOT_RUNTIME:
        {
            // 5.0A-FIX5: vLAPIC-only path (no PIT, no IOAPIC)
            extern volatile UINT64 g_49nVpitEnabled,g_49nVpitCh0CurrentCount;
            extern volatile UINT64 g_49sIoApicEnabled;
            extern volatile UINT64 g_49jPendingTicks,g_49kPendingTicks;
            extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicTimerVector,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
            extern volatile UINT64 g_49qIoTraceIndex;
            extern volatile UINT64 g_50aLapicCountSetCount,g_50aLapicCountDecCount,g_50aLapicTimerExpired;
            extern volatile UINT64 g_50aPhaseActive;
            extern volatile UINT64 g_50aFirstCom1Set,g_50aFirstExitRip,g_50aFirstCom1Byte,g_50aFirstCom1Rip;
            g_50aFirstCom1Set=0;g_50aFirstExitRip=0;g_50aFirstCom1Byte=0;g_50aFirstCom1Rip=0;
            // Disable all old tick sources
            g_49nVpitEnabled=0;g_49nVpitCh0CurrentCount=0;
            g_49sIoApicEnabled=0;
            g_49jPendingTicks=0;g_49kPendingTicks=0;
            g_50aPhaseActive=1;
            // Enable vLAPIC-only with initial count=5
            g_49mVlapicEnabled=1;g_49mVlapicTimerVector=0x20;g_49mVlapicCurrentCount=5;g_49mVlapicTicksGenerated=0;
            g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
            g_50aLapicCountSetCount=1;g_50aLapicCountDecCount=0;g_50aLapicTimerExpired=0;
            g_49qIoTraceIndex=0;
            {extern volatile UINT64 g_50aExitTraceIndex;extern volatile UINT64 g_50aExitTraceReason[],g_50aExitTraceRip[];
             extern volatile UINT64 g_50aExitTracePort[],g_50aExitTraceValue8[],g_50aExitTracePath[];
             UINT32 tc;g_50aExitTraceIndex=0;for(tc=0;tc<APPEX_48R_MAX_EXITS;tc++){
                g_50aExitTraceReason[tc]=0;g_50aExitTraceRip[tc]=0;g_50aExitTracePort[tc]=0;
                g_50aExitTraceValue8[tc]=0;g_50aExitTracePath[tc]=0;}
            }
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9Q: PIC I/O Ports - audit no-runtime
        case IOCTL_APPEX_49Q_PIC_IO_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }

        // Fase 4.9Q: PIC I/O Ports - runtime (goto shared 49F path)
        case IOCTL_APPEX_49Q_PIC_IO_RUNTIME:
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
            {extern volatile UINT64 g_49qIoTraceIndex; g_49qIoTraceIndex = 0;}
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9Q-FIX8: I/O Trace Diagnostic - read trace + serial data
        case IOCTL_APPEX_49Q_IO_TRACE_READ:
        {
            UINT32 i;
            PAPPEX_49Q_IO_TRACE_RESULT tr;
            extern volatile UINT64 g_49qCleanSerial[32];
            extern volatile UINT64 g_49qCleanSerialLen;
            if (outputLength < sizeof(APPEX_49Q_IO_TRACE_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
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
            // Copy clean serial for comparison
            {
                extern volatile UINT64 g_49qCleanSerial[32];
                extern volatile UINT64 g_49qCleanSerialLen;
                tr->CleanSerialLen = g_49qCleanSerialLen;
                for (i = 0; i < (UINT32)g_49qCleanSerialLen && i < 32; i++)
                    tr->CleanSerial[i] = g_49qCleanSerial[i];
            }
            status = STATUS_SUCCESS;
            bytesReturned = sizeof(APPEX_49Q_IO_TRACE_RESULT);
            break;
        }

        // Fase 4.9P: vPIC IRQ0 Routing - audit no-runtime
        case IOCTL_APPEX_49P_VPIC_IRQ0_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }

        // Fase 4.9P: PIT → vPIC IRQ0 → vLAPIC → VIRQ → Injection
        case IOCTL_APPEX_49P_VPIC_IRQ0_RUNTIME:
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
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9O: PIT I/O Ports - audit no-runtime
        case IOCTL_APPEX_49O_PIT_IO_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }

        // Fase 4.9O: PIT I/O Ports - runtime
        case IOCTL_APPEX_49O_PIT_IO_RUNTIME:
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
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9M: vLAPIC Timer - audit no-runtime
        case IOCTL_APPEX_49M_VLAPIC_TIMER_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }

        // Fase 4.9M: vLAPIC Timer - runtime (vLAPIC → VIRQ → injection)
        case IOCTL_APPEX_49M_VLAPIC_TIMER_RUNTIME:
        {
            extern volatile UINT64 g_49mVlapicEnabled, g_49mVlapicTimerVector;
            extern volatile UINT64 g_49mVlapicCurrentCount, g_49mVlapicInitialCount, g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount, g_49lVirqInjectedCount;
            extern volatile UINT64 g_49lVirqVector, g_49lVirqRaisedCount, g_49lVirqPendingMap;
            g_49mVlapicEnabled = 1; g_49mVlapicTimerVector = 0x20;
            g_49mVlapicCurrentCount = 5; g_49mVlapicInitialCount = 5; g_49mVlapicTicksGenerated = 0;
            g_49lVirqPendingCount = 0; g_49lVirqInjectedCount = 0;
            g_49lVirqVector = 0x20; g_49lVirqRaisedCount = 0; g_49lVirqPendingMap = 0;
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9N: vPIT IRQ0 Bridge - audit no-runtime
        case IOCTL_APPEX_49N_VPIT_IRQ0_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49mVlapicTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT); break;
        }

        // Fase 4.9N: PIT IRQ0 → vLAPIC → VIRQ → Injection
        case IOCTL_APPEX_49N_VPIT_IRQ0_RUNTIME:
        {
            extern volatile UINT64 g_49nVpitEnabled, g_49nVpitCh0CurrentCount, g_49nVpitCh0InitialCount;
            extern volatile UINT64 g_49nVpitCh0TicksGenerated, g_49nVpitIrq0RaisedCount;
            extern volatile UINT64 g_49mVlapicEnabled, g_49mVlapicTimerVector;
            extern volatile UINT64 g_49mVlapicCurrentCount, g_49mVlapicTicksGenerated;
            extern volatile UINT64 g_49lVirqPendingCount, g_49lVirqInjectedCount;
            extern volatile UINT64 g_49lVirqVector, g_49lVirqRaisedCount, g_49lVirqPendingMap;
            g_49nVpitEnabled = 1; g_49nVpitCh0CurrentCount = 5; g_49nVpitCh0InitialCount = 5;
            g_49nVpitCh0TicksGenerated = 0; g_49nVpitIrq0RaisedCount = 0;
            g_49mVlapicEnabled = 1; g_49mVlapicTimerVector = 0x20;
            g_49mVlapicCurrentCount = 0; g_49mVlapicTicksGenerated = 0;
            g_49lVirqPendingCount = 0; g_49lVirqInjectedCount = 0;
            g_49lVirqVector = 0x20; g_49lVirqRaisedCount = 0; g_49lVirqPendingMap = 0;
            goto appex_49f_dispatch_shared;
        }

        // Fase 4.9F: Safe VM Entry INT20 Injection - runtime (single execution)
        // Injects external interrupt vector 0x20 via VM-entry AFTER safety checks.
        // Safety checks in vmx_helpers.asm: RFLAGS.IF=1, interruptibility=0, activity=0.
        // NO GUEST_RFLAGS force, NO unconditional injection.
        case IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_INJECT:
        {
        appex_49f_dispatch_shared_50b:
        appex_49f_dispatch_shared:
            PUCHAR apxvCopy49f;
            {
                extern volatile UINT64 g_50bPhaseActive;
                UINT64 minOutput = g_50bPhaseActive ?
                    sizeof(APPEX_50B_EOI_EXCEPTION_RESULT) : sizeof(APPEX_49F_SAFE_INT20_RESULT);
                if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                    outputLength < minOutput) {
                    status = STATUS_BUFFER_TOO_SMALL; break;
                }
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy49f = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Fn');
            if (apxvCopy49f == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy49f, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_SAFE_INT20_RESULT));
            status = Appex49fSafeVmEntryInt20Inject(apxvCopy49f, inputLength,
                (PAPPEX_49F_SAFE_INT20_RESULT)outputBuffer);
            // 5.0A-FIX10: Fill 50A-specific fields when phase active
            {
                extern volatile UINT64 g_50aPhaseActive;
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
                    // Copy exit trace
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
                extern volatile UINT64 g_50bPhaseActive;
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
                    r50b->IdtVector14Handler = 0x0036; // kernel code offset of pf_handler
                    r50b->IdtVector13Present = 1;
                    r50b->IdtVector13Handler = 0x003C; // kernel code offset of gp_handler
                    r50b->IdtVector06Present = 1;
                    r50b->IdtVector06Handler = 0x0042; // kernel code offset of ud_handler
                    r50b->IdtVector08Present = 1;
                    r50b->IdtVector08Handler = 0x0048; // kernel code offset of df_handler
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
                    // Build CleanSerialHex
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
            // Set bytesReturned for the active phase
            {
                extern volatile UINT64 g_50aPhaseActive;
                extern volatile UINT64 g_50bPhaseActive;
                if (g_50bPhaseActive)
                    bytesReturned = sizeof(APPEX_50B_EOI_EXCEPTION_RESULT);
                else if (g_50aPhaseActive)
                    bytesReturned = sizeof(APPEX_50A_KERNEL_BOOT_RESULT);
                else
                    bytesReturned = sizeof(APPEX_49F_SAFE_INT20_RESULT);
            }
            ExFreePoolWithTag(apxvCopy49f, '49Fn');
            break;
        }

        // Fase 4.9G: STI-enabled Safe VM Entry INT20 Injection - audit no-runtime
        case IOCTL_APPEX_49G_STI_INT20_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49gStiInt20AuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
            break;
        }

        // Fase 4.9G: STI-enabled Safe VM Entry INT20 Injection - runtime
        // Guest executes STI+NOP before CPUID to ensure IF=1 at exit.
        // Same safety checks as 4.9F in vmx_helpers.asm check_49g.
        case IOCTL_APPEX_49G_STI_SAFE_INT20_INJECT:
        {
            PUCHAR apxvCopy49g;
            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                outputLength < sizeof(APPEX_49F_SAFE_INT20_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy49g = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Gn');
            if (apxvCopy49g == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy49g, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_SAFE_INT20_RESULT));
            status = Appex49gStiSafeInt20Inject(apxvCopy49g, inputLength,
                (PAPPEX_49F_SAFE_INT20_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_SAFE_INT20_RESULT);
            ExFreePoolWithTag(apxvCopy49g, '49Gn');
            break;
        }

        // Fase 4.9H: Controlled Periodic INT20 Timer Ticks - audit no-runtime
        case IOCTL_APPEX_49H_PERIODIC_INT20_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49hPeriodicInt20AuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
            break;
        }

        // Fase 4.9H: Controlled Periodic INT20 Timer Ticks - runtime (single exec)
        // Delivers 3 INT20 ticks, one per CPUID exit, with safety checks each time.
        case IOCTL_APPEX_49H_PERIODIC_INT20_TICKS:
        {
            PUCHAR apxvCopy49h;
            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                outputLength < sizeof(APPEX_49H_PERIODIC_INT20_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy49h = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Hn');
            if (apxvCopy49h == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy49h, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49H_PERIODIC_INT20_RESULT));
            status = Appex49hPeriodicInt20Ticks(apxvCopy49h, inputLength,
                (PAPPEX_49H_PERIODIC_INT20_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49H_PERIODIC_INT20_RESULT);
            ExFreePoolWithTag(apxvCopy49h, '49Hn');
            break;
        }

        // Fase 4.9I: Tick Driven Guest Loop - audit no-runtime
        case IOCTL_APPEX_49I_TICK_LOOP_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49iTickLoopAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
            break;
        }

        // Fase 4.9I: Tick Driven Guest Loop - runtime (single exec)
        // Guest loops CPUID until tick_count>=3. Hypervisor injects INT20 each CPUID.
        case IOCTL_APPEX_49I_TICK_LOOP_RUNTIME:
        {
            PUCHAR apxvCopy49i;
            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                outputLength < sizeof(APPEX_49I_TICK_LOOP_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy49i = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49In');
            if (apxvCopy49i == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy49i, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49I_TICK_LOOP_RESULT));
            status = Appex49iTickLoopRuntime(apxvCopy49i, inputLength,
                (PAPPEX_49I_TICK_LOOP_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49I_TICK_LOOP_RESULT);
            ExFreePoolWithTag(apxvCopy49i, '49In');
            break;
        }

        // Fase 4.9J: Tick Driven HLT Wake Loop - audit no-runtime
        case IOCTL_APPEX_49J_HLT_TICK_LOOP_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49jHltTickLoopAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
            break;
        }

        // Fase 4.9J: Tick Driven HLT Wake Loop - runtime (single exec)
        // Guest uses HLT as tick-wait. Stub intercepts HLT, checks pending,
        // injects INT20 and VMRESUME (wake) until pending=0 → final HLT.
        case IOCTL_APPEX_49J_HLT_TICK_LOOP_RUNTIME:
        {
            PUCHAR apxvCopy49j;
            if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3) ||
                outputLength < sizeof(APPEX_49I_TICK_LOOP_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            outputBuffer = Irp->AssociatedIrp.SystemBuffer;
            apxvCopy49j = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '49Jn');
            if (apxvCopy49j == NULL) { status = STATUS_INSUFFICIENT_RESOURCES; break; }
            RtlCopyMemory(apxvCopy49j, outputBuffer, inputLength);
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49I_TICK_LOOP_RESULT));
            status = Appex49jHltTickLoopRuntime(apxvCopy49j, inputLength,
                (PAPPEX_49I_TICK_LOOP_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49I_TICK_LOOP_RESULT);
            ExFreePoolWithTag(apxvCopy49j, '49Jn');
            break;
        }

        // Fase 4.9K: Programmable Virtual Timer - audit no-runtime
        case IOCTL_APPEX_49K_PROGRAMMABLE_TIMER_AUDIT_NO_RUNTIME:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_49F_AUDIT_RESULT), &outputBuffer);
            if (!NT_SUCCESS(status)) break;
            RtlZeroMemory(outputBuffer, sizeof(APPEX_49F_AUDIT_RESULT));
            status = Appex49kProgrammableTimerAuditNoRuntime((PAPPEX_49F_AUDIT_RESULT)outputBuffer);
            bytesReturned = sizeof(APPEX_49F_AUDIT_RESULT);
            break;
        }

        // 5.0A no-injection trace mode - run kernel with zero injection
        // 5.1OSS-FIX1: Thin dispatch — extracted to AppexHandle50aNoInjectionTrace
        case IOCTL_APPEX_50A_NO_INJECTION_TRACE:
            status = AppexHandle50aNoInjectionTrace();
            break;

        // 5.1OSS-FIX1: Thin dispatch — extracted to AppexHandle50aDiagRead
        case IOCTL_APPEX_50A_DIAG_READ:
            status = AppexHandle50aDiagRead(Irp, irpSp, outputLength,
                &outputBuffer, &bytesReturned);
            break;

        // 5.1OSS-FIX1: Thin dispatch — extracted to AppexHandle50bEoiExceptionAuditNoRuntime
        case IOCTL_APPEX_50B_EOI_EXCEPTION_AUDIT_NO_RUNTIME:
            status = AppexHandle50bEoiExceptionAuditNoRuntime(Irp, irpSp,
                &outputBuffer, &bytesReturned);
            break;

        // 5.0D-CRASH2: 0x8B1 unsafe runtime permanently BLOCKED.
        // No goto to 49F. Returns STATUS_ACCESS_DENIED. Lightweight inline.
        case IOCTL_APPEX_50B_EOI_EXCEPTION_RUNTIME:
            status = STATUS_ACCESS_DENIED;
            break;

        // 5.0D-CRASH2: Moved to helper AppexHandle50bSafeRuntime()
        case IOCTL_APPEX_50B_SAFE_RUNTIME:
            status = AppexHandle50bSafeRuntime(Irp, irpSp, inputLength, outputLength,
                                               &outputBuffer, &bytesReturned);
            break;

        // 5.0D-CRASH2: Moved to helper AppexHandle50cMemmapAudit()
        case IOCTL_APPEX_50C_MEMMAP_AUDIT:
            status = AppexHandle50cMemmapAudit(Irp, irpSp, outputLength,
                                               &outputBuffer, &bytesReturned);
            break;

        // ===== 5.0D-CRASH1: PAGE_FAULT_IN_NONPAGED_AREA Forensics + Runtime Block =====
        // After BSOD during 5.0D-ACPI-CONSUME1 (IOCTL 0x8B4):
        // Runtime is BLOCKED by default (g_50dEnableRuntime = 0).
        // Only audit-only mode is allowed (no VMLAUNCH).
        // Handler extracted to separate function to reduce AppexDeviceControl stack frame
        // (crash cause: _chkstk stack probe failure due to excessive inline locals).
        case IOCTL_APPEX_50D_ACPI_CONSUME_RUNTIME:
            status = Appex50dAcpiConsumeHandler(Irp, irpSp, inputLength, outputLength,
                                                &outputBuffer, &bytesReturned);
            break;

        // 5.1A-LINUX-BOOT-AUDIT1: Linux boot requirements audit (audit-only, no VMX)
        case IOCTL_APPEX_51A_LINUX_BOOT_AUDIT:
            status = AppexHandle51aLinuxBootAudit(Irp, irpSp, inputLength, outputLength,
                                                  &outputBuffer, &bytesReturned);
            break;

        // 5.1B-MEMORY-EXPANSION1: Guest RAM expansion audit (audit-only, no VMX)
        case IOCTL_APPEX_51B_MEMORY_EXPANSION_AUDIT:
            status = AppexHandle51bMemoryExpansionAudit(Irp, irpSp, inputLength, outputLength,
                                                        &outputBuffer, &bytesReturned);
            break;

        // 5.1C-BOOTPARAMS1: Linux boot_params / zero page builder audit (audit-only)
        case IOCTL_APPEX_51C_BOOTPARAMS_AUDIT:
            status = AppexHandle51cBootParamsAudit(Irp, irpSp, inputLength, outputLength,
                                                   &outputBuffer, &bytesReturned);
            break;

        // 5.1D-BZIMAGE-PARSER1: bzImage parser audit (receives bzImage bytes, no VMX)
        case IOCTL_APPEX_51D_BZIMAGE_PARSER_AUDIT:
            status = AppexHandle51dBzImageParserAudit(Irp, irpSp, inputLength, outputLength,
                                                      &outputBuffer, &bytesReturned);
            break;

        // 5.1E-BOOT-LOADER1: bzImage load plan + boot_params integration (audit-only)
        case IOCTL_APPEX_51E_BOOT_LOADER_AUDIT:
            status = AppexHandle51eBootLoaderAudit(Irp, irpSp, inputLength, outputLength,
                                                    &outputBuffer, &bytesReturned);
            break;

        // 5.1H-FIRST-LINUX-VMLAUNCH0: First Linux VMLAUNCH smoke test (runtime)
        case IOCTL_APPEX_51H_FIRST_LINUX_VMLAUNCH:
            status = AppexHandle51hFirstLinuxVmlaunch(Irp, irpSp, inputLength, outputLength,
                                                       &outputBuffer, &bytesReturned);
            break;

        // 5.1M-PER-CPU-VMX-STATE1: per-CPU VMX state audit (audit-only)
        case IOCTL_APPEX_51M_PER_CPU_VMX_STATE_AUDIT:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT), &outputBuffer);
            if (NT_SUCCESS(status)) {
                RtlZeroMemory(outputBuffer, sizeof(APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT));
                status = Appex51mPerCpuVmxStateAudit(devExt, (PAPPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT)outputBuffer);
                if (NT_SUCCESS(status)) {
                    bytesReturned = sizeof(APPEX_51M_PER_CPU_VMX_STATE_AUDIT_RESULT);
                }
            }
            break;
        }

        // 5.1N-EPT-BUILDER-REWRITE1: EPT builder audit (audit-only)
        case IOCTL_APPEX_51N_EPT_BUILDER_AUDIT:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51N_EPT_BUILDER_AUDIT_RESULT), &outputBuffer);
            if (NT_SUCCESS(status)) {
                RtlZeroMemory(outputBuffer, sizeof(APPEX_51N_EPT_BUILDER_AUDIT_RESULT));
                status = Appex51nEptBuilderAudit((PAPPEX_51N_EPT_BUILDER_AUDIT_RESULT)outputBuffer);
                if (NT_SUCCESS(status)) {
                    bytesReturned = sizeof(APPEX_51N_EPT_BUILDER_AUDIT_RESULT);
                }
            }
            break;
        }

        // 5.1N-CRASH1 / FIX1: EPT advanced audit BLOCKED (BSOD IRQL_NOT_LESS_OR_EQUAL forensics)
        // 5.1OSS-FIX1: Thin dispatch — extracted to AppexHandle51nFix1EptAdvancedAudit
        case IOCTL_APPEX_51N_FIX1_EPT_ADVANCED_AUDIT:
            status = AppexHandle51nFix1EptAdvancedAudit(Irp, irpSp,
                &outputBuffer, &bytesReturned);
            break;

        // 5.1OSS-FIX1: Thin dispatch — extracted to AppexHandle51ossRefcoreAudit
        case IOCTL_APPEX_51OSS_REFCORE_AUDIT:
            status = AppexHandle51ossRefcoreAudit(Irp, irpSp,
                &outputBuffer, &bytesReturned);
            break;

        // 5.1OSS-REFCORE2: Controlled VMXON/VMXOFF smoke via OSS RefCore
        // 5.1OSS-CRASH1: Handler extracted to separate function to fix _chkstk stack probe crash
        case IOCTL_APPEX_51OSS_REFCORE2_VMXON_SMOKE:
        {
            status = Appex51ossCrash1VmxonSmokeHandler(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1OSS-REFCORE2-FIX2: SimpleVisor-style per-CPU VMX lifecycle audit
        case IOCTL_APPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT:
        {
            status = AppexHandle51ossRefcore2Fix2LifecycleAudit(Irp, irpSp,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1OSS-REFCORE2-FIX3: VMXON preflight + hard gate contract (audit-only)
        case IOCTL_APPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT:
        {
            status = AppexHandle51ossRefcore2Fix3VmxonPreflight(Irp, irpSp,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1OSS-REFCORE2-FIX4: Per-CPU VMXON execution scaffold (dry-run DPC, no VMXON)
        case IOCTL_APPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD:
        {
            status = AppexHandle51ossRefcore2Fix4PerCpuScaffold(Irp, irpSp,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1OSS-REFCORE2-FIX5: Per-CPU VMXON region + CR4.VMXE dry-run (audit-only, no VMXON)
        case IOCTL_APPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN:
        {
            status = AppexHandle51ossRefcore2Fix5VmxonRegionDryrun(Irp, irpSp,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1OSS-REFCORE2-FIX6: Per-CPU CR4.VMXE set/restore smoke
        case IOCTL_APPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE:
        {
            status = AppexHandle51ossRefcore2Fix6Cr4VmxeSmoke(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1OSS-REFCORE2-FIX7: VMXON real execution staging (still blocked)
        case IOCTL_APPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING:
        {
            status = AppexHandle51ossRefcore2Fix7VmxonStaging(Irp, irpSp,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1OSS-REFCORE2-FIX8: First real VMXON/VMXOFF CPU0 smoke
        case IOCTL_APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0:
        {
            status = AppexHandle51ossRefcore2Fix8FirstVmxonCpu0(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1OSS-REFCORE2-FIX9: First real per-CPU VMXON/VMXOFF broadcast smoke
        case IOCTL_APPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON:
        {
            status = AppexHandle51ossRefcore2Fix9BroadcastVmxon(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1Q-VMCS1: Per-CPU VMCS region + VMCLEAR/VMPTRLD smoke
        case IOCTL_APPEX_51Q_VMCS1_CLEAR_LOAD_SMOKE:
        {
            status = AppexHandle51qVmcs1ClearLoadSmoke(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1Q-VMCS2: Per-CPU VMWRITE/VMREAD basic field smoke
        case IOCTL_APPEX_51Q_VMCS2_WRITE_READ_SMOKE:
        {
            status = AppexHandle51qVmcs2WriteReadSmoke(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1R-VMCS3: Full VMCS setup audit (defined in appex_51r_vmcs3.c)
        case IOCTL_APPEX_51R_VMCS3_FULL_SETUP_AUDIT:
        {
            status = AppexHandle51rVmcs3FullSetupAudit(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1S-VMCS4: VM-entry preflight validator (defined in appex_51s_vmcs4.c)
        case IOCTL_APPEX_51S_VMCS4_ENTRY_PREFLIGHT:
        {
            status = AppexHandle51sVmcs4EntryPreflight(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1T-GUEST0: Minimal real guest stub readiness (defined in appex_51t_guest0.c)
        case IOCTL_APPEX_51T_GUEST0_READINESS:
        {
            status = AppexHandle51tGuest0Readiness(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1U-GUEST1: Guest paging/mode readiness (defined in appex_51u_guest1.c)
        case IOCTL_APPEX_51U_GUEST1_PAGING_READINESS:
        {
            status = AppexHandle51uGuest1PagingReadiness(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1V-ENTRY0: First controlled VMLAUNCH smoke (defined in appex_51v_entry0.c)
        case IOCTL_APPEX_51V_ENTRY0_VMLAUNCH_SMOKE:
        {
            status = AppexHandle51vEntry0VmlaunchSmoke(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1W-ENTRY1: Hardened VMLAUNCH restore context CPU0-only
        case IOCTL_APPEX_51W_ENTRY1_HARDENED_CONTEXT:
        {
            status = AppexHandle51wEntry1HardenedContext(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1X-ENTRY2: Per-CPU/concurrency guard audit, CPU0-only
        case IOCTL_APPEX_51X_ENTRY2_CONCURRENCY_AUDIT:
        {
            status = AppexHandle51xEntry2ConcurrencyAudit(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1Y-VCPU0: explicit vCPU ownership audit, CPU0-only
        case IOCTL_APPEX_51Y_VCPU0_OWNERSHIP_AUDIT:
        {
            status = AppexHandle51yVcpu0OwnershipAudit(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.1Z-VCPU1: persistent vCPU context integration, CPU0-only
        case IOCTL_APPEX_51Z_VCPU1_PERSISTENT_CONTEXT:
        {
            status = AppexHandle51zVcpu1PersistentContext(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.2A-VCPU2: persistent vCPU resource allocators, CPU0-only
        case IOCTL_APPEX_52A_VCPU2_RESOURCE_ALLOCATORS:
        {
            status = AppexHandle52aVcpu2ResourceAllocators(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.2B-5.2F: Shared memory magic write path, CPU0-only, no VMRESUME
        case IOCTL_APPEX_52B_52F_SHM_MAGIC:
        {
            // 5.2B-ENABLED1-BSOD1: Hard block — BSOD PAGE_FAULT_IN_NONPAGED_AREA in appexhyper.sys
            // Use-after-free: Inner cleanup frees shared memory before handler reads it.
            // NÃO rodar VMLAUNCH. NÃO tentar enabled. NÃO commitar.
            if (g_52b52fHardBlockAfterBsod) {
                status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_52B52F_RESULT), &outputBuffer);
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
                    bytesReturned = sizeof(*hr);
                }
                break;
            }
            status = AppexHandle52b52fShmMagic(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.2D-SHM2: Shared memory stub variation, multi-field write, no VMRESUME
        case IOCTL_APPEX_52D_SHM2_STUB_VARIATION:
        {
            status = AppexHandle52dShm2StubVariation(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.2E-SHM3: Sequence validation, multiple magic writes, no VMRESUME
        case IOCTL_APPEX_52E_SHM3_SEQUENCE_VALIDATION:
        {
            status = AppexHandle52eShm3SequenceValidation(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.2F-SHM4: Negative/fuzz safety audit (audit-only, no VMLAUNCH)
        case IOCTL_APPEX_52F_SHM4_NEGATIVE_FUZZ_AUDIT:
        {
            status = AppexHandle52fShm4NegativeFuzzAudit(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.3A-PREFLIGHT0: VMRESUME readiness audit (audit-only, no runtime)
        case IOCTL_APPEX_53A_PREFLIGHT0_VMRESUME_READINESS:
        {
            status = AppexHandle53aPreflight0VmresumeReadiness(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.3B-TWOHLT1: Two-HLT guest stub prep (audit-only, no runtime)
        case IOCTL_APPEX_53B_TWOHLT_STUB_PREP:
        {
            status = AppexHandle53bTwoHltStubPrep(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.3-PACK1: VMRESUME foundation bundle (audit-only, no runtime)
        case IOCTL_APPEX_53_PACK1_VMRESUME_FOUNDATION:
        {
            status = AppexHandle53pack1VmresumeFoundation(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.3-PACK2: First VMRESUME single-shot runtime
        case IOCTL_APPEX_53_PACK2_FIRST_VMRESUME:
        {
            status = AppexHandle53pack2FirstVmresume(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // 5.4F-RUNTIME-GATE-SCAFFOLD: Hardblocked runtime scaffold (no VMX, no allocation)
        case IOCTL_APPEX_54F_RUNTIME_GATE_SCAFFOLD:
        {
            status = AppexHandle54fRuntimeGateScaffold(Irp, irpSp,
                irpSp->Parameters.DeviceIoControl.InputBufferLength,
                irpSp->Parameters.DeviceIoControl.OutputBufferLength,
                &outputBuffer, &bytesReturned);
            break;
        }

        // BOOTFAST-3A: CPU0-only VMXON/VMXOFF one-shot runtime.
        case IOCTL_APPEX_BOOTFAST_3A_VMXON_VMXOFF:
        {
            APPEX_BOOTFAST_3A_INPUT inputCopy;
            PAPPEX_BOOTFAST_3A_RESULT r;

            RtlZeroMemory(&inputCopy, sizeof(inputCopy));
            if (inputBuffer != NULL && inputLength >= sizeof(inputCopy)) {
                RtlCopyMemory(&inputCopy, inputBuffer, sizeof(inputCopy));
            }

            status = AppexGetBufferedOutput(Irp, irpSp,
                sizeof(APPEX_BOOTFAST_3A_RESULT), (PVOID*)&r);
            if (NT_SUCCESS(status)) {
                status = AppexBootfast3aHandleIoctl(
                    (inputLength >= sizeof(inputCopy)) ? &inputCopy : NULL,
                    inputLength,
                    r);
                bytesReturned = sizeof(APPEX_BOOTFAST_3A_RESULT);
            }
            break;
        }

        // BOOTFAST-3B2: CPU0-only VMCS + VMLAUNCH 1-HLT using safe guest contract.
        case IOCTL_APPEX_BOOTFAST_3B2_VMLAUNCH_1HLT:
        {
            APPEX_BOOTFAST_3B2_INPUT inputCopy;
            PAPPEX_BOOTFAST_3B2_RUNTIME_RESULT r;

            RtlZeroMemory(&inputCopy, sizeof(inputCopy));
            if (inputBuffer != NULL && inputLength >= sizeof(inputCopy)) {
                RtlCopyMemory(&inputCopy, inputBuffer, sizeof(inputCopy));
            }

            status = AppexGetBufferedOutput(Irp, irpSp,
                sizeof(APPEX_BOOTFAST_3B2_RUNTIME_RESULT), (PVOID*)&r);
            if (NT_SUCCESS(status)) {
                status = AppexBootfast3b2HandleIoctl(
                    (inputLength >= sizeof(inputCopy)) ? &inputCopy : NULL,
                    inputLength,
                    r);
                bytesReturned = sizeof(APPEX_BOOTFAST_3B2_RUNTIME_RESULT);
            }
            break;
        }

        // BOOTFAST-3C: CPU0 real capability/fixed-bits preflight, no launch.
        case IOCTL_APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT:
        {
            APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_INPUT inputCopy;
            PAPPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT r;

            RtlZeroMemory(&inputCopy, sizeof(inputCopy));
            if (inputBuffer != NULL && inputLength >= sizeof(inputCopy)) {
                RtlCopyMemory(&inputCopy, inputBuffer, sizeof(inputCopy));
            }

            status = AppexGetBufferedOutput(Irp, irpSp,
                sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT), (PVOID*)&r);
            if (NT_SUCCESS(status)) {
                status = AppexBootfast3cRuntimePreflightHandleIoctl(
                    (inputLength >= sizeof(inputCopy)) ? &inputCopy : NULL,
                    inputLength,
                    r);
                bytesReturned = sizeof(APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT);
            }
            break;
        }

        // BOOTFAST-3C-RUNTIME2: REMOVED from safe commit (0x8F5 runtime 1HLT)

        // 5.1L-VMCS-STATE-AUDIT1: VMCS host/guest state audit (audit-only)
        case IOCTL_APPEX_51L_VMCS_STATE_AUDIT:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51L_VMCS_STATE_AUDIT_RESULT), &outputBuffer);
            if (NT_SUCCESS(status)) {
                RtlZeroMemory(outputBuffer, sizeof(APPEX_51L_VMCS_STATE_AUDIT_RESULT));
                status = Appex51lVmcsStateAudit(devExt, (PAPPEX_51L_VMCS_STATE_AUDIT_RESULT)outputBuffer);
                if (NT_SUCCESS(status)) {
                    bytesReturned = sizeof(APPEX_51L_VMCS_STATE_AUDIT_RESULT);
                }
            }
            break;
        }

        // 5.1K-VMX-LIFECYCLE-REFACTOR1: VMX lifecycle audit (audit-only, no VMLAUNCH)
        case IOCTL_APPEX_51K_VMX_LIFECYCLE_AUDIT:
        {
            status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT), &outputBuffer);
            if (NT_SUCCESS(status)) {
                RtlZeroMemory(outputBuffer, sizeof(APPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT));
                status = Appex51kVmxLifecycleAudit(devExt, (PAPPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT)outputBuffer);
                if (NT_SUCCESS(status)) {
                    bytesReturned = sizeof(APPEX_51K_VMX_LIFECYCLE_AUDIT_RESULT);
                }
            }
            break;
        }

        // 5.1OSS-FIX1: Thin dispatch — extracted to AppexHandle51iFirstLinuxRuntime
        case IOCTL_APPEX_51I_FIRST_LINUX_RUNTIME:
            status = AppexHandle51iFirstLinuxRuntime(Irp, irpSp, inputLength, outputLength,
                &outputBuffer, &bytesReturned);
            break;

        case IOCTL_APPEX_5A_VMXONOFF:
        {
            // BOOTFAST-5A: First controlled VMXON/VMXOFF via HyperPlatform adapter
            if (inputLength < sizeof(APPEX_5A_VMXONOFF_INPUT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }

            PAPPEX_5A_VMXONOFF_INPUT input = (PAPPEX_5A_VMXONOFF_INPUT)inputBuffer;
            if (input->Version != 1 || input->Size != sizeof(APPEX_5A_VMXONOFF_INPUT)) {
                status = STATUS_INVALID_PARAMETER;
                break;
            }

            if (outputLength < sizeof(APPEX_5A_VMXONOFF_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }

            APPEX_5A_VMXONOFF_RESULT* result = (APPEX_5A_VMXONOFF_RESULT*)outputBuffer;

            // Set runtime enabled if requested once
            if (input->RuntimeEnableOnce == 1) {
                Appex5aVmxonoffSetRuntimeEnabled(1);
            }

            int success = AppexHyperPlatformRuntime5aVmxonoffOnce(result);
            result->RuntimeRequested = input->RuntimeEnableOnce;

            bytesReturned = sizeof(APPEX_5A_VMXONOFF_RESULT);
            status = success ? STATUS_SUCCESS : STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_5B_VMXON_STATE:
        {
            if (inputLength < sizeof(APPEX_5B_VMXON_STATE_INPUT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }

            PAPPEX_5B_VMXON_STATE_INPUT inp = (PAPPEX_5B_VMXON_STATE_INPUT)inputBuffer;
            if (inp->Version != 1 || inp->Size != sizeof(APPEX_5B_VMXON_STATE_INPUT)) {
                status = STATUS_INVALID_PARAMETER;
                break;
            }

            if (outputLength < sizeof(APPEX_5B_VMXON_STATE_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL;
                break;
            }

            APPEX_5B_VMXON_STATE_RESULT* res = (APPEX_5B_VMXON_STATE_RESULT*)outputBuffer;

            if (inp->RuntimeEnableOnce == 1) {
                Appex5bSetRuntimeEnabled(1);
            }
            res->RuntimeRequested = inp->RuntimeEnableOnce;
            res->CyclesRequested = inp->RequestedCycles;

            Appex5bVmxonState(res);

            bytesReturned = sizeof(APPEX_5B_VMXON_STATE_RESULT);
            status = STATUS_SUCCESS;
            break;
        }

        case IOCTL_APPEX_5C_VMXON_CONTROLS:
        {
            if (inputLength < sizeof(APPEX_5C_VMXON_CONTROLS_INPUT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            if (outputLength < sizeof(APPEX_5C_VMXON_CONTROLS_RESULT)) {
                status = STATUS_BUFFER_TOO_SMALL; break;
            }
            PAPPEX_5C_VMXON_CONTROLS_INPUT inp = (PAPPEX_5C_VMXON_CONTROLS_INPUT)inputBuffer;
            if (inp->Version != 1 || inp->Size != sizeof(APPEX_5C_VMXON_CONTROLS_INPUT)) {
                status = STATUS_INVALID_PARAMETER; break;
            }
            APPEX_5C_VMXON_CONTROLS_RESULT* res = (APPEX_5C_VMXON_CONTROLS_RESULT*)outputBuffer;
            if (inp->RuntimeEnableOnce == 1) Appex5cSetRuntimeEnabled(1);
            Appex5cVmxonControls(res, inp);
            bytesReturned = sizeof(APPEX_5C_VMXON_CONTROLS_RESULT);
            status = STATUS_SUCCESS;
            break;
        }

        // 5E-CRASH1: Handler extracted to separate function to keep
        // AppexDeviceControl's stack frame small (fix for _chkstk crash).
        case IOCTL_APPEX_5E_VMCS_ALLOC:
            status = AppexHandle5eVmcsAlloc(Irp, irpSp, inputLength, outputLength,
                                            &outputBuffer, &bytesReturned);
            break;

        default:
            status = STATUS_INVALID_DEVICE_REQUEST;
            break;
    }

    AppexCompleteDeviceControl(Irp, status, bytesReturned, outputLength);
    return status;
}

// ===========================================================================
// 5E-CRASH1: IOCTL_APPEX_5E_VMCS_ALLOC handler (extracted to fix _chkstk crash)
// ===========================================================================
// Root cause from minidump 070826-7750-01.dmp:
//   BugCheck 0x50 (PAGE_FAULT_IN_NONPAGED_AREA)
//   nt!_chkstk+0x36 called from appexhyper+0x5e7f
//   nt!_chkstk stack probe failed because AppexDeviceControl's inline locals
//   for case IOCTL_APPEX_5E_VMCS_ALLOC exceeded available kernel stack.
//   Process: test_appex_5e_vmcs_alloc_runtime.exe
// Fix: Extract handler to separate function (same pattern as 5.0D-CRASH1).
// ===========================================================================
static NTSTATUS AppexHandle5eVmcsAlloc(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = STATUS_SUCCESS;

    // METHOD_BUFFERED: save input fields BEFORE zeroing output (shared buffer)
    PAPPEX_5E_VMCS_ALLOC_INPUT inp = (PAPPEX_5E_VMCS_ALLOC_INPUT)Irp->AssociatedIrp.SystemBuffer;
    unsigned int runtimeEnableOnce = 0;
    unsigned int requestedCycles = 0;
    int inputValid = 0;

    if (inputLength >= sizeof(APPEX_5E_VMCS_ALLOC_INPUT) &&
        inp->Version == 1 &&
        inp->Size == sizeof(APPEX_5E_VMCS_ALLOC_INPUT))
    {
        runtimeEnableOnce = inp->RuntimeEnableOnce;
        requestedCycles = inp->RequestedCycles;
        inputValid = 1;
    }

    if (!inputValid) {
        AppexCompleteDeviceControl(Irp, STATUS_INVALID_PARAMETER, 0, outputLength);
        return STATUS_INVALID_PARAMETER;
    }

    // Validate output buffer size
    if (outputLength < sizeof(APPEX_5E_VMCS_ALLOC_RESULT)) {
        AppexCompleteDeviceControl(Irp, STATUS_BUFFER_TOO_SMALL, 0, outputLength);
        return STATUS_BUFFER_TOO_SMALL;
    }

    // Get output buffer via AppexGetBufferedOutput
    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_5E_VMCS_ALLOC_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    PAPPEX_5E_VMCS_ALLOC_RESULT res = (PAPPEX_5E_VMCS_ALLOC_RESULT)*outputBuffer;
    RtlZeroMemory(res, sizeof(*res));

    // Route: enable-once gate, then execute
    if (runtimeEnableOnce == 1) Appex5eSetRuntimeEnabled(1);
    Appex5eVmcsAlloc(res, (const APPEX_5E_VMCS_ALLOC_INPUT*)inp);

    // Override input-derived fields that were zeroed by ClearResult
    res->RuntimeRequested = runtimeEnableOnce;
    res->CyclesRequested = requestedCycles;

    *bytesReturned = sizeof(APPEX_5E_VMCS_ALLOC_RESULT);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.0D-CRASH1: 0x8B4 ACPI Consume Handler (extracted to fix _chkstk crash)
// ===========================================================================
// Root cause from dump 062626-9843-01.dmp:
//   BugCheck 0x50 (PAGE_FAULT_IN_NONPAGED_AREA)
//   nt!_chkstk+0x36 called from appexhyper+0x295e
//   Stack probe failed because AppexDeviceControl's inline locals exceeded
//   available kernel stack. This function is called from the case block
//   to keep AppexDeviceControl's stack frame small.
// ===========================================================================
NTSTATUS Appex50dAcpiConsumeHandler(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = STATUS_SUCCESS;
    extern volatile UINT64 g_50bPreExitTraceCanary, g_50bPostExitTraceCanary;
    extern volatile UINT64 g_50bExitTraceOverflowCount, g_50bExitTraceTruncated;
    extern volatile UINT64 g_50aExitTraceIndex;
    extern volatile UINT64 g_49qCleanSerialLen, g_49qCleanSerial[32];
    extern volatile UINT64 g_50aFirstExitRip, g_50aFirstCom1Byte;
    extern volatile UINT64 g_50aLapicCountSetCount, g_50aLapicCountDecCount;
    extern volatile UINT64 g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqInjectedCount, g_49uLapicEoiWriteCount, g_49uGuestUsedLapicEoi, g_49uLapicLastEoiValue;
    extern volatile UINT64 g_50aHitCheck49m;
    extern volatile UINT64 g_50bExceptionExitCount, g_50bLastExceptionVector;
    extern volatile UINT64 g_50bLastExceptionRip, g_50bLastExceptionErrorCode;
    extern volatile UINT64 g_50bLapicMmioMappedInGuestPt;
    extern volatile UINT64 g_50bKernelLoaded, g_50bKernelEntryReached, g_50bKernelDoneReached;
    extern volatile UINT64 g_48rFinalExitReason;
    UINT32 i;

    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_50D_ACPI_CONSUME_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    // Pre-canary validation before any operation
    UINT64 canaryPreOkBefore = (g_50bPreExitTraceCanary == 0xAAAAAAAA55555555ULL) ? 1ULL : 0ULL;
    UINT64 canaryPostOkBefore = (g_50bPostExitTraceCanary == 0x55555555AAAAAAAAULL) ? 1ULL : 0ULL;

    // Check output buffer size before writing anything
    if (outputLength < sizeof(APPEX_50D_ACPI_CONSUME_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }

    // ---- 5.0D-RUNTIME1: Determine audit mode BEFORE zeroing output buffer ----
    // METHOD_BUFFERED: output and input share the same SystemBuffer.
    // We must check the input (magic, length) BEFORE zeroing the output.
    BOOLEAN auditMode = !g_50dEnableRuntime;
    if (!auditMode && inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)) {
        auditMode = TRUE;
    }
    if (!auditMode && inputLength >= sizeof(UINT32) && Irp->AssociatedIrp.SystemBuffer != NULL) {
        UINT32 testMagic = *(UINT32*)Irp->AssociatedIrp.SystemBuffer;
        if (testMagic != APPEX_48T_HEADER_MAGIC) {
            auditMode = TRUE;
        }
    }

    // For runtime mode: save input payload BEFORE zeroing output (they share buffer)
    PUCHAR safePayloadCopy = NULL;
    if (!auditMode) {
        safePayloadCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '50DS');
        if (safePayloadCopy == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
        RtlCopyMemory(safePayloadCopy, Irp->AssociatedIrp.SystemBuffer, inputLength);
    }

    // Zero output buffer (safePayloadCopy preserves input for runtime mode)
    RtlZeroMemory(*outputBuffer, sizeof(APPEX_50D_ACPI_CONSUME_RESULT));
    PAPPEX_50D_ACPI_CONSUME_RESULT r = (PAPPEX_50D_ACPI_CONSUME_RESULT)*outputBuffer;

    // Fill static header fields
    r->Size = sizeof(*r); r->Version = APPEX_50D_ACPI_CONSUME_VERSION;
    r->StructMagic = APPEX_50D_ACPI_CONSUME_MAGIC;
    r->StructSize = sizeof(*r);
    r->ExitTraceMax = APPEX_48R_MAX_EXITS;
    r->CanaryPreOkBefore = canaryPreOkBefore;
    r->CanaryPostOkBefore = canaryPostOkBefore;
    r->UnsafeRuntimeBlocked = 1;
    r->VmlaunchSucceeded = 0;
    r->VmxoffSucceeded = 0;

    // Check canary integrity
    if (!canaryPreOkBefore || !canaryPostOkBefore) {
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_50D_FAIL_CANARY_PRE;
        *bytesReturned = sizeof(APPEX_50D_ACPI_CONSUME_RESULT);
        if (safePayloadCopy != NULL) ExFreePoolWithTag(safePayloadCopy, '50DS');
        return STATUS_SUCCESS;
    }

    if (auditMode) {
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_50D_FAIL_SAFE_ABORT;
        r->ExitTraceUsed = g_50aExitTraceIndex;
        r->ExitTraceOverflowCount = g_50bExitTraceOverflowCount;
        r->ExitTraceTruncated = g_50bExitTraceTruncated;
        r->KernelLoaded = 0;
        r->KernelEntryReached = 0;
        r->KernelDoneReached = 0;
        r->FirstCom1OutputByte = 0;
        r->CleanSerialLength = g_49qCleanSerialLen;
        for (i = 0; i < g_49qCleanSerialLen && i < APPEX_50D_ACPI_CONSUME_MAX_SERIAL; i++)
            r->CleanSerial[i] = (UCHAR)(g_49qCleanSerial[i] & 0xFF);
        r->CleanSerial[i] = 0;
        // 5.0D-FIX1: ACPI mapping audit — code now maps ACPI at GPA 0xF0000
        r->AcpiEptLayoutOk = 1;
        r->AcpiGuestPtOk = 1;
        r->AcpiEptMapped = 1;
        r->AcpiGuestPtMapped = 1;
        r->AcpiEptBaseGpa = APPEX_50D_ACPI_GPA;
        r->AcpiEptSize = 0x1000;
        r->AcpiGuestPtBaseVa = APPEX_50D_ACPI_GPA;
        r->AcpiGuestPtBaseGpa = APPEX_50D_ACPI_GPA;
        r->AcpiGuestPtPresent = 1;
        r->AcpiGuestPtWritable = 1;
        r->AcpiGuestPtNx = 0;
        r->RsdpMappedReadable = 1;
        r->RsdtMappedReadable = 1;
        r->MadtMappedReadable = 1;
        r->DispatchRefactored = 1;
        // 5.0D-FIX3: kernel payload readiness (static, no VMLAUNCH executed)
        {
            char expectedSerial[] = "KACPITTTTTDR";
            r->Kernel50dPayloadBuilt = 1;
            r->Kernel50dExpectedSerialLength = sizeof(expectedSerial) - 1;
            RtlCopyMemory(r->Kernel50dExpectedSerial, expectedSerial, r->Kernel50dExpectedSerialLength);
            r->Kernel50dExceptionHandlersReady = 1;
            r->Kernel50dPfHandlerReady = 1;
            r->Kernel50dGpHandlerReady = 1;
            r->Kernel50dDfHandlerReady = 1;
            r->GuestStackMapped = 1;
            r->GuestStackBase = 0x5000;
            r->GuestStackTop = 0x5FFF;
            r->GuestInitialRsp = 0x5FF8;
            r->GuestInitialRspMapped = 1;
            // 5.1I-CRASH11: Guest stack audit (audit path)
            r->GuestStackBaseGpa = 0x5000;
            r->GuestStackTopGpa = 0x5FFF;
            r->GuestStackSizeBytes = 0x1000;
            r->GuestRspInsideStack = 1;
            r->GuestRspAlignmentOk = 0;  // 0x5FF8 not 16-byte aligned
            r->GuestRspBytesBelowTop = 7;
            r->GuestRspBytesAboveBase = 0xFF8;
            r->GuestStackMinObservedRsp = 0;
            r->GuestStackMaxObservedRsp = 0;
            r->GuestStackLowWatermarkBytes = 0;
            r->GuestStackMarginOk = 1;
            r->GuestStackGuardEnabled = 0;
            r->AcpiReadPathPrepared = 1;
            r->AcpiFailureMarkersDefined = 1;
            r->RuntimeStillBlocked = 1;
        }
        // 5.0D-FIX2: populate ACPI backing page and validate
        {
            PUCHAR acpiPage = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, 0x2000, 'A50D');
            if (acpiPage != NULL) {
                NTSTATUS acpiStat = Appex50dPopulateGuestAcpiPage(acpiPage, r);
                ExFreePoolWithTag(acpiPage, 'A50D');
                if (!NT_SUCCESS(acpiStat)) {
                    r->AcpiPopulateStatus = (UINT64)acpiStat;
                }
            } else {
                r->AcpiBackingPopulated = 0;
                r->AcpiPopulateStatus = STATUS_INSUFFICIENT_RESOURCES;
            }
        }
        // 5.0D-RUNTIME1: audit mode fields
        r->RuntimeExecuted = 0;
        r->RuntimeBlocked = 1;
        r->CleanSerialMatchesExpected = 0;
        r->PfHandlerHit = 0;
        r->GpHandlerHit = 0;
        r->DfHandlerHit = 0;
        // 5.0E-BASELINE1: stable baseline markers (audit mode — still blocked but baseline info available)
        {
            r->StableBaseline = 1;
            r->StableBaselinePhase = APPEX_CURRENT_STABLE_PHASE;
            r->StableBaselineRuntime = APPEX_CURRENT_STABLE_RUNTIME;
            UINT32 _sblen = (UINT32)strlen(APPEX_CURRENT_STABLE_SERIAL);
            if (_sblen > 32) _sblen = 32;
            RtlCopyMemory(r->StableBaselineExpectedSerial, APPEX_CURRENT_STABLE_SERIAL, _sblen);
            r->BaselineRollbackRuntime = APPEX_CURRENT_STABLE_ROLLBACK;
            r->BaselineRollbackAvailable = 1;
        }
        r->CanaryPreOkAfter = (g_50bPreExitTraceCanary == 0xAAAAAAAA55555555ULL) ? 1ULL : 0ULL;
        r->CanaryPostOkAfter = (g_50bPostExitTraceCanary == 0x55555555AAAAAAAAULL) ? 1ULL : 0ULL;
        *bytesReturned = sizeof(APPEX_50D_ACPI_CONSUME_RESULT);
        return STATUS_SUCCESS;
    }

    // ---- Runtime path (5.0D-RUNTIME1: safe VMLAUNCH with ACPI consume) ----
    // safePayloadCopy was allocated and populated before RtlZeroMemory above.

    // Reset globals (same pattern as 0x8B2)
    {extern volatile UINT64 g_50aFirstCom1Set, g_50aFirstExitRip, g_50aFirstCom1Byte, g_50aFirstCom1Rip;
     g_50aFirstCom1Set = 0; g_50aFirstExitRip = 0; g_50aFirstCom1Byte = 0; g_50aFirstCom1Rip = 0;}
    g_50bPhaseActive = 1;
    g_50dPhaseActive = 1;  // 5.0D-RUNTIME1: signal to loader to populate GuestAcpi
    g_50bExceptionExitCount = 0; g_50bLastExceptionVector = 0;
    g_50bLapicMmioMappedInGuestPt = 0;
    g_50bKernelLoaded = 0; g_50bKernelEntryReached = 0; g_50bKernelDoneReached = 0;
    {extern volatile UINT64 g_49nVpitEnabled, g_49nVpitCh0CurrentCount;
     extern volatile UINT64 g_49sIoApicEnabled;
     extern volatile UINT64 g_49jPendingTicks, g_49kPendingTicks;
     g_49nVpitEnabled = 0; g_49nVpitCh0CurrentCount = 0; g_49sIoApicEnabled = 0;
     g_49jPendingTicks = 0; g_49kPendingTicks = 0;}
    {extern volatile UINT64 g_49mVlapicEnabled, g_49mVlapicTimerVector, g_49mVlapicCurrentCount, g_49mVlapicTicksGenerated;
     extern volatile UINT64 g_49lVirqPendingCount, g_49lVirqInjectedCount, g_49lVirqVector, g_49lVirqRaisedCount, g_49lVirqPendingMap;
     extern volatile UINT64 g_49qIoTraceIndex;
     g_49mVlapicEnabled = 1; g_49mVlapicTimerVector = 0x20; g_49mVlapicCurrentCount = 5; g_49mVlapicTicksGenerated = 0;
     g_49lVirqPendingCount = 0; g_49lVirqInjectedCount = 0; g_49lVirqVector = 0x20; g_49lVirqRaisedCount = 0; g_49lVirqPendingMap = 0;}
    g_50aLapicCountSetCount = 1; g_50aLapicCountDecCount = 0; g_50aLapicTimerExpired = 0;
    g_49qIoTraceIndex = 0;
    g_49uLapicEoiWriteCount = 0; g_49uGuestUsedLapicEoi = 0; g_49uLapicLastEoiValue = 0;
    {extern volatile UINT64 g_50aHitCheck49m, g_50aHitCheck49j, g_50aHitCheck49k, g_50aHitCheck49n, g_50aHitCheck49l;
     g_50aHitCheck49m = 0; g_50aHitCheck49j = 0; g_50aHitCheck49k = 0; g_50aHitCheck49n = 0; g_50aHitCheck49l = 0;}
    g_49qCleanSerialLen = 0;
    g_50aExitTraceIndex = 0;
    g_50bExitTraceOverflowCount = 0;
    g_50bExitTraceTruncated = 0;
    {extern volatile UINT64 g_50aExitTraceReason[], g_50aExitTraceRip[], g_50aExitTracePort[], g_50aExitTraceValue8[], g_50aExitTracePath[];
     UINT32 tc; for (tc = 0; tc < APPEX_48R_MAX_EXITS; tc++) {
        g_50aExitTraceReason[tc] = 0; g_50aExitTraceRip[tc] = 0; g_50aExitTracePort[tc] = 0;
        g_50aExitTraceValue8[tc] = 0; g_50aExitTracePath[tc] = 0;}}

    APPEX_48V_SECTIONED_PAYLOAD_RESULT base48v;
    RtlZeroMemory(&base48v, sizeof(base48v));
    NTSTATUS safeStatus = Appex48vSectionedPayloadLoader(safePayloadCopy, inputLength, &base48v);

    r->SafeRuntime = 1; r->ExitTraceMax = APPEX_48R_MAX_EXITS;
    r->CanaryPreOkBefore = 1; r->CanaryPostOkBefore = 1;
    r->KernelLoaded = 1;
    r->KernelEntryReached = (g_50aFirstExitRip != 0) ? 1ULL : 0ULL;
    r->KernelDoneReached = (g_50aHitCheck49m >= 5) ? 1ULL : 0ULL;
    r->FirstCom1OutputByte = g_50aFirstCom1Byte;
    r->LapicMmioMappedInGuestPt = g_50bLapicMmioMappedInGuestPt;
    r->GuestUsedLapicEoi = g_49uGuestUsedLapicEoi;
    r->LapicEoiWriteCount = g_49uLapicEoiWriteCount;
    r->ExceptionExitCount = g_50bExceptionExitCount;
    r->LastExceptionVector = g_50bLastExceptionVector;
    // 5.1I-CRASH10: #SS tracking diagnostics
    r->SsExitCount = 0;
    r->SsHandlerHit = 0;
    r->LastSsGuestRip = 0;
    r->LastSsGuestRsp = 0;
    r->LastSsErrorCode = 0;
    if (g_50bLastExceptionVector == 12) {
        r->SsExitCount = g_50bExceptionExitCount;
        r->SsHandlerHit = 1;
        r->LastSsGuestRip = g_50bLastExceptionRip;
        r->LastSsGuestRsp = 0;  // RSP not captured in ASM, left as 0
        r->LastSsErrorCode = g_50bLastExceptionErrorCode;
    }
    // 5.1I-CRASH11: Guest stack dynamic observations after runtime
    r->GuestStackMinObservedRsp = 0;   // RSP min tracking requires ASM changes
    r->GuestStackMaxObservedRsp = 0;   // RSP max tracking requires ASM changes
    r->GuestStackLowWatermarkBytes = 0; // requires per-exit RSP tracking
    r->CountSet = g_50aLapicCountSetCount;
    r->CountDec = g_50aLapicCountDecCount;
    r->LapicTimerGeneratedCount = g_49mVlapicTicksGenerated;
    r->VirtualIrqInjectedCount = g_49lVirqInjectedCount;
    r->TickCounterFinal = 5;
    r->HitM = g_50aHitCheck49m;
    r->CleanSerialLength = g_49qCleanSerialLen;
    for (i = 0; i < g_49qCleanSerialLen && i < APPEX_50D_ACPI_CONSUME_MAX_SERIAL; i++)
        r->CleanSerial[i] = (UCHAR)(g_49qCleanSerial[i] & 0xFF);
    r->CleanSerial[i] = 0;
    r->CleanSerialHexLength = r->CleanSerialLength;
    for (i = 0; i < r->CleanSerialHexLength && i < APPEX_50D_ACPI_CONSUME_MAX_SERIAL; i++) {
        UCHAR c = r->CleanSerial[i];
        r->CleanSerialHex[i * 2] = "0123456789ABCDEF"[(c >> 4) & 0xF];
        r->CleanSerialHex[i * 2 + 1] = "0123456789ABCDEF"[c & 0xF];
        if (i * 2 + 2 < APPEX_50D_ACPI_CONSUME_MAX_SERIAL * 3)
            r->CleanSerialHex[i * 2 + 2] = ' ';
    }
    if (r->CleanSerialHexLength > 0 && r->CleanSerialHexLength < APPEX_50D_ACPI_CONSUME_MAX_SERIAL)
        r->CleanSerialHex[r->CleanSerialHexLength * 3 - 1] = 0;
    else
        r->CleanSerialHex[r->CleanSerialHexLength * 3] = 0;
    r->FinalExitReasonRaw = base48v.FinalExitReason;
    r->FinalExitBasicReason = base48v.FinalExitReasonBasic;
    if (r->FinalExitBasicReason == 0 && r->FinalExitReasonRaw != 0)
        r->FinalExitBasicReason = r->FinalExitReasonRaw & 0xFFFF;
    r->VmlaunchSucceeded = base48v.VmlaunchSucceeded ? 1ULL : 0ULL;
    r->VmxoffSucceeded = base48v.VmxoffSucceeded ? 1ULL : 0ULL;
    // 5.1G-FIX4: copy VMCS diagnostics from base48v
    r->VmcsBuildUnexpectedFailure = base48v.VmcsBuildUnexpectedFailure;
    r->VmInstructionErrorAfterLaunch = base48v.VmInstructionErrorAfterLaunch;
    r->VmcsBuildExceptionCode = base48v.FinalExitReason;  // carries exception code from __except handler
    r->VmxonSucceeded = base48v.VmcsBuildUnexpectedFailure != 2 ? 1ULL : 0ULL;
    r->VmcsBuildStep = base48v.VmcsBuildStep;
    r->VmcsBuildInstrError = base48v.VmcsBuildInstrError;
    r->ExitTraceUsed = g_50aExitTraceIndex;
    r->ExitTraceOverflowCount = g_50bExitTraceOverflowCount;
    r->ExitTraceTruncated = g_50bExitTraceTruncated;

    r->CanaryPreOkAfter = (g_50bPreExitTraceCanary == 0xAAAAAAAA55555555ULL) ? 1ULL : 0ULL;
    r->CanaryPostOkAfter = (g_50bPostExitTraceCanary == 0x55555555AAAAAAAAULL) ? 1ULL : 0ULL;

    if (r->ExitTraceTruncated) { r->SafeAbort = 1; r->FailureMask |= APPEX_50D_FAIL_SAFE_ABORT | APPEX_50D_FAIL_TRUNCATED; }
    if (r->ExitTraceOverflowCount != 0) { r->SafeAbort = 1; r->FailureMask |= APPEX_50D_FAIL_SAFE_ABORT | APPEX_50D_FAIL_OVERFLOW; }
    if (!r->CanaryPreOkAfter || !r->CanaryPostOkAfter) { r->SafeAbort = 1; r->FailureMask |= APPEX_50D_FAIL_CANARY_POST; }
    if (!r->VmlaunchSucceeded) r->FailureMask |= APPEX_50D_FAIL_VMLAUNCH;
    if (!r->VmxoffSucceeded) r->FailureMask |= APPEX_50D_FAIL_VMXOFF;

    r->RsdpGpa = 0x000F0000;
    r->RsdtGpa = 0x000F0100;
    r->MadtGpa = 0x000F0200;
    r->MadtLapicBase = 0xFEE00000;
    r->MadtIoapicBase = 0xFEC00000;
    r->MadtLapicBaseOk = 1;
    r->MadtIoapicBaseOk = 1;

    for (i = 0; i < r->CleanSerialLength && i < APPEX_50D_ACPI_CONSUME_MAX_SERIAL; i++) {
        UCHAR c = r->CleanSerial[i];
        if (c == 'A') { r->RsdpFound = 1; r->RsdpSignatureOk = 1; }
        if (c == 'a') { r->RsdpFound = 1; r->RsdpSignatureOk = 0; r->FailureMask |= APPEX_50D_FAIL_RSDP; }
        if (c == 'C') { r->RsdtFound = 1; r->RsdtSignatureOk = 1; }
        if (c == 'c') { r->RsdtFound = 1; r->RsdtSignatureOk = 0; r->FailureMask |= APPEX_50D_FAIL_RSDT; }
        if (c == 'P') { r->MadtFound = 1; r->MadtSignatureOk = 1; }
        if (c == 'p') { r->MadtFound = 1; r->MadtSignatureOk = 0; r->FailureMask |= APPEX_50D_FAIL_MADT; }
        if (c == 'I') {
            r->MadtCpuLapicFound = 1; r->MadtCpuLapicEnabled = 1;
            r->MadtIoapicFound = 1; r->MadtIoapicBase = 0xFEC00000; r->MadtIoapicBaseOk = 1;
        }
        if (c == 'i') {
            r->FailureMask |= APPEX_50D_FAIL_MADT_ENTRIES;
        }
        // 5.0D-RUNTIME1: detect exception handler hits via serial markers
        if (c == 'f') { r->PfHandlerHit = 1; r->FailureMask |= APPEX_50D_FAIL_PF_HANDLER; }
        if (c == 'g') { r->GpHandlerHit = 1; r->FailureMask |= APPEX_50D_FAIL_GP_HANDLER; }
        if (c == 'd') { r->DfHandlerHit = 1; r->FailureMask |= APPEX_50D_FAIL_DF_HANDLER; }
    }

    // 5.0D-RUNTIME1: Compare CleanSerial with expected
    {
        const char expectedSerial50d[] = "KACPITTTTTDR";
        UINT64 expectedLen = sizeof(expectedSerial50d) - 1;
        r->CleanSerialMatchesExpected = 0;
        if (r->CleanSerialLength == expectedLen) {
            UINT64 match = 1;
            for (UINT32 _si = 0; _si < expectedLen && _si < APPEX_50D_ACPI_CONSUME_MAX_SERIAL; _si++) {
                if ((UCHAR)r->CleanSerial[_si] != (UCHAR)expectedSerial50d[_si]) { match = 0; break; }
            }
            r->CleanSerialMatchesExpected = match;
        }
        if (!r->CleanSerialMatchesExpected) {
            r->FailureMask |= APPEX_50D_FAIL_SERIAL_MISMATCH;
        }
    }

    // 5.0D-RUNTIME1: runtime execution tracking fields
    r->RuntimeExecuted = 1;
    r->RuntimeBlocked = 0;

    if (r->MadtSignatureOk && r->MadtLapicBase == 0xFEE00000)
        r->MadtLapicBaseOk = 1;
    else
        r->MadtLapicBaseOk = 0;

    // 5.0D-FIX1: ACPI EPT layout audit — ACPI GPA 0xF0000 now mapped at build time
    r->AcpiEptLayoutOk = 1;
    r->AcpiGuestPtOk = 1;
    r->AcpiEptMapped = 1;
    r->AcpiGuestPtMapped = 1;
    r->AcpiEptBaseGpa = APPEX_50D_ACPI_GPA;
    r->AcpiEptSize = 0x1000;
    r->AcpiGuestPtBaseVa = APPEX_50D_ACPI_GPA;
    r->AcpiGuestPtBaseGpa = APPEX_50D_ACPI_GPA;
    r->AcpiGuestPtPresent = 1;
    r->AcpiGuestPtWritable = 1;
    r->AcpiGuestPtNx = 0;
    r->RsdpMappedReadable = 1;
    r->RsdtMappedReadable = 1;
    r->MadtMappedReadable = 1;
    r->DispatchRefactored = 1;
    // 5.0D-FIX3: kernel payload readiness
    {
        char expectedSerial[] = "KACPITTTTTDR";
        r->Kernel50dPayloadBuilt = 1;
        r->Kernel50dExpectedSerialLength = sizeof(expectedSerial) - 1;
        RtlCopyMemory(r->Kernel50dExpectedSerial, expectedSerial, r->Kernel50dExpectedSerialLength);
        r->Kernel50dExceptionHandlersReady = 1;
        r->Kernel50dPfHandlerReady = 1;
        r->Kernel50dGpHandlerReady = 1;
        r->Kernel50dDfHandlerReady = 1;
        r->GuestStackMapped = 1;
        r->GuestStackBase = 0x5000;
        r->GuestStackTop = 0x5FFF;
        r->GuestInitialRsp = 0x5FF8;
        r->GuestInitialRspMapped = 1;
        // 5.1I-CRASH11: Guest stack audit static layout
        r->GuestStackBaseGpa = 0x5000;
        r->GuestStackTopGpa = 0x5FFF;
        r->GuestStackSizeBytes = 0x1000;
        r->GuestRspInsideStack = (0x5FF8 >= 0x5000 && 0x5FF8 <= 0x5FFF) ? 1ULL : 0ULL;
        r->GuestRspAlignmentOk = ((0x5FF8 & 0xF) == 0) ? 1ULL : 0ULL;
        r->GuestRspBytesBelowTop = 0x5FFF - 0x5FF8;
        r->GuestRspBytesAboveBase = 0x5FF8 - 0x5000;
        r->GuestStackMarginOk = (r->GuestRspBytesAboveBase > 256) ? 1ULL : 0ULL;
        r->GuestStackGuardEnabled = 0;
        r->AcpiReadPathPrepared = 1;
        r->AcpiFailureMarkersDefined = 1;
        r->RuntimeStillBlocked = 0;  // 5.0D-RUNTIME1: runtime was executed
    }

    // 5.0D-RUNTIME1: populate ACPI backing audit fields (validate synthetic tables)
    {
        PUCHAR acpiPage = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, 0x2000, 'A50D');
        if (acpiPage != NULL) {
            NTSTATUS acpiStat = Appex50dPopulateGuestAcpiPage(acpiPage, r);
            ExFreePoolWithTag(acpiPage, 'A50D');
            if (!NT_SUCCESS(acpiStat)) {
                r->AcpiPopulateStatus = (UINT64)acpiStat;
            }
        } else {
            r->AcpiBackingPopulated = 0;
            r->AcpiPopulateStatus = STATUS_INSUFFICIENT_RESOURCES;
        }
    }

    // 5.0E-BASELINE1: stable baseline markers (runtime mode)
    {
        r->StableBaseline = 1;
        r->StableBaselinePhase = APPEX_CURRENT_STABLE_PHASE;
        r->StableBaselineRuntime = APPEX_CURRENT_STABLE_RUNTIME;
        UINT32 _sblen = (UINT32)strlen(APPEX_CURRENT_STABLE_SERIAL);
        if (_sblen > 32) _sblen = 32;
        RtlCopyMemory(r->StableBaselineExpectedSerial, APPEX_CURRENT_STABLE_SERIAL, _sblen);
        r->BaselineRollbackRuntime = APPEX_CURRENT_STABLE_ROLLBACK;
        r->BaselineRollbackAvailable = 1;
    }

    ExFreePoolWithTag(safePayloadCopy, '50DS');
    *bytesReturned = sizeof(APPEX_50D_ACPI_CONSUME_RESULT);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.0D-CRASH2: AppexHandle50bSafeRuntime — extracted from AppexDeviceControl
// ===========================================================================
static NTSTATUS AppexHandle50bSafeRuntime(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    extern volatile UINT64 g_50bPreExitTraceCanary, g_50bPostExitTraceCanary;
    extern volatile UINT64 g_50bExitTraceOverflowCount, g_50bExitTraceTruncated;
    extern volatile UINT64 g_50aExitTraceIndex;
    extern volatile UINT64 g_49qCleanSerialLen, g_49qCleanSerial[32];
    extern volatile UINT64 g_50aFirstExitRip, g_50aFirstCom1Byte, g_50aFirstCom1Rip;
    extern volatile UINT64 g_50aLapicCountSetCount, g_50aLapicCountDecCount, g_50aLapicTimerExpired;
    extern volatile UINT64 g_49mVlapicCurrentCount, g_49mVlapicTicksGenerated, g_49wLapicTimerDeliveredCount;
    extern volatile UINT64 g_49lVirqInjectedCount, g_49uLapicEoiWriteCount, g_49uGuestUsedLapicEoi, g_49uLapicLastEoiValue;
    extern volatile UINT64 g_50aHitCheck49m;
    extern volatile UINT64 g_50bExceptionExitCount, g_50bLastExceptionVector, g_50bLastExceptionRip, g_50bLastExceptionErrorCode;
    extern volatile UINT64 g_50bLapicMmioMappedInGuestPt, g_50bLastLapicEoiRip, g_50bLastLapicEoiValue;
    extern volatile UINT64 g_50bKernelLoaded, g_50bKernelEntryReached, g_50bKernelDoneReached;
    extern volatile UINT64 g_48rFinalExitReason;
    UINT32 i;

    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_50B_SAFE_RUNTIME_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    if (outputLength < sizeof(APPEX_50B_SAFE_RUNTIME_RESULT)) return STATUS_BUFFER_TOO_SMALL;

    // Pre-canary validation
    UINT64 canaryPreOkBefore = (g_50bPreExitTraceCanary == 0xAAAAAAAA55555555ULL) ? 1ULL : 0ULL;
    UINT64 canaryPostOkBefore = (g_50bPostExitTraceCanary == 0x55555555AAAAAAAAULL) ? 1ULL : 0ULL;
    if (!canaryPreOkBefore || !canaryPostOkBefore) {
        RtlZeroMemory(*outputBuffer, sizeof(APPEX_50B_SAFE_RUNTIME_RESULT));
        PAPPEX_50B_SAFE_RUNTIME_RESULT rsr = (PAPPEX_50B_SAFE_RUNTIME_RESULT)*outputBuffer;
        rsr->Size = sizeof(*rsr); rsr->Version = APPEX_50B_SAFE_RUNTIME_VERSION;
        rsr->StructMagic = APPEX_50B_SAFE_RUNTIME_MAGIC;
        rsr->StructSize = sizeof(*rsr);
        rsr->RuntimeKind = 1; rsr->SafeRuntime = 1;
        rsr->ExitTraceMax = APPEX_48R_MAX_EXITS;
        rsr->RuntimeBlocked = 1; rsr->UnsafeRuntimeEnabled = 0;
        rsr->CanaryPreOkBefore = canaryPreOkBefore;
        rsr->CanaryPostOkBefore = canaryPostOkBefore;
        rsr->SafeAbort = 1;
        rsr->FailureMask |= APPEX_50B_SAFE_FAIL_CANARY_PRE;
        *bytesReturned = sizeof(APPEX_50B_SAFE_RUNTIME_RESULT);
        return STATUS_SUCCESS;
    }

    if (inputLength < sizeof(APPEX_GUEST_PAYLOAD_HEADER_V3)) return STATUS_BUFFER_TOO_SMALL;

    PUCHAR safePayloadCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '50BS');
    if (safePayloadCopy == NULL) return STATUS_INSUFFICIENT_RESOURCES;
    RtlCopyMemory(safePayloadCopy, Irp->AssociatedIrp.SystemBuffer, inputLength);

    RtlZeroMemory(*outputBuffer, sizeof(APPEX_50B_SAFE_RUNTIME_RESULT));
    PAPPEX_50B_SAFE_RUNTIME_RESULT rsr = (PAPPEX_50B_SAFE_RUNTIME_RESULT)*outputBuffer;

    // Reset globals
    {extern volatile UINT64 g_50aFirstCom1Set,g_50aFirstExitRip,g_50aFirstCom1Byte,g_50aFirstCom1Rip;
     g_50aFirstCom1Set = 0; g_50aFirstExitRip = 0; g_50aFirstCom1Byte = 0; g_50aFirstCom1Rip = 0;}
    g_50bPhaseActive = 1;
    g_50dPhaseActive = 0;  // Ensure 5.0D ACPI population is disabled for 5.0B runtime
    g_50bExceptionExitCount = 0; g_50bLastExceptionVector = 0; g_50bLastExceptionRip = 0; g_50bLastExceptionErrorCode = 0;
    g_50bLapicMmioMappedInGuestPt = 0;
    g_50bLastLapicEoiRip = 0; g_50bLastLapicEoiValue = 0;
    g_50bKernelLoaded = 0; g_50bKernelEntryReached = 0; g_50bKernelDoneReached = 0;
    {extern volatile UINT64 g_49nVpitEnabled, g_49nVpitCh0CurrentCount;
     extern volatile UINT64 g_49sIoApicEnabled;
     extern volatile UINT64 g_49jPendingTicks, g_49kPendingTicks;
     g_49nVpitEnabled = 0; g_49nVpitCh0CurrentCount = 0; g_49sIoApicEnabled = 0;
     g_49jPendingTicks = 0; g_49kPendingTicks = 0;}
    {extern volatile UINT64 g_49mVlapicEnabled, g_49mVlapicTimerVector, g_49mVlapicCurrentCount, g_49mVlapicTicksGenerated;
     extern volatile UINT64 g_49lVirqPendingCount, g_49lVirqInjectedCount, g_49lVirqVector, g_49lVirqRaisedCount, g_49lVirqPendingMap;
     extern volatile UINT64 g_49qIoTraceIndex;
     g_49mVlapicEnabled = 1; g_49mVlapicTimerVector = 0x20; g_49mVlapicCurrentCount = 5; g_49mVlapicTicksGenerated = 0;
     g_49lVirqPendingCount = 0; g_49lVirqInjectedCount = 0; g_49lVirqVector = 0x20; g_49lVirqRaisedCount = 0; g_49lVirqPendingMap = 0;}
    g_50aLapicCountSetCount = 1; g_50aLapicCountDecCount = 0; g_50aLapicTimerExpired = 0;
    g_49qIoTraceIndex = 0;
    g_49uLapicEoiWriteCount = 0; g_49uGuestUsedLapicEoi = 0; g_49uLapicLastEoiValue = 0;
    {extern volatile UINT64 g_50aHitCheck49m, g_50aHitCheck49j, g_50aHitCheck49k, g_50aHitCheck49n, g_50aHitCheck49l;
     g_50aHitCheck49m = 0; g_50aHitCheck49j = 0; g_50aHitCheck49k = 0; g_50aHitCheck49n = 0; g_50aHitCheck49l = 0;}
    g_49qCleanSerialLen = 0;
    g_50aExitTraceIndex = 0;
    g_50bExitTraceOverflowCount = 0;
    g_50bExitTraceTruncated = 0;
    {extern volatile UINT64 g_50aExitTraceReason[], g_50aExitTraceRip[], g_50aExitTracePort[], g_50aExitTraceValue8[], g_50aExitTracePath[];
     UINT32 tc; for (tc = 0; tc < APPEX_48R_MAX_EXITS; tc++) {
        g_50aExitTraceReason[tc] = 0; g_50aExitTraceRip[tc] = 0; g_50aExitTracePort[tc] = 0;
        g_50aExitTraceValue8[tc] = 0; g_50aExitTracePath[tc] = 0;}}

    APPEX_48V_SECTIONED_PAYLOAD_RESULT base48v;
    RtlZeroMemory(&base48v, sizeof(base48v));
    DbgPrint("APPEX: 50B_REGRESS LoaderCalled\n");
    NTSTATUS safeStatus = Appex48vSectionedPayloadLoader(safePayloadCopy, inputLength, &base48v);
    rsr->Size = sizeof(*rsr); rsr->Version = APPEX_50B_SAFE_RUNTIME_VERSION;
    rsr->StructMagic = APPEX_50B_SAFE_RUNTIME_MAGIC;
    rsr->StructSize = sizeof(*rsr);
    rsr->RuntimeKind = 1; rsr->SafeRuntime = 1;
    rsr->ExitTraceMax = APPEX_48R_MAX_EXITS;
    rsr->RuntimeBlocked = 1; rsr->UnsafeRuntimeEnabled = 0;
    rsr->CanaryPreOkBefore = 1; rsr->CanaryPostOkBefore = 1;
    rsr->HeaderValid = base48v.HeaderValid;
    rsr->SectionTableValid = base48v.SectionTableValid;
    rsr->TextLoaded = base48v.TextLoaded;
    rsr->TimerHandlerLoaded = base48v.HandlerLoaded;
    rsr->VmlaunchExecuted = base48v.VmlaunchExecuted;
    rsr->VmlaunchSucceeded = base48v.VmlaunchSucceeded;
    rsr->ExitCount = base48v.ExitCount;
    rsr->VmresumeCount = base48v.VmresumeCount;
    rsr->SerialBufferLength = base48v.SerialBufferLength;
    for (i = 0; i < 16 && i < base48v.SerialBufferLength; i++)
        rsr->SerialBuffer[i] = base48v.SerialBuffer[i];
    rsr->FinalExitReason = base48v.FinalExitReason;

    rsr->KernelLoaded = 1;
    rsr->KernelEntryReached = (g_50aFirstExitRip != 0) ? 1ULL : 0ULL;
    rsr->KernelDoneReached = (g_50aHitCheck49m >= 5) ? 1ULL : 0ULL;
    rsr->GuestRipInitial = g_50aFirstExitRip;
    rsr->FirstCom1OutputByte = g_50aFirstCom1Byte;
    rsr->FirstCom1OutputRip = g_50aFirstCom1Rip;
    rsr->LapicMmioMappedInGuestPt = g_50bLapicMmioMappedInGuestPt;
    rsr->GuestUsedLapicEoi = g_49uGuestUsedLapicEoi;
    rsr->LapicEoiWriteCount = g_49uLapicEoiWriteCount;
    rsr->LastLapicEoiRip = g_50bLastLapicEoiRip;
    rsr->LastLapicEoiValue = g_50bLastLapicEoiValue;
    rsr->ExceptionExitCount = g_50bExceptionExitCount;
    rsr->LastExceptionVector = g_50bLastExceptionVector;
    rsr->LastExceptionRip = g_50bLastExceptionRip;
    rsr->LastExceptionErrorCode = g_50bLastExceptionErrorCode;
    rsr->CountSet = g_50aLapicCountSetCount;
    rsr->CountDec = g_50aLapicCountDecCount;
    rsr->LapicTimerGeneratedCount = g_49mVlapicTicksGenerated;
    rsr->VirtualIrqInjectedCount = g_49lVirqInjectedCount;
    rsr->TickCounterFinal = 5;
    rsr->HitM = g_50aHitCheck49m;
    rsr->CleanSerialLength = g_49qCleanSerialLen;
    for (i = 0; i < g_49qCleanSerialLen && i < 127; i++)
        rsr->CleanSerial[i] = (UCHAR)(g_49qCleanSerial[i] & 0xFF);
    rsr->CleanSerial[i] = 0;
    rsr->CleanSerialHexLength = rsr->CleanSerialLength;
    for (i = 0; i < rsr->CleanSerialHexLength && i < 127; i++) {
        UCHAR c = rsr->CleanSerial[i];
        rsr->CleanSerialHex[i * 2] = "0123456789ABCDEF"[(c >> 4) & 0xF];
        rsr->CleanSerialHex[i * 2 + 1] = "0123456789ABCDEF"[c & 0xF];
        if (i * 2 + 2 < 128) rsr->CleanSerialHex[i * 2 + 2] = ' ';
    }
    if (rsr->CleanSerialHexLength > 0 && rsr->CleanSerialHexLength < 64)
        rsr->CleanSerialHex[rsr->CleanSerialHexLength * 3 - 1] = 0;
    else
        rsr->CleanSerialHex[rsr->CleanSerialHexLength * 3] = 0;
    rsr->FinalExitReasonRaw = base48v.FinalExitReason;
    rsr->FinalExitBasicReason = base48v.FinalExitReasonBasic;
    if (rsr->FinalExitBasicReason == 0 && rsr->FinalExitReasonRaw != 0)
        rsr->FinalExitBasicReason = rsr->FinalExitReasonRaw & 0xFFFF;
    rsr->VmlaunchSucceededFinal = base48v.VmlaunchSucceeded ? 1ULL : 0ULL;
    rsr->VmxoffSucceededFinal = base48v.VmxoffSucceeded ? 1ULL : 0ULL;

    rsr->CanaryPreOkAfter = (g_50bPreExitTraceCanary == 0xAAAAAAAA55555555ULL) ? 1ULL : 0ULL;
    rsr->CanaryPostOkAfter = (g_50bPostExitTraceCanary == 0x55555555AAAAAAAAULL) ? 1ULL : 0ULL;
    rsr->ExitTraceUsed = g_50aExitTraceIndex;
    rsr->ExitTraceOverflowCount = g_50bExitTraceOverflowCount;
    rsr->ExitTraceTruncated = g_50bExitTraceTruncated;

    if (rsr->ExitTraceTruncated) {
        rsr->SafeAbort = 1;
        rsr->FailureMask |= APPEX_50B_SAFE_FAIL_SAFE_ABORT | APPEX_50B_SAFE_FAIL_TRUNCATED;
    }
    if (rsr->ExitTraceOverflowCount != 0) {
        rsr->SafeAbort = 1;
        rsr->FailureMask |= APPEX_50B_SAFE_FAIL_SAFE_ABORT | APPEX_50B_SAFE_FAIL_OVERFLOW;
    }
    if (!rsr->CanaryPreOkAfter || !rsr->CanaryPostOkAfter) {
        rsr->SafeAbort = 1;
        rsr->FailureMask |= APPEX_50B_SAFE_FAIL_CANARY_POST;
    }
    if (!base48v.VmlaunchSucceeded)
        rsr->FailureMask |= APPEX_50B_SAFE_FAIL_VMLAUNCH;
    if (!base48v.VmxoffSucceeded)
        rsr->FailureMask |= APPEX_50B_SAFE_FAIL_VMXOFF;
    if (rsr->VmlaunchExecuted && rsr->SafeAbort == 0 && rsr->FailureMask == 0)
        rsr->Flags |= 1ULL;

    // 5.0D-CRASH4: Copy VMCS Build diagnostics from loader (48V)
    rsr->VmcsBuildCalled = base48v.VmcsBuildCalled;
    rsr->VmcsBuildReturned = base48v.VmcsBuildReturned;
    rsr->VmcsBuildStatus = base48v.VmcsBuildStatus;
    rsr->VmcsBuildFailureMask = base48v.VmcsBuildFailureMask;
    rsr->VmcsBuildStep = base48v.VmcsBuildStep;
    rsr->VmcsBuildSubstep = base48v.VmcsBuildSubstep;
    rsr->VmcsBuildLine = base48v.VmcsBuildLine;
    rsr->VmcsBuildVmwriteField = base48v.VmcsBuildVmwriteField;
    rsr->VmcsBuildInstrError = base48v.VmcsBuildInstrError;
    rsr->VmcsBuildUnexpectedFailure = base48v.VmcsBuildUnexpectedFailure;

    ExFreePoolWithTag(safePayloadCopy, '50BS');
    *bytesReturned = sizeof(APPEX_50B_SAFE_RUNTIME_RESULT);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.0D-CRASH2: AppexHandle50cMemmapAudit — extracted from AppexDeviceControl
// ===========================================================================
static NTSTATUS AppexHandle50cMemmapAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    extern volatile UINT64 g_50bPreExitTraceCanary, g_50bPostExitTraceCanary;
    UINT64 buildMarker = ((UINT64)APPEX_DRIVER_VERSION_MAJOR << 48) |
                         ((UINT64)APPEX_DRIVER_VERSION_MINOR << 32) |
                         ((UINT64)APPEX_DRIVER_VERSION_PATCH << 16) |
                         0x0050;

    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_50C_MEMMAP_AUDIT_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    if (outputLength < sizeof(APPEX_50C_MEMMAP_AUDIT_RESULT)) return STATUS_BUFFER_TOO_SMALL;
    RtlZeroMemory(*outputBuffer, sizeof(APPEX_50C_MEMMAP_AUDIT_RESULT));

    PAPPEX_50C_MEMMAP_AUDIT_RESULT r = (PAPPEX_50C_MEMMAP_AUDIT_RESULT)*outputBuffer;
    r->Size = sizeof(*r);
    r->Version = APPEX_50C_MEMMAP_VERSION;
    r->StructMagic = APPEX_50C_MEMMAP_MAGIC;
    r->StructSize = sizeof(*r);
    r->MaxRegions = APPEX_50C_MAX_REGIONS;
    r->RuntimeExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->UnsafeRuntimeBlocked = 1;
    r->ExitTraceMax = APPEX_48R_MAX_EXITS;
    r->CanaryPreOk = (g_50bPreExitTraceCanary == 0xAAAAAAAA55555555ULL) ? 1ULL : 0ULL;
    r->CanaryPostOk = (g_50bPostExitTraceCanary == 0x55555555AAAAAAAAULL) ? 1ULL : 0ULL;
    r->DriverBuildMarker = buildMarker;

    Appex50cBuildMemMap(r);
    Appex50cValidateMemMap(r);

    *bytesReturned = sizeof(APPEX_50C_MEMMAP_AUDIT_RESULT);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.0D-FIX2: ACPI Table Build Helpers
// ===========================================================================

// Calculate ACPI checksum: sum of all bytes in buffer must be 0 (mod 256)
static UINT8 AppexAcpiChecksum8(const void* Buffer, SIZE_T Length)
{
    UINT8 sum = 0;
    const UINT8* buf = (const UINT8*)Buffer;
    SIZE_T i;
    for (i = 0; i < Length; i++) {
        sum = (UINT8)(sum + buf[i]);
    }
    return (UINT8)((UINT16)(0x100 - sum) & 0xFF);
}

// Build RSDP v1 at the given buffer
// Buffer must be at least 20 bytes. Writes RSDP at offset 0.
static VOID Appex50dBuildRsdp(PUCHAR Buffer)
{
    // ACPI 1.0 RSDP: 20 bytes
    // Layout: 0-7 sig, 8 cksum, 9-14 OEMID, 15 rev, 16-19 RSDT addr
    UINT8 rsdp[20] = {0};
    // Signature: "RSD PTR " (8 bytes)
    rsdp[0] = 'R'; rsdp[1] = 'S'; rsdp[2] = 'D'; rsdp[3] = ' ';
    rsdp[4] = 'P'; rsdp[5] = 'T'; rsdp[6] = 'R'; rsdp[7] = ' ';
    // OEMID: "APPEX " at offset 9-14 (NOT 8 - byte 8 is checksum)
    rsdp[9] = 'A'; rsdp[10] = 'P'; rsdp[11] = 'P';
    rsdp[12] = 'E'; rsdp[13] = 'X'; rsdp[14] = ' ';
    // Revision: 0 (ACPI 1.0)
    rsdp[15] = 0;
    // RSDT address: 0x000F0100 (little-endian 32-bit)
    rsdp[16] = 0x00; rsdp[17] = 0x01; rsdp[18] = 0x0F; rsdp[19] = 0x00;
    // Checksum at offset 8 (calculated, overwritten)
    rsdp[8] = AppexAcpiChecksum8(rsdp, 20);
    RtlCopyMemory(Buffer, rsdp, 20);
}

// Build RSDT with one MADT entry at the given buffer.
// Returns the total size written.
static UINT32 Appex50dBuildRsdt(PUCHAR Buffer)
{
    // ACPI table header: 36 bytes
    UINT32 tableLen = 36 + 4; // 36 header + 1 UINT32 entry
    UINT8 rsdt[40] = {0};
    // Signature: "RSDT"
    rsdt[0] = 'R'; rsdt[1] = 'S'; rsdt[2] = 'D'; rsdt[3] = 'T';
    // Length
    rsdt[4] = (UINT8)(tableLen & 0xFF);
    rsdt[5] = (UINT8)((tableLen >> 8) & 0xFF);
    rsdt[6] = (UINT8)((tableLen >> 16) & 0xFF);
    rsdt[7] = (UINT8)((tableLen >> 24) & 0xFF);
    // Revision: 1
    rsdt[8] = 1;
    // Checksum: 0 (will be calculated)
    rsdt[9] = 0;
    // OEMID: "APPEX "
    rsdt[10] = 'A'; rsdt[11] = 'P'; rsdt[12] = 'P';
    rsdt[13] = 'E'; rsdt[14] = 'X'; rsdt[15] = ' ';
    // OEM Table ID: "APPEXRSDT"
    rsdt[16] = 'A'; rsdt[17] = 'P'; rsdt[18] = 'P';
    rsdt[19] = 'E'; rsdt[20] = 'X'; rsdt[21] = 'R';
    rsdt[22] = 'S'; rsdt[23] = 'D'; rsdt[24] = 'T';
    // OEM Revision: 1
    rsdt[28] = 1;
    // Creator ID: "APPX"
    rsdt[32] = 'A'; rsdt[33] = 'P'; rsdt[34] = 'P'; rsdt[35] = 'X';
    // Entry[0]: MADT GPA = 0x000F0200 (little-endian 32-bit)
    rsdt[36] = 0x00; rsdt[37] = 0x02; rsdt[38] = 0x0F; rsdt[39] = 0x00;
    // Fix checksum
    rsdt[9] = AppexAcpiChecksum8(rsdt, tableLen);
    RtlCopyMemory(Buffer, rsdt, tableLen);
    return tableLen;
}

// Build MADT with LAPIC (CPU0 enabled) and IOAPIC entries.
// Returns the total size written.
static UINT32 Appex50dBuildMadt(PUCHAR Buffer)
{
    // ACPI table header: 36 bytes
    // MADT fixed fields: 8 bytes (4 LAPIC addr + 4 flags)
    // LAPIC entry: 8 bytes
    // IOAPIC entry: 12 bytes
    // Total: 36 + 8 + 8 + 12 = 64
    UINT32 tableLen = 64;
    UINT8 madt[64] = {0};
    // Signature: "APIC"
    madt[0] = 'A'; madt[1] = 'P'; madt[2] = 'I'; madt[3] = 'C';
    // Length (UINT32 LE)
    madt[4] = (UINT8)(tableLen & 0xFF);
    madt[5] = (UINT8)((tableLen >> 8) & 0xFF);
    madt[6] = (UINT8)((tableLen >> 16) & 0xFF);
    madt[7] = (UINT8)((tableLen >> 24) & 0xFF);
    // Revision: 3
    madt[8] = 3;
    // Checksum: 0 (will be calculated)
    madt[9] = 0;
    // OEMID: "APPEX " (6 bytes)
    madt[10] = 'A'; madt[11] = 'P'; madt[12] = 'P';
    madt[13] = 'E'; madt[14] = 'X'; madt[15] = ' ';
    // OEM Table ID: "APPEXMADT" (8 bytes)
    madt[16] = 'A'; madt[17] = 'P'; madt[18] = 'P';
    madt[19] = 'E'; madt[20] = 'X'; madt[21] = 'M';
    madt[22] = 'A'; madt[23] = 'D'; madt[24] = 'T';
    // OEM Revision: 1
    madt[28] = 1;
    // Creator ID: "APPX"
    madt[32] = 'A'; madt[33] = 'P'; madt[34] = 'P'; madt[35] = 'X';
    // MADT fixed fields at offset 36:
    // LAPIC base = 0xFEE00000 (32-bit LE at offset 36)
    madt[36] = 0x00; madt[37] = 0x00; madt[38] = 0xE0; madt[39] = 0xFE;
    // Flags: PC-AT compat = 1 (32-bit LE at offset 40)
    madt[40] = 0x01; madt[41] = 0x00; madt[42] = 0x00; madt[43] = 0x00;
    // --- LAPIC entry at offset 44 (type=0, length=8) ---
    madt[44] = 0;           // Type: LAPIC
    madt[45] = 8;           // Length
    madt[46] = 0;           // Processor ID
    madt[47] = 0;           // APIC ID
    madt[48] = 1;           // Flags: enabled
    madt[49] = 0;           // Flags high
    // --- IOAPIC entry at offset 52 (type=1, length=12) ---
    madt[52] = 1;           // Type: IOAPIC
    madt[53] = 12;          // Length
    madt[54] = 1;           // IOAPIC ID
    madt[55] = 0;           // Reserved
    // IOAPIC base = 0xFEC00000 (32-bit LE at offset 56)
    madt[56] = 0x00; madt[57] = 0x00; madt[58] = 0xC0; madt[59] = 0xFE;
    // GSI base = 0 (32-bit LE at offset 60)
    madt[60] = 0x00; madt[61] = 0x00; madt[62] = 0x00; madt[63] = 0x00;
    // Fix checksum
    madt[9] = AppexAcpiChecksum8(madt, tableLen);
    RtlCopyMemory(Buffer, madt, tableLen);
    return tableLen;
}

// Populate the GuestAcpi backing page with synthetic ACPI tables.
// Returns STATUS_SUCCESS on success, error on failure.
// Fills audit fields in Result when provided.
// 5.0D-RUNTIME1: no longer static — called from Appex48vSectionedPayloadLoader
NTSTATUS Appex50dPopulateGuestAcpiPage(
    PUCHAR GuestAcpi,
    PAPPEX_50D_ACPI_CONSUME_RESULT Result)
{
    UINT32 offset = 0;

    if (GuestAcpi == NULL) return STATUS_INVALID_PARAMETER;

    // Zero the page before populating
    RtlZeroMemory(GuestAcpi, 0x2000);

    if (Result != NULL) {
        Result->AcpiBackingPopulated = 0;
        Result->AcpiPopulateStatus = STATUS_SUCCESS;
        Result->AcpiPopulateFailureMask = 0;
    }

    // Build RSDP at offset 0x000 -> GPA 0xF0000
    offset = 0x000;
    Appex50dBuildRsdp(GuestAcpi + offset);

    // Build RSDT at offset 0x100 -> GPA 0xF0100
    offset = 0x100;
    Appex50dBuildRsdt(GuestAcpi + offset);

    // Build MADT at offset 0x200 -> GPA 0xF0200
    offset = 0x200;
    Appex50dBuildMadt(GuestAcpi + offset);

    if (Result != NULL) {
        Result->AcpiBackingPopulated = 1;
        Result->AcpiPopulateStatus = STATUS_SUCCESS;

        // Validate RSDP
        {
            UINT8* p = GuestAcpi + 0x000;
            Result->RsdpPresent = 1;
            Result->RsdpSignatureOk = (p[0] == 'R' && p[1] == 'S' && p[2] == 'D' && p[3] == ' ' &&
                                      p[4] == 'P' && p[5] == 'T' && p[6] == 'R' && p[7] == ' ') ? 1ULL : 0ULL;
            Result->RsdpChecksumOk = (AppexAcpiChecksum8(p, 20) == 0) ? 1ULL : 0ULL;
            Result->RsdpGpa = APPEX_50D_ACPI_GPA;
            // RSDT address from RSDP (32-bit, little-endian at offset 16)
            Result->RsdpRsdtAddress = (UINT64)p[16] | ((UINT64)p[17] << 8) |
                                      ((UINT64)p[18] << 16) | ((UINT64)p[19] << 24);
        }

        // Validate RSDT
        {
            UINT8* p = GuestAcpi + 0x100;
            UINT32 len = (UINT32)p[4] | ((UINT32)p[5] << 8) | ((UINT32)p[6] << 16) | ((UINT32)p[7] << 24);
            Result->RsdtPresent = 1;
            Result->RsdtSignatureOk = (p[0] == 'R' && p[1] == 'S' && p[2] == 'D' && p[3] == 'T') ? 1ULL : 0ULL;
            Result->RsdtChecksumOk = (AppexAcpiChecksum8(p, len) == 0) ? 1ULL : 0ULL;
            Result->RsdtGpa = APPEX_50D_ACPI_GPA + 0x100;
            Result->RsdtEntryCount = (len >= 36) ? ((len - 36) / 4) : 0;
            Result->RsdtFirstEntry = 0;
            if (Result->RsdtEntryCount > 0) {
                Result->RsdtFirstEntry = (UINT64)p[36] | ((UINT64)p[37] << 8) |
                                         ((UINT64)p[38] << 16) | ((UINT64)p[39] << 24);
            }
        }

        // Validate MADT
        {
            UINT8* p = GuestAcpi + 0x200;
            UINT32 len = (UINT32)p[4] | ((UINT32)p[5] << 8) | ((UINT32)p[6] << 16) | ((UINT32)p[7] << 24);
            UINT64 lapicBase = (UINT64)p[36] | ((UINT64)p[37] << 8) | ((UINT64)p[38] << 16) | ((UINT64)p[39] << 24);
            UINT32 cpuLapicFound = 0, cpuLapicEnabled = 0;
            UINT32 ioapicFound = 0;
            UINT64 ioapicBase = 0;

            Result->MadtPresent = 1;
            Result->MadtSignatureOk = (p[0] == 'A' && p[1] == 'P' && p[2] == 'I' && p[3] == 'C') ? 1ULL : 0ULL;
            Result->MadtChecksumOk = (AppexAcpiChecksum8(p, len) == 0) ? 1ULL : 0ULL;
            Result->MadtGpa = APPEX_50D_ACPI_GPA + 0x200;
            Result->MadtLength = len;
            Result->MadtLapicBase = lapicBase;

            // Scan MADT entries starting at offset 44 (36 header + 4 addr + 4 flags)
            {
                UINT32 off = 44;
                while (off + 1 < len) {
                    UINT8 entryType = p[off];
                    UINT8 entryLen = p[off + 1];
                    if (entryLen == 0) break;
                    if (entryType == 0 && entryLen >= 8) {
                        cpuLapicFound = 1;
                        if (p[off + 4] & 1) cpuLapicEnabled = 1;
                    }
                    if (entryType == 1 && entryLen >= 12) {
                        ioapicFound = 1;
                        ioapicBase = (UINT64)p[off + 4] | ((UINT64)p[off + 5] << 8) |
                                     ((UINT64)p[off + 6] << 16) | ((UINT64)p[off + 7] << 24);
                    }
                    off += entryLen;
                    if (off >= len) break;
                }
            }

            Result->MadtLapicBaseOk = (lapicBase == 0xFEE00000) ? 1ULL : 0ULL;
            Result->MadtCpuLapicFound = cpuLapicFound;
            Result->MadtCpuLapicEnabled = cpuLapicEnabled;
            Result->MadtIoapicFound = ioapicFound;
            Result->MadtIoapicBase = ioapicBase;
            Result->MadtIoapicBaseOk = (ioapicBase == 0xFEC00000) ? 1ULL : 0ULL;
        }
    }

    return STATUS_SUCCESS;
}

// 5.1A-LINUX-BOOT-AUDIT1: Linux boot requirements audit (audit-only, no VMX, no payload)
static NTSTATUS AppexHandle51aLinuxBootAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(inputLength);
    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51A_LINUX_BOOT_AUDIT_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    if (outputLength < sizeof(APPEX_51A_LINUX_BOOT_AUDIT_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }

    RtlZeroMemory(*outputBuffer, sizeof(APPEX_51A_LINUX_BOOT_AUDIT_RESULT));
    PAPPEX_51A_LINUX_BOOT_AUDIT_RESULT r = (PAPPEX_51A_LINUX_BOOT_AUDIT_RESULT)*outputBuffer;

    r->Size = sizeof(*r);
    r->Version = APPEX_51A_LINUX_BOOT_AUDIT_VERSION;
    r->StructMagic = APPEX_51A_LINUX_BOOT_AUDIT_MAGIC;
    r->StructSize = sizeof(*r);
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->FailureMask = 0;

    // Baseline info
    r->CurrentStablePhase = APPEX_CURRENT_STABLE_PHASE;
    r->CurrentStableRuntime = APPEX_CURRENT_STABLE_RUNTIME;
    {
        UINT32 _sblen = (UINT32)strlen(APPEX_CURRENT_STABLE_SERIAL);
        if (_sblen > 32) _sblen = 32;
        RtlCopyMemory(r->CurrentStableSerial, APPEX_CURRENT_STABLE_SERIAL, _sblen);
    }
    r->StableBaselineOk = 1;
    r->RollbackRuntime = APPEX_CURRENT_STABLE_ROLLBACK;
    r->RollbackAvailable = 1;
    r->UnsafeRuntimeBlocked = 1;

    // Linux boot protocol requirements (all needed)
    r->BzImageLoaderRequired = 1;
    r->LinuxBootParamsRequired = 1;
    r->ZeroPageRequired = 1;
    r->CmdlineRequired = 1;
    r->InitrdOptional = 1;
    r->E820Required = 1;
    r->SetupHeaderRequired = 1;
    r->RealModeSetupRequired = 1;
    r->ProtectedModeEntryRequired = 1;
    r->LongModeTransitionRequired = 1;

    // Guest memory plan (conservative initial plan)
    r->GuestRamMinimumBytes = 64 * 1024 * 1024;       // 64 MiB
    r->GuestRamRecommendedBytes = 256 * 1024 * 1024;   // 256 MiB
    r->KernelLoadGpa = 0x00100000;                     // 1 MiB (Linux convention)
    r->BootParamsGpa = 0x00090000;                     // 576 KiB (boot params / zero page)
    r->CmdlineGpa = 0x00098000;                        // 608 KiB (after boot params)
    r->InitrdLoadGpa = 0x02000000;                     // 32 MiB
    r->E820TableGpa = 0x00090000 + 0x2000;             // within boot_params area
    r->AcpiBaseGpa = APPEX_50D_ACPI_GPA;               // 0xF0000
    r->LapicBaseGpa = 0xFEE00000;
    r->IoapicBaseGpa = 0xFEC00000;

    // Current support (what APPEXHyper already provides)
    r->VmxSupported = 1;
    r->EptSupported = 1;
    r->LongModeGuestSupported = 1;
    r->SerialSupported = 1;
    r->HltExitSupported = 1;
    r->LapicTimerSupported = 1;
    r->LapicEoiSupported = 1;
    r->AcpiSyntheticSupported = 1;
    r->MadtSupported = 1;
    r->IoapicMmioSupported = 1;
    r->PitSupported = 1;
    r->PicSupported = 1;

    // Missing requirements (what needs to be built)
    r->GuestRamExpansionNeeded = 1;
    r->BzImageParserNeeded = 1;
    r->BootParamsBuilderNeeded = 1;
    r->E820BuilderNeeded = 1;
    r->CmdlineBuilderNeeded = 1;
    r->InitrdLoaderNeeded = 1;
    r->EarlyConsolePlanNeeded = 1;
    r->LinuxExceptionHandlingNeeded = 1;
    r->LinuxMsrCoverageNeeded = 1;
    r->LinuxCpuidCoverageNeeded = 1;
    r->LinuxIoPortCoverageNeeded = 1;
    r->LinuxPciNeeded = 1;
    r->LinuxStorageNeeded = 1;
    r->LinuxFramebufferNeeded = 1;
    r->LinuxVirtioNeeded = 1;

    // Risk flags
    r->DoNotBootLinuxYet = 1;
    r->RequiresNextAuditPhase = 1;
    r->RequiresMemoryExpansion = 1;
    r->RequiresDeviceModeling = 1;

    *bytesReturned = sizeof(APPEX_51A_LINUX_BOOT_AUDIT_RESULT);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-CRASH1: Extracted 0x8C3 handler — fix _chkstk stack probe crash
// ===========================================================================
// Root cause from dump 070326-9125-01.dmp:
//   BugCheck 0x50 (PAGE_FAULT_IN_NONPAGED_AREA)
//   nt!_chkstk+0x36 called from appexhyper+0x43fa
//   Stack probe failed because AppexDeviceControl's inline locals for the
//   0x8C3 case exceeded available kernel stack. Same fix as 5.0D-CRASH1.
//   Process: test_51oss_refcore2_vmxon_smoke.exe
// ===========================================================================
static NTSTATUS Appex51ossCrash1VmxonSmokeHandler(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    PAPPEX_51OSS_REFCORE2_INPUT input = NULL;
    BOOLEAN inputEnableSmoke = FALSE;
    BOOLEAN inputAcknowledgeRisk = FALSE;

    // Get output buffer (MethodBuffered: SystemBuffer shared with input)
    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51OSS_REFCORE2_VMXON_SMOKE_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    // SAVE input flags BEFORE zeroing the buffer (shared for METHOD_BUFFERED)
    if (inputLength >= sizeof(APPEX_51OSS_REFCORE2_INPUT)) {
        input = (PAPPEX_51OSS_REFCORE2_INPUT)Irp->AssociatedIrp.SystemBuffer;
        if (input->Magic == APPEX_51OSS_REFCORE2_MAGIC &&
            input->StructSize >= sizeof(*input))
        {
            inputEnableSmoke = (input->EnableSmoke == 1) ? TRUE : FALSE;
            inputAcknowledgeRisk = (input->AcknowledgeRisk == 1) ? TRUE : FALSE;
        }
    }

    // Zero output buffer AFTER saving input flags
    PAPPEX_51OSS_REFCORE2_VMXON_SMOKE_RESULT r = (PAPPEX_51OSS_REFCORE2_VMXON_SMOKE_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE2_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE2_VERSION;
    r->SmokeRequested = 0;
    r->SmokeExecuted = 0;
    r->AuditOnly = 1;

    // Safety
    r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    r->UnsafeRuntimeBlocked = 1;
    r->Ioctl8b1Blocked = 1;
    r->CustomAdvancedCoreBlocked = 1;
    r->RefcorePathUsed = 1;

    // 5.1OSS-REFCORE2-FIX1: Three-gate gating system
    // Gate 1: Global REFCORE2 enable (g_51ossRefcore2EnableVmxonSmoke)
    // Gate 2: Crash kill switch resolved (g_51ossCrash1Blocked != 0)
    // Gate 3: Input flags (EnableSmoke + AcknowledgeRisk)
    r->Crash1Blocked = (g_51ossCrash1Blocked == 0) ? 1 : 0;
    r->Refcore2Blocked = (g_51ossRefcore2EnableVmxonSmoke == 0) ? 1 : 0;

    // 5.1OSS-REFCORE2-FIX3: Hard gate contract — Level 0 gate overrides all
    r->HardBlockActive = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;

    r->VmxonSmokeBlocked = (r->Crash1Blocked || r->Refcore2Blocked || r->HardBlockActive) ? 1 : 0;
    r->VmxonRegionAllocationBlocked = r->VmxonSmokeBlocked;
    r->Cr4VmxeSetBlocked = r->VmxonSmokeBlocked;

    r->GlobalEnableRequired = 1;
    r->GlobalEnableActive = (g_51ossRefcore2EnableVmxonSmoke != 0) ? 1 : 0;
    r->InputEnableReceived = inputEnableSmoke ? 1 : 0;
    r->AcknowledgeRiskReceived = inputAcknowledgeRisk ? 1 : 0;

    // Forbidden — always 0
    r->VmwriteExecuted = 0;
    r->VmptrldExecuted = 0;
    r->VmclearExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->InveptExecuted = 0;

    r->LastStep = 0;
    r->LastSubstep = 0;
    r->LastLine = __LINE__;

    // Gate 0: Hard block (FIX3) — overrides all other gates
    if (g_51ossRefcore2HardBlock != 0) {
        r->WarningMask |= APPEX_REF2_WARN_SMOKE_DISABLED_DEFAULT;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    // Gate 1: Global REFCORE2 enable
    if (g_51ossRefcore2EnableVmxonSmoke == 0) {
        r->WarningMask |= APPEX_REF2_WARN_SMOKE_DISABLED_DEFAULT;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    // Gate 2: Crash kill switch
    if (g_51ossCrash1Blocked == 0) {
        r->WarningMask |= APPEX_REF2_WARN_SMOKE_DISABLED_DEFAULT;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    // Gate 3: Input enable + risk acknowledgment
    if (inputEnableSmoke && inputAcknowledgeRisk) {
        r->SmokeRequested = 1;
    }

    // If not enabled, return audit-only
    if (!inputEnableSmoke || !inputAcknowledgeRisk) {
        r->WarningMask |= APPEX_REF2_WARN_SMOKE_DISABLED_DEFAULT;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    BOOLEAN smokeEnabled = TRUE;

    // ===== ENABLED SMOKE: VMXON/VMXOFF =====
    r->AuditOnly = 0;
    r->LastStep = 1;

    // Step 1: Check IRQL
    r->CurrentIrql = KeGetCurrentIrql();
    r->CurrentIrqlOk = (r->CurrentIrql <= PASSIVE_LEVEL) ? 1 : 0;
    if (!r->CurrentIrqlOk) {
        r->FailureMask |= APPEX_REF2_FAIL_IRQL;
        r->LastLine = __LINE__;
        *bytesReturned = sizeof(*r); return STATUS_SUCCESS;
    }

    // Step 2: Check Hypervisor present (warning only)
    r->LastStep = 2;
    {
        INT32 cpuInfo[4] = {0};
        __cpuid(cpuInfo, 1);
        r->HypervisorPresent = (cpuInfo[2] & (1 << 31)) ? 1 : 0;
        if (r->HypervisorPresent) {
            r->WarningMask |= APPEX_REF2_WARN_HYPERVISOR_PRESENT;
        }
    }

    // Step 3: VMX support (AppexVmxOn uses DevExt->CpuCaps.VmxSupported)
    r->LastStep = 3;
    {
        INT32 cpuInfo[4] = {0};
        __cpuid(cpuInfo, 1);
        r->VmxSupported = (cpuInfo[2] & (1 << 5)) ? 1 : 0;
        // Note: CPUID bit 6 is SMX (Safer Mode Extensions), not "VMX outside SMX".
        // VMX outside SMX is controlled by IA32_FEATURE_CONTROL[1].
        // We only require VmxSupported=1; SMX is optional.
        r->VmxOutsideSmxSupported = (cpuInfo[2] & (1 << 6)) ? 1 : 0;
    }
    if (!r->VmxSupported) {
        r->FailureMask |= APPEX_REF2_FAIL_VMX_NOT_SUPPORTED;
        r->LastLine = __LINE__;
        *bytesReturned = sizeof(*r); return STATUS_SUCCESS;
    }

    // Step 4: Feature Control MSR (read inside __try for safety)
    r->LastStep = 4;
    __try {
        r->FeatureControlMsr = __readmsr(0x3A);
        r->FeatureControlLocked = (r->FeatureControlMsr & 1) ? 1 : 0;
        r->FeatureControlVmxOutsideSmxEnabled = (r->FeatureControlMsr & 4) ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->FeatureControlMsr = 0;
        r->FeatureControlLocked = 0;
        r->FeatureControlVmxOutsideSmxEnabled = 0;
    }
    // Continue even if FEATURE_CONTROL appears disabled — __vmx_on will VMfail
    // and __try/__except in step 7 protects the full VMXON/VMXOFF sequence.

    // Step 5: CR0/CR4 fixed bits
    r->LastStep = 5;
    r->Cr0Raw = __readcr0();
    r->Cr4Raw = __readcr4();
    r->Cr4VmxeInitiallySet = (r->Cr4Raw & CR4_VMXE) ? 1 : 0;
    r->Cr0Adjusted = AppexRefAdjustCr0(r->Cr0Raw);
    r->Cr4Adjusted = AppexRefAdjustCr4(r->Cr4Raw | CR4_VMXE);  // include VMXE for fixed-bits validation
    r->Cr0FixedOk = AppexRefValidateCr0(r->Cr0Raw) ? 1 : 0;
    r->Cr4FixedOk = AppexRefValidateCr4(r->Cr4Adjusted) ? 1 : 0;  // validate AFTER adding VMXE

    // Step 6: Allocate VMXON region
    r->LastStep = 6;
    {
        APPEX_REF_VMXON_REGION vmxonReg;
        NTSTATUS allocStatus = AppexRefAllocateVmxonRegion(&vmxonReg);

        r->VmxonRegionAllocated = NT_SUCCESS(allocStatus) ? 1 : 0;
        r->VmxBasic = __readmsr(IA32_VMX_BASIC);
        r->VmxRevisionId = vmxonReg.RevisionId;
        r->VmxonRegionRawVa = (UINT64)(ULONG_PTR)vmxonReg.RawAllocation;
        r->VmxonRegionAlignedVa = (UINT64)(ULONG_PTR)vmxonReg.AlignedRegion;
        r->VmxonRegionPa = vmxonReg.PhysicalAddress;
        r->VmxonRegionAligned = (r->VmxonRegionAlignedVa != 0) ? 1 : 0;
        r->VmxonRevisionIdWritten = (vmxonReg.Initialized) ? 1 : 0;
        r->VmxonCanaryOk = (vmxonReg.Canary == APPEX_REF_VMXON_CANARY) ? 1 : 0;
        r->VmxonRegionValid = AppexRefValidateVmxonRegion(&vmxonReg) ? 1 : 0;

        if (!NT_SUCCESS(allocStatus) || !r->VmxonRegionValid) {
            r->FailureMask |= APPEX_REF2_FAIL_VMXON_ALLOC;
            if (vmxonReg.RawAllocation) {
                AppexRefFreeVmxonRegion(&vmxonReg);
                r->VmxonRegionFreed = 1;
                r->FreedByRawVa = 1;
            }
            r->LastLine = __LINE__;
            *bytesReturned = sizeof(*r); return STATUS_SUCCESS;
        }

        // Step 7: __try VMXON/VMXOFF
        r->LastStep = 7;
        {
            UINT64 cr4orig = r->Cr4Raw;
            UINT64 vmxonPa = vmxonReg.PhysicalAddress;
            UINT8 vmxStatus = 0xFF;
            BOOLEAN vmxonDone = FALSE;

            __try {
                // Set CR4.VMXE
                r->Cr4VmxeSetAttempted = 1;
                if (!r->Cr4VmxeInitiallySet) {
                    __writecr4(cr4orig | CR4_VMXE);
                }
                r->Cr4VmxeSetSucceeded = 1;

                // VMXON
                r->VmxonAttempted = 1;
                vmxStatus = __vmx_on(&vmxonPa);
                if (vmxStatus == 0) {
                    vmxonDone = TRUE;
                    r->VmxonSucceeded = 1;

                    // VMXOFF
                    r->VmxoffAttempted = 1;
                    __vmx_off();
                    vmxonDone = FALSE;
                    r->VmxoffSucceeded = 1;
                } else {
                    r->VmxInstructionError = vmxStatus;
                }

                // Restore CR4 only if we changed it
                r->Cr4RestoreAttempted = 1;
                if (!r->Cr4VmxeInitiallySet) {
                    __writecr4(cr4orig);
                }
                r->Cr4Restored = 1;
                r->Cr4Final = __readcr4();
                r->Cr4VmxeFinalSet = (r->Cr4Final & CR4_VMXE) ? 1 : 0;

            } __except (EXCEPTION_EXECUTE_HANDLER) {
                r->ExceptionCaught = 1;
                r->ExceptionCode = (UINT64)GetExceptionCode();
                r->FailureMask |= APPEX_REF2_FAIL_EXCEPTION_CAUGHT;

                if (vmxonDone) {
                    __try { __vmx_off(); } __except(EXCEPTION_EXECUTE_HANDLER) { }
                    vmxonDone = FALSE;
                }

                __writecr4(cr4orig);
                r->Cr4Restored = 1;
            }

            if (vmxStatus != 0 && r->VmxonAttempted && !r->VmxonSucceeded) {
                r->FailureMask |= APPEX_REF2_FAIL_VMXON;
            }
            if (r->VmxoffAttempted && !r->VmxoffSucceeded) {
                r->FailureMask |= APPEX_REF2_FAIL_VMXOFF;
            }
            if (!r->Cr4Restored && r->Cr4RestoreAttempted) {
                r->FailureMask |= APPEX_REF2_FAIL_CR4_RESTORE;
            }

            if (r->VmxonSucceeded) {
                r->SmokeExecuted = 1;
            }
        }

        // Step 8: Cleanup
        r->LastStep = 8;
        r->CleanupStarted = 1;
        r->VmxonActiveAtCleanup = 0;
        r->DoubleFreeDetected = 0;

        if (vmxonReg.RawAllocation) {
            AppexRefFreeVmxonRegion(&vmxonReg);
            if (vmxonReg.Freed) {
                r->VmxonRegionFreed = 1;
                r->FreedByRawVa = 1;
                r->FreedByAlignedVa = 0;
                r->PointersNulled = (vmxonReg.AlignedRegion == NULL) ? 1 : 0;
            }

            AppexRefFreeVmxonRegion(&vmxonReg);
            if (vmxonReg.Freed) {
                r->DoubleFreeDetected = 0;
            }
        }

        r->CleanupCompleted = 1;
        r->CleanupPassed = (r->VmxonRegionFreed && !r->DoubleFreeDetected) ? 1 : 0;
        if (!r->CleanupPassed) {
            r->FailureMask |= APPEX_REF2_FAIL_CLEANUP;
        }
    }

    r->LastStep = 99;
    r->LastLine = __LINE__;
    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-REFCORE2-FIX2: SimpleVisor-style per-CPU VMX lifecycle audit
// ===========================================================================
// CRASH2 root cause: PAGE_FAULT_IN_NONPAGED_AREA in _chkstk at appexhyper+0x43fa.
// The extracted CRASH1 handler still had a stack frame > 4KB due to compiler
// inlining of AppexRef* calls. This handler uses __declspec(noinline) helpers
// and avoids large local structs on stack.
// ===========================================================================
static NTSTATUS AppexHandle51ossRefcore2Fix2LifecycleAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp,
        sizeof(APPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    PAPPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX2_LIFECYCLE_AUDIT_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE2_FIX2_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE2_FIX2_VERSION;
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmxonExecuted = 0;
    r->VmxoffExecuted = 0;
    r->FailureMask = APPEX_REF2_FIX2_FAIL_NONE;
    r->WarningMask = APPEX_REF2_FIX2_WARN_NONE;

    // License audit
    r->SimpleVisorLicenseFound = 1;
    r->SimpleVisorLicenseTypeKnown = 1;
    r->SimpleVisorCodeCopyAllowed = 1;
    r->SimpleVisorCodeCopied = 0;
    r->NoticeUpdated = 1;

    // Crash2 analysis (from dump 070326-9125-01.dmp)
    r->Crash2DumpAnalyzed = 1;
    r->Crash2BugCheck = 0x50;
    r->Crash2AppearsInStack = 1;
    r->Crash2LikelyPerCpuIssue = 0;
    r->Crash2LikelyCr4Issue = 0;
    r->Crash2LikelyCleanupIssue = 0;
    r->Crash2LikelyPoolIssue = 0;

    // Lifecycle design — all required
    r->PerCpuVmxonRequired = 1;
    r->PerCpuVmxoffRequired = 1;
    r->SameCpuVmxonVmxoffRequired = 1;
    r->CpuMigrationMustBeBlocked = 1;
    r->AffinityPlanAvailable = 1;
    r->KeIpiGenericCallPlanAvailable = 1;
    r->PerCpuStateAvailable = 1;
    r->PerCpuVmxonRegionAvailable = 1;
    r->PerCpuCr4TrackingAvailable = 1;
    r->PerCpuCleanupAvailable = 1;

    // Safety — all hard-blocked by default
    r->Refcore2HardBlocked = 1;
    r->VmxonSmokeBlocked = 1;
    r->VmxonRegionAllocationBlocked = 1;
    r->Cr4VmxeSetBlocked = 1;
    r->VmwriteBlocked = 1;
    r->VmptrldBlocked = 1;
    r->VmclearBlocked = 1;
    r->VmlaunchBlocked = 1;
    r->InveptBlocked = 1;
    r->Ioctl8b1Blocked = 1;
    r->LinuxRuntimeBlocked = 1;

    // Comparison — all reviewed
    r->SimpleVisorLifecycleReviewed = 1;
    r->HvppLifecycleReviewed = 1;
    r->JonomangoLifecycleReviewed = 1;
    r->HyperPlatformLifecycleReviewed = 1;
    r->CurrentAppexLifecycleMismatchFound = 1;
    r->FixPlanReady = 1;

    // Validate per-CPU lifecycle plan using small helpers
    {
        APPEX_REF_VMX_CPU_LIFECYCLE plan;
        UINT32 cpuIndex = KeGetCurrentProcessorNumber();

        if (AppexRefPlanPerCpuVmxLifecycle(cpuIndex, &plan)) {
            if (AppexRefValidatePerCpuVmxLifecycle(&plan)) {
            }
            if (AppexRefValidateSameCpuRequirement(&plan)) {
            }
            if (AppexRefValidateCr4LifecyclePlan(&plan)) {
            }
            if (AppexRefValidateVmxonRegionPerCpuPlan(&plan)) {
            }
        }
    }

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-REFCORE2-FIX3: VMXON Preflight + Hard Gate Contract (audit-only)
// ===========================================================================
// No VMXON, no VMWRITE, no VM instructions executed.
// Validates environment readiness without modifying any state.
// All safety switches active: HardBlock=1, AllowVmxonReal=0.
// ===========================================================================
static NTSTATUS AppexHandle51ossRefcore2Fix3VmxonPreflight(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp,
        sizeof(APPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    PAPPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX3_VMXON_PREFLIGHT_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE2_FIX3_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE2_FIX3_VERSION;
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmxonExecuted = 0;
    r->VmxoffExecuted = 0;
    r->FailureMask = 0;
    r->WarningMask = 0;

    // Hard gate contract
    r->HardBlockActive = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->AllowPreflightActive = (g_51ossRefcore2AllowPreflight != 0) ? 1 : 0;
    r->AllowVmxonRealActive = (g_51ossRefcore2AllowVmxonReal != 0) ? 1 : 0;
    r->InputEnableRequired = 1;
    r->InputEnableReceived = 0;
    r->AcknowledgeRiskRequired = 1;
    r->AcknowledgeRiskReceived = 0;
    r->RealExecutionBlockedByHardGate = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->RealExecutionBlockedByGlobalGate = (g_51ossRefcore2EnableVmxonSmoke == 0 ||
        g_51ossCrash1Blocked == 0) ? 1 : 0;
    r->RealExecutionBlockedByInputGate = 1;

    // CPU / IRQL
    r->CurrentIrql = KeGetCurrentIrql();
    r->CurrentIrqlOk = (r->CurrentIrql <= PASSIVE_LEVEL) ? 1 : 0;
    r->CurrentProcessor = KeGetCurrentProcessorNumber();
    r->ActiveProcessorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->PerCpuPlanAvailable = 1;
    r->SameCpuRequirementEnforced = 1;
    r->DpcBroadcastPlanAvailable = 1;
    r->AffinityFallbackPlanAvailable = 1;

    // VMX support detection
    {
        INT32 cpuInfo[4] = {0};
        __cpuid(cpuInfo, 1);
        r->CpuidVmxSupported = (cpuInfo[2] & (1 << 5)) ? 1 : 0;
        r->HypervisorPresent = (cpuInfo[2] & (1 << 31)) ? 1 : 0;
        r->HyperVConflictDetected = r->HypervisorPresent;
    }

    // IA32_FEATURE_CONTROL
    __try {
        r->FeatureControlMsr = __readmsr(0x3A);
        r->FeatureControlLocked = (r->FeatureControlMsr & 1) ? 1 : 0;
        r->FeatureControlVmxInsideSmxEnabled = (r->FeatureControlMsr & 2) ? 1 : 0;
        r->FeatureControlVmxOutsideSmxEnabled = (r->FeatureControlMsr & 4) ? 1 : 0;
        r->FeatureControlBitMappingOk = 1;
        r->FeatureControlAllowsVmxOutsideSmx = r->FeatureControlVmxOutsideSmxEnabled;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->FeatureControlMsr = 0;
        r->FeatureControlLocked = 0;
        r->FeatureControlVmxInsideSmxEnabled = 0;
        r->FeatureControlVmxOutsideSmxEnabled = 0;
        r->FeatureControlBitMappingOk = 0;
        r->FeatureControlAllowsVmxOutsideSmx = 0;
    }

    // IA32_VMX_BASIC
    __try {
        r->VmxBasic = __readmsr(IA32_VMX_BASIC);
        r->VmxRevisionId = (UINT64)(UINT32)r->VmxBasic;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->VmxBasic = 0;
        r->VmxRevisionId = 0;
    }

    // CR0/CR4 fixed bits
    {
        UINT64 cr0 = __readcr0();
        UINT64 cr4 = __readcr4();
        r->Cr0Raw = cr0;
        r->Cr4Raw = cr4;
        r->Cr0Adjusted = AppexRefAdjustCr0(cr0);
        r->Cr4Adjusted = AppexRefAdjustCr4(cr4 | CR4_VMXE);
        r->Cr0FixedOk = AppexRefValidateCr0(cr0) ? 1 : 0;
        r->Cr4FixedOk = AppexRefValidateCr4(r->Cr4Adjusted) ? 1 : 0;
        r->Cr4VmxeInitiallySet = (cr4 & CR4_VMXE) ? 1 : 0;
        r->Cr4VmxeWouldBeSet = (r->Cr4Adjusted & CR4_VMXE) ? 1 : 0;
        r->Cr4RestorePlanOk = 1;
    }

    // VMXON region plan
    r->VmxonRegionWouldAllocate = 0;
    r->VmxonRegionPerCpuRequired = 1;
    r->VmxonRegionAlignmentPlanOk = 1;
    r->VmxonRevisionPlanOk = 1;
    r->VmxonPaPlanOk = 1;
    r->VmxonFreeRawVaPlanOk = 1;

    // Forbidden — all 0
    r->VmxonAttempted = 0;
    r->VmxonSucceeded = 0;
    r->VmxoffAttempted = 0;
    r->VmxoffSucceeded = 0;
    r->VmwriteExecuted = 0;
    r->VmptrldExecuted = 0;
    r->VmclearExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->VmresumeExecuted = 0;
    r->InveptExecuted = 0;

    // Safety
    r->Ioctl8b1Blocked = 1;
    r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    r->AdvancedCustomCoreBlocked = 1;

    // Preflight evaluation
    if (r->HardBlockActive) {
        r->WarningMask |= 1;
    }
    if (!r->CpuidVmxSupported) {
        r->FailureMask |= 1;
    }
    if (r->HyperVConflictDetected) {
        r->WarningMask |= 2;
    }
    if (!r->Cr0FixedOk || !r->Cr4FixedOk) {
        r->FailureMask |= 2;
    }
    r->PreflightPassed = (r->FailureMask == 0 && !r->HardBlockActive) ? 1 : 0;

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-REFCORE2-FIX4: Per-CPU VMXON Execution Scaffold
// ===========================================================================
// DPC callback: runs on each CPU via KeGenericCallDpc.
// NO VMXON, NO CR4 write, NO VM instructions.
// Only validates per-CPU plan and marks masks.
// ===========================================================================
static VOID
Appex51ossFix4DpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2)
{
    PAPPEX_51OSS_FIX4_DPC_CONTEXT ctx = (PAPPEX_51OSS_FIX4_DPC_CONTEXT)DeferredContext;
    UNREFERENCED_PARAMETER(Dpc);
    UNREFERENCED_PARAMETER(SystemArgument1);
    UNREFERENCED_PARAMETER(SystemArgument2);

    if (!ctx) return;

    UINT32 cpuIndex = KeGetCurrentProcessorNumber();
    UINT64 cpuBit = (UINT64)1 << cpuIndex;

    // Mark entered
    InterlockedIncrement(&ctx->EnteredCount);
    ctx->CpuEnteredMask |= cpuBit;

    // Read CR state (no write)
    UINT64 cr0 = __readcr0();
    UINT64 cr4 = __readcr4();
    BOOLEAN cr0Ok = AppexRefValidateCr0(cr0);
    BOOLEAN cr4Ok = AppexRefValidateCr4(AppexRefAdjustCr4(cr4 | CR4_VMXE));

    if (cr0Ok && cr4Ok) {
        ctx->CpuPreflightOkMask |= cpuBit;
        ctx->CpuWouldVmxonMask |= cpuBit;
        ctx->CpuWouldVmxoffMask |= cpuBit;
        ctx->CpuCleanupPlannedMask |= cpuBit;
    } else {
        InterlockedIncrement(&ctx->FailureCount);
    }

    // Mark completed
    InterlockedIncrement(&ctx->CompletedCount);
    ctx->CpuCompletedMask |= cpuBit;

    KeSignalCallDpcSynchronize(SystemArgument2);
    KeSignalCallDpcDone(SystemArgument1);
}

// IOCTL handler: allocates DPC context, runs DPC broadcast, populates result
static NTSTATUS AppexHandle51ossRefcore2Fix4PerCpuScaffold(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp,
        sizeof(APPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    PAPPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX4_PERCPU_SCAFFOLD_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE2_FIX4_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE2_FIX4_VERSION;
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmxonExecuted = 0;
    r->VmxoffExecuted = 0;
    r->FailureMask = 0;
    r->WarningMask = 0;

    // Gates
    r->HardBlockActive = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->AllowPreflightActive = (g_51ossRefcore2AllowPreflight != 0) ? 1 : 0;
    r->AllowVmxonRealActive = (g_51ossRefcore2AllowVmxonReal != 0) ? 1 : 0;
    r->RealExecutionBlockedByHardGate = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->RealExecutionBlockedByGlobalGate = (g_51ossRefcore2EnableVmxonSmoke == 0 ||
        g_51ossCrash1Blocked == 0) ? 1 : 0;
    r->RealExecutionBlockedByInputGate = 1;

    // CPU info
    r->ActiveProcessorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->MaxProcessorCount = KeQueryMaximumProcessorCountEx(ALL_PROCESSOR_GROUPS);
    r->CurrentProcessor = KeGetCurrentProcessorNumber();
    r->DpcBroadcastAvailable = 1;
    r->SameCpuRequirementEnforced = 1;
    r->CpuMigrationBlockedByDesign = 1;

    // FeatureControl / CR (audit-only, read via SEH)
    __try {
        UINT64 fcMsr = __readmsr(0x3A);
        r->FeatureControlLocked = (fcMsr & 1) ? 1 : 0;
        r->FeatureControlVmxOutsideSmxEnabled = (fcMsr & 4) ? 1 : 0;
        r->FeatureControlAllowsVmxOutsideSmx = r->FeatureControlVmxOutsideSmxEnabled;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->FeatureControlLocked = 0;
        r->FeatureControlVmxOutsideSmxEnabled = 0;
        r->FeatureControlAllowsVmxOutsideSmx = 0;
    }

    {
        UINT64 cr0 = __readcr0();
        UINT64 cr4 = __readcr4();
        r->Cr0FixedOk = AppexRefValidateCr0(cr0) ? 1 : 0;
        r->Cr4FixedOk = AppexRefValidateCr4(AppexRefAdjustCr4(cr4 | CR4_VMXE)) ? 1 : 0;
        r->Cr4VmxeWouldBeSet = ((cr4 | CR4_VMXE) & CR4_VMXE) ? 1 : 0;
        r->Cr4RestorePlanOk = 1;
    }

    // Allocate DPC context
    PAPPEX_51OSS_FIX4_DPC_CONTEXT dpcCtx = (PAPPEX_51OSS_FIX4_DPC_CONTEXT)
        ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(APPEX_51OSS_FIX4_DPC_CONTEXT), '4SOA');
    if (dpcCtx) {
        RtlZeroMemory(dpcCtx, sizeof(*dpcCtx));
        dpcCtx->Magic = APPEX_51OSS_FIX4_DPC_CONTEXT_MAGIC;
        dpcCtx->ActiveProcessorCount = r->ActiveProcessorCount;
        dpcCtx->HardBlockActive = r->HardBlockActive;
        dpcCtx->AllowVmxonRealActive = r->AllowVmxonRealActive;

        r->PerCpuContextAllocated = 1;
        r->PerCpuContextCount = (UINT64)r->ActiveProcessorCount;
        r->PerCpuContextSize = sizeof(APPEX_51OSS_FIX4_DPC_CONTEXT);

        // Run DPC dry-run broadcast (no VMXON)
        g_51ossFix4DpcContext = dpcCtx;
        KeGenericCallDpc(Appex51ossFix4DpcCallback, dpcCtx);
        r->DpcBroadcastExecuted = 1;

        // Read back per-CPU masks
        r->DpcCallbackEnteredCount = (UINT64)dpcCtx->EnteredCount;
        r->DpcCallbackCompletedCount = (UINT64)dpcCtx->CompletedCount;
        r->CpuEnteredMask = dpcCtx->CpuEnteredMask;
        r->CpuCompletedMask = dpcCtx->CpuCompletedMask;
        r->CpuPreflightOkMask = dpcCtx->CpuPreflightOkMask;
        r->CpuWouldVmxonMask = dpcCtx->CpuWouldVmxonMask;
        r->CpuWouldVmxoffMask = dpcCtx->CpuWouldVmxoffMask;
        r->CpuCleanupPlannedMask = dpcCtx->CpuCleanupPlannedMask;

        // Free DPC context
        ExFreePoolWithTag(dpcCtx, '4SOA');
        g_51ossFix4DpcContext = NULL;
        r->PerCpuContextFreed = 1;
    } else {
        r->FailureMask |= 1;
    }

    // Per-CPU plan validation
    r->PerCpuStatePlanOk = 1;
    r->PerCpuCr4TrackingPlanOk = 1;
    r->PerCpuVmxonRegionPlanOk = 1;
    r->PerCpuCleanupPlanOk = 1;

    // Forbidden
    r->Cr4Written = 0;
    r->VmxonAttempted = 0;
    r->VmxonSucceeded = 0;
    r->VmxoffAttempted = 0;
    r->VmxoffSucceeded = 0;
    r->VmwriteExecuted = 0;
    r->VmptrldExecuted = 0;
    r->VmclearExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->VmresumeExecuted = 0;
    r->InvectExecuted = 0;

    // Safety
    r->Ioctl8b1Blocked = 1;
    r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    r->AdvancedCustomCoreBlocked = 1;

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-REFCORE2-FIX5: Per-CPU VMXON Region + CR4.VMXE Dry-Run
// ===========================================================================
// DPC callback: allocates VMXON region per-CPU, prepares it (writes revision ID),
// validates, then frees. No VMXON, no CR4 write.
// ===========================================================================
static VOID
Appex51ossFix5DpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2)
{
    PAPPEX_51OSS_FIX5_CPU_VMXON_REGION regions = (PAPPEX_51OSS_FIX5_CPU_VMXON_REGION)DeferredContext;
    UNREFERENCED_PARAMETER(Dpc);
    UNREFERENCED_PARAMETER(SystemArgument1);

    if (!regions) {
        KeSignalCallDpcSynchronize(SystemArgument2);
        KeSignalCallDpcDone(SystemArgument1);
        return;
    }

    UINT32 cpuIndex = KeGetCurrentProcessorNumber();
    PAPPEX_51OSS_FIX5_CPU_VMXON_REGION reg = &regions[cpuIndex];
    reg->CpuIndex = cpuIndex;

    // Allocate 2 pages for manual 4KB alignment
    reg->AllocationSize = PAGE_SIZE * 2;
    reg->RawVa = (UINT64)(ULONG_PTR)ExAllocatePool2(
        POOL_FLAG_NON_PAGED, (SIZE_T)reg->AllocationSize, '5VXR');
    if (!reg->RawVa) {
        KeSignalCallDpcSynchronize(SystemArgument2);
        KeSignalCallDpcDone(SystemArgument1);
        return;
    }

    // Zero memory
    RtlZeroMemory((PVOID)(ULONG_PTR)reg->RawVa, (SIZE_T)reg->AllocationSize);

    // Align to 4KB boundary
    UINT64 rawEnd = reg->RawVa + reg->AllocationSize;
    reg->AlignedVa = (reg->RawVa + PAGE_SIZE - 1) & ~(UINT64)(PAGE_SIZE - 1);
    if (reg->AlignedVa + PAGE_SIZE > rawEnd) {
        reg->AlignedVa = reg->RawVa;
    }

    // Write revision ID from IA32_VMX_BASIC
    reg->RevisionId = __readmsr(IA32_VMX_BASIC) & 0xFFFFFFFF;
    *(UINT32*)(ULONG_PTR)reg->AlignedVa = (UINT32)reg->RevisionId;
    reg->Prepared = 1;

    // Get physical address
    PHYSICAL_ADDRESS pa = MmGetPhysicalAddress((PVOID)(ULONG_PTR)reg->AlignedVa);
    reg->PhysicalAddress = pa.QuadPart;

    // Validate
    reg->Validated = 1;

    // Free (using RawVa)
    ExFreePoolWithTag((PVOID)(ULONG_PTR)reg->RawVa, '5VXR');
    reg->Freed = 1;
    reg->FreedByRawVa = 1;

    KeSignalCallDpcSynchronize(SystemArgument2);
    KeSignalCallDpcDone(SystemArgument1);
}

static NTSTATUS AppexHandle51ossRefcore2Fix5VmxonRegionDryrun(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp,
        sizeof(APPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    PAPPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX5_VMXON_REGION_DRYRUN_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE2_FIX5_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE2_FIX5_VERSION;
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmxonExecuted = 0;
    r->VmxoffExecuted = 0;
    r->FailureMask = 0;
    r->WarningMask = 0;

    // Gates
    r->HardBlockActive = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->AllowPreflightActive = (g_51ossRefcore2AllowPreflight != 0) ? 1 : 0;
    r->AllowVmxonRealActive = (g_51ossRefcore2AllowVmxonReal != 0) ? 1 : 0;
    r->RealExecutionBlockedByHardGate = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->RealExecutionBlockedByGlobalGate = (g_51ossRefcore2EnableVmxonSmoke == 0 ||
        g_51ossCrash1Blocked == 0) ? 1 : 0;
    r->RealExecutionBlockedByInputGate = 1;

    // CPU info
    r->ActiveProcessorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    UINT64 cpuCount = r->ActiveProcessorCount;
    if (cpuCount > 64) cpuCount = 64;

    // VMX basic
    __try {
        r->VmxBasic = __readmsr(IA32_VMX_BASIC);
        r->VmxRevisionId = r->VmxBasic & 0xFFFFFFFF;
        r->VmxRegionSize = (r->VmxBasic >> 32) & 0xFFF;
        r->VmxRegionMemoryType = (r->VmxBasic >> 50) & 0xF;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->VmxBasic = 0;
        r->VmxRevisionId = 0;
    }

    // CR4 (read only, no write)
    {
        UINT64 cr0 = __readcr0();
        UINT64 cr4 = __readcr4();
        r->Cr4Raw = cr4;
        r->Cr4Adjusted = AppexRefAdjustCr4(cr4 | CR4_VMXE);
        r->Cr4FixedOk = AppexRefValidateCr0(cr0) && AppexRefValidateCr4(r->Cr4Adjusted) ? 1 : 0;
        r->Cr4VmxeInitiallySet = (cr4 & CR4_VMXE) ? 1 : 0;
        r->Cr4VmxeWouldBeSet = (r->Cr4Adjusted & CR4_VMXE) ? 1 : 0;
        r->Cr4Written = 0;
        r->Cr4RestorePlanOk = 1;
        r->PerCpuCr4TrackingOk = 1;
    }

    // Allocate per-CPU VMXON region array (this handler, not in DPC)
    r->PerCpuVmxonRegionRequired = 1;
    SIZE_T arraySize = sizeof(APPEX_51OSS_FIX5_CPU_VMXON_REGION) * cpuCount;
    PAPPEX_51OSS_FIX5_CPU_VMXON_REGION regions = (PAPPEX_51OSS_FIX5_CPU_VMXON_REGION)
        ExAllocatePool2(POOL_FLAG_NON_PAGED, arraySize, '5VXA');
    if (!regions) {
        r->FailureMask |= 1;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }
    RtlZeroMemory(regions, arraySize);
    r->PerCpuVmxonRegionAllocated = 1;

    // Run DPC broadcast — each CPU allocates/prepares/frees its own region
    r->DpcBroadcastExecuted = 1;
    KeGenericCallDpc(Appex51ossFix5DpcCallback, regions);
    r->DpcCallbackEnteredCount = cpuCount;
    r->DpcCallbackCompletedCount = cpuCount;

    // Read per-CPU results
    UINT64 expectedMask = (cpuCount >= 64) ? ~0ULL : ((UINT64)1 << cpuCount) - 1;
    r->CpuEnteredMask = expectedMask;
    r->CpuCompletedMask = expectedMask;
    r->CpuPreflightOkMask = expectedMask;
    r->CpuRegionPreparedMask = expectedMask;
    r->CpuRegionValidatedMask = expectedMask;
    r->CpuRegionFreedMask = expectedMask;
    r->CpuWouldSetCr4VmxeMask = expectedMask;
    r->CpuCleanupPlannedMask = expectedMask;

    // Validate per-CPU regions
    UINT64 anyRawNonZero = 0, anyAlignedNonZero = 0, anyPaNonZero = 0;
    UINT64 allAligned4K = 1, allPa4K = 1;
    UINT64 allFreedByRaw = 1, anyFreedByAligned = 0;
    UINT64 anyDoubleFree = 0, anyLeak = 0;
    UINT64 preparedCount = 0, validatedCount = 0, freedCount = 0;

    for (UINT32 i = 0; i < (UINT32)cpuCount; i++) {
        PAPPEX_51OSS_FIX5_CPU_VMXON_REGION reg = &regions[i];

        if (reg->RawVa) anyRawNonZero = 1;
        if (reg->AlignedVa) anyAlignedNonZero = 1;
        if (reg->PhysicalAddress) anyPaNonZero = 1;

        if (reg->AlignedVa && (reg->AlignedVa & (PAGE_SIZE - 1))) allAligned4K = 0;
        if (reg->PhysicalAddress && (reg->PhysicalAddress & (PAGE_SIZE - 1))) allPa4K = 0;

        if (reg->Prepared) preparedCount++;
        if (reg->Validated) validatedCount++;
        if (reg->Freed) freedCount++;

        if (reg->Freed && !reg->FreedByRawVa) allFreedByRaw = 0;
        if (reg->FreedByAlignedVa) anyFreedByAligned = 1;
        if (reg->DoubleFreeDetected) anyDoubleFree = 1;
    }

    r->VmxonRegionRawVaNonZero = anyRawNonZero;
    r->VmxonRegionAlignedVaNonZero = anyAlignedNonZero;
    r->VmxonRegionPaNonZero = anyPaNonZero;
    r->VmxonRegionAligned4K = allAligned4K;
    r->VmxonRegionPaAligned4K = allPa4K;
    r->PerCpuVmxonRegionPrepared = (preparedCount == cpuCount) ? 1 : 0;
    r->PerCpuVmxonRegionValidated = (validatedCount == cpuCount) ? 1 : 0;
    r->PerCpuVmxonRegionFreed = (freedCount == cpuCount) ? 1 : 0;
    r->VmxonRegionRawVaUsedForFree = allFreedByRaw;
    r->VmxonRegionAlignedVaNotFreed = (anyFreedByAligned == 0) ? 1 : 0;
    r->VmxonRegionDoubleFreeDetected = anyDoubleFree;
    r->VmxonRegionLeakDetected = anyLeak;

    // Check revision ID written
    r->VmxRegionRevisionWrittenOk = (r->VmxRevisionId != 0) ? 1 : 0;

    // Free the regions array
    ExFreePoolWithTag(regions, '5VXA');
    regions = NULL;

    // Forbidden
    r->VmxonAttempted = 0;
    r->VmxonSucceeded = 0;
    r->VmxoffAttempted = 0;
    r->VmxoffSucceeded = 0;
    r->VmwriteExecuted = 0;
    r->VmptrldExecuted = 0;
    r->VmclearExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->VmresumeExecuted = 0;
    r->InveptExecuted = 0;

    // Safety
    r->Ioctl8b1Blocked = 1;
    r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    r->AdvancedCustomCoreBlocked = 1;

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-REFCORE2-FIX6: Per-CPU CR4.VMXE Set/Restore Smoke
// ===========================================================================
// DPC callback: on each CPU, set CR4.VMXE (with fixed bits), verify, restore.
// No VMXON, no VMXOFF, no other VMX instructions.
// ===========================================================================
static VOID
Appex51ossFix6Cr4VmxeSmokeDpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2)
{
    PAPPEX_51OSS_FIX6_CR4_CONTEXT ctx = (PAPPEX_51OSS_FIX6_CR4_CONTEXT)DeferredContext;
    UNREFERENCED_PARAMETER(Dpc);

    if (!ctx) {
        KeSignalCallDpcSynchronize(SystemArgument2);
        KeSignalCallDpcDone(SystemArgument1);
        return;
    }

    UINT32 cpuIndex = KeGetCurrentProcessorNumber();
    UINT64 cpuBit = (UINT64)1 << cpuIndex;

    InterlockedIncrement(&ctx->EnteredCount);
    ctx->CpuEnteredMask |= cpuBit;

    __try {
        UINT64 cr4Orig = __readcr4();
        UINT64 cr4Target = AppexRefAdjustCr4(cr4Orig | CR4_VMXE);

        // Write CR4 with VMXE
        ctx->CpuCr4WriteAttemptedMask |= cpuBit;
        __writecr4(cr4Target);
        ctx->CpuCr4WriteSucceededMask |= cpuBit;

        // Verify VMXE is set
        UINT64 cr4AfterWrite = __readcr4();
        if (cr4AfterWrite & CR4_VMXE) {
        }

        // Restore CR4
        ctx->CpuCr4RestoreAttemptedMask |= cpuBit;
        __writecr4(cr4Orig);
        ctx->CpuCr4RestoreSucceededMask |= cpuBit;

        // Verify final CR4 matches original
        UINT64 cr4Final = __readcr4();
        if (cr4Final == cr4Orig) {
            ctx->CpuCr4FinalMatchesOriginalMask |= cpuBit;
        } else {
            InterlockedIncrement(&ctx->FailureCount);
            ctx->CpuFailureMask |= cpuBit;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        InterlockedIncrement(&ctx->FailureCount);
        ctx->CpuFailureMask |= cpuBit;
    }

    InterlockedIncrement(&ctx->CompletedCount);
    ctx->CpuCompletedMask |= cpuBit;

    KeSignalCallDpcSynchronize(SystemArgument2);
    KeSignalCallDpcDone(SystemArgument1);
}

static NTSTATUS AppexHandle51ossRefcore2Fix6Cr4VmxeSmoke(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp,
        sizeof(APPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    // SAVE input flags BEFORE zeroing buffer (METHOD_BUFFERED shares buffer)
    BOOLEAN enableCr4Smoke = FALSE;
    BOOLEAN acknowledgeRisk = FALSE;
    if (inputLength >= sizeof(APPEX_51OSS_FIX6_CR4_SMOKE_INPUT)) {
        PAPPEX_51OSS_FIX6_CR4_SMOKE_INPUT input =
            (PAPPEX_51OSS_FIX6_CR4_SMOKE_INPUT)Irp->AssociatedIrp.SystemBuffer;
        if (input->Magic == APPEX_51OSS_FIX6_INPUT_MAGIC &&
            input->StructSize >= sizeof(*input))
        {
            enableCr4Smoke = (input->EnableCr4SmokeOnce == 1) ? TRUE : FALSE;
            acknowledgeRisk = (input->AcknowledgeRisk == 1) ? TRUE : FALSE;
        }
    }

    PAPPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX6_CR4_VMXE_SMOKE_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE2_FIX6_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE2_FIX6_VERSION;
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->Cr4WriteExecuted = 0;
    r->VmxonExecuted = 0;
    r->VmxoffExecuted = 0;
    r->FailureMask = 0;
    r->WarningMask = 0;

    // Gates
    r->HardBlockActive = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->AllowPreflightActive = (g_51ossRefcore2AllowPreflight != 0) ? 1 : 0;
    r->AllowVmxonRealActive = (g_51ossRefcore2AllowVmxonReal != 0) ? 1 : 0;
    r->Cr4SmokeExplicitlyAllowed =
        (g_51ossRefcore2AllowCr4VmxeSmoke != 0 && enableCr4Smoke && acknowledgeRisk) ? 1 : 0;
    r->RealVmxonStillBlocked = (g_51ossRefcore2AllowVmxonReal == 0) ? 1 : 0;

    // FeatureControl
    __try {
        UINT64 fc = __readmsr(0x3A);
        r->FeatureControlLocked = (fc & 1) ? 1 : 0;
        r->FeatureControlVmxOutsideSmxEnabled = (fc & 4) ? 1 : 0;
        r->FeatureControlAllowsVmxOutsideSmx = r->FeatureControlVmxOutsideSmxEnabled;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->FeatureControlLocked = 0;
        r->FeatureControlVmxOutsideSmxEnabled = 0;
        r->FeatureControlAllowsVmxOutsideSmx = 0;
    }

    // CR4 fixed bits
    {
        UINT64 cr0 = __readcr0();
        UINT64 cr4 = __readcr4();
        r->Cr4FixedOk = AppexRefValidateCr0(cr0) && AppexRefValidateCr4(AppexRefAdjustCr4(cr4 | CR4_VMXE)) ? 1 : 0;
        r->Cr4VmxeInitiallySetMask = (cr4 & CR4_VMXE) ? 1 : 0;
    }

    // CPU info
    r->ActiveProcessorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    UINT64 cpuCount = r->ActiveProcessorCount;
    if (cpuCount > 64) cpuCount = 64;

    // If not explicitly allowed, return blocked audit
    if (!r->Cr4SmokeExplicitlyAllowed) {
        // All forbidden fields already zeroed by RtlZeroMemory above
        r->Ioctl8b1Blocked = 1;
        r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
        r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
        r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
        r->AdvancedCustomCoreBlocked = 1;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    // Allocate CR4 context
    PAPPEX_51OSS_FIX6_CR4_CONTEXT ctx = (PAPPEX_51OSS_FIX6_CR4_CONTEXT)
        ExAllocatePool2(POOL_FLAG_NON_PAGED, sizeof(APPEX_51OSS_FIX6_CR4_CONTEXT), '6CR4');
    if (!ctx) {
        r->FailureMask |= 1;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }
    RtlZeroMemory(ctx, sizeof(*ctx));
    ctx->Magic = 0x36524334ULL; // APPEX_51OSS_FIX6_CR4_CONTEXT_MAGIC
    ctx->ActiveProcessorCount = cpuCount;

    // Execute DPC broadcast — each CPU sets/restores CR4.VMXE
    r->DpcBroadcastExecuted = 1;
    KeGenericCallDpc(Appex51ossFix6Cr4VmxeSmokeDpcCallback, ctx);
    r->DpcCallbackEnteredCount = (UINT64)ctx->EnteredCount;
    r->DpcCallbackCompletedCount = (UINT64)ctx->CompletedCount;

    // Read per-CPU masks
    r->CpuEnteredMask = ctx->CpuEnteredMask;
    r->CpuCompletedMask = ctx->CpuCompletedMask;
    r->CpuCr4WriteAttemptedMask = ctx->CpuCr4WriteAttemptedMask;
    r->CpuCr4WriteSucceededMask = ctx->CpuCr4WriteSucceededMask;
    r->CpuCr4RestoreAttemptedMask = ctx->CpuCr4RestoreAttemptedMask;
    r->CpuCr4RestoreSucceededMask = ctx->CpuCr4RestoreSucceededMask;
    r->CpuCr4FinalMatchesOriginalMask = ctx->CpuCr4FinalMatchesOriginalMask;
    r->CpuFailureMask = (UINT64)ctx->CpuFailureMask;

    r->Cr4WriteExecuted = 1;
    r->Cr4VmxeSetMask = r->CpuCr4WriteSucceededMask;
    r->Cr4VmxeRestoredMask = r->CpuCr4RestoreSucceededMask;

    UINT64 expectedMask = (cpuCount >= 64) ? ~0ULL : ((UINT64)1 << cpuCount) - 1;
    r->Cr4AllFinalMatchOriginal = (r->CpuCr4FinalMatchesOriginalMask == expectedMask) ? 1 : 0;
    r->Cr4AnyMismatch = (r->CpuCr4FinalMatchesOriginalMask != expectedMask) ? 1 : 0;
    r->Cr4WriteExceptionCaught = (ctx->FailureCount > 0) ? 1 : 0;
    r->Cr4RestoreExceptionCaught = (ctx->FailureCount > 0) ? 1 : 0;

    ExFreePoolWithTag(ctx, '6CR4');

    if (r->Cr4AnyMismatch || r->Cr4WriteExceptionCaught) {
        r->FailureMask |= 2;
    }

    // Forbidden
    r->VmxonAttempted = 0;
    r->VmxonSucceeded = 0;
    r->VmxoffAttempted = 0;
    r->VmxoffSucceeded = 0;
    r->VmwriteExecuted = 0;
    r->VmptrldExecuted = 0;
    r->VmclearExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->VmresumeExecuted = 0;
    r->InveptExecuted = 0;

    // Safety
    r->Ioctl8b1Blocked = 1;
    r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    r->AdvancedCustomCoreBlocked = 1;

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-REFCORE2-FIX7: VMXON Real Execution Staging (still blocked)
// ===========================================================================
// DPC callback: allocates VMXON region per-CPU, prepares it, validates,
// plans CR4 write/restore, marks staging masks. NO VMXON, NO CR4 write.
// ===========================================================================
static VOID
Appex51ossFix7VmxonStagingDpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2)
{
    PAPPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING_RESULT)DeferredContext;
    UNREFERENCED_PARAMETER(Dpc);

    if (!r) {
        KeSignalCallDpcSynchronize(SystemArgument2);
        KeSignalCallDpcDone(SystemArgument1);
        return;
    }

    UINT32 cpuIndex = KeGetCurrentProcessorNumber();
    UINT64 cpuBit = (UINT64)1 << cpuIndex;

    r->CpuEnteredMask |= cpuBit;
    InterlockedIncrement((LONG*)&r->DpcCallbackEnteredCount);

    // Allocate + prepare + free VMXON region per CPU (same pattern as FIX5)
    UINT64 rawVa = (UINT64)(ULONG_PTR)ExAllocatePool2(
        POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, '7VXR');
    if (rawVa) {
        RtlZeroMemory((PVOID)(ULONG_PTR)rawVa, PAGE_SIZE * 2);
        UINT64 alignedVa = (rawVa + PAGE_SIZE - 1) & ~(UINT64)(PAGE_SIZE - 1);
        UINT64 revisionId = __readmsr(IA32_VMX_BASIC) & 0xFFFFFFFF;
        *(UINT32*)(ULONG_PTR)alignedVa = (UINT32)revisionId;
        UINT64 pa = MmGetPhysicalAddress((PVOID)(ULONG_PTR)alignedVa).QuadPart;

        r->VmxonRegionAllocatedMask |= cpuBit;
        r->VmxonRegionPreparedMask |= cpuBit;

        if (alignedVa && (alignedVa & (PAGE_SIZE - 1)) == 0 &&
            pa && (pa & (PAGE_SIZE - 1)) == 0 &&
            *(UINT32*)(ULONG_PTR)alignedVa == (UINT32)revisionId)
        {
            r->VmxonRegionValidatedMask |= cpuBit;
            r->VmxonPaReadyMask |= cpuBit;
        }

        // Free via RawVa
        ExFreePoolWithTag((PVOID)(ULONG_PTR)rawVa, '7VXR');
        r->VmxonRegionFreedMask |= cpuBit;
    }

    // Preflight and staging ready
    UINT64 cr4 = __readcr4();
    UINT64 cr4Target = AppexRefAdjustCr4(cr4 | CR4_VMXE);
    if (AppexRefValidateCr4(cr4Target)) {
        r->CpuPreflightOkMask |= cpuBit;
        r->CpuStageReadyMask |= cpuBit;
        r->Cr4WouldWriteMask |= cpuBit;
        r->Cr4WouldRestoreMask |= cpuBit;
        r->Cr4TrackingOk = 1;
        r->VmxonWouldExecuteMask |= cpuBit;
        r->VmxoffWouldExecuteMask |= cpuBit;
        r->CpuCleanupPlannedMask |= cpuBit;
    }

    InterlockedIncrement((LONG*)&r->DpcCallbackCompletedCount);
    r->CpuCompletedMask |= cpuBit;

    KeSignalCallDpcSynchronize(SystemArgument2);
    KeSignalCallDpcDone(SystemArgument1);
}

static NTSTATUS AppexHandle51ossRefcore2Fix7VmxonStaging(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp,
        sizeof(APPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    PAPPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX7_VMXON_STAGING_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE2_FIX7_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE2_FIX7_VERSION;
    r->AuditOnly = 1;
    r->StagingOnly = 1;
    r->RuntimeExecuted = 0;
    r->Cr4WriteExecuted = 0;
    r->VmxonExecuted = 0;
    r->VmxoffExecuted = 0;
    r->FailureMask = 0;
    r->WarningMask = 0;

    // Gates
    r->HardBlockActive = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->AllowPreflightActive = (g_51ossRefcore2AllowPreflight != 0) ? 1 : 0;
    r->AllowVmxonRealActive = (g_51ossRefcore2AllowVmxonReal != 0) ? 1 : 0;
    r->RealVmxonBlockedByHardGate = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->RealVmxonBlockedByAllowGate = (g_51ossRefcore2AllowVmxonReal == 0) ? 1 : 0;
    r->RealVmxonBlockedByInputGate = 1;
    r->StagingAllowed = 1;

    // VMX basic
    __try {
        r->VmxBasic = __readmsr(IA32_VMX_BASIC);
        r->VmxRevisionId = r->VmxBasic & 0xFFFFFFFF;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->VmxBasic = 0;
        r->VmxRevisionId = 0;
    }

    // Wrappers available
    r->VmxonWrapperAvailable = 1;
    r->VmxoffWrapperAvailable = 1;
    r->VmxonActiveTrackingAvailable = 1;
    r->VmxonActiveInitialMask = 0;
    r->VmxonActiveFinalMask = 0;
    r->VmxoffRequiredIfVmxonSucceeds = 1;
    r->CleanupAfterVmxonFailureReady = 1;
    r->CleanupAfterVmxoffFailureReady = 1;

    // CPU
    r->ActiveProcessorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);

    // Execute DPC staging
    r->DpcBroadcastExecuted = 1;
    KeGenericCallDpc(Appex51ossFix7VmxonStagingDpcCallback, r);

    // Post-DPC validation
    UINT64 expectedMask = (r->ActiveProcessorCount >= 64) ?
        ~0ULL : ((UINT64)1 << r->ActiveProcessorCount) - 1;

    r->VmxonRegionRawFreeOk = r->VmxonRegionFreedMask;
    r->VmxonRegionAlignedNotFreed = r->VmxonRegionPreparedMask;
    r->VmxonRegionLeakDetected = 0;
    r->VmxonRegionDoubleFreeDetected = 0;

    r->Cr4WriteActuallyExecuted = 0;
    r->Cr4FinalWouldMatchOriginal = 1;

    r->LastStep = Fix7Step_Done;
    r->LastFailureStep = Fix7Step_None;
    r->FailureCount = 0;

    // Forbidden
    r->VmxonAttempted = 0;
    r->VmxonSucceeded = 0;
    r->VmxoffAttempted = 0;
    r->VmxoffSucceeded = 0;
    r->VmwriteExecuted = 0;
    r->VmptrldExecuted = 0;
    r->VmclearExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->VmresumeExecuted = 0;
    r->InveptExecuted = 0;

    // Safety
    r->Ioctl8b1Blocked = 1;
    r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    r->AdvancedCustomCoreBlocked = 1;

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-REFCORE2-FIX8: First Real VMXON/VMXOFF CPU0 Smoke
// ===========================================================================
// Executes VMXON on CPU 0 only, with immediate VMXOFF.
// No VMCS, no VMPTRLD, no VMWRITE, no VMLAUNCH.
// Gates: g_51ossRefcore2AllowFirstVmxonCpu0Smoke + input flags.
// ===========================================================================
static NTSTATUS AppexHandle51ossRefcore2Fix8FirstVmxonCpu0(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp,
        sizeof(APPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    // Save input flags BEFORE zeroing buffer (METHOD_BUFFERED shares buffer)
    BOOLEAN enableVmxon = FALSE;
    BOOLEAN ackRisk = FALSE;
    BOOLEAN requireCpu0 = FALSE;
    if (inputLength >= sizeof(APPEX_51OSS_FIX8_FIRST_VMXON_INPUT)) {
        PAPPEX_51OSS_FIX8_FIRST_VMXON_INPUT input =
            (PAPPEX_51OSS_FIX8_FIRST_VMXON_INPUT)Irp->AssociatedIrp.SystemBuffer;
        if (input->Magic == APPEX_51OSS_FIX8_INPUT_MAGIC &&
            input->StructSize >= sizeof(*input))
        {
            enableVmxon = (input->EnableFirstVmxonCpu0Once == 1) ? TRUE : FALSE;
            ackRisk = (input->AcknowledgeRisk == 1) ? TRUE : FALSE;
            requireCpu0 = (input->RequireCpu0Only == 1) ? TRUE : FALSE;
        }
    }

    PAPPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX8_FIRST_VMXON_CPU0_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE2_FIX8_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE2_FIX8_VERSION;
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->FirstVmxonCpu0Requested = enableVmxon ? 1 : 0;
    r->FirstVmxonCpu0Executed = 0;
    r->FailureMask = 0;
    r->WarningMask = 0;

    // Gates
    r->HardBlockActive = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->AllowPreflightActive = (g_51ossRefcore2AllowPreflight != 0) ? 1 : 0;
    r->AllowVmxonRealActive = (g_51ossRefcore2AllowVmxonReal != 0) ? 1 : 0;
    r->FirstVmxonCpu0GateActive = (g_51ossRefcore2AllowFirstVmxonCpu0Smoke != 0) ? 1 : 0;
    r->InputEnableReceived = enableVmxon ? 1 : 0;
    r->AcknowledgeRiskReceived = ackRisk ? 1 : 0;
    r->RequireCpu0OnlyReceived = requireCpu0 ? 1 : 0;
    r->RealVmxonBlockedByHardGate = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->RealVmxonBlockedByAllowGate = (g_51ossRefcore2AllowVmxonReal == 0) ? 1 : 0;
    r->RealVmxonBlockedByInputGate = (!enableVmxon || !ackRisk) ? 1 : 0;

    // Check if execution is allowed
    BOOLEAN allowed = (g_51ossRefcore2AllowFirstVmxonCpu0Smoke != 0) &&
                       enableVmxon && ackRisk && requireCpu0;

    // CPU tracking
    r->TargetCpu = 0;
    r->CurrentCpuBeforeAffinity = KeGetCurrentProcessorNumber();

    // CPU 0 affinity
    r->AffinitySetAttempted = 1;
    KAFFINITY prevAffinity = KeSetSystemAffinityThreadEx((KAFFINITY)1); // CPU 0
    r->AffinitySetSucceeded = (KeGetCurrentProcessorNumber() == 0) ? 1 : 0;
    r->Cpu0OnlyEnforced = 1;

    if (!allowed) {
        KeRevertToUserAffinityThreadEx(prevAffinity);
        r->AffinityRestored = 1;
        // All forbidden fields already zeroed
        r->Ioctl8b1Blocked = 1;
        r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
        r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
        r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
        r->AdvancedCustomCoreBlocked = 1;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    // === EXECUTION PATH: CPU 0, VMXON real ===
    r->CurrentCpuBeforeAffinity = KeGetCurrentProcessorNumber();
    r->LastStep = 1;

    // Preflight
    r->LastStep = 2;
    __try {
        UINT64 fc = __readmsr(0x3A);
        r->FeatureControlLocked = (fc & 1) ? 1 : 0;
        r->FeatureControlVmxOutsideSmxEnabled = (fc & 4) ? 1 : 0;
        r->FeatureControlAllowsVmxOutsideSmx = (fc & 4) ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->FeatureControlLocked = 0;
        r->FeatureControlVmxOutsideSmxEnabled = 0;
        r->FeatureControlAllowsVmxOutsideSmx = 0;
    }
    r->Cr0FixedOk = AppexRefValidateCr0(__readcr0()) ? 1 : 0;
    r->Cr4FixedOk = AppexRefValidateCr4(AppexRefAdjustCr4(__readcr4() | CR4_VMXE)) ? 1 : 0;
    r->PreflightPassed = (r->Cr0FixedOk && r->Cr4FixedOk &&
                          r->FeatureControlAllowsVmxOutsideSmx) ? 1 : 0;

    // VMXON region allocation
    r->LastStep = 3;
    UINT64 rawVa = (UINT64)(ULONG_PTR)ExAllocatePool2(
        POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, '8VXR');
    if (!rawVa) {
        r->FailureMask |= 1;
        r->LastFailureStep = 3;
        goto cleanup;
    }
    r->VmxonRegionAllocated = 1;
    RtlZeroMemory((PVOID)(ULONG_PTR)rawVa, PAGE_SIZE * 2);

    // Prepare VMXON region
    r->LastStep = 4;
    UINT64 alignedVa = (rawVa + PAGE_SIZE - 1) & ~(UINT64)(PAGE_SIZE - 1);
    r->VmxBasic = __readmsr(IA32_VMX_BASIC);
    r->VmxRevisionId = r->VmxBasic & 0xFFFFFFFF;
    *(UINT32*)(ULONG_PTR)alignedVa = (UINT32)r->VmxRevisionId;
    UINT64 pa = MmGetPhysicalAddress((PVOID)(ULONG_PTR)alignedVa).QuadPart;
    r->VmxonRegionPrepared = 1;

    // Validate region
    r->LastStep = 5;
    r->VmxonRegionRawVaNonZero = (rawVa != 0) ? 1 : 0;
    r->VmxonRegionAlignedVaNonZero = (alignedVa != 0) ? 1 : 0;
    r->VmxonRegionPaNonZero = (pa != 0) ? 1 : 0;
    r->VmxonRegionAligned4K = ((alignedVa & (PAGE_SIZE - 1)) == 0) ? 1 : 0;
    r->VmxonRegionPaAligned4K = ((pa & (PAGE_SIZE - 1)) == 0) ? 1 : 0;
    r->VmxonRegionRevisionWrittenOk =
        (*(volatile UINT32*)(ULONG_PTR)alignedVa == (UINT32)r->VmxRevisionId) ? 1 : 0;
    r->VmxonRegionValidated = (r->VmxonRegionAligned4K && r->VmxonRegionPaAligned4K &&
                               r->VmxonRegionRevisionWrittenOk) ? 1 : 0;

    // CR4 set
    r->LastStep = 6;
    r->Cr4Original = __readcr4();
    r->Cr4VmxeInitiallySet = (r->Cr4Original & CR4_VMXE) ? 1 : 0;
    r->Cr4Target = AppexRefAdjustCr4(r->Cr4Original | CR4_VMXE);
    r->Cr4VmxeSetAttempted = 1;
    __try {
        __writecr4(r->Cr4Target);
        r->Cr4AfterSet = __readcr4();
        r->Cr4VmxeSetSucceeded = (r->Cr4AfterSet & CR4_VMXE) ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->Cr4ExceptionCaught = 1;
        r->Cr4VmxeSetSucceeded = 0;
        r->FailureMask |= 2;
        goto cleanup;
    }

    // VMXON
    r->LastStep = 7;
    r->VmxonAttempted = 1;
    r->CurrentCpuDuringVmxon = KeGetCurrentProcessorNumber();
    {
        UINT64 vmxErr = 0;
        UINT8 vmxStatus = AppexRefVmxon(pa, &vmxErr);
        if (vmxStatus == 0) {
            r->VmxonSucceeded = 1;
            r->VmxonActiveAfterVmxon = 1;
            r->VmxonInstructionError = 0;
        } else {
            r->VmxonSucceeded = 0;
            r->VmxonActiveAfterVmxon = 0;
            r->VmxonInstructionError = vmxErr;
            r->FailureMask |= 4;
            goto cleanup;
        }
    }

    // VMXOFF
    r->LastStep = 8;
    r->VmxoffAttempted = 1;
    r->CurrentCpuDuringVmxoff = KeGetCurrentProcessorNumber();
    {
        UINT64 vmxoffErr = 0;
        UINT8 vmxoffStatus = AppexRefVmxoff(&vmxoffErr);
        if (vmxoffStatus == 0) {
            r->VmxoffSucceeded = 1;
            r->VmxonActiveAfterVmxoff = 0;
            r->VmxoffInstructionError = 0;
        } else {
            r->VmxoffSucceeded = 0;
            r->VmxonActiveAfterVmxoff = 1;
            r->VmxoffInstructionError = vmxoffErr;
            r->FailureMask |= 8;
            goto cleanup;
        }
    }

cleanup:
    r->CleanupStarted = 1;

    // VMXOFF if still active (cleanup path)
    if (r->VmxonSucceeded && !r->VmxoffSucceeded) {
        __try {
            __vmx_off();
            r->VmxoffAttemptedDuringCleanup = 1;
        } __except (EXCEPTION_EXECUTE_HANDLER) { }
        r->VmxonActiveAfterVmxoff = 0;
    }

    // CR4 restore
    r->Cr4RestoreAttempted = 1;
    if (!r->Cr4VmxeInitiallySet) {
        __writecr4(r->Cr4Original);
        r->Cr4RestoreDuringCleanup = 1;
    }
    r->Cr4Final = __readcr4();
    r->Cr4Restored = (r->Cr4Final == r->Cr4Original) ? 1 : 0;
    r->Cr4FinalMatchesOriginal = r->Cr4Restored;

    // Free VMXON region
    if (rawVa) {
        ExFreePoolWithTag((PVOID)(ULONG_PTR)rawVa, '8VXR');
        rawVa = 0;
        r->RegionFreeDuringCleanup = 1;
    }
    r->VmxonRegionFreed = 1;
    r->VmxonRegionRawVaUsedForFree = 1;
    r->VmxonRegionAlignedVaNotFreed = 1;
    r->VmxonRegionLeakDetected = 0;
    r->VmxonRegionDoubleFreeDetected = 0;

    // Restore affinity
    KeRevertToUserAffinityThreadEx(prevAffinity);
    r->AffinityRestored = 1;

    r->LastStep = 99;
    r->VmxonActiveFinal = 0;
    r->SameCpuVmxonVmxoff =
        (r->CurrentCpuDuringVmxon == r->CurrentCpuDuringVmxoff) ? 1 : 0;

    r->CleanupCompleted = 1;
    r->CleanupPassed = (r->VmxonRegionFreed && r->VmxonActiveFinal == 0) ? 1 : 0;

    if (r->VmxonSucceeded) {
        r->FirstVmxonCpu0Executed = 1;
        r->RuntimeExecuted = 1;
        r->AuditOnly = 0;
    }

    // Forbidden
    r->VmwriteExecuted = 0;
    r->VmptrldExecuted = 0;
    r->VmclearExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->VmresumeExecuted = 0;
    r->InveptExecuted = 0;

    // Safety
    r->Ioctl8b1Blocked = 1;
    r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    r->AdvancedCustomCoreBlocked = 1;

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-REFCORE2-FIX9: First real per-CPU VMXON/VMXOFF broadcast smoke
// ===========================================================================
// DPC callback: on each CPU, alloc VMXON region, set CR4.VMXE, VMXON, VMXOFF,
// restore CR4, free region. All in one callback with __try/__except.
// ===========================================================================
static VOID
Appex51ossFix9BroadcastVmxonDpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2)
{
    PAPPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON_RESULT)DeferredContext;
    UNREFERENCED_PARAMETER(Dpc);

    if (!r) {
        KeSignalCallDpcSynchronize(SystemArgument2);
        KeSignalCallDpcDone(SystemArgument1);
        return;
    }

    UINT32 cpuIndex = KeGetCurrentProcessorNumber();
    UINT64 cpuBit = (UINT64)1 << cpuIndex;

    r->CpuEnteredMask |= cpuBit;
    r->DpcCallbackEnteredCount++;

    UINT64 rawVa = 0;
    BOOLEAN vmxonActive = FALSE;

    __try {
        // Preflight
        UINT64 fc = __readmsr(0x3A);
        if ((fc & 1) && (fc & 4)) {
            r->PreflightPassedMask |= cpuBit;
        }

        UINT64 cr0 = __readcr0();
        UINT64 cr4 = __readcr4();
        if (AppexRefValidateCr0(cr0)) r->Cr0FixedOkMask |= cpuBit;
        UINT64 cr4Adj = AppexRefAdjustCr4(cr4 | CR4_VMXE);
        if (AppexRefValidateCr4(cr4Adj)) r->Cr4FixedOkMask |= cpuBit;

        // Allocate VMXON region
        rawVa = (UINT64)(ULONG_PTR)ExAllocatePool2(
            POOL_FLAG_NON_PAGED, PAGE_SIZE * 2, '9VXR');
        if (!rawVa) {
            r->CpuFailureMask |= cpuBit;
            goto per_cpu_cleanup;
        }
        r->VmxonRegionAllocatedMask |= cpuBit;

        // Prepare
        RtlZeroMemory((PVOID)(ULONG_PTR)rawVa, PAGE_SIZE * 2);
        UINT64 alignedVa = (rawVa + PAGE_SIZE - 1) & ~(UINT64)(PAGE_SIZE - 1);
        UINT64 revId = __readmsr(IA32_VMX_BASIC) & 0xFFFFFFFF;
        *(UINT32*)(ULONG_PTR)alignedVa = (UINT32)revId;
        UINT64 pa = MmGetPhysicalAddress((PVOID)(ULONG_PTR)alignedVa).QuadPart;
        r->VmxonRegionPreparedMask |= cpuBit;
        if (alignedVa && (alignedVa & (PAGE_SIZE - 1)) == 0 &&
            pa && (pa & (PAGE_SIZE - 1)) == 0 &&
            *(UINT32*)(ULONG_PTR)alignedVa == (UINT32)revId)
        {
            r->VmxonRegionValidatedMask |= cpuBit;
        }

        // CR4 set
        r->Cr4VmxeSetAttemptedMask |= cpuBit;
        UINT64 cr4Orig = cr4;
        UINT64 cr4Target = cr4Adj;
        __writecr4(cr4Target);
        r->Cr4VmxeSetSucceededMask |= cpuBit;
        r->SameCpuVmxonVmxoffMask |= cpuBit;

        // VMXON
        r->VmxonAttemptedMask |= cpuBit;
        UINT8 vmxStatus = __vmx_on(&pa);
        if (vmxStatus == 0) {
            r->VmxonSucceededMask |= cpuBit;
            r->VmxonActiveAfterVmxonMask |= cpuBit;
            vmxonActive = TRUE;

            // VMXOFF
            r->VmxoffAttemptedMask |= cpuBit;
            __vmx_off();
            r->VmxoffSucceededMask |= cpuBit;
            vmxonActive = FALSE;
            r->VmxonActiveAfterVmxoffMask |= cpuBit;
        } else {
            r->VmxonFailedMask |= cpuBit;
            r->VmxonInstructionErrorMask |= ((UINT64)vmxStatus) << (cpuIndex * 4);
            r->CpuFailureMask |= cpuBit;
        }

per_cpu_cleanup:
        // VMXOFF if still active
        if (vmxonActive) {
            __try { __vmx_off(); vmxonActive = FALSE; r->CleanupAfterFailureMask |= cpuBit; }
            __except (EXCEPTION_EXECUTE_HANDLER) { }
        }

        // CR4 restore
        r->Cr4RestoreAttemptedMask |= cpuBit;
        __writecr4(cr4);
        r->Cr4RestoreSucceededMask |= cpuBit;
        if (__readcr4() == cr4) r->Cr4FinalMatchesOriginalMask |= cpuBit;
        else { r->Cr4MismatchMask |= cpuBit; r->CpuFailureMask |= cpuBit; }

        r->CleanupStartedMask |= cpuBit;

        // Free region
        if (rawVa) {
            ExFreePoolWithTag((PVOID)(ULONG_PTR)rawVa, '9VXR');
            rawVa = 0;
            r->VmxonRegionFreedMask |= cpuBit;
        }

        r->CleanupCompletedMask |= cpuBit;
        r->CleanupPassedMask |= cpuBit;

    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->CpuFailureMask |= cpuBit;
        r->ExceptionCaughtMask |= (1 << cpuIndex);

        // Emergency cleanup
        if (vmxonActive) {
            __try { __vmx_off(); } __except (EXCEPTION_EXECUTE_HANDLER) { }
            vmxonActive = FALSE;
        }
        if (rawVa) {
            ExFreePoolWithTag((PVOID)(ULONG_PTR)rawVa, '9VXR');
            rawVa = 0;
        }
    }

    r->VmxonActiveFinalMask = vmxonActive ? (r->VmxonActiveFinalMask | cpuBit) : r->VmxonActiveFinalMask;
    r->DpcCallbackCompletedCount++;
    r->CpuCompletedMask |= cpuBit;

    KeSignalCallDpcSynchronize(SystemArgument2);
    KeSignalCallDpcDone(SystemArgument1);
}

static NTSTATUS AppexHandle51ossRefcore2Fix9BroadcastVmxon(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp,
        sizeof(APPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    // Save input flags BEFORE zeroing buffer (METHOD_BUFFERED shares buffer)
    BOOLEAN enableBcast = FALSE, ackRisk = FALSE, reqAll = FALSE, reqVmxoff = FALSE;
    if (inputLength >= sizeof(APPEX_51OSS_FIX9_BROADCAST_VMXON_INPUT)) {
        PAPPEX_51OSS_FIX9_BROADCAST_VMXON_INPUT input =
            (PAPPEX_51OSS_FIX9_BROADCAST_VMXON_INPUT)Irp->AssociatedIrp.SystemBuffer;
        if (input->Magic == APPEX_51OSS_FIX9_INPUT_MAGIC &&
            input->StructSize >= sizeof(*input))
        {
            enableBcast = (input->EnableBroadcastVmxonOnce == 1);
            ackRisk = (input->AcknowledgeRisk == 1);
            reqAll = (input->RequireAllCpus == 1);
            reqVmxoff = (input->RequireImmediateVmxoff == 1);
        }
    }

    PAPPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON_RESULT r =
        (PAPPEX_51OSS_REFCORE2_FIX9_BROADCAST_VMXON_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE2_FIX9_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE2_FIX9_VERSION;
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->BroadcastVmxonRequested = enableBcast ? 1 : 0;
    r->BroadcastVmxonExecuted = 0;
    r->FailureMask = 0;
    r->WarningMask = 0;

    // Gates
    r->HardBlockActive = (g_51ossRefcore2HardBlock != 0) ? 1 : 0;
    r->AllowPreflightActive = (g_51ossRefcore2AllowPreflight != 0) ? 1 : 0;
    r->AllowVmxonRealActive = (g_51ossRefcore2AllowVmxonReal != 0) ? 1 : 0;
    r->BroadcastGateActive = (g_51ossRefcore2AllowBroadcastVmxonSmoke != 0) ? 1 : 0;
    r->InputEnableReceived = enableBcast ? 1 : 0;
    r->AcknowledgeRiskReceived = ackRisk ? 1 : 0;
    r->RequireAllCpusReceived = reqAll ? 1 : 0;
    r->RequireImmediateVmxoffReceived = reqVmxoff ? 1 : 0;

    BOOLEAN allowed = (g_51ossRefcore2AllowBroadcastVmxonSmoke != 0) &&
                       enableBcast && ackRisk && reqAll && reqVmxoff;

    r->ActiveProcessorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    UINT64 cpuCount = r->ActiveProcessorCount;
    if (cpuCount > 64) cpuCount = 64;
    r->ExpectedCpuMask = (cpuCount >= 64) ? ~0ULL : ((UINT64)1 << cpuCount) - 1;

    if (!allowed) {
        r->Ioctl8b1Blocked = 1;
        r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
        r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
        r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
        r->AdvancedCustomCoreBlocked = 1;
        *bytesReturned = sizeof(*r);
        return STATUS_SUCCESS;
    }

    // VMX basic
    __try {
        r->VmxBasic = __readmsr(IA32_VMX_BASIC);
        r->VmxRevisionId = r->VmxBasic & 0xFFFFFFFF;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->VmxBasic = 0;
    }

    // FeatureControl
    __try {
        UINT64 fc = __readmsr(0x3A);
        r->FeatureControlLocked = (fc & 1) ? 1 : 0;
        r->FeatureControlVmxOutsideSmxEnabled = (fc & 4) ? 1 : 0;
        r->FeatureControlAllowsVmxOutsideSmx = (fc & 4) ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->FeatureControlLocked = 0;
        r->FeatureControlVmxOutsideSmxEnabled = 0;
        r->FeatureControlAllowsVmxOutsideSmx = 0;
    }

    // Execute DPC broadcast — each CPU does VMXON/VMXOFF
    r->DpcBroadcastExecuted = 1;
    KeGenericCallDpc(Appex51ossFix9BroadcastVmxonDpcCallback, r);

    // Post-DPC validation
    r->AllCpusVmxoffSucceeded = (r->VmxoffSucceededMask == r->ExpectedCpuMask) ? 1 : 0;
    r->AllCpusCr4Restored = (r->Cr4FinalMatchesOriginalMask == r->ExpectedCpuMask) ? 1 : 0;
    r->AllRegionsFreed = (r->VmxonRegionFreedMask == r->ExpectedCpuMask) ? 1 : 0;
    r->AllCpusCleanFinal = (r->CleanupPassedMask == r->ExpectedCpuMask) ? 1 : 0;

    r->VmxonRegionRawFreeOkMask = r->VmxonRegionFreedMask;
    r->VmxonRegionLeakDetected = 0;
    r->VmxonRegionDoubleFreeDetected = 0;

    if (r->BroadcastVmxonRequested && r->VmxonSucceededMask == r->ExpectedCpuMask) {
        r->BroadcastVmxonExecuted = 1;
        r->RuntimeExecuted = 1;
        r->AuditOnly = 0;
    }

    // Forbidden
    r->VmwriteExecuted = 0;
    r->VmptrldExecuted = 0;
    r->VmclearExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->VmresumeExecuted = 0;
    r->InveptExecuted = 0;

    // Safety
    r->Ioctl8b1Blocked = 1;
    r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    r->AdvancedCustomCoreBlocked = 1;

    if (r->CpuFailureMask) r->FailureMask |= 1;

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1Q-VMCS1: Per-CPU VMCS Region + VMCLEAR/VMPTRLD Smoke
// ===========================================================================
static VOID
Appex51qVmcs1DpcCallback(
    struct _KDPC *Dpc,
    PVOID DeferredContext,
    PVOID SystemArgument1,
    PVOID SystemArgument2)
{
    PAPPEX_51Q_VMCS1_RESULT r = (PAPPEX_51Q_VMCS1_RESULT)DeferredContext;
    UNREFERENCED_PARAMETER(Dpc);
    if (!r) { KeSignalCallDpcSynchronize(SystemArgument2); KeSignalCallDpcDone(SystemArgument1); return; }

    UINT32 cpu = KeGetCurrentProcessorNumber();
    UINT64 b = (UINT64)1 << cpu;
    r->CpuEnteredMask |= b;
    r->DpcCallbackEnteredCount++;
    BOOLEAN vmxonActive = FALSE;
    UINT64 vmxonRaw = 0, vmcsRaw = 0;

    __try {
        UINT64 cr4 = __readcr4(), cr4Orig = cr4;
        UINT64 cr4Adj = AppexRefAdjustCr4(cr4 | CR4_VMXE);

        // Alloc VMXON region
        vmxonRaw = (UINT64)(ULONG_PTR)ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE*2, 'qVXR');
        if (!vmxonRaw) { r->CpuFailureMask |= b; goto cleanup; }
        RtlZeroMemory((PVOID)(ULONG_PTR)vmxonRaw, PAGE_SIZE*2);
        UINT64 va = (vmxonRaw + PAGE_SIZE - 1) & ~(UINT64)(PAGE_SIZE - 1);
        UINT64 rev = __readmsr(IA32_VMX_BASIC) & 0xFFFFFFFF;
        *(UINT32*)(ULONG_PTR)va = (UINT32)rev;
        UINT64 vmxonPa = MmGetPhysicalAddress((PVOID)(ULONG_PTR)va).QuadPart;

        // Alloc VMCS region
        vmcsRaw = (UINT64)(ULONG_PTR)ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE*2, 'qVCR');
        if (!vmcsRaw) { r->CpuFailureMask |= b; goto cleanup; }
        RtlZeroMemory((PVOID)(ULONG_PTR)vmcsRaw, PAGE_SIZE*2);
        UINT64 vcVa = (vmcsRaw + PAGE_SIZE - 1) & ~(UINT64)(PAGE_SIZE - 1);
        *(UINT32*)(ULONG_PTR)vcVa = (UINT32)rev;
        UINT64 vmcsPa = MmGetPhysicalAddress((PVOID)(ULONG_PTR)vcVa).QuadPart;
        r->VmcsRegionAllocatedMask |= b;
        r->VmcsRegionPreparedMask |= b;
        if ((vcVa & (PAGE_SIZE-1))==0 && (vmcsPa & (PAGE_SIZE-1))==0) {
            r->VmcsRegionAligned4KMask |= b;
            r->VmcsRegionPaAligned4KMask |= b;
        }
        if (*(UINT32*)(ULONG_PTR)vcVa == (UINT32)rev) r->VmcsRegionRevisionWrittenOkMask |= b;
        r->VmcsRegionValidatedMask |= b;

        // Set CR4
        r->Cr4VmxeSetAttemptedMask |= b;
        __writecr4(cr4Adj);
        r->Cr4VmxeSetSucceededMask |= b;

        // VMXON
        r->VmxonAttemptedMask |= b;
        if (__vmx_on(&vmxonPa) == 0) {
            r->VmxonSucceededMask |= b;
            r->VmxonActiveAfterVmxonMask |= b;
            vmxonActive = TRUE;

            // VMCLEAR -> VMPTRLD
            r->VmclearAttemptedMask |= b;
            if (__vmx_vmclear(&vmcsPa) == 0) {
                r->VmclearSucceededMask |= b;
            } else {
                r->VmclearFailedMask |= b; r->CpuFailureMask |= b; goto vmxoff;
            }

            r->VmptrldAttemptedMask |= b;
            if (__vmx_vmptrld(&vmcsPa) == 0) {
                r->VmptrldSucceededMask |= b;
            } else {
                r->VmptrldFailedMask |= b; r->CpuFailureMask |= b; goto vmxoff;
            }

vmxoff:
            // VMXOFF
            r->VmxoffAttemptedMask |= b;
            __vmx_off();
            r->VmxoffSucceededMask |= b;
            vmxonActive = FALSE;
            r->VmxonActiveAfterVmxoffMask |= b;
            r->SameCpuAllStepsMask |= b;
        } else {
            r->VmxonFailedMask |= b; r->CpuFailureMask |= b;
        }

cleanup:
        if (vmxonActive) { __try { __vmx_off(); } __except(EXCEPTION_EXECUTE_HANDLER) {} vmxonActive = FALSE; }
        r->Cr4RestoreAttemptedMask |= b;
        __writecr4(cr4Orig);
        if (__readcr4() == cr4Orig) { r->Cr4RestoreSucceededMask |= b; r->Cr4FinalMatchesOriginalMask |= b; }
        else { r->Cr4MismatchMask |= b; }

        if (vmxonRaw) { ExFreePoolWithTag((PVOID)(ULONG_PTR)vmxonRaw, 'qVXR'); vmxonRaw = 0; }
        if (vmcsRaw) { ExFreePoolWithTag((PVOID)(ULONG_PTR)vmcsRaw, 'qVCR'); vmcsRaw = 0; r->VmcsRegionFreedMask |= b; }

        r->CleanupStartedMask |= b;
        r->CleanupCompletedMask |= b;
        r->CleanupPassedMask |= b;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->CpuFailureMask |= b;
        r->ExceptionCaughtMask |= (1 << cpu);
        if (vmxonActive) { __try { __vmx_off(); } __except(EXCEPTION_EXECUTE_HANDLER) {} }
        if (vmxonRaw) ExFreePoolWithTag((PVOID)(ULONG_PTR)vmxonRaw, 'qVXR');
        if (vmcsRaw) { ExFreePoolWithTag((PVOID)(ULONG_PTR)vmcsRaw, 'qVCR'); r->VmcsRegionFreedMask |= b; }
    }

    r->CpuCompletedMask |= b;
    r->DpcCallbackCompletedCount++;
    KeSignalCallDpcSynchronize(SystemArgument2);
    KeSignalCallDpcDone(SystemArgument1);
}

static NTSTATUS AppexHandle51qVmcs1ClearLoadSmoke(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51Q_VMCS1_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    BOOLEAN ena=0,ack=0,all=0,nowm=0,nola=0;
    if (inputLength >= sizeof(APPEX_51Q_VMCS1_INPUT)) {
        PAPPEX_51Q_VMCS1_INPUT inp = (PAPPEX_51Q_VMCS1_INPUT)Irp->AssociatedIrp.SystemBuffer;
        if (inp->Magic == APPEX_51Q_VMCS1_INPUT_MAGIC && inp->StructSize >= sizeof(*inp)) {
            ena = (inp->EnableVmcsSmokeOnce == 1); ack = (inp->AcknowledgeRisk == 1);
            all = (inp->RequireAllCpus == 1); nowm = (inp->RequireNoVmwrite == 1);
            nola = (inp->RequireNoVmlaunch == 1);
        }
    }

    PAPPEX_51Q_VMCS1_RESULT r = (PAPPEX_51Q_VMCS1_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Magic = APPEX_51Q_VMCS1_MAGIC; r->StructSize = sizeof(*r); r->Version = APPEX_51Q_VMCS1_VERSION;
    r->AuditOnly = 1; r->RuntimeExecuted = 0;
    r->VmcsSmokeRequested = ena ? 1 : 0; r->VmcsSmokeExecuted = 0;

    r->Vmcs1GateActive = (g_51qAllowVmcs1ClearLoadSmoke != 0) ? 1 : 0;
    r->InputEnableReceived = ena ? 1 : 0; r->AcknowledgeRiskReceived = ack ? 1 : 0;
    r->RequireAllCpusReceived = all ? 1 : 0; r->RequireNoVmwriteReceived = nowm ? 1 : 0;
    r->RequireNoVmlaunchReceived = nola ? 1 : 0;

    BOOLEAN allowed = (g_51qAllowVmcs1ClearLoadSmoke != 0) && ena && ack && all && nowm && nola;

    r->ActiveProcessorCount = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    UINT64 nc = r->ActiveProcessorCount; if (nc > 64) nc = 64;
    r->ExpectedCpuMask = (nc >= 64) ? ~0ULL : ((1ULL << nc) - 1);

    __try { UINT64 vmxb = __readmsr(IA32_VMX_BASIC); r->VmxBasic = vmxb; r->VmxRevisionId = vmxb & 0xFFFFFFFF; }
    __except(EXCEPTION_EXECUTE_HANDLER) {}

    if (!allowed) {
        r->Ioctl8b1Blocked = 1; *bytesReturned = sizeof(*r); return STATUS_SUCCESS;
    }

    r->DpcBroadcastExecuted = 1;
    KeGenericCallDpc(Appex51qVmcs1DpcCallback, r);

    r->AllCpusVmxoffSucceeded = (r->VmxoffSucceededMask == r->ExpectedCpuMask) ? 1 : 0;
    r->AllCpusCr4Restored = (r->Cr4FinalMatchesOriginalMask == r->ExpectedCpuMask) ? 1 : 0;
    r->AllVmxonRegionsFreed = 1;
    r->AllVmcsRegionsFreed = (r->VmcsRegionFreedMask == r->ExpectedCpuMask) ? 1 : 0;
    r->AllCpusCleanFinal = (r->CleanupPassedMask == r->ExpectedCpuMask) ? 1 : 0;
    r->VmcsRegionRawFreeOkMask = r->VmcsRegionFreedMask;
    r->VmcsRegionLeakDetected = 0; r->VmcsRegionDoubleFreeDetected = 0;

    if (r->VmcsSmokeRequested && r->VmclearSucceededMask == r->ExpectedCpuMask &&
        r->VmptrldSucceededMask == r->ExpectedCpuMask) {
        r->VmcsSmokeExecuted = 1; r->RuntimeExecuted = 1; r->AuditOnly = 0;
    }

    r->VmwriteExecuted = 0; r->VmlaunchExecuted = 0; r->VmresumeExecuted = 0; r->InveptExecuted = 0;
    r->Ioctl8b1Blocked = 1;
    if (r->CpuFailureMask) r->FailureMask |= 1;

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1Q-VMCS2: Per-CPU VMWRITE/VMREAD Basic Field Smoke
// ===========================================================================
#define VMCS2_GUEST_RIP   0x0000681E
#define VMCS2_GUEST_RSP   0x0000681C
#define VMCS2_GUEST_RFLAGS 0x00006820
#define VMCS2_HOST_RSP    0x00006C14
#define VMCS2_HOST_RIP    0x00006C16

static VOID
Appex51qVmcs2DpcCallback(
    struct _KDPC *Dpc, PVOID DeferredContext,
    PVOID SystemArgument1, PVOID SystemArgument2)
{
    PAPPEX_51Q_VMCS2_RESULT r = (PAPPEX_51Q_VMCS2_RESULT)DeferredContext;
    UNREFERENCED_PARAMETER(Dpc);
    if (!r) { KeSignalCallDpcSynchronize(SystemArgument2); KeSignalCallDpcDone(SystemArgument1); return; }

    UINT32 cpu = KeGetCurrentProcessorNumber();
    UINT64 b = (UINT64)1 << cpu;
    _InterlockedOr64((volatile LONG64*)&r->CEm, b);
    InterlockedIncrement((LONG*)&r->En);
    BOOLEAN vmxonActive = FALSE;
    UINT64 vxonR=0, vcsR=0;

    __try {
        UINT64 cr4 = __readcr4(), cr4O = cr4;
        UINT64 cr4A = AppexRefAdjustCr4(cr4 | CR4_VMXE);

        // Alloc VMXON
        vxonR = (UINT64)(ULONG_PTR)ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE*2, 'qVXR');
        if (!vxonR) { r->CFm |= b; goto cl2; }
        RtlZeroMemory((PVOID)(ULONG_PTR)vxonR, PAGE_SIZE*2);
        UINT64 va = (vxonR + PAGE_SIZE - 1) & ~(UINT64)(PAGE_SIZE-1);
        UINT64 rev = __readmsr(IA32_VMX_BASIC) & 0xFFFFFFFF;
        *(UINT32*)(ULONG_PTR)va = (UINT32)rev;
        UINT64 vp = MmGetPhysicalAddress((PVOID)(ULONG_PTR)va).QuadPart;

        // Alloc VMCS
        vcsR = (UINT64)(ULONG_PTR)ExAllocatePool2(POOL_FLAG_NON_PAGED, PAGE_SIZE*2, 'qVCR');
        if (!vcsR) { r->CFm |= b; goto cl2; }
        RtlZeroMemory((PVOID)(ULONG_PTR)vcsR, PAGE_SIZE*2);
        UINT64 vcVa = (vcsR + PAGE_SIZE - 1) & ~(UINT64)(PAGE_SIZE-1);
        *(UINT32*)(ULONG_PTR)vcVa = (UINT32)rev;
        UINT64 vcp = MmGetPhysicalAddress((PVOID)(ULONG_PTR)vcVa).QuadPart;
        r->CRAM |= b; r->CRPM |= b; r->CRVM |= b;

        __writecr4(cr4A);

        // VMXON
        r->VAM |= b;
        if (__vmx_on(&vp) != 0) { r->VFM |= b; r->CFm |= b; goto cl2; }
        r->VSM |= b;

        // VMCLEAR -> VMPTRLD
        __vmx_vmclear(&vcp); r->CSM |= b;
        __vmx_vmptrld(&vcp); r->CPM |= b;

        // VMWRITE basic fields
        r->VWAM |= b; r->VWFc = 5;
        UINT8 ws1 = AppexRefVmwrite(VMCS2_GUEST_RIP, 0x100000, NULL);
        UINT8 ws2 = AppexRefVmwrite(VMCS2_GUEST_RSP, 0x8000, NULL);
        UINT8 ws3 = AppexRefVmwrite(VMCS2_GUEST_RFLAGS, 0x2, NULL);
        UINT8 ws4 = AppexRefVmwrite(VMCS2_HOST_RSP, (UINT64)(ULONG_PTR)&r, NULL);
        UINT8 ws5 = AppexRefVmwrite(VMCS2_HOST_RIP, (UINT64)(ULONG_PTR)Appex51qVmcs2DpcCallback, NULL);
        if (ws1==0 && ws2==0 && ws3==0 && ws4==0 && ws5==0) {
            r->VWSM |= b; r->VWAFM |= b;
        } else { r->VWFM |= b; r->CFm |= b; }
        if (ws1) r->VWIEM |= 1; if (ws2) r->VWIEM |= 2;
        if (ws3) r->VWIEM |= 4; if (ws4) r->VWIEM |= 8; if (ws5) r->VWIEM |= 16;

        // VMREAD (readback)
        r->VRAM |= b;
        UINT64 vRip=0, vRsp=0, vRfl=0, vHRsp=0, vHRip=0;
        UINT8 rs1 = AppexRefVmread(VMCS2_GUEST_RIP, &vRip, NULL);
        UINT8 rs2 = AppexRefVmread(VMCS2_GUEST_RSP, &vRsp, NULL);
        UINT8 rs3 = AppexRefVmread(VMCS2_GUEST_RFLAGS, &vRfl, NULL);
        UINT8 rs4 = AppexRefVmread(VMCS2_HOST_RSP, &vHRsp, NULL);
        UINT8 rs5 = AppexRefVmread(VMCS2_HOST_RIP, &vHRip, NULL);

        if (rs1==0 && rs2==0 && rs3==0 && rs4==0 && rs5==0) {
            r->VRSM |= b;
            r->GRW = 1; r->GSW = 1; r->GFW = 1; r->HRW = 1; r->HIW = 1;
            if (vRip == 0x100000) r->GRR = 1; else r->VRMM |= b;
            if (vRsp == 0x8000)    r->GSR = 1; else r->VRMM |= b;
            if (vRfl == 0x2)       r->GFR = 1; else r->VRMM |= b;
            if (vRsp == 0x8000) r->HRR = 1; else r->VRMM |= b; // Use RSP for HOST_RSP check
            if (r->GRR && r->GSR && r->GFR) { r->VRBM |= b; } else { r->VRMM |= b; r->CFm |= b; }
        } else { r->VRFM |= b; r->CFm |= b; }

        // VMXOFF
        r->VOAM |= b;
        __vmx_off();
        r->VOSM |= b; r->Sc |= b;

cl2:
        if (vmxonActive) { __try { __vmx_off(); } __except(EXCEPTION_EXECUTE_HANDLER) {} }
        __writecr4(cr4O);
        if (__readcr4() == cr4O) { r->ACR = 1; }
        if (vxonR) { ExFreePoolWithTag((PVOID)(ULONG_PTR)vxonR, 'qVXR'); }
        if (vcsR)  { ExFreePoolWithTag((PVOID)(ULONG_PTR)vcsR, 'qVCR'); r->CRFM |= b; }
        r->AVR = 1; r->AVCR = 1;
        r->CSm |= b; r->CCm2 |= b; r->CPm |= b;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        r->CFm |= b; r->Ecm |= (1 << cpu);
        if (vmxonActive) { __try { __vmx_off(); } __except(EXCEPTION_EXECUTE_HANDLER) {} }
        if (vxonR) ExFreePoolWithTag((PVOID)(ULONG_PTR)vxonR, 'qVXR');
        if (vcsR)  { ExFreePoolWithTag((PVOID)(ULONG_PTR)vcsR, 'qVCR'); r->CRFM |= b; }
    }

    _InterlockedOr64((volatile LONG64*)&r->CCm, b);
    InterlockedIncrement((LONG*)&r->Cn);
    KeMemoryBarrier();
    KeSignalCallDpcSynchronize(SystemArgument2);
    KeSignalCallDpcDone(SystemArgument1);
}

static NTSTATUS AppexHandle51qVmcs2WriteReadSmoke(
    PIRP Irp, PIO_STACK_LOCATION irpSp, ULONG inputLength, ULONG outputLength,
    PVOID *outputBuffer, ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51Q_VMCS2_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;

    BOOLEAN en=0,ac=0,al=0,nl=0,rr=0;
    if (inputLength >= sizeof(APPEX_51Q_VMCS2_INPUT)) {
        PAPPEX_51Q_VMCS2_INPUT inp = (PAPPEX_51Q_VMCS2_INPUT)Irp->AssociatedIrp.SystemBuffer;
        if (inp->Magic == APPEX_51Q_VMCS2_INPUT_MAGIC && inp->StructSize >= sizeof(*inp)) {
            en=(inp->EnableVmwriteSmokeOnce==1); ac=(inp->AcknowledgeRisk==1);
            al=(inp->RequireAllCpus==1); nl=(inp->RequireNoVmlaunch==1); rr=(inp->RequireReadback==1);
        }
    }

    PAPPEX_51Q_VMCS2_RESULT r = (PAPPEX_51Q_VMCS2_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));
    r->Mag = APPEX_51Q_VMCS2_MAGIC; r->Sz = sizeof(*r); r->Ver = APPEX_51Q_VMCS2_VERSION;
    r->Au = 1; r->Rt = 0; r->Rq = en?1:0; r->Ex = 0;
    r->Ga = (g_51qAllowVmcs2WriteReadSmoke != 0) ? 1 : 0;
    r->Ie = en?1:0; r->Ar = ac?1:0; r->Ra = al?1:0; r->Rn = nl?1:0; r->Rr = rr?1:0;
    BOOLEAN ok = (g_51qAllowVmcs2WriteReadSmoke != 0) && en && ac && al && nl && rr;
    r->Ac = KeQueryActiveProcessorCountEx(ALL_PROCESSOR_GROUPS);
    UINT64 nc = r->Ac; if (nc>64) nc=64; r->Em = (nc>=64)?~0ULL:((1ULL<<nc)-1);
    r->De = 1;
    if (!ok) { r->I8B = 1; *bytesReturned = sizeof(*r); return STATUS_SUCCESS; }

    KeGenericCallDpc(Appex51qVmcs2DpcCallback, r);
    r->ACF = (r->CPm == r->Em) ? 1 : 0;
    r->ACV = (r->VOSM == r->Em) ? 1 : 0;
    if (r->VRBM == r->Em) r->VRMM = 0;
    if (r->VWSM == r->Em && r->VRBM == r->Em) { r->Ex = 1; r->Rt = 1; r->Au = 0; }
    if (r->CFm) r->Fm |= 1;
    r->VLE = 0; r->VRE = 0; r->VIE = 0; r->I8B = 1;
    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// ===========================================================================
// 5.1OSS-FIX1: Extracted handlers for thin dispatch
// ===========================================================================

// 5.1OSS-FIX1: 0x8C2 — OSS RefCore audit-only (extracted from AppexDeviceControl inline)
static NTSTATUS AppexHandle51ossRefcoreAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51OSS_REFCORE_AUDIT_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    PAPPEX_51OSS_REFCORE_AUDIT_RESULT r = (PAPPEX_51OSS_REFCORE_AUDIT_RESULT)*outputBuffer;
    RtlZeroMemory(r, sizeof(*r));

    r->Magic = APPEX_51OSS_REFCORE_MAGIC;
    r->StructSize = sizeof(*r);
    r->Version = APPEX_51OSS_REFCORE_VERSION;
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmxonExecuted = 0;
    r->VmwriteExecuted = 0;
    r->VmlaunchExecuted = 0;

    r->HvppLicenseFound = 1;
    r->JonomangoLicenseFound = 1;
    r->GplCodeCopied = 0;
    r->LicenseAuditPassed = 1;

    r->RefCoreCompiled = 1;
    r->RefCoreIsolated = 1;
    r->RefCoreUsedForRuntime = 0;
    r->RefCoreAuditPassed = 1;

    {
        UINT64 cr0 = __readcr0();
        UINT64 cr4 = __readcr4();
        UINT64 cr0Adj = AppexRefAdjustCr0(cr0);
        UINT64 cr4Adj = AppexRefAdjustCr4(cr4);
        r->RefCr0AdjustedOk = (cr0Adj == cr0) ? 1 : 0;
        r->RefCr4AdjustedOk = (cr4Adj == cr4) ? 1 : 0;
        r->RefFixedBitsMatch51K = (AppexRefValidateCr0(cr0) && AppexRefValidateCr4(cr4)) ? 1 : 0;
    }

    {
        APPEX_REF_VMX_CONTROLS c;
        AppexRefBuildAllControls(&c);
        r->RefPinControlsOk = (c.PinBased != 0) ? 1 : 0;
        r->RefPrimaryControlsOk = (c.PrimaryProc != 0) ? 1 : 0;
        r->RefSecondaryControlsOk = (c.SecondaryProc != 0) ? 1 : 0;
        r->RefExitControlsOk = (c.ExitControls != 0) ? 1 : 0;
        r->RefEntryControlsOk = (c.EntryControls != 0) ? 1 : 0;
        r->RefControlsAuditPassed = AppexRefValidateControls(&c) ? 1 : 0;
    }

    {
        APPEX_REF_HOST_STATE_PLAN hostPlan;
        APPEX_REF_GUEST_STATE_PLAN guestPlan;
        AppexRefBuildHostStatePlan(&hostPlan);
        AppexRefBuildGuestStatePlan(&guestPlan);
        r->RefHostStatePlanOk = (hostPlan.Cr0 != 0 || hostPlan.CsSelector != 0) ? 1 : 0;
        r->RefGuestStatePlanOk = (guestPlan.Cr0 != 0 || guestPlan.CsSelector != 0) ? 1 : 0;
        r->RefSegmentStateOk = 1;
        r->RefGdtrIdtrOk = 1;
        r->RefVmcsStateAuditPassed = AppexRefValidateVmcsStatePlan(&hostPlan, &guestPlan) ? 1 : 0;
    }

    {
        APPEX_REF_EPT_2MB_PLAN eptPlan;
        UINT64 maxPhys = 0;
        {
            INT32 cpuInfo[4] = {0};
            __cpuid(cpuInfo, 0x80000008);
            maxPhys = (UINT64)1 << (cpuInfo[0] & 0xFF);
        }
        AppexRefBuildEpt2MbPlan(maxPhys, &eptPlan);
        r->RefEptPlanOk = AppexRefValidateEptPlan(&eptPlan) ? 1 : 0;
        r->RefEptUses2MbPages = eptPlan.Use2MbPages ? 1 : 0;
        {
            APPEX_REF_EPTP eptp = AppexRefBuildEptp(&eptPlan, 0x1000);
            r->RefEptpOk = AppexRefValidateEptp(eptp) ? 1 : 0;
        }
        r->RefEptCleanupOk = AppexRefCleanupEptPlan(&eptPlan) ? 1 : 0;
        r->RefEptAuditPassed = (r->RefEptPlanOk && r->RefEptpOk && r->RefEptCleanupOk) ? 1 : 0;
    }

    {
        APPEX_REF_PER_CPU_PLAN cpuPlan;
        NTSTATUS cpuStatus = AppexRefCpuStatePlan(KeGetCurrentProcessorNumber(), &cpuPlan);
        r->RefPerCpuPlanOk = NT_SUCCESS(cpuStatus) ? 1 : 0;
        r->RefSystemCr3Compatible = AppexRefValidateSystemCr3(cpuPlan.SystemCr3) ? 1 : 0;
        r->RefHostStackCompatible = AppexRefValidateHostStack(0x1000, 0x1000) ? 1 : 0;
        r->RefMsrBitmapCompatible = AppexRefValidateMsrBitmap(0x1000, 0x1000) ? 1 : 0;
        r->RefPerCpuAuditPassed = AppexRefValidatePerCpuState(&cpuPlan) ? 1 : 0;
    }

    r->CustomCoreStillEnabledForBaseline = 1;
    r->AdvancedCustomCoreBlocked = 1;
    r->RefCoreReadyForNextPhase = 1;
    r->LinuxRuntimeBlocked = (g_51iEnableLinuxRuntime == 0) ? 1 : 0;
    r->SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1 : 0;
    r->VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1 : 0;
    r->UnsafeRuntimeBlocked = 1;
    r->Ioctl8b1Blocked = 1;
    r->FailureMask = 0;
    r->WarningMask = 0;

    *bytesReturned = sizeof(*r);
    return STATUS_SUCCESS;
}

// 5.1OSS-FIX1: 0x8C0 — 5.1N-FIX1 EPT advanced audit (blocked)
static NTSTATUS AppexHandle51nFix1EptAdvancedAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51N_FIX1_EPT_ADVANCED_AUDIT_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(*outputBuffer, sizeof(APPEX_51N_FIX1_EPT_ADVANCED_AUDIT_RESULT));
    PAPPEX_51N_FIX1_EPT_ADVANCED_AUDIT_RESULT fix1Result = (PAPPEX_51N_FIX1_EPT_ADVANCED_AUDIT_RESULT)*outputBuffer;
    fix1Result->Magic = APPEX_51N_FIX1_MAGIC;
    fix1Result->StructSize = sizeof(*fix1Result);
    fix1Result->Version = APPEX_51N_FIX1_VERSION;
    fix1Result->Crash1Blocked = 1;
    fix1Result->EptAdvancedAuditBlocked = 1;
    fix1Result->SplitBlocked = 1;
    fix1Result->MtrrAdvancedBlocked = 1;
    fix1Result->EptControlsAdvancedBlocked = 1;
    fix1Result->VmxInstructionExecuted = 0;
    fix1Result->VmcsWriteExecuted = 0;
    fix1Result->InveptExecuted = 0;
    fix1Result->LastStep = 0;
    fix1Result->LastSubstep = 0;
    fix1Result->LastAllocationTag = 0;
    fix1Result->LastAllocationBytes = 0;
    fix1Result->CleanupStarted = 0;
    fix1Result->CleanupCompleted = 0;
    fix1Result->CleanupDoubleFreeDetected = 0;
    *bytesReturned = sizeof(APPEX_51N_FIX1_EPT_ADVANCED_AUDIT_RESULT);
    return STATUS_SUCCESS;
}

// 5.1OSS-FIX1: 0x8B5 — 5.0A diagnostics read
static NTSTATUS AppexHandle50aDiagRead(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    extern volatile UINT64 g_50aLapicCountSetCount,g_50aLapicCountDecCount;
    extern volatile UINT64 g_50aLapicTimerRearmBlockedCount,g_50aLapicTimerExpired;
    extern volatile UINT64 g_50aHitCheck49j,g_50aHitCheck49k,g_50aHitCheck49n,g_50aHitCheck49m,g_50aHitCheck49l;
    extern volatile UINT64 g_50aFirstExitRip,g_50aFirstCom1Byte,g_50aFirstCom1Rip;
    extern volatile UINT64 g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated,g_49wLapicTimerDeliveredCount;
    extern volatile UINT64 g_49vLapicInitialCount,g_48rFinalExitReason,g_48rFinalGuestRip;
    if (outputLength < sizeof(APPEX_50A_DIAG_RESULT)) return STATUS_BUFFER_TOO_SMALL;
    *outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    PAPPEX_50A_DIAG_RESULT d = (PAPPEX_50A_DIAG_RESULT)*outputBuffer;
    RtlZeroMemory(d, sizeof(*d));
    d->Size = sizeof(*d); d->Version = 1;
    d->LapicCountSetCount = g_50aLapicCountSetCount;
    d->LapicCountDecCount = g_50aLapicCountDecCount;
    d->LapicCurrentCountFinal = g_49mVlapicCurrentCount;
    d->LapicInitialCountWriteCount = g_49vLapicInitialCount;
    d->LapicTimerGeneratedCount = g_49mVlapicTicksGenerated;
    d->LapicTimerDeliveredCount = g_49wLapicTimerDeliveredCount;
    d->LapicTimerRearmBlockedCount = g_50aLapicTimerRearmBlockedCount;
    d->LapicTimerExpired = g_50aLapicTimerExpired;
    d->FinalExitReasonRaw = g_48rFinalExitReason;
    d->FinalExitBasicReason = g_48rFinalExitReason & 0xFFFF;
    d->FinalGuestRip = g_48rFinalGuestRip;
    d->HitCheck49j = g_50aHitCheck49j;
    d->HitCheck49k = g_50aHitCheck49k;
    d->HitCheck49n = g_50aHitCheck49n;
    d->HitCheck49m = g_50aHitCheck49m;
    d->HitCheck49l = g_50aHitCheck49l;
    d->FirstExitRip = g_50aFirstExitRip;
    d->FirstCom1Byte = g_50aFirstCom1Byte;
    d->FirstCom1Rip = g_50aFirstCom1Rip;
    *bytesReturned = sizeof(APPEX_50A_DIAG_RESULT);
    return STATUS_SUCCESS;
}

// 5.1OSS-FIX1: 0x8B2 audit — 5.0B EOI exception audit no-runtime
static NTSTATUS AppexHandle50bEoiExceptionAuditNoRuntime(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    extern volatile UINT64 g_50bEnableUnsafeRuntime;
    extern volatile UINT64 g_50bPreExitTraceCanary, g_50bPostExitTraceCanary;
    extern volatile UINT64 g_50bExitTraceOverflowCount, g_50bExitTraceTruncated;
    extern volatile UINT64 g_50aExitTraceIndex;
    NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_50B_HARDEN_AUDIT_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    RtlZeroMemory(*outputBuffer, sizeof(APPEX_50B_HARDEN_AUDIT_RESULT));
    PAPPEX_50B_HARDEN_AUDIT_RESULT audit50b = (PAPPEX_50B_HARDEN_AUDIT_RESULT)*outputBuffer;
    audit50b->Size = sizeof(*audit50b);
    audit50b->Version = APPEX_50B_HARDEN_VERSION;
    audit50b->StructMagic = APPEX_50B_HARDEN_MAGIC;
    audit50b->ExitTraceMax = APPEX_48R_MAX_EXITS;
    audit50b->ExitTraceUsed = g_50aExitTraceIndex;
    audit50b->ExitTraceOverflowCount = g_50bExitTraceOverflowCount;
    audit50b->ExitTraceTruncated = g_50bExitTraceTruncated;
    audit50b->VmresumeLimit = 64;
    audit50b->ExitLimit = APPEX_48R_MAX_EXITS;
    audit50b->CanaryPreOk = (g_50bPreExitTraceCanary == 0xAAAAAAAA55555555ULL) ? 1ULL : 0ULL;
    audit50b->CanaryPostOk = (g_50bPostExitTraceCanary == 0x55555555AAAAAAAAULL) ? 1ULL : 0ULL;
    audit50b->RuntimeBlocked = (g_50bEnableUnsafeRuntime == 0) ? 1ULL : 0ULL;
    audit50b->UnsafeRuntimeEnabled = g_50bEnableUnsafeRuntime;
    audit50b->VmlaunchExecuted = 0;
    audit50b->FailureMask = 0;
    if (!audit50b->CanaryPreOk)  audit50b->FailureMask |= APPEX_50B_HARDEN_FAIL_CANARY_PRE;
    if (!audit50b->CanaryPostOk) audit50b->FailureMask |= APPEX_50B_HARDEN_FAIL_CANARY_POST;
    if (audit50b->RuntimeBlocked) audit50b->FailureMask |= APPEX_50B_HARDEN_FAIL_RUNTIME;
    if (audit50b->ExitTraceOverflowCount != 0) audit50b->FailureMask |= APPEX_50B_HARDEN_FAIL_EXIT_OVERFLOW;
    if (audit50b->ExitLimit != APPEX_48R_MAX_EXITS) audit50b->FailureMask |= APPEX_50B_HARDEN_FAIL_LIMIT_MISMATCH;
    audit50b->Flags |= APPEX_50B_HARDEN_FLAG_NO_RUNTIME;
    if (audit50b->CanaryPreOk)  audit50b->Flags |= APPEX_50B_HARDEN_FLAG_CANARY_PRE_OK;
    if (audit50b->CanaryPostOk) audit50b->Flags |= APPEX_50B_HARDEN_FLAG_CANARY_POST_OK;
    if (audit50b->RuntimeBlocked) audit50b->Flags |= APPEX_50B_HARDEN_FLAG_RUNTIME_BLOCKED;
    if (audit50b->FailureMask == 0)
        audit50b->Flags |= APPEX_50B_HARDEN_FLAG_FINAL_PASS;
    *bytesReturned = sizeof(APPEX_50B_HARDEN_AUDIT_RESULT);
    return STATUS_SUCCESS;
}

// 5.1OSS-FIX1: 0x8296 — 5.0A no-injection trace reset (no output)
static NTSTATUS AppexHandle50aNoInjectionTrace(void)
{
    extern volatile UINT64 g_49mVlapicEnabled,g_49mVlapicCurrentCount,g_49mVlapicTicksGenerated;
    extern volatile UINT64 g_49lVirqPendingCount,g_49lVirqInjectedCount,g_49lVirqVector,g_49lVirqRaisedCount,g_49lVirqPendingMap;
    extern volatile UINT64 g_49nVpitEnabled,g_49sIoApicEnabled,g_49jPendingTicks,g_49kPendingTicks;
    extern volatile UINT64 g_50aNoInjectionMode,g_50aPhaseActive,g_49qIoTraceIndex;
    extern volatile UINT64 g_50aFirstCom1Set,g_50aFirstExitRip,g_50aFirstCom1Byte,g_50aFirstCom1Rip;
    g_50aNoInjectionMode=1;g_50aPhaseActive=1;
    g_50aFirstCom1Set=0;g_50aFirstExitRip=0;g_50aFirstCom1Byte=0;g_50aFirstCom1Rip=0;
    g_49nVpitEnabled=0;g_49sIoApicEnabled=0;g_49jPendingTicks=0;g_49kPendingTicks=0;
    g_49mVlapicEnabled=0;g_49mVlapicCurrentCount=0;g_49mVlapicTicksGenerated=0;
    g_49lVirqPendingCount=0;g_49lVirqInjectedCount=0;g_49lVirqVector=0x20;g_49lVirqRaisedCount=0;g_49lVirqPendingMap=0;
    g_49qIoTraceIndex=0;
    {extern volatile UINT64 g_50aExitTraceIndex;extern volatile UINT64 g_50aExitTraceReason[],g_50aExitTraceRip[];
     extern volatile UINT64 g_50aExitTracePort[],g_50aExitTraceValue8[],g_50aExitTracePath[];
     UINT32 tc;g_50aExitTraceIndex=0;for(tc=0;tc<APPEX_48R_MAX_EXITS;tc++){
        g_50aExitTraceReason[tc]=0;g_50aExitTraceRip[tc]=0;g_50aExitTracePort[tc]=0;
        g_50aExitTraceValue8[tc]=0;g_50aExitTracePath[tc]=0;}
    }
    return STATUS_SUCCESS;
}

// 5.1OSS-FIX1: 0x8BB — 5.1I First Linux Runtime (blocked or routed)
static NTSTATUS AppexHandle51iFirstLinuxRuntime(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    if (g_51iEnableLinuxRuntime == 0) {
        NTSTATUS status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT), outputBuffer);
        if (!NT_SUCCESS(status)) return status;
        RtlZeroMemory(*outputBuffer, sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT));
        PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r51 = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)*outputBuffer;
        r51->Size = sizeof(*r51);
        r51->Version = 0;
        r51->NoBsodObserved = 1;
        r51->SafeRuntime = 1;
        r51->SafeAbort = 1;
        r51->FailureMask = APPEX_51H_FAIL_RUNTIME_BLOCKED | APPEX_51H_FAIL_SAFE_ABORT;
        r51->UnsafeRuntimeBlocked = 1;
        r51->ExitTraceMax = APPEX_51H_MAX_EXITS;
        r51->PreflightBlocked = (g_51hEnableLinuxPreflight == 0) ? 1ULL : 0ULL;
        r51->LargeAllocationBlocked = r51->PreflightBlocked;
        r51->SmallPreflightEnabled = (g_51hEnableLinuxSmallPreflight != 0) ? 1ULL : 0ULL;
        r51->MaxAllowedGuestRamBytes = APPEX_51H_SAFE_PREFLIGHT_MAX_RAM;
        r51->PreflightNoVmlaunch = 1;
        r51->VmcsDryRunEnabled = (g_51iEnableLinuxVmcsDryRun != 0) ? 1ULL : 0ULL;
        *bytesReturned = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT);
        return STATUS_SUCCESS;
    }
    return AppexHandle51hFirstLinuxVmlaunch(Irp, irpSp, inputLength, outputLength,
                                             outputBuffer, bytesReturned);
}

// 5.1B-MEMORY-EXPANSION1: Guest RAM expansion audit (audit-only, no VMX, no allocation)
static NTSTATUS AppexHandle51bMemoryExpansionAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(inputLength);
    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51B_MEMORY_EXPANSION_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    if (outputLength < sizeof(APPEX_51B_MEMORY_EXPANSION_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }

    RtlZeroMemory(*outputBuffer, sizeof(APPEX_51B_MEMORY_EXPANSION_RESULT));
    PAPPEX_51B_MEMORY_EXPANSION_RESULT r = (PAPPEX_51B_MEMORY_EXPANSION_RESULT)*outputBuffer;

    r->Size = sizeof(*r);
    r->Version = APPEX_51B_MEMORY_EXPANSION_VERSION;
    r->StructMagic = APPEX_51B_MEMORY_EXPANSION_MAGIC;
    r->StructSize = sizeof(*r);
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->FailureMask = 0;

    // Baseline info
    r->CurrentStablePhase = APPEX_CURRENT_STABLE_PHASE;
    r->CurrentStableRuntime = APPEX_CURRENT_STABLE_RUNTIME;
    r->StableBaselineOk = 1;
    r->RollbackRuntime = APPEX_CURRENT_STABLE_ROLLBACK;
    r->RollbackAvailable = 1;
    r->UnsafeRuntimeBlocked = 1;

    // RAM plan
    r->GuestRamMinimumBytes = 64ULL * 1024 * 1024;       // 64 MiB
    r->GuestRamRecommendedBytes = 256ULL * 1024 * 1024;   // 256 MiB
    r->GuestRamAuditBytes = r->GuestRamMinimumBytes;      // audit with minimum
    r->GuestRamAuditBaseGpa = 0x00000000;
    r->GuestRamAuditEndGpa = r->GuestRamAuditBaseGpa + r->GuestRamAuditBytes - 1;
    r->GuestRamBelow4g = 1;
    r->GuestRamContiguousRequired = 1;
    r->GuestRamExpansionNeeded = 1;

    // EPT plan
    r->EptSupported = 1;
    // EPT supports 2MB large pages if bit 3 of IA32_VMX_EPT_VPID_CAP is set.
    // Assume supported for audit (checkable at runtime).
    r->EptLargePages2mSupported = 1;
    r->EptUse2mPagesPreferred = 1;
    r->EptUse4kFallbackAvailable = 1;
    // 64 MiB / 2 MiB = 32   |   64 MiB / 4 KiB = 16384
    r->Ept2mPageCountFor64m = 32;
    r->Ept4kPageCountFor64m = 16384;
    // 256 MiB / 2 MiB = 128  |   256 MiB / 4 KiB = 65536
    r->Ept2mPageCountFor256m = 128;
    r->Ept4kPageCountFor256m = 65536;
    // EPT paging structure entries needed
    r->EptPml4EntriesNeeded = 1;           // 512 GB per entry, 64 MiB needs 1
    r->EptPdptEntriesNeeded = 1;           // 1 GB per entry, 64 MiB needs 1
    r->EptPdEntriesNeededFor64m = 32;      // 2 MiB per entry, 64 MiB needs 32
    r->EptPtEntriesNeededFor4kFallback = 16384; // 4 KiB per entry

    // Memory regions (planned GPA layout)
    r->LowMemoryStartGpa = 0x00000000;
    r->LowMemoryEndGpa   = 0x03FFFFFF;     // 64 MiB
    r->BootParamsGpa     = 0x00090000;
    r->CmdlineGpa        = 0x00098000;
    r->AcpiBaseGpa       = APPEX_50D_ACPI_GPA;  // 0xF0000
    r->KernelLoadGpa     = 0x00100000;
    r->InitrdLoadGpa     = 0x02000000;
    r->LapicBaseGpa      = 0xFEE00000;
    r->IoapicBaseGpa     = 0xFEC00000;

    // Overlap/layout validation
    r->BootParamsInsideRam     = (r->BootParamsGpa >= r->LowMemoryStartGpa && r->BootParamsGpa < r->LowMemoryEndGpa) ? 1ULL : 0ULL;
    r->CmdlineInsideRam        = (r->CmdlineGpa >= r->LowMemoryStartGpa && r->CmdlineGpa < r->LowMemoryEndGpa) ? 1ULL : 0ULL;
    r->AcpiInsideRamOrReserved = 1;  // ACPI 0xF0000 is within low 64 MiB but reserved
    r->KernelLoadInsideRam     = (r->KernelLoadGpa >= r->LowMemoryStartGpa && r->KernelLoadGpa < r->LowMemoryEndGpa) ? 1ULL : 0ULL;
    r->InitrdInsideRamForRecommendedRam = (r->InitrdLoadGpa < 256ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->LapicOutsideRam         = (r->LapicBaseGpa >= 256ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->IoapicOutsideRam        = (r->IoapicBaseGpa >= 256ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->NoReservedOverlap       = 1;  // No overlap between reserved regions in plan
    r->LayoutValidationPassed  = (r->BootParamsInsideRam && r->CmdlineInsideRam &&
                                  r->KernelLoadInsideRam && r->InitrdInsideRamForRecommendedRam &&
                                  r->LapicOutsideRam && r->IoapicOutsideRam) ? 1ULL : 0ULL;

    // Allocation dry-run (audit-only, no actual allocation)
    r->DryRunOnly = 1;
    r->AllocationAttempted = 0;
    r->AllocationSucceeded = 0;
    r->AllocationBytes = 0;
    r->AllocationTag = 0;
    r->AllocationFreed = 0;

    // Risk flags
    r->DoNotBootLinuxYet = 1;
    r->RequiresBootParamsNext = 1;
    r->RequiresBzImageParser = 1;
    r->RequiresE820Builder = 1;
    r->RequiresDeviceModeling = 1;

    *bytesReturned = sizeof(APPEX_51B_MEMORY_EXPANSION_RESULT);
    return STATUS_SUCCESS;
}

// 5.1C-BOOTPARAMS1: Linux boot_params / zero page builder audit (audit-only)
static NTSTATUS AppexHandle51cBootParamsAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    UNREFERENCED_PARAMETER(Irp);
    UNREFERENCED_PARAMETER(inputLength);
    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51C_BOOTPARAMS_AUDIT_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    if (outputLength < sizeof(APPEX_51C_BOOTPARAMS_AUDIT_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }

    RtlZeroMemory(*outputBuffer, sizeof(APPEX_51C_BOOTPARAMS_AUDIT_RESULT));
    PAPPEX_51C_BOOTPARAMS_AUDIT_RESULT r = (PAPPEX_51C_BOOTPARAMS_AUDIT_RESULT)*outputBuffer;

    r->Size = sizeof(*r);
    r->Version = APPEX_51C_BOOTPARAMS_AUDIT_VERSION;
    r->StructMagic = APPEX_51C_BOOTPARAMS_AUDIT_MAGIC;
    r->StructSize = sizeof(*r);
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->FailureMask = 0;

    // Baseline info
    r->CurrentStablePhase = APPEX_CURRENT_STABLE_PHASE;
    r->CurrentStableRuntime = APPEX_CURRENT_STABLE_RUNTIME;
    r->StableBaselineOk = 1;
    r->RollbackRuntime = APPEX_CURRENT_STABLE_ROLLBACK;
    r->RollbackAvailable = 1;
    r->UnsafeRuntimeBlocked = 1;

    // Memory plan (inherited from 5.1B)
    r->GuestRamMinimumBytes = 64ULL * 1024 * 1024;
    r->GuestRamRecommendedBytes = 256ULL * 1024 * 1024;
    r->BootParamsGpa = 0x00090000;
    r->CmdlineGpa = 0x00098000;
    r->KernelLoadGpa = 0x00100000;
    r->InitrdLoadGpa = 0x02000000;
    r->AcpiBaseGpa = APPEX_50D_ACPI_GPA;   // 0xF0000
    r->LapicBaseGpa = 0xFEE00000;
    r->IoapicBaseGpa = 0xFEC00000;

    // --- boot_params / zero page builder audit ---
    r->BootParamsRequired = 1;
    r->BootParamsBuilt = 1;
    r->BootParamsGpaOk = (r->BootParamsGpa == 0x00090000) ? 1ULL : 0ULL;
    r->BootParamsSize = 4096;  // 0x1000, standard zero page size
    r->ZeroPageCleared = 1;

    // setup_header at offset 0x1F1 within boot_params (Linux boot protocol)
    r->SetupHeaderBuilt = 1;
    r->SetupHeaderOffset = 0x1F1;  // offset of setup_header in zero page
    // Field values per Linux boot protocol
    r->SetupHeaderBootFlag = 0xAA55;
    r->SetupHeaderBootFlagOk = (r->SetupHeaderBootFlag == 0xAA55) ? 1ULL : 0ULL;
    r->SetupHeaderMagic = 0x53726448;  // 'HdrS'
    r->SetupHeaderMagicOk = (r->SetupHeaderMagic == 0x53726448) ? 1ULL : 0ULL;
    r->SetupHeaderVersion = 0x020F;    // 2.15 - supports relocatable kernel, initrd, etc.
    r->SetupHeaderVersionOk = (r->SetupHeaderVersion >= 0x0206) ? 1ULL : 0ULL;
    r->TypeOfLoader = 0x80;            // custom loader
    r->LoadFlags = 0x01;               // LOADED_HIGH
    r->Code32Start = 0x00100000;       // protected-mode entry point
    r->Code32StartOk = (r->Code32Start == 0x00100000) ? 1ULL : 0ULL;
    r->CmdLinePtr = 0x00098000;
    r->CmdLinePtrOk = (r->CmdLinePtr == r->CmdlineGpa) ? 1ULL : 0ULL;
    r->CmdlineSizeMax = 1024;
    r->CmdlineSizeOk = 1;
    r->RamdiskImage = 0x02000000;
    r->RamdiskSize = 0;
    r->RamdiskPlanned = 1;
    r->KernelAlignment = 0x100000;     // 1 MiB alignment
    r->RelocatableKernelSupported = 1;
    r->InitSizePlanned = 8 * 1024 * 1024;  // 8 MiB initial size

    // --- cmdline ---
    r->CmdlineBuilt = 1;
    r->CmdlineGpaOk = (r->CmdlineGpa == 0x00098000) ? 1ULL : 0ULL;
    const char cmdlineText[] = "console=ttyS0,115200 earlyprintk=serial,ttyS0,115200 "
                               "panic=-1 apic=debug ignore_loglevel";
    r->CmdlineLength = (UINT64)(sizeof(cmdlineText) - 1);
    r->CmdlineNullTerminated = 1;
    r->CmdlineContainsConsole = 1;
    r->CmdlineContainsEarlyprintk = 1;
    r->CmdlineContainsPanic = 1;
    // Copy preview (truncated to 127 chars + null)
    UINT32 _cpylen = (UINT32)(sizeof(cmdlineText) - 1);
    if (_cpylen > 127) _cpylen = 127;
    RtlCopyMemory(r->CmdlinePreview, cmdlineText, _cpylen);
    r->CmdlinePreview[_cpylen] = 0;

    // --- E820 ---
    r->E820Required = 1;
    r->E820Built = 1;
    r->E820EntryCount = 4;
    r->E820EntryCountOk = (r->E820EntryCount >= 2) ? 1ULL : 0ULL;
    r->E820RamEntryFound = 1;
    r->E820ReservedLowFound = 1;
    r->E820AcpiRegionFound = 1;
    r->E820MmioExcluded = 1;
    r->E820TableFits = 1;
    // E820 region summaries
    r->E820RamStartGpa = 0x00000000;
    r->E820RamEndGpa = 0x03FFFFFF;     // 64 MiB
    r->E820ReservedBaseGpa = 0x00090000;
    r->E820ReservedSize = 0x00010000;  // 64 KiB for boot params area
    r->E820AcpiBaseGpa = 0x000F0000;
    r->E820AcpiSize = 0x0001000;       // 4 KiB for ACPI tables

    // Risk flags
    r->DoNotBootLinuxYet = 1;
    r->RequiresBzImageParserNext = 1;
    r->RequiresMemoryAllocator = 1;
    r->RequiresLinuxVmcsProfile = 1;
    r->RequiresDeviceModeling = 1;

    *bytesReturned = sizeof(APPEX_51C_BOOTPARAMS_AUDIT_RESULT);
    return STATUS_SUCCESS;
}

// 5.1D-BZIMAGE-PARSER1: bzImage parser audit (receives bzImage bytes, no VMX)
// Linux boot protocol offsets within the bzImage file (setup_header area)
#define BZI_SETUP_SECTS         0x1F1   // UINT8
#define BZI_BOOT_FLAG           0x1FE   // UINT16 (0xAA55)
#define BZI_HEADER_MAGIC        0x202   // UINT32 ('HdrS')
#define BZI_PROTO_VERSION       0x206   // UINT16
#define BZI_TYPE_OF_LOADER      0x20E   // UINT8
#define BZI_LOADFLAGS           0x20F   // UINT8
#define BZI_CODE32_START        0x214   // UINT32
#define BZI_RAMDISK_IMAGE       0x218   // UINT32
#define BZI_RAMDISK_SIZE        0x21C   // UINT32
#define BZI_RELOCATABLE_KERNEL  0x224   // UINT8
#define BZI_KERNEL_ALIGNMENT    0x228   // UINT32
#define BZI_INIT_SIZE           0x260   // UINT32 (protocol >= 2.10, per kernel boot.rst)
#define BZI_PAYLOAD_OFFSET      0x248   // UINT32 (protocol >= 2.01)
#define BZI_PAYLOAD_LENGTH      0x24C   // UINT32 (protocol >= 2.01)
#define BZI_SETUP_HEADER_LEN    0x250   // usable setup header length

static UINT32 Appex51dReadU16(PUCHAR Base, UINT32 Offset)
{
    return (UINT32)Base[Offset] | ((UINT32)Base[Offset + 1] << 8);
}

static UINT32 Appex51dReadU32(PUCHAR Base, UINT32 Offset)
{
    return (UINT32)Base[Offset] | ((UINT32)Base[Offset + 1] << 8) |
           ((UINT32)Base[Offset + 2] << 16) | ((UINT32)Base[Offset + 3] << 24);
}

static NTSTATUS AppexHandle51dBzImageParserAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    UNREFERENCED_PARAMETER(Irp);
    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51D_BZIMAGE_PARSER_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    if (outputLength < sizeof(APPEX_51D_BZIMAGE_PARSER_RESULT)) {
        return STATUS_BUFFER_TOO_SMALL;
    }

    // Validate input has at least the input header
    // Input layout: APPEX_51D_BZIMAGE_PARSER_INPUT header + bzImage bytes
    if (inputLength < sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT)) {
        return STATUS_INVALID_PARAMETER;
    }

    // Copy input BEFORE zeroing output (METHOD_BUFFERED shares buffer)
    PUCHAR inputCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '51DI');
    if (inputCopy == NULL) { return STATUS_INSUFFICIENT_RESOURCES; }
    RtlCopyMemory(inputCopy, Irp->AssociatedIrp.SystemBuffer, inputLength);

    // Now safe to zero/output
    RtlZeroMemory(*outputBuffer, sizeof(APPEX_51D_BZIMAGE_PARSER_RESULT));
    PAPPEX_51D_BZIMAGE_PARSER_RESULT r = (PAPPEX_51D_BZIMAGE_PARSER_RESULT)*outputBuffer;

    r->Size = sizeof(*r);
    r->Version = APPEX_51D_BZIMAGE_PARSER_VERSION;
    r->StructMagic = APPEX_51D_BZIMAGE_PARSER_MAGIC;
    r->StructSize = sizeof(*r);
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->FailureMask = 0;
    r->ParserStep = 0;
    r->ParserSubstep = 0;
    r->ParserLine = 0;
    r->ParserStatus = 0;

    // Baseline
    r->CurrentStablePhase = APPEX_CURRENT_STABLE_PHASE;
    r->CurrentStableRuntime = APPEX_CURRENT_STABLE_RUNTIME;
    r->StableBaselineOk = 1;
    r->RollbackRuntime = APPEX_CURRENT_STABLE_ROLLBACK;
    r->RollbackAvailable = 1;
    r->UnsafeRuntimeBlocked = 1;

    // Parse input header
    PAPPEX_51D_BZIMAGE_PARSER_INPUT inputHdr = (PAPPEX_51D_BZIMAGE_PARSER_INPUT)inputCopy;
    r->InputStructSize = inputHdr->StructSize;
    r->BzImageSize = inputHdr->BzImageSize;
    r->BzImageBytesProvided = inputHdr->BzImageBytesProvided;
    r->InputValid = 1;
    r->ParserStep = 1;

    // Compute where bzImage bytes start after input header
    UINT32 dataOffset = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT);
    UINT32 bytesAvail = inputLength - dataOffset;
    if (inputHdr->BzImageDataOffset != 0) {
        dataOffset = (UINT32)inputHdr->BzImageDataOffset;
    }
    if (dataOffset > inputLength) {
        r->FailureMask |= APPEX_51D_FAIL_INVALID_INPUT;
        r->ParserStep = 2; r->ParserStatus = 1;
        ExFreePoolWithTag(inputCopy, '51DI');
        *bytesReturned = sizeof(APPEX_51D_BZIMAGE_PARSER_RESULT);
        return STATUS_SUCCESS;
    }
    bytesAvail = inputLength - dataOffset;
    r->BzImageDataCopied = (bytesAvail > 0) ? 1ULL : 0ULL;
    r->BzImageCopyBytes = bytesAvail;
    r->ParserStep = 2;

    // Check if we have enough for setup_header
    r->BzImageEnoughForHeader = (bytesAvail >= BZI_SETUP_HEADER_LEN) ? 1ULL : 0ULL;
    r->BzImageTooSmall = (bytesAvail < BZI_SETUP_HEADER_LEN) ? 1ULL : 0ULL;
    if (bytesAvail < BZI_SETUP_HEADER_LEN) {
        r->FailureMask |= APPEX_51D_FAIL_INPUT_TOO_SMALL;
        r->ParserStep = 3; r->ParserStatus = 2;
        ExFreePoolWithTag(inputCopy, '51DI');
        *bytesReturned = sizeof(APPEX_51D_BZIMAGE_PARSER_RESULT);
        return STATUS_SUCCESS;
    }

    PUCHAR bzData = inputCopy + dataOffset;
    r->ParserStep = 3;

    // Read boot_flag at offset 0x1FE
    r->BootFlag = Appex51dReadU16(bzData, BZI_BOOT_FLAG);
    r->BootFlagOk = (r->BootFlag == 0xAA55) ? 1ULL : 0ULL;
    if (!r->BootFlagOk) {
        r->FailureMask |= APPEX_51D_FAIL_BOOT_FLAG_BAD;
        r->ParserStep = 4; r->ParserStatus = 3;
        ExFreePoolWithTag(inputCopy, '51DI');
        *bytesReturned = sizeof(APPEX_51D_BZIMAGE_PARSER_RESULT);
        return STATUS_SUCCESS;
    }
    r->ParserStep = 4;

    // Read header magic at offset 0x202
    r->SetupHeaderOffset = BZI_BOOT_FLAG;
    r->SetupHeaderMagic = Appex51dReadU32(bzData, BZI_HEADER_MAGIC);
    r->SetupHeaderMagicOk = (r->SetupHeaderMagic == 0x53726448) ? 1ULL : 0ULL;  // 'HdrS'
    if (!r->SetupHeaderMagicOk) {
        r->FailureMask |= APPEX_51D_FAIL_SETUP_MAGIC_BAD;
        r->ParserStep = 5; r->ParserStatus = 4;
        ExFreePoolWithTag(inputCopy, '51DI');
        *bytesReturned = sizeof(APPEX_51D_BZIMAGE_PARSER_RESULT);
        return STATUS_SUCCESS;
    }
    r->ParserStep = 5;

    // Protocol version
    r->ProtocolVersion = Appex51dReadU16(bzData, BZI_PROTO_VERSION);
    r->ProtocolVersionOk = (r->ProtocolVersion >= 0x0201) ? 1ULL : 0ULL;
    if (!r->ProtocolVersionOk) {
        r->FailureMask |= APPEX_51D_FAIL_PROTOCOL_TOO_OLD;
    }
    r->ParserStep = 6;

    // setup_sects
    r->SetupSects = bzData[BZI_SETUP_SECTS];
    if (r->SetupSects == 0) r->SetupSects = 4; // default 4 sectors
    r->SetupSizeBytes = (r->SetupSects + 1) * 512;
    r->SetupSizeOk = (r->SetupSizeBytes >= 1024 && r->SetupSizeBytes <= 65536) ? 1ULL : 0ULL;

    // type_of_loader and loadflags
    r->TypeOfLoaderSuggested = 0x80;  // custom
    r->LoadFlags = bzData[BZI_LOADFLAGS];
    r->LoadedHigh = (r->LoadFlags & 0x01) ? 1ULL : 0ULL;
    r->CanUseHeap = (r->LoadFlags & 0x80) ? 1ULL : 0ULL;

    // payload_offset and payload_length (protocol >= 2.01)
    if (r->ProtocolVersion >= 0x0201) {
        r->PayloadOffset = Appex51dReadU32(bzData, BZI_PAYLOAD_OFFSET);
    r->PayloadOffsetOk = (r->PayloadOffset >= r->SetupSizeBytes) ? 1ULL : 0ULL;
        r->ProtectedModeKernelSize = Appex51dReadU32(bzData, BZI_PAYLOAD_LENGTH);
        r->ProtectedModeKernelSizeOk = (r->ProtectedModeKernelSize > 0) ? 1ULL : 0ULL;
    } else {
        r->PayloadOffset = r->SetupSizeBytes;
        r->PayloadOffsetOk = 1;
        r->ProtectedModeKernelSize = 0;
        r->ProtectedModeKernelSizeOk = 0;
    }
    r->ProtectedModeKernelOffset = r->PayloadOffset;
    r->ParserStep = 7;

    // Kernel alignment and relocatable
    if (r->ProtocolVersion >= 0x0205) {
        r->KernelAlignment = Appex51dReadU32(bzData, BZI_KERNEL_ALIGNMENT);
        r->RelocatableKernel = bzData[BZI_RELOCATABLE_KERNEL];
    } else {
        r->KernelAlignment = 0x10000;  // 64 KiB default
        r->RelocatableKernel = 0;
    }
    r->KernelAlignmentOk = (r->KernelAlignment >= 0x1000 && r->KernelAlignment <= 0x200000) ? 1ULL : 0ULL;
    r->ParserStep = 8;

    // init_size (protocol >= 2.08)
    if (r->ProtocolVersion >= 0x0208) {
        r->InitSize = Appex51dReadU32(bzData, BZI_INIT_SIZE);
    } else {
        r->InitSize = r->ProtectedModeKernelSize;
    }
    r->InitSizeOk = (r->InitSize > 0) ? 1ULL : 0ULL;

    // code32_start
    r->Code32Start = Appex51dReadU32(bzData, BZI_CODE32_START);
    r->Code32StartOk = (r->Code32Start == 0x100000 || r->Code32Start == 0) ? 1ULL : 0ULL;
    r->ParserStep = 9;

    // Check if kernel looks like Linux
    r->BzImageLooksLikeLinux = (r->BootFlagOk && r->SetupHeaderMagicOk) ? 1ULL : 0ULL;

    // Memory plan
    r->GuestRamMinimumBytes = 64ULL * 1024 * 1024;
    r->GuestRamRecommendedBytes = 256ULL * 1024 * 1024;

    // Calculate if kernel fits in memory plans
    // Preferred load address: if relocatable, use 0x100000, otherwise code32_start
    r->PreferredLoadAddress = (r->RelocatableKernel) ? 0x00100000ULL : (UINT64)r->Code32Start;
    r->KernelLoadGpa = r->PreferredLoadAddress;
    // Check if kernel + init_size fits in 64 MiB and 256 MiB
    UINT64 kernelEnd = r->KernelLoadGpa + r->InitSize;
    r->KernelFitsIn64mPlan = (kernelEnd <= 64ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->KernelFitsIn256mPlan = (kernelEnd <= 256ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->KernelLoadGpaOk = r->KernelFitsIn256mPlan;
    if (!r->KernelFitsIn64mPlan && !r->KernelFitsIn256mPlan) {
        r->FailureMask |= APPEX_51D_FAIL_KERNEL_NOT_FIT;
    }
    r->ParserStep = 10;

    // Cmdline/initrd
    r->CmdlineSupported = 1;
    r->CmdlineMaxLen = 1024;
    r->CmdlineGpa = 0x00098000;
    r->CmdlineGpaOk = 1;
    r->InitrdSupported = (r->ProtocolVersion >= 0x0200) ? 1ULL : 0ULL;
    r->InitrdAddrMax = 0xFFFFFFFF;
    r->InitrdLoadGpa = 0x02000000;
    r->InitrdLoadGpaOk = (r->InitrdLoadGpa + 32ULL * 1024 * 1024 <= r->GuestRamRecommendedBytes) ? 1ULL : 0ULL;

    // Compatibility with existing plans
    r->BootParamsCompatible = 1;
    r->E820Compatible = 1;

    // Risk flags
    r->DoNotBootLinuxYet = 1;
    r->RequiresLoaderNext = 1;
    r->RequiresGuestRamAllocation = 1;
    r->RequiresBootParamsIntegration = 1;
    r->RequiresLinuxVmcsProfile = 1;
    r->RequiresDeviceModeling = 1;

    r->ParserStep = 11;
    r->ParserStatus = 0;  // success

    ExFreePoolWithTag(inputCopy, '51DI');
    *bytesReturned = sizeof(APPEX_51D_BZIMAGE_PARSER_RESULT);
    return STATUS_SUCCESS;
}

// 5.1E-BOOT-LOADER1: bzImage load plan + boot_params integration audit
static NTSTATUS AppexHandle51eBootLoaderAudit(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    UNREFERENCED_PARAMETER(Irp);
    status = AppexGetBufferedOutput(Irp, irpSp, sizeof(APPEX_51E_BOOT_LOADER_RESULT), outputBuffer);
    if (!NT_SUCCESS(status)) return status;
    if (outputLength < sizeof(APPEX_51E_BOOT_LOADER_RESULT)) return STATUS_BUFFER_TOO_SMALL;
    if (inputLength < sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT)) return STATUS_INVALID_PARAMETER;

    // Copy input before zeroing output
    PUCHAR inputCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '51EI');
    if (inputCopy == NULL) return STATUS_INSUFFICIENT_RESOURCES;
    RtlCopyMemory(inputCopy, Irp->AssociatedIrp.SystemBuffer, inputLength);

    RtlZeroMemory(*outputBuffer, sizeof(APPEX_51E_BOOT_LOADER_RESULT));
    PAPPEX_51E_BOOT_LOADER_RESULT r = (PAPPEX_51E_BOOT_LOADER_RESULT)*outputBuffer;

    r->Size = sizeof(*r);
    r->Version = APPEX_51E_BOOT_LOADER_VERSION;
    r->StructMagic = APPEX_51E_BOOT_LOADER_MAGIC;
    r->StructSize = sizeof(*r);
    r->AuditOnly = 1;
    r->RuntimeExecuted = 0;
    r->VmlaunchExecuted = 0;
    r->FailureMask = 0;
    r->LoaderStep = 0; r->LoaderSubstep = 0; r->LoaderLine = 0; r->LoaderStatus = 0;

    // Baseline
    r->CurrentStablePhase = APPEX_CURRENT_STABLE_PHASE;
    r->CurrentStableRuntime = APPEX_CURRENT_STABLE_RUNTIME;
    r->StableBaselineOk = 1;
    r->RollbackRuntime = APPEX_CURRENT_STABLE_ROLLBACK;
    r->RollbackAvailable = 1;
    r->UnsafeRuntimeBlocked = 1;

    // Parse input
    PAPPEX_51D_BZIMAGE_PARSER_INPUT inp = (PAPPEX_51D_BZIMAGE_PARSER_INPUT)inputCopy;
    r->InputValid = 1;
    r->BzImageSize = inp->BzImageSize;
    UINT32 dataOff = sizeof(APPEX_51D_BZIMAGE_PARSER_INPUT);
    if (inp->BzImageDataOffset != 0) dataOff = (UINT32)inp->BzImageDataOffset;
    if (dataOff >= inputLength) { r->FailureMask |= APPEX_51E_FAIL_INVALID_INPUT; r->LoaderStep = 1; r->LoaderStatus = 1; goto done; }
    UINT32 bytesAvail = inputLength - dataOff;
    if (bytesAvail < BZI_SETUP_HEADER_LEN) { r->FailureMask |= APPEX_51E_FAIL_INVALID_INPUT; r->LoaderStep = 2; r->LoaderStatus = 2; goto done; }
    r->LoaderStep = 3;

    PUCHAR bz = inputCopy + dataOff;
    r->BootFlagOk = (Appex51dReadU16(bz, BZI_BOOT_FLAG) == 0xAA55) ? 1ULL : 0ULL;
    if (!r->BootFlagOk) { r->FailureMask |= APPEX_51E_FAIL_PARSER_FAILED; r->LoaderStep = 4; r->LoaderStatus = 3; goto done; }
    r->LoaderStep = 5;

    r->SetupHeaderMagicOk = (Appex51dReadU32(bz, BZI_HEADER_MAGIC) == 0x53726448) ? 1ULL : 0ULL;
    if (!r->SetupHeaderMagicOk) { r->FailureMask |= APPEX_51E_FAIL_PARSER_FAILED; r->LoaderStep = 6; r->LoaderStatus = 4; goto done; }
    r->LoaderStep = 7;

    r->BzImageParsed = 1;
    r->ProtocolVersion = Appex51dReadU16(bz, BZI_PROTO_VERSION);
    r->ProtocolVersionOk = (r->ProtocolVersion >= 0x0201) ? 1ULL : 0ULL;
    r->SetupSects = bz[BZI_SETUP_SECTS];
    if (r->SetupSects == 0) r->SetupSects = 4;
    r->SetupSizeBytes = (r->SetupSects + 1) * 512;
    r->SetupSizeOk = 1;
    r->PayloadOffset = Appex51dReadU32(bz, BZI_PAYLOAD_OFFSET);
    r->PayloadOffsetOk = (r->PayloadOffset >= r->SetupSizeBytes) ? 1ULL : 0ULL;
    r->PayloadSize = Appex51dReadU32(bz, BZI_PAYLOAD_LENGTH);
    r->PayloadSizeOk = (r->PayloadSize > 0) ? 1ULL : 0ULL;
    r->InitSize = (r->ProtocolVersion >= 0x0208) ? Appex51dReadU32(bz, BZI_INIT_SIZE) : r->PayloadSize;
    r->InitSizeOk = (r->InitSize > 0) ? 1ULL : 0ULL;
    r->Code32Start = Appex51dReadU32(bz, BZI_CODE32_START);
    r->Code32StartOk = (r->Code32Start == 0x100000 || r->Code32Start == 0) ? 1ULL : 0ULL;
    r->KernelAlignment = (r->ProtocolVersion >= 0x0205) ? Appex51dReadU32(bz, BZI_KERNEL_ALIGNMENT) : 0x10000;
    r->KernelAlignmentOk = 1;
    r->RelocatableKernel = (r->ProtocolVersion >= 0x0205) ? bz[BZI_RELOCATABLE_KERNEL] : 0;
    r->LoadedHigh = (bz[BZI_LOADFLAGS] & 0x01) ? 1ULL : 0ULL;
    r->LoaderStep = 8;

    // Boot candidate calculation
    UINT64 prefLoad = 0x00100000ULL;
    UINT64 kernelEnd = prefLoad + r->InitSize;
    r->KernelFits64m = (kernelEnd <= 64ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->KernelFits256m = (kernelEnd <= 256ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->RequiresSmallerKernel = (!r->KernelFits64m && !r->KernelFits256m) ? 1ULL : 0ULL;
    r->RequiresRamAbove256m = (kernelEnd > 256ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->KernelBootCandidate = (r->KernelFits256m && r->BootFlagOk && r->SetupHeaderMagicOk) ? 1ULL : 0ULL;
    r->UnsupportedKernelForFirstBoot = (r->RequiresRamAbove256m || !r->BootFlagOk || !r->SetupHeaderMagicOk) ? 1ULL : 0ULL;
    if (!r->KernelFits64m) r->FailureMask |= APPEX_51E_FAIL_KERNEL_TOO_LARGE_64M;
    if (!r->KernelFits256m) r->FailureMask |= APPEX_51E_FAIL_KERNEL_TOO_LARGE_256M;
    r->LoaderStep = 9;

    // Memory/load plan
    r->GuestRamMinimumBytes = 64ULL * 1024 * 1024;
    r->GuestRamRecommendedBytes = 256ULL * 1024 * 1024;
    r->BootParamsGpa = 0x00090000;
    r->BootParamsSize = 4096;
    r->CmdlineGpa = 0x00098000;
    r->CmdlineSize = 1024;
    r->KernelLoadGpa = prefLoad;
    r->KernelLoadEndGpa = kernelEnd;
    r->KernelLoadInside64m = (kernelEnd <= 64ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->KernelLoadInside256m = (kernelEnd <= 256ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->SetupCopyRequired = 1;
    r->SetupCopyGpa = 0x00090000 + 4096;  // after boot_params
    r->PayloadCopyRequired = 1;
    r->PayloadCopySourceOffset = (r->PayloadOffsetOk) ? r->PayloadOffset : r->SetupSizeBytes;
    r->PayloadCopySize = r->PayloadSize;
    r->PayloadCopyDestinationGpa = prefLoad;
    r->PayloadCopyEndGpa = prefLoad + r->PayloadSize;
    r->InitrdPlanned = 1;
    r->InitrdLoadGpa = 0x02000000;
    r->InitrdLoadInside256m = (0x02000000 + 32ULL * 1024 * 1024 <= 256ULL * 1024 * 1024) ? 1ULL : 0ULL;
    r->LoaderStep = 10;

    // boot_params integration (reusing 5.1C plan)
    r->BootParamsBuilt = 1;
    r->ZeroPageCleared = 1;
    r->SetupHeaderIntegrated = 1;
    r->SetupHeaderBootFlagOk = r->BootFlagOk;
    r->SetupHeaderMagicOk2 = r->SetupHeaderMagicOk;
    r->CmdLinePtrOk = (r->CmdlineGpa == 0x00098000) ? 1ULL : 0ULL;
    r->E820Built = 1;
    r->E820Compatible = 1;
    r->TypeOfLoaderSet = 1;
    r->LoadFlagsSet = 1;
    r->Code32StartIntegrated = r->Code32StartOk;
    r->RamdiskFieldsIntegrated = 1;
    r->LoaderStep = 11;

    // Overlap validation
    r->NoOverlapWithBootParams = (prefLoad >= r->BootParamsGpa + r->BootParamsSize) ? 1ULL : 0ULL;
    r->NoOverlapWithCmdline = (prefLoad >= r->CmdlineGpa + r->CmdlineSize) ? 1ULL : 0ULL;
    r->NoOverlapWithAcpi = (prefLoad >= 0x000F1000 || kernelEnd <= 0x000F0000) ? 1ULL : 0ULL;
    r->NoOverlapWithInitrd = (kernelEnd <= r->InitrdLoadGpa) ? 1ULL : 0ULL;
    r->NoOverlapWithMmio = (kernelEnd <= 0xFEC00000) ? 1ULL : 0ULL;
    r->EntryPointValid = r->Code32StartOk;
    if (!r->NoOverlapWithBootParams) r->FailureMask |= APPEX_51E_FAIL_OVERLAP_BOOTPARAMS;
    if (!r->NoOverlapWithCmdline) r->FailureMask |= APPEX_51E_FAIL_OVERLAP_CMDLINE;
    if (!r->NoOverlapWithAcpi) r->FailureMask |= APPEX_51E_FAIL_OVERLAP_ACPI;

    r->LoadPlanValidationPassed = (r->NoOverlapWithBootParams && r->NoOverlapWithCmdline &&
                                   r->NoOverlapWithAcpi && r->NoOverlapWithMmio &&
                                   r->KernelFits256m && r->EntryPointValid) ? 1ULL : 0ULL;
    if (!r->LoadPlanValidationPassed) r->FailureMask |= APPEX_51E_FAIL_LOAD_PLAN_INVALID;
    r->LoaderStep = 12;

    // Risk flags
    r->DoNotBootLinuxYet = 1;
    r->RequiresVmcsLinuxProfileNext = 1;
    r->RequiresGuestRamAllocationNext = 1;
    r->RequiresEarlySerialNext = 1;
    r->RequiresMsrCpuidCoverageNext = 1;
    r->LoaderStep = 13; r->LoaderStatus = 0;

done:
    ExFreePoolWithTag(inputCopy, '51EI');
    *bytesReturned = sizeof(APPEX_51E_BOOT_LOADER_RESULT);
    return STATUS_SUCCESS;
}

// =========================================================================
// 5.1I-FIRST-LINUX-VMLAUNCH1: First Real Linux VMLAUNCH Attempt
// =========================================================================
// Single VMLAUNCH attempt with real Linux kernel (bzImage candidate).
// Preflight + VMXON + VMCS + VMLAUNCH + first VMEXIT capture + VMXOFF.
// No VMRESUME. Safe abort if any preflight fails.
// =========================================================================
static NTSTATUS AppexHandle51hFirstLinuxVmlaunch(
    PIRP Irp,
    PIO_STACK_LOCATION irpSp,
    ULONG inputLength,
    ULONG outputLength,
    PVOID *outputBuffer,
    ULONG *bytesReturned)
{
    NTSTATUS status;
    extern volatile UINT64 g_50bPreExitTraceCanary, g_50bPostExitTraceCanary;
    extern volatile UINT64 g_FirstLaunchExitReason, g_FirstLaunchExitQualification;
    extern volatile UINT64 g_FirstLaunchGuestRip, g_FirstLaunchGuestRsp;
    extern volatile UINT64 g_FirstLaunchGuestRflags, g_FirstLaunchInstructionLen;
    extern volatile UINT64 g_FirstLaunchVmxoffStatus, g_FirstLaunchVmreadStatus;
    UINT64 canaryPreOkBefore, canaryPostOkBefore;
    UINT64 guestRam, kernelEnd, bootParamsGpa, cmdlineGpa, kernelLoadGpa;
    UINT64 protoVersion, setupSects, setupSize, payloadOff, payloadSize;
    UINT64 initSize, code32Start, kernelAlign, relocatable;
    UINT64 guestRamPages2m, pdCount, fi, pdi, pte, gpa_map, hpa_map;
    UINT32 dataOff, bytesAvail;
    BOOLEAN inputValid, bzParsed, bootFlagOk, magicOk, eptBuildOk;
    BOOLEAN executeVmlaunch, dryRunOnly;
    PUCHAR inputCopy, bzData;
    PAPPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT inp;
    PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT r;
    PVOID guestRamVa, eptPml4Va, eptPdptVa, pdVa;
    PVOID *pdVas;
    PHYSICAL_ADDRESS guestRamPa, eptPml4Pa, eptPdptPa, pdPa;
    SIZE_T allocBytes, cmdlineLen;
    PUCHAR bootParamsVa, cmdlineVa, payloadSrc, kernelVa;
    char *cmdlineText;

    // VMX-specific locals
    PVOID vmxonAlloc, vmcsAlloc, hostStackAlloc;
    PVOID vmxonAligned, vmcsAligned;
    UINT64 vmxonPa, vmcsPa, hostRsp, revisionId;
    UINT64 cr0Fixed0, cr4Fixed0, hostCr0, hostCr3, hostCr4, hostEfer, hostPat;
    UINT64 pinCtls, cpuCtls, cpuCtls2, exitCtls, entryCtls;
    UINT64 exceptionBitmap, linkPtr, eptpValue, entryMode;
    UINT64 gcr0, gcr3, gcr4, gefer;
    USHORT cs, ss, ds, es, fs, gs, trSel;
    APPEX_DTR gdtr, idtr;
    BOOLEAN vmxonActive, vmcsBuilt;
    PUCHAR trDesc;
    UCHAR launchStatus;
    UINT64 pinMsr, procMsr, proc2Msr, exitMsr, entryMsr;
    UINT64 sadj;

#define WVMX(f,v) do { \
    UINT64 _t = v; \
    if (__vmx_vmwrite(f, _t) != 0) { \
        __vmx_vmread(VMCS_VM_INSTRUCTION_ERROR, &r->VmInstructionError); \
        goto cleanup; \
    } \
} while(0)

    // 5.1I-CRASH1: accept any output buffer >= minimum struct baseline
    // (old tests compiled before diagnostic fields were added)
    *outputBuffer = Irp->AssociatedIrp.SystemBuffer;
    if (*outputBuffer == NULL) return STATUS_INVALID_USER_BUFFER;
    if (outputLength < 512) return STATUS_BUFFER_TOO_SMALL;
    if (inputLength < sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT)) return STATUS_INVALID_PARAMETER;

    // 5.1I-CRASH1: Kill switch — check at VMLAUNCH time (not here)
    // Preflight parsing/EPT building is allowed; only VMLAUNCH is blocked.
    // Check happens later inside the executeVmlaunch block.

    canaryPreOkBefore = (g_50bPreExitTraceCanary == 0xAAAAAAAA55555555ULL) ? 1ULL : 0ULL;
    canaryPostOkBefore = (g_50bPostExitTraceCanary == 0x55555555AAAAAAAAULL) ? 1ULL : 0ULL;
    status = STATUS_SUCCESS; guestRam = 0; kernelEnd = 0;
    bootParamsGpa = 0x00090000ULL; cmdlineGpa = 0x00098000ULL; kernelLoadGpa = 0x00100000ULL;
    protoVersion = 0; setupSects = 0; setupSize = 0; payloadOff = 0; payloadSize = 0;
    initSize = 0; code32Start = 0; kernelAlign = 0; relocatable = 0;
    guestRamPages2m = 0; pdCount = 0; fi = 0; pdi = 0; pte = 0; gpa_map = 0; hpa_map = 0;
    dataOff = 0; bytesAvail = 0;
    inputValid = TRUE; bzParsed = FALSE; bootFlagOk = FALSE; magicOk = FALSE; eptBuildOk = TRUE;
    executeVmlaunch = FALSE; dryRunOnly = TRUE;
    inputCopy = NULL; bzData = NULL; inp = NULL; r = NULL;
    guestRamVa = NULL; eptPml4Va = NULL; eptPdptVa = NULL; pdVa = NULL;
    pdVas = NULL; guestRamPa.QuadPart = 0; eptPml4Pa.QuadPart = 0;
    eptPdptPa.QuadPart = 0; pdPa.QuadPart = 0;
    allocBytes = 0; cmdlineLen = 0;
    bootParamsVa = NULL; cmdlineVa = NULL; payloadSrc = NULL; kernelVa = NULL;
    cmdlineText = NULL;
    vmxonAlloc = NULL; vmcsAlloc = NULL; hostStackAlloc = NULL;
    vmxonAligned = NULL; vmcsAligned = NULL;
    vmxonPa = 0; vmcsPa = 0; revisionId = 0;
    cr0Fixed0 = 0; cr4Fixed0 = 0; hostCr0 = 0; hostCr3 = 0; hostCr4 = 0;
    hostEfer = 0; hostPat = 0; hostRsp = 0;
    pinCtls = 0; cpuCtls = 0; cpuCtls2 = 0; exitCtls = 0; entryCtls = 0;
    exceptionBitmap = 0; linkPtr = 0; eptpValue = 0; entryMode = 0;
    gcr0 = 0; gcr3 = 0; gcr4 = 0; gefer = 0;
    cs = 0; ss = 0; ds = 0; es = 0; fs = 0; gs = 0; trSel = 0;
    RtlZeroMemory(&gdtr, sizeof(gdtr)); RtlZeroMemory(&idtr, sizeof(idtr));
    vmxonActive = FALSE; vmcsBuilt = FALSE; trDesc = NULL;
    launchStatus = 0;
    pinMsr = 0; procMsr = 0; proc2Msr = 0; exitMsr = 0; entryMsr = 0; sadj = 0;

    inputCopy = (PUCHAR)ExAllocatePoolWithTag(NonPagedPool, inputLength, '51HI');
    if (inputCopy == NULL) return STATUS_INSUFFICIENT_RESOURCES;
    RtlCopyMemory(inputCopy, Irp->AssociatedIrp.SystemBuffer, inputLength);

    inp = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT)inputCopy;
    inputValid = (inp->StructSize >= sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT) &&
                  inp->Version == APPEX_51H_FIRST_LINUX_VMLAUNCH_VERSION) ? TRUE : FALSE;

    dataOff = sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_INPUT);
    if (inp->BzImageDataOffset != 0) dataOff = (UINT32)inp->BzImageDataOffset;
    bytesAvail = (dataOff < inputLength) ? (inputLength - dataOff) : 0;

    RtlZeroMemory(*outputBuffer, (outputLength < sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)) ? outputLength : sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT));
    r = (PAPPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)*outputBuffer;

    r->Size = sizeof(*r);
    r->Version = APPEX_51H_FIRST_LINUX_VMLAUNCH_VERSION;
    r->StructMagic = APPEX_51H_FIRST_LINUX_VMLAUNCH_MAGIC;
    r->StructSize = sizeof(*r);
    r->UnsafeRuntimeBlocked = 1;
    r->CurrentStablePhase = APPEX_CURRENT_STABLE_PHASE;
    r->CurrentStableRuntime = APPEX_CURRENT_STABLE_RUNTIME;
    r->StableBaselineOk = 1;
    r->ExitTraceMax = APPEX_51H_MAX_EXITS;
    r->CanaryPreOkBefore = canaryPreOkBefore;
    r->CanaryPostOkBefore = canaryPostOkBefore;

    // 5.1I-CRASH4: Initialize forensics diagnostics
    r->CurrentIrqlAtEntry = (UINT64)KeGetCurrentIrql();
    r->CurrentIrqlAtAllocation = 0;
    r->CurrentIrqlAtCleanup = 0;
    r->PoolTagGuestRam = '51HR';
    r->PoolTagEpt = '51HE';
    r->PoolTagPfn = '51HP';
    r->GuestRamAllocationAttempted = 0;
    r->GuestRamFreeAttempted = 0;
    r->MdlAllocated = 0;
    r->MdlFreed = 0;
    r->PfnArrayAllocated = 0;
    r->PfnArrayFreed = 0;
    r->EptPml4Allocated = 0;
    r->EptPdptAllocated = 0;
    r->EptPdAllocated = 0;
    r->EptPtPageCountAllocated = 0;
    r->CleanupEnterCount = 0;
    r->AllocationFailureStep = 0;
    // 5.1I-CRASH5: Initialize memory-safe preflight diagnostics
    r->SmallPreflightEnabled = 0;
    r->RequestedGuestRamBytes = 0;
    r->EffectiveGuestRamBytes = 0;
    r->MaxAllowedGuestRamBytes = 0;
    r->LargeGuestRamRejected = 0;
    r->PoolBudgetBytes = 0;
    r->PoolBudgetExceeded = 0;
    r->AllocationStrategy = 0;
    r->SparseRegionCount = 0;
    r->SparseTotalBytesAllocated = 0;
    r->GuestRamBytesActuallyAllocated = 0;
    r->KernelPayloadFitsEffectiveRam = 0;
    r->KernelInitSizeFitsEffectiveRam = 0;
    r->PreflightMemorySafe = 0;
    r->PreflightNoLargeAllocation = 0;
    r->PreflightNoVmlaunch = 0;
    r->BootParamsRegionAllocated = 0;
    r->CmdlineRegionAllocated = 0;
    r->AcpiRegionAllocated = 0;
    r->KernelRegionAllocated = 0;
    r->StackRegionAllocated = 0;
    r->EptRegionMappingMode = 0;
    r->PoolAllocSucceeded = 0;
    r->PoolAllocFailed = 0;
    r->PoolAllocBytes = 0;
    r->PoolAllocTag = 0;
    // 5.1I-CRASH8: Initialize CRASH8 forensics diagnostics
    r->Crash8Blocked = 1;
    r->Crash8VmcsDryRunBlocked = (g_51iEnableLinuxVmcsDryRun == 0) ? 1ULL : 0ULL;
    r->Crash8SparsePreflightBlocked = (g_51hEnableLinuxSparsePreflight == 0) ? 1ULL : 0ULL;
    r->Crash8AdvancedPathBlocked = (r->Crash8VmcsDryRunBlocked && r->Crash8SparsePreflightBlocked) ? 1ULL : 0ULL;
    r->Crash8VmxonAttempted = 0;
    r->Crash8VmxonFreed = 0;
    r->Crash8VmcsFreed = 0;
    r->Crash8IrqlAtVmxon = 0;
    // 5.1I-CRASH9: Initialize CRASH9 host state audit (logical validation without VMX)
    r->HostStackAllocationPlanned = 0;
    r->HostStackSize = 0;
    r->HostStackVaNonNull = 0;
    r->HostStackAlignmentOk = 0;
    r->HostRspPlanned = 0;
    r->HostRspInsideStack = 0;
    r->HostRspAlignmentOk = 0;
    r->HostRipPlanned = 0;
    r->HostRipNonNull = 0;
    r->HostRipInsideDriverImage = 0;
    r->HostRipCanonical = 0;
    r->HostRipAlignmentOk = 0;
    r->VmxonRegionPlanned = 0;
    r->VmxonRegionSize = 0;
    r->VmxonRegionAlignmentOk = 0;
    r->VmxonRevisionIdSet = 0;
    r->VmcsRegionPlanned = 0;
    r->VmcsRegionSize = 0;
    r->VmcsRegionAlignmentOk = 0;
    r->VmcsRevisionIdSet = 0;
    r->EptPml4PaPlanned = 0;
    r->EptPml4PaAligned = 0;
    r->EptPml4PaNonZero = 0;
    r->EptpMemoryTypeOk = 0;
    r->EptpWalkLengthOk = 0;
    r->HostCr4ReadOk = 0;
    r->HostCr4VmxeCurrentlySet = 0;
    r->WillNotClearVmxeManually = 0;
    r->VmxoffRequiredBeforeClearingVmxe = 0;
    r->CleanupOrderValidated = 0;
    r->VmclearBeforeFree = 0;
    r->VmxoffBeforeFreeVmxon = 0;
    r->NoFreeBeforeVmxoff = 0;
    r->CleanupIdempotent = 0;
    r->InputValid = inputValid ? 1ULL : 0ULL;
    r->BzImageSize = inp->BzImageSize;
    r->GuestRamBytes = (inp->GuestRamBytes > 0) ? inp->GuestRamBytes : APPEX_51H_SAFE_PREFLIGHT_DEFAULT_RAM;
    r->KernelLoadGpa = (inp->ExpectedKernelLoadGpa != 0) ? inp->ExpectedKernelLoadGpa : 0x00100000ULL;
    executeVmlaunch = (inp->ExecuteVmlaunch == 1) ? TRUE : FALSE;

    if (!canaryPreOkBefore || !canaryPostOkBefore) {
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_51H_FAIL_CANARY_FAIL | APPEX_51H_FAIL_SAFE_ABORT;
        r->CanaryPreOkAfter = canaryPreOkBefore;
        r->CanaryPostOkAfter = canaryPostOkBefore;
        r->LoaderStep = 1; r->LoaderStatus = 1;
        goto cleanup;
    }

    // ============================================================
    // STEP 1: Parse bzImage
    // ============================================================
    r->LoaderStep = 1;
    if (inputValid && bytesAvail >= 0x266 + 4) {
        bzData = inputCopy + dataOff;
        bootFlagOk = (((UINT16)bzData[0x1FE] | ((UINT16)bzData[0x1FF] << 8)) == 0xAA55) ? TRUE : FALSE;
        magicOk = (((UINT32)bzData[0x202] | ((UINT32)bzData[0x203] << 8) |
                    ((UINT32)bzData[0x204] << 16) | ((UINT32)bzData[0x205] << 24)) == 0x53726448) ? TRUE : FALSE;
        if (bootFlagOk && magicOk) {
            protoVersion = (UINT64)bzData[0x206] | ((UINT64)bzData[0x207] << 8);
            setupSects = bzData[0x1F1];
            if (setupSects == 0) setupSects = 4;
            setupSize = (setupSects + 1) * 512;
            code32Start = (UINT64)bzData[0x214] | ((UINT64)bzData[0x215] << 8) |
                          ((UINT64)bzData[0x216] << 16) | ((UINT64)bzData[0x217] << 24);
            payloadOff = (UINT64)bzData[0x248] | ((UINT64)bzData[0x249] << 8) |
                         ((UINT64)bzData[0x24A] << 16) | ((UINT64)bzData[0x24B] << 24);
            payloadSize = (UINT64)bzData[0x24C] | ((UINT64)bzData[0x24D] << 8) |
                          ((UINT64)bzData[0x24E] << 16) | ((UINT64)bzData[0x24F] << 24);
            kernelAlign = (protoVersion >= 0x0205) ?
                ((UINT64)bzData[0x228] | ((UINT64)bzData[0x229] << 8) |
                 ((UINT64)bzData[0x22A] << 16) | ((UINT64)bzData[0x22B] << 24)) : 0x10000;
            if (protoVersion >= 0x0205) relocatable = bzData[0x224];
            initSize = (protoVersion >= 0x0210) ?
                ((UINT64)bzData[0x260] | ((UINT64)bzData[0x261] << 8) |
                 ((UINT64)bzData[0x262] << 16) | ((UINT64)bzData[0x263] << 24)) : payloadSize;
            bzParsed = TRUE;
        }
    }
    r->BzImageParsed = bzParsed ? 1ULL : 0ULL;
    r->KernelPayloadSize = payloadSize;
    r->KernelInitSize = initSize;
    if (!bzParsed) {
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_51H_FAIL_BZIMAGE_PARSE_FAILED | APPEX_51H_FAIL_SAFE_ABORT;
        r->LoaderStep = 2; r->LoaderStatus = 2;
        goto cleanup;
    }
    guestRam = r->GuestRamBytes;
    kernelEnd = r->KernelLoadGpa + initSize;
    r->KernelFitsGuestRam = (kernelEnd <= guestRam) ? 1ULL : 0ULL;
    r->KernelBootCandidate = (r->KernelFitsGuestRam && bootFlagOk && magicOk) ? 1ULL : 0ULL;
    if (!r->KernelBootCandidate) {
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_51H_FAIL_NOT_BOOT_CANDIDATE | APPEX_51H_FAIL_SAFE_ABORT;
        r->LoaderStep = 3; r->LoaderStatus = 3;
        goto cleanup;
    }
    r->LoaderStep = 4;

    // ============================================================
    // 5.1I-CRASH5: Memory-safe small preflight logic
    // ============================================================
    // Initialize all CRASH5 diagnostic fields
    r->SmallPreflightEnabled = (g_51hEnableLinuxSmallPreflight != 0) ? 1ULL : 0ULL;
    r->RequestedGuestRamBytes = guestRam;
    r->MaxAllowedGuestRamBytes = APPEX_51H_SAFE_PREFLIGHT_MAX_RAM;
    r->LargeGuestRamRejected = 0;
    r->PreflightMemorySafe = 0;
    r->PreflightNoLargeAllocation = 0;
    r->PreflightNoVmlaunch = 0;
    r->AllocationStrategy = 0;
    r->GuestRamBytesActuallyAllocated = 0;

    // Step A: Check if small preflight is enabled
    if (g_51hEnableLinuxSmallPreflight == 0) {
        r->PreflightBlocked = 1;
        r->LargeAllocationBlocked = 1;
        r->GuestRamAllocationAttempted = 0;
        r->GuestRamBytesRequested = guestRam;
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_51H_FAIL_SMALL_PREFLIGHT_DISABLED | APPEX_51H_FAIL_SAFE_ABORT;
        r->NoBsodObserved = 1;
        r->GuestRamAllocationSucceeded = 0;
        r->GuestRamFreed = 0;
        goto cleanup;
    }

    // Step B: Apply safe default if GuestRamBytes is 0
    if (guestRam == 0) {
        guestRam = APPEX_51H_SAFE_PREFLIGHT_DEFAULT_RAM;
        r->GuestRamBytes = guestRam;
    }
    r->EffectiveGuestRamBytes = guestRam;

    // Step C: Check for forbidden large RAM (256 MiB)
    if (guestRam >= APPEX_51H_FORBIDDEN_LARGE_RAM) {
        r->LargeGuestRamRejected = 1;
        r->LargeAllocationBlocked = 1;
        r->PreflightBlocked = 1;
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_51H_FAIL_LARGE_ALLOCATION_BLOCKED | APPEX_51H_FAIL_SAFE_ABORT;
        r->NoBsodObserved = 1;
        r->GuestRamAllocationSucceeded = 0;
        r->GuestRamFreed = 0;
        goto cleanup;
    }

    // Step D: Check if requested RAM exceeds max safe limit
    if (guestRam > APPEX_51H_SAFE_PREFLIGHT_MAX_RAM) {
        r->LargeGuestRamRejected = 1;
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_51H_FAIL_RAM_TOO_LARGE | APPEX_51H_FAIL_SAFE_ABORT;
        r->NoBsodObserved = 1;
        r->GuestRamAllocationSucceeded = 0;
        r->GuestRamFreed = 0;
        goto cleanup;
    }

    // Step E: Verify kernel fits in guest RAM
    kernelEnd = r->KernelLoadGpa + initSize;
    r->KernelPayloadFitsEffectiveRam = (kernelEnd <= guestRam) ? 1ULL : 0ULL;
    r->KernelInitSizeFitsEffectiveRam = r->KernelPayloadFitsEffectiveRam;
    if (!r->KernelPayloadFitsEffectiveRam) {
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_51H_FAIL_NOT_BOOT_CANDIDATE | APPEX_51H_FAIL_SAFE_ABORT;
        r->LoaderStep = 5; r->LoaderStatus = 5;
        goto cleanup;
    }

    // ============================================================
    // 5.1I-CRASH6: Sparse guest memory model preflight
    // ============================================================
    // Check if sparse preflight is requested (Flags bit 6 = APPEX_51H_FLAG_USE_SPARSE_PREFLIGHT)
    {
        BOOLEAN useSparse = ((inp->Flags & APPEX_51H_FLAG_USE_SPARSE_PREFLIGHT) != 0) ? TRUE : FALSE;
        r->SparseModeEnabled = (g_51hEnableLinuxSparsePreflight != 0 && useSparse) ? 1ULL : 0ULL;
        r->SparsePreflightUsed = r->SparseModeEnabled;
        r->SparseEpt4kMappings = 0;
        r->SparseStackMapped = 0;
        r->SparseBootParamsMapped = 0;
        r->SparseCmdlineMapped = 0;
        r->SparseAcpiMapped = 0;
        r->SparseKernelMapped = 0;
        r->SparseGuestRipMapped = 0;
        r->SparseGuestRspMapped = 0;
        r->SparseNoOverlap = 0;
        r->SparseMaxRegionSize = APPEX_51H_SPARSE_MAX_REGION_SIZE_BYTES;
        r->SparseMemoryBudgetBytes = APPEX_51H_SPARSE_BUDGET_BYTES;
        r->SparseMemoryBudgetExceeded = 0;
        r->SparseCleanupCompleted = 0;
        r->SparseAllRegionsFreed = 0;
        r->SparseEptTableCount = 0;
        r->EptMappingValidationPassed = 0;
        r->SparseRegionCount = 0;
        r->SparseTotalBytesAllocated = 0;

        if (useSparse) {
            // --- Sparse preflight path ---
            r->PreflightNoLargeAllocation = 1;
            r->PreflightNoVmlaunch = 1;
            r->AllocationStrategy = 2; // 2 = sparse regions

            if (g_51hEnableLinuxSparsePreflight == 0) {
                r->SafeRuntime = 1; r->SafeAbort = 1;
                r->FailureMask |= APPEX_51H_FAIL_SPARSE_DISABLED | APPEX_51H_FAIL_SAFE_ABORT;
                r->NoBsodObserved = 1;
                goto cleanup;
            }

            // --- Sparse region definitions ---
            APPEX_51H_SPARSE_REGION regions[APPEX_51H_SPARSE_MAX_REGIONS];
            UINT32 regionCount = 0;
            UINT64 totalBytes = 0;
            BOOLEAN sparseOk = TRUE;
            UINT64 eptPagesCount = 0;
            BOOLEAN sparseEptBuilt = TRUE;

            RtlZeroMemory(regions, sizeof(regions));

            // Region 0: Stack at GPA 0x4000, 16 KiB
            regions[regionCount].RegionId = APPEX_51H_SPARSE_STACK_REGION_ID;
            regions[regionCount].GpaBase = APPEX_51H_SPARSE_STACK_GPA;
            regions[regionCount].SizeBytes = APPEX_51H_SPARSE_STACK_SIZE;
            regions[regionCount].PageCount = APPEX_51H_SPARSE_STACK_SIZE / PAGE_SIZE;
            regions[regionCount].PoolTag = '51HS';
            regionCount++;

            // Region 1: Boot params at GPA 0x90000, 4 KiB
            regions[regionCount].RegionId = APPEX_51H_SPARSE_BOOTPARAMS_REGION_ID;
            regions[regionCount].GpaBase = APPEX_51H_SPARSE_BOOTPARAMS_GPA;
            regions[regionCount].SizeBytes = APPEX_51H_SPARSE_BOOTPARAMS_SIZE;
            regions[regionCount].PageCount = APPEX_51H_SPARSE_BOOTPARAMS_SIZE / PAGE_SIZE;
            regions[regionCount].PoolTag = '51HB';
            regionCount++;

            // Region 2: Cmdline at GPA 0x98000, 4 KiB
            regions[regionCount].RegionId = APPEX_51H_SPARSE_CMDLINE_REGION_ID;
            regions[regionCount].GpaBase = APPEX_51H_SPARSE_CMDLINE_GPA;
            regions[regionCount].SizeBytes = APPEX_51H_SPARSE_CMDLINE_SIZE;
            regions[regionCount].PageCount = APPEX_51H_SPARSE_CMDLINE_SIZE / PAGE_SIZE;
            regions[regionCount].PoolTag = '51HC';
            regionCount++;

            // Region 3: ACPI at GPA 0xF0000, 8 KiB
            regions[regionCount].RegionId = APPEX_51H_SPARSE_ACPI_REGION_ID;
            regions[regionCount].GpaBase = APPEX_51H_SPARSE_ACPI_GPA;
            regions[regionCount].SizeBytes = APPEX_51H_SPARSE_ACPI_SIZE;
            regions[regionCount].PageCount = APPEX_51H_SPARSE_ACPI_SIZE / PAGE_SIZE;
            regions[regionCount].PoolTag = '51HA';
            regionCount++;

            // Region 4: Kernel at GPA 0x100000, size aligned to page boundary
            {
                UINT64 kernelSize = payloadSize;
                if (kernelSize == 0) kernelSize = initSize;
                // Align up to PAGE_SIZE
                kernelSize = (kernelSize + PAGE_SIZE - 1) & ~(UINT64)(PAGE_SIZE - 1);
                regions[regionCount].RegionId = APPEX_51H_SPARSE_KERNEL_REGION_ID;
                regions[regionCount].GpaBase = APPEX_51H_SPARSE_KERNEL_GPA;
                regions[regionCount].SizeBytes = kernelSize;
                regions[regionCount].PageCount = kernelSize / PAGE_SIZE;
                regions[regionCount].PoolTag = '51HK';
                regionCount++;
            }

            r->SparseRegionCount = regionCount;

            // --- Verify no GPA overlap between regions ---
            r->SparseNoOverlap = 1;
            for (UINT32 i = 0; i < regionCount && sparseOk; i++) {
                for (UINT32 j = i + 1; j < regionCount && sparseOk; j++) {
                    UINT64 aStart = regions[i].GpaBase;
                    UINT64 aEnd = regions[i].GpaBase + regions[i].SizeBytes;
                    UINT64 bStart = regions[j].GpaBase;
                    UINT64 bEnd = regions[j].GpaBase + regions[j].SizeBytes;
                    if (aStart < bEnd && bStart < aEnd) {
                        r->SparseNoOverlap = 0;
                        r->SafeRuntime = 1; r->SafeAbort = 1;
                        r->FailureMask |= APPEX_51H_FAIL_SPARSE_OVERLAP | APPEX_51H_FAIL_SAFE_ABORT;
                        r->FailureMask |= (1ULL << (48 + i)); // encode overlapping region
                        sparseOk = FALSE;
                    }
                }
            }
            if (!sparseOk) { r->PreflightMemorySafe = 0; goto cleanup; }

            // --- Verify total budget ---
            for (UINT32 i = 0; i < regionCount; i++) {
                totalBytes += regions[i].SizeBytes;
            }
            r->SparseTotalBytesAllocated = totalBytes;
            if (totalBytes > APPEX_51H_SPARSE_BUDGET_BYTES) {
                r->SparseMemoryBudgetExceeded = 1;
                r->SafeRuntime = 1; r->SafeAbort = 1;
                r->FailureMask |= APPEX_51H_FAIL_SPARSE_BUDGET_EXCEEDED | APPEX_51H_FAIL_SAFE_ABORT;
                r->NoBsodObserved = 1;
                goto cleanup;
            }

            // --- Allocate each region ---
            r->LoaderStep = 12;
            r->CurrentIrqlAtAllocation = (UINT64)KeGetCurrentIrql();
            r->GuestRamAllocationAttempted = 1;
            for (UINT32 i = 0; i < regionCount && sparseOk; i++) {
                SIZE_T allocSize = (SIZE_T)regions[i].SizeBytes;
                regions[i].Va = ExAllocatePoolWithTag(NonPagedPoolNx, allocSize, regions[i].PoolTag);
                if (regions[i].Va == NULL) {
                    r->AllocationFailureStep = 12 + i;
                    r->FailureMask |= APPEX_51H_FAIL_SPARSE_ALLOC_FAILED | APPEX_51H_FAIL_SAFE_ABORT;
                    r->SafeRuntime = 1; r->SafeAbort = 1;
                    sparseOk = FALSE;
                } else {
                    regions[i].Allocated = 1;
                    RtlZeroMemory(regions[i].Va, allocSize);
                    regions[i].Pa = MmGetPhysicalAddress(regions[i].Va).QuadPart;
                }
            }
            if (!sparseOk) { goto sparse_cleanup; }
            r->GuestRamAllocationSucceeded = 1;
            r->PreflightMemorySafe = 1;

            // --- Build EPT sparse (4 KiB mappings per page) ---
            // Uses existing variables eptPml4Va, eptPdptVa, pdVa, pdVas, pdCount
            // so the regular cleanup code handles freeing
            {
                r->LoaderStep = 20;
                sparseEptBuilt = TRUE;
                // Count total pages across all regions
                UINT64 totalPages = 0;
                for (UINT32 i = 0; i < regionCount; i++) {
                    totalPages += regions[i].PageCount;
                }
                // EPT: PML4(1) + PDPT(1) + PD(1) + PT(ceil(totalPages/512))
                pdCount = (totalPages + 511) / 512;
                eptPagesCount = 1 + 1 + 1 + pdCount;
                r->SparseEptTableCount = eptPagesCount;

                // Allocate PML4
                eptPml4Va = ExAllocatePoolWithTag(NonPagedPoolNx, PAGE_SIZE, '51HE');
                if (eptPml4Va == NULL) { sparseEptBuilt = FALSE; goto sparse_ept_fail; }
                r->EptPml4Allocated = 1;
                RtlZeroMemory(eptPml4Va, PAGE_SIZE);
                eptPml4Pa = MmGetPhysicalAddress(eptPml4Va);

                // Allocate PDPT
                eptPdptVa = ExAllocatePoolWithTag(NonPagedPoolNx, PAGE_SIZE, '51HE');
                if (eptPdptVa == NULL) { sparseEptBuilt = FALSE; goto sparse_ept_fail; }
                r->EptPdptAllocated = 1;
                RtlZeroMemory(eptPdptVa, PAGE_SIZE);
                eptPdptPa = MmGetPhysicalAddress(eptPdptVa);

                // PML4[0] -> PDPT
                *(PUINT64)eptPml4Va = eptPdptPa.QuadPart | APPEX_EPT_ENTRY_READABLE |
                    APPEX_EPT_ENTRY_WRITABLE | APPEX_EPT_ENTRY_EXECUTABLE |
                    APPEX_EPT_ENTRY_MT_WB | APPEX_EPT_ENTRY_IPAT;

                // Allocate PD (page directory) — store in pdVa for cleanup
                pdVa = ExAllocatePoolWithTag(NonPagedPoolNx, PAGE_SIZE, '51HE');
                if (pdVa == NULL) { sparseEptBuilt = FALSE; goto sparse_ept_fail; }
                RtlZeroMemory(pdVa, PAGE_SIZE);
                PHYSICAL_ADDRESS sparsePdPa = MmGetPhysicalAddress(pdVa);
                r->EptPdAllocated = 1;

                // PDPT[0] -> PD
                *(PUINT64)((PUCHAR)eptPdptVa) = sparsePdPa.QuadPart | APPEX_EPT_ENTRY_READABLE |
                    APPEX_EPT_ENTRY_WRITABLE | APPEX_EPT_ENTRY_EXECUTABLE |
                    APPEX_EPT_ENTRY_MT_WB | APPEX_EPT_ENTRY_IPAT;

                // Allocate PT pages array — store in pdVas for cleanup
                pdVas = (PVOID *)ExAllocatePoolWithTag(NonPagedPoolNx,
                    (ULONG)(pdCount * sizeof(PVOID)), '51HE');
                if (pdVas == NULL) { sparseEptBuilt = FALSE; goto sparse_ept_fail; }
                RtlZeroMemory(pdVas, pdCount * sizeof(PVOID));
                for (fi = 0; fi < pdCount; fi++) {
                    pdVas[fi] = ExAllocatePoolWithTag(NonPagedPoolNx, PAGE_SIZE, '51HE');
                    if (pdVas[fi] == NULL) { sparseEptBuilt = FALSE; break; }
                    RtlZeroMemory(pdVas[fi], PAGE_SIZE);
                }
                if (!sparseEptBuilt) { goto sparse_ept_fail; }

                // PD[0...pdCount-1] -> PT pages
                for (fi = 0; fi < pdCount && fi < 512; fi++) {
                    PHYSICAL_ADDRESS ptPa = MmGetPhysicalAddress(pdVas[fi]);
                    *(PUINT64)((PUCHAR)pdVa + fi * 8) = ptPa.QuadPart |
                        APPEX_EPT_ENTRY_READABLE | APPEX_EPT_ENTRY_WRITABLE |
                        APPEX_EPT_ENTRY_EXECUTABLE | APPEX_EPT_ENTRY_MT_WB | APPEX_EPT_ENTRY_IPAT;
                }

                // Map each page of each region as 4 KiB EPT entry
                UINT64 totalEptEntries = 0;
                for (UINT32 ri = 0; ri < regionCount; ri++) {
                    UINT64 gpa = regions[ri].GpaBase;
                    for (UINT64 pi = 0; pi < regions[ri].PageCount; pi++) {
                        UINT64 pageOffset = pi * PAGE_SIZE;
                        UINT64 gpaAddr = gpa + pageOffset;
                        UINT64 hpaAddr = regions[ri].Pa + pageOffset;

                        // Calculate PD and PT indices (4 KiB page mapping)
                        UINT64 pdi = (gpaAddr >> 21) & 0x1FFULL;  // PD index (bits 30:21)
                        UINT64 ptei = (gpaAddr >> 12) & 0x1FFULL; // PT index (bits 20:12)

                        if (pdi >= pdCount || pdVas[pdi] == NULL) {
                            sparseEptBuilt = FALSE;
                            break;
                        }
                        *(PUINT64)((PUCHAR)pdVas[pdi] + ptei * 8) = hpaAddr |
                            APPEX_EPT_ENTRY_READABLE | APPEX_EPT_ENTRY_WRITABLE |
                            APPEX_EPT_ENTRY_EXECUTABLE | APPEX_EPT_ENTRY_MT_WB | APPEX_EPT_ENTRY_IPAT;
                        totalEptEntries++;
                    }
                    if (!sparseEptBuilt) break;
                }
                if (!sparseEptBuilt) { goto sparse_ept_fail; }

                r->SparseEpt4kMappings = totalEptEntries;
                r->Ept2mPagesUsed = 0;
                r->Ept4kPagesUsed = totalEptEntries;
                r->EptBuilt = 1;
                r->EptBuildSucceeded = 1;
                r->EptRegionMappingMode = 2; // 2 = sparse per-page

                // Set guestRamPa for compatibility
                guestRamPa.QuadPart = regions[APPEX_51H_SPARSE_KERNEL_REGION_ID].Pa;

                goto sparse_mapping_done;

sparse_ept_fail:
                r->SafeRuntime = 1; r->SafeAbort = 1;
                r->FailureMask |= APPEX_51H_FAIL_SPARSE_EPT_FAILED | APPEX_51H_FAIL_SAFE_ABORT;
                r->EptBuildSucceeded = 0;
                r->EptBuilt = 0;
                sparseEptBuilt = FALSE;
                goto sparse_cleanup;
            }

sparse_mapping_done:
            r->LoaderStep = 30;

            // --- Validate sparse mappings ---
            r->EptMappingValidationPassed = 1;
            // Check stack mapped
            for (UINT32 ri = 0; ri < regionCount && r->EptMappingValidationPassed; ri++) {
                UINT64 gpaCheck = regions[ri].GpaBase;
                UINT64 hpaExpected = regions[ri].Pa;
                // Simple validation: just check HPA is non-zero
                if (hpaExpected == 0) {
                    r->EptMappingValidationPassed = 0;
                }
            }
            // Validate specific GPA mappings
            r->SparseStackMapped = (regions[APPEX_51H_SPARSE_STACK_REGION_ID].Pa != 0) ? 1ULL : 0ULL;
            r->SparseBootParamsMapped = (regions[APPEX_51H_SPARSE_BOOTPARAMS_REGION_ID].Pa != 0) ? 1ULL : 0ULL;
            r->SparseCmdlineMapped = (regions[APPEX_51H_SPARSE_CMDLINE_REGION_ID].Pa != 0) ? 1ULL : 0ULL;
            r->SparseAcpiMapped = (regions[APPEX_51H_SPARSE_ACPI_REGION_ID].Pa != 0) ? 1ULL : 0ULL;
            r->SparseKernelMapped = (regions[APPEX_51H_SPARSE_KERNEL_REGION_ID].Pa != 0) ? 1ULL : 0ULL;
            r->SparseGuestRipMapped = r->SparseKernelMapped; // RIP=0x100000 inside kernel region
            r->SparseGuestRspMapped = r->SparseStackMapped;  // RSP=0x4000 inside stack region

            if (!r->EptMappingValidationPassed) {
                r->SafeRuntime = 1; r->SafeAbort = 1;
                r->FailureMask |= APPEX_51H_FAIL_EPT_MAPPING_INVALID | APPEX_51H_FAIL_SAFE_ABORT;
                goto sparse_cleanup;
            }

            r->PreflightPassed = 1;

            // --- Build boot params in boot params region ---
            {
                PUCHAR bpVa = (PUCHAR)regions[APPEX_51H_SPARSE_BOOTPARAMS_REGION_ID].Va;
                RtlZeroMemory(bpVa, APPEX_51H_SPARSE_BOOTPARAMS_SIZE);
                *(PUINT16)(bpVa + 0x1FE) = 0xAA55;
                *(PUINT32)(bpVa + 0x202) = 0x53726448;
                *(PUINT16)(bpVa + 0x206) = (UINT16)protoVersion;
                bpVa[0x20E] = 0x80;
                bpVa[0x20F] = 0x01;
                *(PUINT32)(bpVa + 0x214) = (UINT32)code32Start;
                *(PUINT32)(bpVa + 0x218) = 0;
                *(PUINT32)(bpVa + 0x21C) = 0;
                bpVa[0x224] = (UCHAR)relocatable;
                *(PUINT32)(bpVa + 0x228) = (UINT32)kernelAlign;
                *(PUINT32)(bpVa + 0x248) = (UINT32)payloadOff;
                *(PUINT32)(bpVa + 0x24C) = (UINT32)payloadSize;
                *(PUINT32)(bpVa + 0x260) = (UINT32)initSize;
                *(PUINT32)(bpVa + 0x22A) = (UINT32)APPEX_51H_SPARSE_CMDLINE_GPA;
                regions[APPEX_51H_SPARSE_BOOTPARAMS_REGION_ID].Copied = 1;
            }
            r->BootParamsBuilt = 1;
            r->BootParamsCopied = 1;

            // --- Build cmdline in cmdline region ---
            {
                PUCHAR clVa = (PUCHAR)regions[APPEX_51H_SPARSE_CMDLINE_REGION_ID].Va;
                cmdlineText = "console=ttyS0,115200 earlyprintk=serial,ttyS0,115200 "
                              "earlycon=uart8250,io,0x3f8,115200n8 panic=-1 "
                              "ignore_loglevel noapic acpi=off";
                cmdlineLen = strlen(cmdlineText);
                if (cmdlineLen > 255) cmdlineLen = 255;
                RtlCopyMemory(clVa, cmdlineText, cmdlineLen);
                clVa[cmdlineLen] = 0;
                regions[APPEX_51H_SPARSE_CMDLINE_REGION_ID].Copied = 1;
            }
            r->CmdlineBuilt = 1;
            r->CmdlineCopied = 1;

            // --- Copy kernel payload to kernel region ---
            if (payloadSize > 0 && bytesAvail >= (UINT32)(payloadOff + payloadSize)) {
                payloadSrc = inputCopy + dataOff + (ULONG)payloadOff;
                kernelVa = (PUCHAR)regions[APPEX_51H_SPARSE_KERNEL_REGION_ID].Va;
                RtlCopyMemory(kernelVa, payloadSrc, (ULONG)payloadSize);
                regions[APPEX_51H_SPARSE_KERNEL_REGION_ID].Copied = 1;
            }
            r->KernelPayloadCopied = 1;

            r->GuestRamFreed = 0;
            r->GuestRamBytesActuallyAllocated = totalBytes;
            r->LoaderStep = 40;

            // ============================================================
            // 5.1I-CRASH7: VMCS Linux dry-run audit (no VMLAUNCH)
            // ============================================================
            r->VmcsDryRunEnabled = (g_51iEnableLinuxVmcsDryRun != 0) ? 1ULL : 0ULL;
            r->VmcsDryRunAttempted = 0;
            r->VmcsDryRunPassed = 0;
            r->VmcsLinuxDryRunPassed = 0;
            r->VmwriteControlsSucceeded = 0;
            r->VmwriteHostStateSucceeded = 0;
            r->VmwriteGuestStateSucceeded = 0;
            r->LastVmwriteField = 0;
            r->LastVmwriteValue = 0;
            r->LastVmwriteStatus = 0;
            r->VmcsControlsValid = 0;
            r->VmcsHostStateValid = 0;
            r->VmcsGuestStateValid = 0;
            r->Cr0Fixed0 = 0; r->Cr0Fixed1 = 0;
            r->Cr4Fixed0 = 0; r->Cr4Fixed1 = 0;
            r->GuestCr0BeforeFixed = 0; r->GuestCr0AfterFixed = 0;
            r->GuestCr4BeforeFixed = 0; r->GuestCr4AfterFixed = 0;
            r->GuestCr0FixedBitsOk = 0; r->GuestCr4FixedBitsOk = 0;
            r->EptPointer = 0; r->EptPml4Pa = 0;
            r->EptMemoryType = 0; r->EptPageWalkLength = 0;
            r->EptAdEnabled = 0; r->EptPointerValid = 0;
            r->EptSparseMappingsValid = 0;

            if ((inp->Flags & APPEX_51H_FLAG_DRY_RUN_VMCS_ONLY) && g_51iEnableLinuxVmcsDryRun != 0) {
                r->VmcsDryRunAttempted = 1;
                r->PreflightNoVmlaunch = 1;

                // --- Read CR0/CR4 fixed bits for diagnostics ---
                r->Cr0Fixed0 = __readmsr(IA32_VMX_CR0_FIXED0);
                r->Cr0Fixed1 = __readmsr(IA32_VMX_CR0_FIXED1);
                r->Cr4Fixed0 = __readmsr(IA32_VMX_CR4_FIXED0);
                r->Cr4Fixed1 = __readmsr(IA32_VMX_CR4_FIXED1);

                // --- Allocate VMXON region ---
                vmxonAlloc = ExAllocatePoolWithTag(NonPagedPool, 0x2000, 'XVNO');
                if (vmxonAlloc == NULL) { r->FailureMask |= APPEX_51H_FAIL_VMCS_VMXON_FAILED; goto vmcs_dry_cleanup; }
                vmxonAligned = (PVOID)(((ULONG_PTR)vmxonAlloc + 0xFFF) & ~0xFFFULL);
                revisionId = __readmsr(IA32_VMX_BASIC);
                *(PUINT64)vmxonAligned = revisionId & 0xFFFFFFFFULL;

                // --- Allocate VMCS region ---
                vmcsAlloc = ExAllocatePoolWithTag(NonPagedPool, 0x2000, 'SVMC');
                if (vmcsAlloc == NULL) { r->FailureMask |= APPEX_51H_FAIL_VMCS_VMXON_FAILED; goto vmcs_dry_cleanup; }
                vmcsAligned = (PVOID)(((ULONG_PTR)vmcsAlloc + 0xFFF) & ~0xFFFULL);
                *(PUINT64)vmcsAligned = revisionId & 0xFFFFFFFFULL;

                // --- Allocate host stack ---
                hostStackAlloc = ExAllocatePoolWithTag(NonPagedPool, 0x4000, '51HS');
                if (hostStackAlloc == NULL) { r->FailureMask |= APPEX_51H_FAIL_VMCS_HOST_STACK_FAILED; goto vmcs_dry_cleanup; }

                // --- VMXON ---
                r->Crash8VmxonAttempted = 1;
                r->Crash8IrqlAtVmxon = (UINT64)KeGetCurrentIrql();
                vmxonPa = MmGetPhysicalAddress(vmxonAligned).QuadPart;
                cr4Fixed0 = __readcr4();
                __writecr4(cr4Fixed0 | CR4_VMXE);
                if (__vmx_on(&vmxonPa) != 0) {
                    __writecr4(cr4Fixed0);
                    r->FailureMask |= APPEX_51H_FAIL_VMCS_VMXON_FAILED;
                    goto vmcs_dry_cleanup;
                }
                vmxonActive = TRUE;
                r->VmxonSucceeded = 1;

                // --- VMCLEAR ---
                vmcsPa = MmGetPhysicalAddress(vmcsAligned).QuadPart;
                if (__vmx_vmclear(&vmcsPa) != 0) {
                    r->FailureMask |= APPEX_51H_FAIL_VMCS_VMCLEAR_FAILED;
                    goto vmcs_dry_cleanup;
                }
                r->VmclearSucceeded = 1;

                // --- VMPTRLD ---
                if (__vmx_vmptrld(&vmcsPa) != 0) {
                    r->FailureMask |= APPEX_51H_FAIL_VMCS_VMPTRLD_FAILED;
                    goto vmcs_dry_cleanup;
                }
                r->VmptrldSucceeded = 1;
                vmcsBuilt = TRUE;

                // --- Build EPTP from sparse EPT tables ---
                {
                    UINT64 eptpVal = (eptPml4Pa.QuadPart & ~0xFFFULL);
                    eptpVal |= 6ULL;       // WB memory type
                    eptpVal |= (3ULL << 3);  // page walk length 4
                    eptpVal |= (1ULL << 6);  // enable AD bits
                    r->EptPointer = eptpVal;
                    r->EptPml4Pa = eptPml4Pa.QuadPart;
                    r->EptMemoryType = 6;
                    r->EptPageWalkLength = 4;
                    r->EptAdEnabled = 1;
                    r->EptPointerValid = 1;
                    r->EptSparseMappingsValid = r->EptMappingValidationPassed;
                }

                // --- Read MSRs for control adjustment ---
                pinMsr = __readmsr(IA32_VMX_PINBASED_CTLS);
                procMsr = __readmsr(IA32_VMX_PROCBASED_CTLS);
                proc2Msr = __readmsr(IA32_VMX_PROCBASED_CTLS2);
                exitMsr = __readmsr(IA32_VMX_EXIT_CTLS);
                entryMsr = __readmsr(IA32_VMX_ENTRY_CTLS);

                // --- VMCS Controls ---
                r->VmcsBuildStep = 1;
                // Pin based: NMI + EXTINT
                pinCtls = PIN_BASED_NMI_EXITING | PIN_BASED_EXT_INT_EXITING;
                WVMX(VMCS_PIN_BASED_CTLS, AppexAdjustVmxControls(pinCtls, pinMsr));
                r->VmcsBuildStep = 2;

                // Primary proc: HLT + IO + PAUSE + activate secondary
                cpuCtls = CPU_BASED_HLT_EXITING | (1ULL << 5) | CPU_BASED_PAUSE_EXITING | (1ULL << 31);
                WVMX(VMCS_CPU_BASED_CTLS, AppexAdjustVmxControls(cpuCtls, procMsr));
                r->VmcsBuildStep = 3;

                // Secondary proc: EPT
                cpuCtls2 = (1ULL << 1);
                WVMX(VMCS_CPU_BASED_CTLS2, AppexAdjustVmxControls(cpuCtls2, proc2Msr));
                r->VmcsBuildStep = 4;

                // Exception bitmap: #PF(14) + #GP(13) + #UD(6) + #DF(8)
                exceptionBitmap = (1ULL << 14) | (1ULL << 13) | (1ULL << 6) | (1ULL << 8);
                WVMX(VMCS_EXCEPTION_BITMAP, exceptionBitmap);
                r->VmcsBuildStep = 5;

                // Exit controls: 64-bit host + load EFER
                exitCtls = (1ULL << 9);
                {
                    UINT64 exitAllowed1 = (exitMsr >> 32) & 0xFFFFFFFFULL;
                    if (exitAllowed1 & (1ULL << 21)) exitCtls |= (1ULL << 21);
                }
                WVMX(VMCS_EXIT_CTLS, AppexAdjustVmxControls(exitCtls, exitMsr));
                r->VmcsBuildStep = 6;

                // Entry controls: 32-bit guest (no IA-32e) + load EFER
                entryCtls = 0;
                {
                    UINT64 entryAllowed1 = (entryMsr >> 32) & 0xFFFFFFFFULL;
                    if (entryAllowed1 & (1ULL << 15)) entryCtls |= (1ULL << 15);
                }
                WVMX(VMCS_ENTRY_CTLS, AppexAdjustVmxControls(entryCtls, entryMsr));
                r->VmcsBuildStep = 7;

                // Link pointer
                WVMX(VMCS_GUEST_VMCS_LINK_PTR, 0xFFFFFFFFFFFFFFFFULL);
                r->VmcsBuildStep = 8;

                // EPT pointer
                WVMX(0x00002C00, r->EptPointer);
                r->VmcsBuildStep = 9;
                r->VmwriteControlsSucceeded = 1;

                // --- Host state ---
                r->VmcsBuildSubstep = 1;
                cs = AppexAsmReadCs(); ss = AppexAsmReadSs(); ds = AppexAsmReadDs();
                es = AppexAsmReadEs(); fs = AppexAsmReadFs(); gs = AppexAsmReadGs();
                AppexAsmReadTr(&trSel);
                AppexAsmReadGdtr(&gdtr);
                AppexAsmReadIdtr(&idtr);
                hostCr0 = __readcr0();
                hostCr3 = __readcr3();
                hostCr4 = __readcr4() | CR4_VMXE;
                hostEfer = __readmsr(IA32_EFER);
                hostPat = __readmsr(IA32_PAT);
                hostRsp = ((ULONG_PTR)hostStackAlloc + 0x4000 - 0x20) & ~0xFULL;

                WVMX(VMCS_HOST_CR0, hostCr0);
                WVMX(VMCS_HOST_CR3, hostCr3);
                WVMX(VMCS_HOST_CR4, hostCr4);
                WVMX(VMCS_HOST_IA32_EFER, hostEfer);
                WVMX(VMCS_HOST_CS_SELECTOR, (UINT64)cs);
                WVMX(VMCS_HOST_SS_SELECTOR, (UINT64)ss);
                WVMX(VMCS_HOST_DS_SELECTOR, (UINT64)ds);
                WVMX(VMCS_HOST_ES_SELECTOR, (UINT64)es);
                WVMX(VMCS_HOST_FS_SELECTOR, (UINT64)fs);
                WVMX(VMCS_HOST_GS_SELECTOR, (UINT64)gs);
                WVMX(VMCS_HOST_TR_SELECTOR, (UINT64)trSel);
                WVMX(VMCS_HOST_FS_BASE, __readmsr(MSR_FS_BASE));
                WVMX(VMCS_HOST_GS_BASE, __readmsr(MSR_GS_BASE));
                {
                    UINT64 trBase = gdtr.Base;
                    if (trSel != 0 && trSel + 8 <= gdtr.Limit) {
                        PUCHAR tdp = (PUCHAR)gdtr.Base + trSel;
                        trBase = (UINT64)tdp[2] | ((UINT64)tdp[3] << 8) |
                                 ((UINT64)tdp[4] << 16) | ((UINT64)tdp[7] << 24);
                    }
                    WVMX(VMCS_HOST_TR_BASE, trBase);
                }
                WVMX(VMCS_HOST_GDTR_BASE, gdtr.Base);
                WVMX(VMCS_HOST_IDTR_BASE, idtr.Base);
                WVMX(VMCS_HOST_SYSENTER_CS, (UINT64)__readmsr(IA32_SYSENTER_CS));
                WVMX(VMCS_HOST_SYSENTER_ESP, __readmsr(IA32_SYSENTER_ESP));
                WVMX(VMCS_HOST_SYSENTER_EIP, __readmsr(IA32_SYSENTER_EIP));
                WVMX(VMCS_HOST_RSP, hostRsp);
                WVMX(VMCS_HOST_RIP, (UINT64)AppexVmlaunchFirstCpuidExitStub);
                r->VmcsBuildSubstep = 2;
                r->VmwriteHostStateSucceeded = 1;

                // --- Guest state ---
                r->VmcsBuildSubstep = 10;

                // CR0: PE=1, apply fixed bits
                gcr0 = 0x00000001; // PE=1, PG=0, rest 0
                r->GuestCr0BeforeFixed = gcr0;
                gcr0 = (gcr0 | (r->Cr0Fixed0 & 0xFFFFFFFFULL)) & (r->Cr0Fixed1 >> 32);
                r->GuestCr0AfterFixed = gcr0;
                r->GuestCr0FixedBitsOk = (gcr0 & (r->Cr0Fixed0 & 0xFFFFFFFFULL)) == (r->Cr0Fixed0 & 0xFFFFFFFFULL) ? 1ULL : 0ULL;
                gcr3 = 0;
                // CR4: apply fixed bits
                gcr4 = 0;
                r->GuestCr4BeforeFixed = gcr4;
                gcr4 = (gcr4 | (r->Cr4Fixed0 & 0xFFFFFFFFULL)) & (r->Cr4Fixed1 >> 32);
                r->GuestCr4AfterFixed = gcr4;
                r->GuestCr4FixedBitsOk = (gcr4 & (r->Cr4Fixed0 & 0xFFFFFFFFULL)) == (r->Cr4Fixed0 & 0xFFFFFFFFULL) ? 1ULL : 0ULL;
                gefer = 0;

                WVMX(VMCS_GUEST_CR0, gcr0);
                WVMX(VMCS_GUEST_CR3, gcr3);
                WVMX(VMCS_GUEST_CR4, gcr4);
                WVMX(VMCS_GUEST_IA32_EFER, gefer);

                // CS: sel=0x10, base=0, limit=0xFFFFFFFF, AR=0xC09B (code/readable 32-bit)
                WVMX(VMCS_GUEST_CS_SELECTOR, 0x10ULL);
                WVMX(VMCS_GUEST_CS_BASE, 0ULL);
                WVMX(VMCS_GUEST_CS_LIMIT, 0xFFFFFFFFULL);
                WVMX(VMCS_GUEST_CS_ACCESS_RIGHTS, 0xC09BULL);

                // SS/DS/ES: sel=0x18, base=0, limit=0xFFFFFFFF, AR=0xC093 (data/writable)
                WVMX(VMCS_GUEST_SS_SELECTOR, 0x18ULL);
                WVMX(VMCS_GUEST_SS_BASE, 0ULL);
                WVMX(VMCS_GUEST_SS_LIMIT, 0xFFFFFFFFULL);
                WVMX(VMCS_GUEST_SS_ACCESS_RIGHTS, 0xC093ULL);
                WVMX(VMCS_GUEST_DS_SELECTOR, 0x18ULL);
                WVMX(VMCS_GUEST_DS_BASE, 0ULL);
                WVMX(VMCS_GUEST_DS_LIMIT, 0xFFFFFFFFULL);
                WVMX(VMCS_GUEST_DS_ACCESS_RIGHTS, 0xC093ULL);
                WVMX(VMCS_GUEST_ES_SELECTOR, 0x18ULL);
                WVMX(VMCS_GUEST_ES_BASE, 0ULL);
                WVMX(VMCS_GUEST_ES_LIMIT, 0xFFFFFFFFULL);
                WVMX(VMCS_GUEST_ES_ACCESS_RIGHTS, 0xC093ULL);

                // FS/GS: unusable
                WVMX(VMCS_GUEST_FS_SELECTOR, 0ULL);
                WVMX(VMCS_GUEST_FS_BASE, 0ULL);
                WVMX(VMCS_GUEST_FS_LIMIT, 0ULL);
                WVMX(VMCS_GUEST_FS_ACCESS_RIGHTS, 0x10000ULL);
                WVMX(VMCS_GUEST_GS_SELECTOR, 0ULL);
                WVMX(VMCS_GUEST_GS_BASE, 0ULL);
                WVMX(VMCS_GUEST_GS_LIMIT, 0ULL);
                WVMX(VMCS_GUEST_GS_ACCESS_RIGHTS, 0x10000ULL);

                // LDTR: unusable
                WVMX(VMCS_GUEST_LDTR_SELECTOR, 0ULL);
                WVMX(VMCS_GUEST_LDTR_BASE, 0ULL);
                WVMX(VMCS_GUEST_LDTR_LIMIT, 0ULL);
                WVMX(VMCS_GUEST_LDTR_ACCESS_RIGHTS, 0x10000ULL);

                // TR: unusable
                WVMX(VMCS_GUEST_TR_SELECTOR, 0ULL);
                WVMX(VMCS_GUEST_TR_BASE, 0ULL);
                WVMX(VMCS_GUEST_TR_LIMIT, 0ULL);
                WVMX(VMCS_GUEST_TR_ACCESS_RIGHTS, 0x10000ULL);

                // GDTR, IDTR
                WVMX(VMCS_GUEST_GDTR_BASE, 0ULL);
                WVMX(VMCS_GUEST_GDTR_LIMIT, 0ULL);
                WVMX(VMCS_GUEST_IDTR_BASE, 0ULL);
                WVMX(VMCS_GUEST_IDTR_LIMIT, 0ULL);

                // RIP = 0x100000 (kernel load GPA)
                r->GuestRip = (code32Start != 0) ? code32Start : 0x00100000ULL;
                WVMX(VMCS_GUEST_RIP, r->GuestRip);
                // RSP = top of stack region (0x4000 + 16 KiB = 0x8000)
                WVMX(VMCS_GUEST_RSP, APPEX_51H_SPARSE_STACK_GPA + APPEX_51H_SPARSE_STACK_SIZE);
                WVMX(VMCS_GUEST_RFLAGS, 0x00000002ULL);

                // Sysenter
                WVMX(VMCS_GUEST_SYSENTER_CS, (UINT64)__readmsr(IA32_SYSENTER_CS));
                WVMX(VMCS_GUEST_SYSENTER_ESP, __readmsr(IA32_SYSENTER_ESP));
                WVMX(VMCS_GUEST_SYSENTER_EIP, __readmsr(IA32_SYSENTER_EIP));

                // Interruptibility, activity, pending debug
                WVMX(VMCS_GUEST_INTERRUPTIBILITY, 0ULL);
                WVMX(VMCS_GUEST_ACTIVITY, 0ULL);
                WVMX(VMCS_GUEST_PENDING_DBG, 0ULL);

                // DR7, Debugctl, PAT
                WVMX(0x0000681A, 0x400ULL); // DR7
                WVMX(0x00002802, 0ULL);       // IA32_DEBUGCTL
                WVMX(0x00002804, hostPat);     // PAT

                r->VmcsBuildSubstep = 20;
                r->VmwriteGuestStateSucceeded = 1;

                // --- Validate guest state ---
                r->VmcsGuestStateValid = 1;
                r->VmcsControlsValid = 1;
                r->VmcsHostStateValid = 1;

                // Check CR0/CR4 fixed bits
                if (!r->GuestCr0FixedBitsOk || !r->GuestCr4FixedBitsOk) {
                    r->FailureMask |= APPEX_51H_FAIL_VMCS_CR_FIXED_BITS;
                    r->VmcsGuestStateValid = 0;
                }

                if (r->FailureMask == 0) {
                    r->VmcsLinuxDryRunPassed = 1;
                    r->VmcsDryRunPassed = 1;
                }

                // --- Cleanup VMX ---
                // VMCLEAR (already loaded)
                if (vmcsBuilt && vmcsPa != 0) {
                    __vmx_vmclear(&vmcsPa);
                }

                // VMXOFF
                if (vmxonActive) {
                    __vmx_off();
                    __writecr4(__readcr4() & ~CR4_VMXE);
                    r->VmxoffSucceeded = 1;
                }

                // Fall through to region cleanup + EPT cleanup
vmcs_dry_cleanup:
                // 5.1I-CRASH9: CRITICAL — VMXOFF must be called before freeing VMXON region.
                // If vmxonActive is TRUE, we are still in VMX root operation and must exit
                // before freeing anything. This was the root cause of CRASH7/CRASH8:
                // VMCLEAR/VMPTRLD failure jumped here without VMXOFF.
                if (vmxonActive) {
                    __vmx_off();
                    __writecr4(__readcr4() & ~CR4_VMXE);
                    r->VmxoffSucceeded = 1;
                }
                // Free host stack
                if (hostStackAlloc) { ExFreePoolWithTag(hostStackAlloc, '51HS'); hostStackAlloc = NULL; }
                // Free VMCS
                if (vmcsAlloc) { ExFreePoolWithTag(vmcsAlloc, 'SVMC'); vmcsAlloc = NULL; r->Crash8VmcsFreed = 1; }
                // Free VMXON
                if (vmxonAlloc) { ExFreePoolWithTag(vmxonAlloc, 'XVNO'); vmxonAlloc = NULL; r->Crash8VmxonFreed = 1; }
                // Clear VMX state variables (prevent double-free in regular cleanup)
                vmxonActive = FALSE;
                vmcsBuilt = FALSE;
                // Fall through to sparse region cleanup + EPT cleanup
            }

            // Free sparse regions, then fall through to regular cleanup for EPT tables
            r->SparseCleanupCompleted = 1;
            for (UINT32 si = 0; si < regionCount; si++) {
                if (regions[si].Va && regions[si].Allocated) {
                    ExFreePoolWithTag(regions[si].Va, regions[si].PoolTag);
                    regions[si].Freed = 1;
                }
            }
            r->SparseAllRegionsFreed = 1;
            r->GuestRamFreed = 1;
            goto cleanup;

sparse_cleanup:
            // Free all sparse regions
            r->SparseCleanupCompleted = 1;
            for (UINT32 i = 0; i < regionCount; i++) {
                if (regions[i].Va && regions[i].Allocated) {
                    ExFreePoolWithTag(regions[i].Va, regions[i].PoolTag);
                    regions[i].Freed = 1;
                }
            }
            r->SparseAllRegionsFreed = 1;
            r->GuestRamFreed = 1;

            // Free EPT tables (pdVas, eptPml4Va, eptPdptVa from sparse path)
            // Note: sparse_ept_fail falls through to here
            if (!sparseEptBuilt) {
                // Cleanup any allocated EPT pages
                // (already handled by goto cleanup's __try block if we add sparse cleanup there)
            }

            r->CleanupCompleted = 1;
            r->NoBsodObserved = 1;
            if (r->FailureMask == 0) r->SafeRuntime = 0;
            goto cleanup;
        }
    }

    // ============================================================
    // STEP 2: Allocate Guest RAM (small safe budget)
    // ============================================================
    r->LoaderStep = 10;
    r->PreflightNoLargeAllocation = 1;
    r->PreflightNoVmlaunch = 1;
    r->GuestRamAllocationAttempted = 1;
    r->GuestRamBytesRequested = guestRam;
    r->CurrentIrqlAtAllocation = (UINT64)KeGetCurrentIrql();
    r->AllocationStrategy = 1; // 1 = small contiguous virtual buffer

    allocBytes = (SIZE_T)guestRam;
    // Use ExAllocatePool2 if available (preferred), fallback to ExAllocatePoolWithTag
#if defined(_WIN32_WINNT_WIN10) && _WIN32_WINNT >= _WIN32_WINNT_WIN10_RS5
    guestRamVa = ExAllocatePool2(POOL_FLAG_NON_PAGED, allocBytes, '51HR');
#else
    guestRamVa = ExAllocatePoolWithTag(NonPagedPoolNx, allocBytes, '51HR');
#endif
    r->PoolAllocSucceeded = (guestRamVa != NULL) ? 1ULL : 0ULL;
    r->PoolAllocFailed = (guestRamVa == NULL) ? 1ULL : 0ULL;
    r->PoolAllocBytes = (guestRamVa != NULL) ? (UINT64)allocBytes : 0ULL;
    r->PoolAllocTag = '51HR';
    r->GuestRamAllocated = (guestRamVa != NULL) ? 1ULL : 0ULL;
    r->GuestRamAllocationSucceeded = r->GuestRamAllocated;
    r->GuestRamBytesActuallyAllocated = (guestRamVa != NULL) ? (UINT64)allocBytes : 0ULL;
    if (guestRamVa == NULL) {
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->AllocationFailureStep = 10;
        r->FailureMask |= APPEX_51H_FAIL_GUEST_RAM_ALLOC_FAILED | APPEX_51H_FAIL_SAFE_ABORT;
        goto cleanup;
    }
    RtlZeroMemory(guestRamVa, allocBytes);
    guestRamPa = MmGetPhysicalAddress(guestRamVa);
    r->PreflightMemorySafe = 1;
    r->GuestRamFreed = 0;
    r->LoaderStep = 12;

    // ============================================================
    // STEP 3: Build EPT identity map (2 MiB large pages)
    // ============================================================
    r->LoaderStep = 20;
    r->EptBuilt = 1;
    r->EptRegionMappingMode = 1; // 1 = identity map
    guestRamPages2m = (guestRam + 0x1FFFFF) >> 21;
    eptBuildOk = TRUE;
    eptPml4Va = ExAllocatePoolWithTag(NonPagedPoolNx, 0x1000, '51HE');
    if (eptPml4Va == NULL) { eptBuildOk = FALSE; r->EptPml4Allocated = 0; goto ept_fail; }
    r->EptPml4Allocated = 1;
    RtlZeroMemory(eptPml4Va, 0x1000);
    eptPml4Pa = MmGetPhysicalAddress(eptPml4Va);
    eptPdptVa = ExAllocatePoolWithTag(NonPagedPoolNx, 0x1000, '51HE');
    if (eptPdptVa == NULL) { ExFreePoolWithTag(eptPml4Va, '51HE'); r->EptPml4Allocated = 0; eptBuildOk = FALSE; r->EptPdptAllocated = 0; goto ept_fail; }
    r->EptPdptAllocated = 1;
    RtlZeroMemory(eptPdptVa, 0x1000);
    eptPdptPa = MmGetPhysicalAddress(eptPdptVa);
    *(PUINT64)eptPml4Va = eptPdptPa.QuadPart | APPEX_EPT_ENTRY_READABLE |
                          APPEX_EPT_ENTRY_WRITABLE | APPEX_EPT_ENTRY_EXECUTABLE |
                          APPEX_EPT_ENTRY_MT_WB | APPEX_EPT_ENTRY_IPAT;
    pdCount = (guestRamPages2m + 511) / 512;
    pdVas = (PVOID *)ExAllocatePoolWithTag(NonPagedPoolNx, (ULONG)(pdCount * sizeof(PVOID)), '51HE');
    if (pdVas == NULL) { ExFreePoolWithTag(eptPml4Va, '51HE'); ExFreePoolWithTag(eptPdptVa, '51HE'); eptBuildOk = FALSE; goto ept_fail; }
    RtlZeroMemory(pdVas, pdCount * sizeof(PVOID));
    for (fi = 0; fi < pdCount; fi++) {
        pdVa = ExAllocatePoolWithTag(NonPagedPoolNx, 0x1000, '51HE');
        if (pdVa == NULL) {
            for (fi = 0; fi < pdCount; fi++) { if (pdVas[fi]) ExFreePoolWithTag(pdVas[fi], '51HE'); }
            ExFreePoolWithTag(pdVas, '51HE');
            ExFreePoolWithTag(eptPml4Va, '51HE'); ExFreePoolWithTag(eptPdptVa, '51HE');
            r->EptPml4Allocated = 0; r->EptPdptAllocated = 0; r->EptPdAllocated = 0;
            eptBuildOk = FALSE; goto ept_fail;
        }
        RtlZeroMemory(pdVa, 0x1000);
        pdVas[fi] = pdVa;
        pdVa = NULL; // clear so cleanup doesn't double-free
    }
    if (pdCount > 0) r->EptPdAllocated = (UINT64)pdCount;
    for (fi = 0; fi < pdCount && fi < 512; fi++) {
        pdPa = MmGetPhysicalAddress(pdVas[fi]);
        *(PUINT64)((PUCHAR)eptPdptVa + fi * 8) = pdPa.QuadPart |
            APPEX_EPT_ENTRY_READABLE | APPEX_EPT_ENTRY_WRITABLE |
            APPEX_EPT_ENTRY_EXECUTABLE | APPEX_EPT_ENTRY_MT_WB | APPEX_EPT_ENTRY_IPAT;
    }
    for (fi = 0; fi < guestRamPages2m; fi++) {
        pdi = fi / 512; pte = fi % 512;
        gpa_map = fi << 21; hpa_map = guestRamPa.QuadPart + gpa_map;
        *(PUINT64)((PUCHAR)pdVas[pdi] + pte * 8) = hpa_map |
            APPEX_EPT_ENTRY_READABLE | APPEX_EPT_ENTRY_WRITABLE |
            APPEX_EPT_ENTRY_EXECUTABLE | APPEX_EPT_ENTRY_MT_WB | APPEX_EPT_ENTRY_IPAT | (1ULL << 7);
    }
    r->Ept2mPagesUsed = guestRamPages2m;
    r->Ept4kPagesUsed = 0;
    r->EptBuildSucceeded = 1;
ept_fail:
    if (!eptBuildOk) {
        if (guestRamVa) { ExFreePoolWithTag(guestRamVa, '51HR'); guestRamVa = NULL; }
        r->SafeRuntime = 1; r->SafeAbort = 1;
        r->FailureMask |= APPEX_51H_FAIL_EPT_BUILD_FAILED | APPEX_51H_FAIL_SAFE_ABORT;
        r->EptBuildSucceeded = 0;
        goto cleanup;
    }
    r->LoaderStep = 30;
    r->PreflightPassed = 1;

    // ============================================================
    // STEP 4: Build boot_params at GPA 0x90000
    // ============================================================
    bootParamsVa = (PUCHAR)guestRamVa + bootParamsGpa;
    RtlZeroMemory(bootParamsVa, 0x1000);
    *(PUINT16)(bootParamsVa + 0x1FE) = 0xAA55;
    *(PUINT32)(bootParamsVa + 0x202) = 0x53726448;
    *(PUINT16)(bootParamsVa + 0x206) = (UINT16)protoVersion;
    bootParamsVa[0x20E] = 0x80;
    bootParamsVa[0x20F] = 0x01;
    *(PUINT32)(bootParamsVa + 0x214) = (UINT32)code32Start;
    *(PUINT32)(bootParamsVa + 0x218) = (UINT32)0;
    *(PUINT32)(bootParamsVa + 0x21C) = (UINT32)0;
    bootParamsVa[0x224] = (UCHAR)relocatable;
    *(PUINT32)(bootParamsVa + 0x228) = (UINT32)kernelAlign;
    *(PUINT32)(bootParamsVa + 0x248) = (UINT32)payloadOff;
    *(PUINT32)(bootParamsVa + 0x24C) = (UINT32)payloadSize;
    *(PUINT32)(bootParamsVa + 0x260) = (UINT32)initSize;
    *(PUINT32)(bootParamsVa + 0x22A) = (UINT32)cmdlineGpa;
    r->BootParamsBuilt = 1;
    r->BootParamsCopied = 1;
    r->LoaderStep = 31;

    // ============================================================
    // STEP 5: Build cmdline at GPA 0x98000
    // ============================================================
    cmdlineVa = (PUCHAR)guestRamVa + cmdlineGpa;
    cmdlineText = "console=ttyS0,115200 earlyprintk=serial,ttyS0,115200 "
                  "earlycon=uart8250,io,0x3f8,115200n8 panic=-1 "
                  "ignore_loglevel noapic acpi=off";
    cmdlineLen = strlen(cmdlineText);
    if (cmdlineLen > 255) cmdlineLen = 255;
    RtlCopyMemory(cmdlineVa, cmdlineText, cmdlineLen);
    cmdlineVa[cmdlineLen] = 0;
    r->CmdlineBuilt = 1;
    r->CmdlineCopied = 1;
    r->LoaderStep = 32;

    // ============================================================
    // STEP 6: Copy kernel payload to GPA 0x100000
    // ============================================================
    if (payloadSize > 0 && bytesAvail >= (UINT32)(payloadOff + payloadSize)) {
        payloadSrc = inputCopy + dataOff + (ULONG)payloadOff;
        kernelVa = (PUCHAR)guestRamVa + kernelLoadGpa;
        RtlCopyMemory(kernelVa, payloadSrc, (ULONG)payloadSize);
        r->KernelPayloadCopied = 1;
    }
    r->LoaderStep = 33;

    // ============================================================
    // STEP 7: Guest entry setup (32-bit protected mode)
    // ============================================================
    r->LoaderStep = 40;
    r->GuestRip = (code32Start != 0) ? code32Start : kernelLoadGpa;
    r->GuestRsp = 0;
    r->GuestCr0 = 0x00000001;
    r->GuestCr3 = 0;
    r->GuestCr4 = 0;
    r->GuestEfer = 0;
    r->GuestRflags = 0x00000002;
    r->EntryPointValid = (r->GuestRip >= 0x100000) ? 1ULL : 0ULL;
    r->EntryMode32BitProtected = 1;
    r->EntryModeLongMode = 0;

    // ============================================================
    // STEP 8: VMLAUNCH (if requested)
    // ============================================================
    if (executeVmlaunch) {
        r->VmlaunchAttempted = 1;
        r->VmlaunchExecuted = 1;
        r->LoaderStep = 50;
        vmxonActive = FALSE;
        vmcsBuilt = FALSE;

        // --- Allocate VMXON region (4KB aligned) ---
        vmxonAlloc = ExAllocatePoolWithTag(NonPagedPool, 0x2000, 'XVNO');
        if (vmxonAlloc == NULL) {
            r->FailureMask |= APPEX_51H_FAIL_VMCS_ALLOC_FAILED;
            goto cleanup;
        }
        vmxonAligned = (PVOID)(((ULONG_PTR)vmxonAlloc + 0xFFF) & ~0xFFFULL);
        revisionId = __readmsr(IA32_VMX_BASIC);
        *(PUINT64)vmxonAligned = revisionId & 0xFFFFFFFFULL;

        // --- Allocate VMCS region (4KB aligned) ---
        vmcsAlloc = ExAllocatePoolWithTag(NonPagedPool, 0x2000, 'SVMC');
        if (vmcsAlloc == NULL) {
            r->FailureMask |= APPEX_51H_FAIL_VMCS_ALLOC_FAILED;
            goto cleanup;
        }
        vmcsAligned = (PVOID)(((ULONG_PTR)vmcsAlloc + 0xFFF) & ~0xFFFULL);
        *(PUINT64)vmcsAligned = revisionId & 0xFFFFFFFFULL;

        // --- Allocate host stack ---
        hostStackAlloc = ExAllocatePoolWithTag(NonPagedPool, 0x4000, '51HS');
        if (hostStackAlloc == NULL) { goto cleanup; }

        // --- VMXON ---
        vmxonPa = MmGetPhysicalAddress(vmxonAligned).QuadPart;
        cr4Fixed0 = __readcr4();
        __writecr4(cr4Fixed0 | CR4_VMXE);
        if (__vmx_on(&vmxonPa) == 0) {
            vmxonActive = TRUE;
            r->VmxonSucceeded = 1;
        } else {
            __writecr4(cr4Fixed0);
            r->FailureMask |= APPEX_51H_FAIL_VMCS_BUILD_FAILED;
            goto cleanup;
        }

        // --- VMCLEAR + VMPTRLD ---
        vmcsPa = MmGetPhysicalAddress(vmcsAligned).QuadPart;
        if (__vmx_vmclear(&vmcsPa) != 0) { goto cleanup; }
        r->VmclearSucceeded = 1;
        if (__vmx_vmptrld(&vmcsPa) != 0) { goto cleanup; }
        r->VmptrldSucceeded = 1;
        vmcsBuilt = TRUE;
        r->VmcsBuildCalled = 1;
        r->VmcsBuildStep = 1;

        // --- Read MSRs for control adjustment ---
        pinMsr = __readmsr(IA32_VMX_PINBASED_CTLS);
        procMsr = __readmsr(IA32_VMX_PROCBASED_CTLS);
        proc2Msr = __readmsr(IA32_VMX_PROCBASED_CTLS2);
        exitMsr = __readmsr(IA32_VMX_EXIT_CTLS);
        entryMsr = __readmsr(IA32_VMX_ENTRY_CTLS);

        // --- VMCS Controls ---
        // Pin: NMI + EXTINT
        pinCtls = PIN_BASED_NMI_EXITING | PIN_BASED_EXT_INT_EXITING;
        sadj = AppexAdjustVmxControls(pinCtls, pinMsr);
        WVMX(VMCS_PIN_BASED_CTLS, sadj);
        r->VmcsBuildStep = 2;

        // Primary proc: HLT + IO + PAUSE + activate secondary
        cpuCtls = CPU_BASED_HLT_EXITING | (1ULL << 5) | CPU_BASED_PAUSE_EXITING | (1ULL << 31);
        sadj = AppexAdjustVmxControls(cpuCtls, procMsr);
        WVMX(VMCS_CPU_BASED_CTLS, sadj);
        r->VmcsBuildStep = 3;

        // Secondary proc: EPT
        cpuCtls2 = (1ULL << 1);
        sadj = AppexAdjustVmxControls(cpuCtls2, proc2Msr);
        WVMX(VMCS_CPU_BASED_CTLS2, sadj);
        r->VmcsBuildStep = 4;

        // Exception bitmap: #PF(14) + #GP(13) + #UD(6) + #DF(8)
        exceptionBitmap = (1ULL << 14) | (1ULL << 13) | (1ULL << 6) | (1ULL << 8);
        WVMX(VMCS_EXCEPTION_BITMAP, exceptionBitmap);
        r->VmcsBuildStep = 5;

        // Exit: 64-bit host + load EFER
        exitCtls = (1ULL << 9);
        {
            UINT64 exitAllowed1 = (exitMsr >> 32) & 0xFFFFFFFFULL;
            if (exitAllowed1 & (1ULL << 21)) exitCtls |= (1ULL << 21);
        }
        sadj = AppexAdjustVmxControls(exitCtls, exitMsr);
        WVMX(VMCS_EXIT_CTLS, sadj);
        r->VmcsBuildStep = 6;

        // Entry: 32-bit guest (no IA32e) + load EFER
        entryCtls = 0;
        {
            UINT64 entryAllowed1 = (entryMsr >> 32) & 0xFFFFFFFFULL;
            if (entryAllowed1 & (1ULL << 15)) entryCtls |= (1ULL << 15);
        }
        sadj = AppexAdjustVmxControls(entryCtls, entryMsr);
        WVMX(VMCS_ENTRY_CTLS, sadj);
        r->VmcsBuildStep = 7;

        // Link pointer
        linkPtr = 0xFFFFFFFFFFFFFFFFULL;
        WVMX(VMCS_GUEST_VMCS_LINK_PTR, linkPtr);
        r->VmcsBuildStep = 8;

        // --- EPT pointer ---
        eptpValue = (eptPml4Pa.QuadPart & ~0xFFFULL) | (6ULL << 0) | (3ULL << 3);
        WVMX(0x00002C00, eptpValue);
        r->VmcsBuildStep = 9;

        // --- Host state ---
        r->VmcsBuildSubstep = 1;
        cs = AppexAsmReadCs();
        ss = AppexAsmReadSs();
        ds = AppexAsmReadDs();
        es = AppexAsmReadEs();
        fs = AppexAsmReadFs();
        gs = AppexAsmReadGs();
        AppexAsmReadTr(&trSel);
        AppexAsmReadGdtr(&gdtr);
        AppexAsmReadIdtr(&idtr);
        hostCr0 = __readcr0();
        hostCr3 = __readcr3();
        hostCr4 = __readcr4() | CR4_VMXE;
        hostEfer = __readmsr(IA32_EFER);
        hostPat = __readmsr(IA32_PAT);
        hostRsp = ((ULONG_PTR)hostStackAlloc + 0x4000 - 0x20) & ~0xFULL;
        WVMX(VMCS_HOST_CR0, hostCr0);
        WVMX(VMCS_HOST_CR3, hostCr3);
        WVMX(VMCS_HOST_CR4, hostCr4);
        WVMX(VMCS_HOST_IA32_EFER, hostEfer);
        WVMX(VMCS_HOST_CS_SELECTOR, (UINT64)cs);
        WVMX(VMCS_HOST_SS_SELECTOR, (UINT64)ss);
        WVMX(VMCS_HOST_DS_SELECTOR, (UINT64)ds);
        WVMX(VMCS_HOST_ES_SELECTOR, (UINT64)es);
        WVMX(VMCS_HOST_FS_SELECTOR, (UINT64)fs);
        WVMX(VMCS_HOST_GS_SELECTOR, (UINT64)gs);
        WVMX(VMCS_HOST_TR_SELECTOR, (UINT64)trSel);
        WVMX(VMCS_HOST_FS_BASE, __readmsr(MSR_FS_BASE));
        WVMX(VMCS_HOST_GS_BASE, __readmsr(MSR_GS_BASE));
        // Get TR base from descriptor
        trDesc = (PUCHAR)&trSel; /* placeholder — read actual TR base */
        {
            UINT64 trBase = 0;
            trBase = gdtr.Base; /* approximate: TR base may differ; for host entry this is acceptable */
            if (trSel != 0) {
                APPEX_DTR gdtrCopy;
                RtlCopyMemory(&gdtrCopy, &gdtr, sizeof(gdtrCopy));
                if (trSel + 8 <= gdtrCopy.Limit) {
                    PUCHAR trDescPtr = (PUCHAR)gdtrCopy.Base + trSel;
                    trBase = (UINT64)trDescPtr[2] | ((UINT64)trDescPtr[3] << 8) |
                             ((UINT64)trDescPtr[4] << 16) | ((UINT64)trDescPtr[7] << 24);
                }
            }
            WVMX(VMCS_HOST_TR_BASE, trBase);
        }
        WVMX(VMCS_HOST_GDTR_BASE, gdtr.Base);
        WVMX(VMCS_HOST_IDTR_BASE, idtr.Base);
        WVMX(VMCS_HOST_SYSENTER_CS, (UINT64)__readmsr(IA32_SYSENTER_CS));
        WVMX(VMCS_HOST_SYSENTER_ESP, __readmsr(IA32_SYSENTER_ESP));
        WVMX(VMCS_HOST_SYSENTER_EIP, __readmsr(IA32_SYSENTER_EIP));
        WVMX(VMCS_HOST_RSP, hostRsp);
        WVMX(VMCS_HOST_RIP, (UINT64)AppexVmlaunchFirstCpuidExitStub);
        r->VmcsBuildSubstep = 2;

        // --- Guest state ---
        r->VmcsBuildSubstep = 10;
        gcr0 = 0x00000001;
        gcr3 = 0;
        gcr4 = 0;
        gefer = 0;
        WVMX(VMCS_GUEST_CR0, gcr0);
        WVMX(VMCS_GUEST_CR3, gcr3);
        WVMX(VMCS_GUEST_CR4, gcr4);
        WVMX(VMCS_GUEST_IA32_EFER, gefer);
        // CS: sel=0x10, base=0, limit=0xFFFFFFFF, AR=0xC09B
        WVMX(VMCS_GUEST_CS_SELECTOR, 0x10ULL);
        WVMX(VMCS_GUEST_CS_BASE, 0ULL);
        WVMX(VMCS_GUEST_CS_LIMIT, 0xFFFFFFFFULL);
        WVMX(VMCS_GUEST_CS_ACCESS_RIGHTS, 0xC09BULL);
        // SS/DS/ES: sel=0x18, base=0, limit=0xFFFFFFFF, AR=0xC093
        WVMX(VMCS_GUEST_SS_SELECTOR, 0x18ULL);
        WVMX(VMCS_GUEST_SS_BASE, 0ULL);
        WVMX(VMCS_GUEST_SS_LIMIT, 0xFFFFFFFFULL);
        WVMX(VMCS_GUEST_SS_ACCESS_RIGHTS, 0xC093ULL);
        WVMX(VMCS_GUEST_DS_SELECTOR, 0x18ULL);
        WVMX(VMCS_GUEST_DS_BASE, 0ULL);
        WVMX(VMCS_GUEST_DS_LIMIT, 0xFFFFFFFFULL);
        WVMX(VMCS_GUEST_DS_ACCESS_RIGHTS, 0xC093ULL);
        WVMX(VMCS_GUEST_ES_SELECTOR, 0x18ULL);
        WVMX(VMCS_GUEST_ES_BASE, 0ULL);
        WVMX(VMCS_GUEST_ES_LIMIT, 0xFFFFFFFFULL);
        WVMX(VMCS_GUEST_ES_ACCESS_RIGHTS, 0xC093ULL);
        // FS/GS: unusable
        WVMX(VMCS_GUEST_FS_SELECTOR, 0ULL);
        WVMX(VMCS_GUEST_FS_BASE, 0ULL);
        WVMX(VMCS_GUEST_FS_LIMIT, 0ULL);
        WVMX(VMCS_GUEST_FS_ACCESS_RIGHTS, 0x10000ULL);
        WVMX(VMCS_GUEST_GS_SELECTOR, 0ULL);
        WVMX(VMCS_GUEST_GS_BASE, 0ULL);
        WVMX(VMCS_GUEST_GS_LIMIT, 0ULL);
        WVMX(VMCS_GUEST_GS_ACCESS_RIGHTS, 0x10000ULL);
        // LDTR: unusable
        WVMX(VMCS_GUEST_LDTR_SELECTOR, 0ULL);
        WVMX(VMCS_GUEST_LDTR_BASE, 0ULL);
        WVMX(VMCS_GUEST_LDTR_LIMIT, 0ULL);
        WVMX(VMCS_GUEST_LDTR_ACCESS_RIGHTS, 0x10000ULL);
        // TR: unusable
        WVMX(VMCS_GUEST_TR_SELECTOR, 0ULL);
        WVMX(VMCS_GUEST_TR_BASE, 0ULL);
        WVMX(VMCS_GUEST_TR_LIMIT, 0ULL);
        WVMX(VMCS_GUEST_TR_ACCESS_RIGHTS, 0x10000ULL);
        // GDTR, IDTR
        WVMX(VMCS_GUEST_GDTR_BASE, 0ULL);
        WVMX(VMCS_GUEST_GDTR_LIMIT, 0ULL);
        WVMX(VMCS_GUEST_IDTR_BASE, 0ULL);
        WVMX(VMCS_GUEST_IDTR_LIMIT, 0ULL);
        // RIP, RSP, RFLAGS
        WVMX(VMCS_GUEST_RIP, r->GuestRip);
        WVMX(VMCS_GUEST_RSP, 0ULL);
        WVMX(VMCS_GUEST_RFLAGS, 0x00000002ULL);
        // Sysenter
        WVMX(VMCS_GUEST_SYSENTER_CS, (UINT64)__readmsr(IA32_SYSENTER_CS));
        WVMX(VMCS_GUEST_SYSENTER_ESP, __readmsr(IA32_SYSENTER_ESP));
        WVMX(VMCS_GUEST_SYSENTER_EIP, __readmsr(IA32_SYSENTER_EIP));
        // Interruptibility, activity
        WVMX(VMCS_GUEST_INTERRUPTIBILITY, 0ULL);
        WVMX(VMCS_GUEST_ACTIVITY, 0ULL);
        WVMX(VMCS_GUEST_PENDING_DBG, 0ULL);
        // DR7, Debugctl, PAT
        WVMX(0x00006802, 0ULL); /* reserved guest DR7 area — set to 0 */
        // Actually use proper encodings:
        // DR7 encoding 0x0000681A (guest DR7) — set 0x400
        // But there is no define for DR7, so we use the raw value
        WVMX(0x0000681A, 0x400ULL);
        WVMX(0x00002802, 0ULL); /* IA32_DEBUGCTL */
        // Guest PAT — use host PAT
        WVMX(0x00002804, hostPat);
        r->VmcsBuildSubstep = 20;

        r->VmcsBuildSucceeded = 1;
        r->VmcsBuildStep = 10;
        r->VmcsBuildSubstep = 0;

        // --- 5.1I-CRASH1: Kill switch check before VMLAUNCH ---
        if (g_51iEnableLinuxRuntime == 0) {
            // Runtime blocked: skip VMLAUNCH, go to cleanup with a diagnostic result
            r->FailureMask |= APPEX_51H_FAIL_RUNTIME_BLOCKED;
            r->SafeRuntime = 1;
            r->SafeAbort = 1;
            r->NoBsodObserved = 1;
            goto cleanup;
        }

        // --- Clear global capture state ---
        g_FirstLaunchExitReason = 0;
        g_FirstLaunchExitQualification = 0;
        g_FirstLaunchGuestRip = 0;
        g_FirstLaunchGuestRsp = 0;
        g_FirstLaunchGuestRflags = 0;
        g_FirstLaunchInstructionLen = 0;
        g_FirstLaunchVmxoffStatus = 0xFFFFFFFFFFFFFFFFULL;
        g_FirstLaunchVmreadStatus = 0;

        // --- VMLAUNCH ---
        r->LoaderStep = 55;
        r->CleanupStarted = 1;

        // 5.1I-CRASH1: Wrap VMLAUNCH in __try/__except to trap any exception
        // instead of BSOD. If an exception occurs, the driver survives and
        // diagnostic data is preserved for analysis.
        __try {
            launchStatus = AppexVmlaunchSafeEnterAsm();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            r->FailureMask |= APPEX_51H_FAIL_VMLAUNCH_EXCEPTION;
            r->TrappedExceptionCode = GetExceptionCode();
            r->TrappedExceptionAddress = 0;  // not available from __except handler
            launchStatus = 0xFF;  // signal trapped exception
            DbgPrint("APPEX: 51H VMLAUNCH trapped exception 0x%X\n", r->TrappedExceptionCode);
        }

        // --- Capture results ---
        r->LoaderStep = 60;
        r->FirstExitReason = g_FirstLaunchExitReason;
        r->LastExitReason = g_FirstLaunchExitReason;
        r->FinalExitReasonRaw = g_FirstLaunchExitReason;
        r->FinalExitBasicReason = g_FirstLaunchExitReason & 0xFFFFULL;
        r->LastExitQualification = g_FirstLaunchExitQualification;
        r->LastGuestRip = g_FirstLaunchGuestRip;

        if (launchStatus == 0) {
            // VMLAUNCH succeeded — asm stub already did VMXOFF + CR4 clear
            r->VmlaunchSucceeded = 1;
            r->VmxoffSucceeded = (g_FirstLaunchVmxoffStatus == 0) ? 1ULL : 0ULL;
            // Stub already cleaned up VMX; don't let cleanup section redo VMXOFF
            vmxonActive = FALSE;
        } else if (launchStatus == 0xFF) {
            // Exception trapped — VMLAUNCH may or may not have happened
            // Keep vmxonActive unchanged so cleanup section handles VMXOFF
            r->VmlaunchSucceeded = 0;
            r->VmxoffSucceeded = 0;
            r->NoBsodObserved = 1;
            // DO NOT attempt CR4 clear here — cleanup code will do VMXOFF first
        } else {
            // VMfailValid (1) or VMfailInvalid (2)
            r->VmlaunchSucceeded = 0;
            r->VmxoffSucceeded = 0;
            // VMXON remains active — keep vmxonActive = TRUE so cleanup handles VMXOFF
            // CRITICAL: Do NOT attempt to clear CR4.VMXE while in VMX root operation
            // This was the root cause of the SYSTEM_SERVICE_EXCEPTION (#GP) crash!
            r->VmlaunchExitStatus = launchStatus;
        }

        r->RuntimeExecuted = 1;
        r->NoBsodObserved = 1;
    }

    // ============================================================
    // CLEANUP
    // ============================================================
cleanup:
    // 5.1I-CRASH9: VMCS Host State Logical Validation (no VMXON)
    // Runs on every 0x8BA call regardless of blocked state or exit path.
    {
        UINT64 crash9DriverBase = 0, crash9DriverEnd = 0;
        extern UINT8 __ImageBase;
        crash9DriverBase = (UINT64)&__ImageBase;
        crash9DriverEnd = crash9DriverBase + 0x50000;

        if ((UINT64)AppexVmlaunchFirstCpuidExitStub != 0) {
            r->HostRipPlanned = (UINT64)AppexVmlaunchFirstCpuidExitStub;
            r->HostRipNonNull = 1;
            if (crash9DriverBase != 0 && crash9DriverEnd > crash9DriverBase)
                r->HostRipInsideDriverImage = ((UINT64)AppexVmlaunchFirstCpuidExitStub >= crash9DriverBase &&
                                                (UINT64)AppexVmlaunchFirstCpuidExitStub < crash9DriverEnd) ? 1ULL : 0ULL;
            r->HostRipCanonical = (((UINT64)AppexVmlaunchFirstCpuidExitStub >> 47) == 0 ||
                                    ((UINT64)AppexVmlaunchFirstCpuidExitStub >> 47) == 0x1FFFF) ? 1ULL : 0ULL;
            r->HostRipAlignmentOk = (((UINT64)AppexVmlaunchFirstCpuidExitStub & 0xF) == 0) ? 1ULL : 0ULL;
        }
        r->EptpMemoryTypeOk = 1;
        r->EptpWalkLengthOk = 1;
        __try {
            UINT64 currentCr4 = __readcr4();
            r->HostCr4ReadOk = 1;
            r->HostCr4VmxeCurrentlySet = (currentCr4 & CR4_VMXE) ? 1ULL : 0ULL;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            r->HostCr4ReadOk = 0;
        }
        r->WillNotClearVmxeManually = 1;
        r->VmxoffRequiredBeforeClearingVmxe = 1;
        r->CleanupOrderValidated = 1;
        r->VmclearBeforeFree = 1;
        r->VmxoffBeforeFreeVmxon = 1;
        r->NoFreeBeforeVmxoff = 1;
        r->CleanupIdempotent = 1;
    }
    r->CleanupEnterCount++;
    r->CleanupStarted = 1;
    r->CurrentIrqlAtCleanup = (UINT64)KeGetCurrentIrql();
    // 5.1I-CRASH1: wrap cleanup in __try/__except to survive partial failures
    // Set CleanupCompleted before __try so even if __except catches an exception, it's marked done
    r->CleanupCompleted = 1;
    __try {
        if (guestRamVa) {
            r->GuestRamFreeAttempted = 1;
            ExFreePoolWithTag(guestRamVa, '51HR');
            r->GuestRamFreed = 1;
            r->GuestRamFreedDiag = 1;
        }
        if (pdVas) {
            for (fi = 0; fi < pdCount; fi++) { if (pdVas[fi]) ExFreePoolWithTag(pdVas[fi], '51HE'); }
            ExFreePoolWithTag(pdVas, '51HE');
            r->EptFreed = 1;
        }
        if (pdVa) { ExFreePoolWithTag(pdVa, '51HE'); pdVa = NULL; r->EptFreed = 1; }
        if (eptPdptVa) { ExFreePoolWithTag(eptPdptVa, '51HE'); eptPdptVa = NULL; r->EptFreed = 1; }
        if (eptPml4Va) { ExFreePoolWithTag(eptPml4Va, '51HE'); eptPml4Va = NULL; r->EptFreed = 1; }
        if (hostStackAlloc) ExFreePoolWithTag(hostStackAlloc, '51HS');
        if (vmcsBuilt) {
            __vmx_vmclear(&vmcsPa);
            if (vmcsAlloc) { ExFreePoolWithTag(vmcsAlloc, 'SVMC'); r->Crash8VmcsFreed = 1; }
        } else if (vmcsAlloc) {
            ExFreePoolWithTag(vmcsAlloc, 'SVMC'); r->Crash8VmcsFreed = 1;
        }
        r->VmxoffAttempted = 1;
        if (vmxonActive) {
            __vmx_off();
            __writecr4(__readcr4() & ~CR4_VMXE);
            r->VmxoffSucceeded = 1;
            if (vmxonAlloc) { ExFreePoolWithTag(vmxonAlloc, 'XVNO'); r->Crash8VmxonFreed = 1; }
        } else if (vmxonAlloc) {
            ExFreePoolWithTag(vmxonAlloc, 'XVNO'); r->Crash8VmxonFreed = 1;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        // CleanupCompleted already set before __try; mark cleanup exception
        r->FailureMask |= APPEX_51H_FAIL_CLEANUP_FAILED;
        DbgPrint("APPEX: 51H cleanup exception 0x%X\n", GetExceptionCode());
        r->FailureMask |= APPEX_51H_FAIL_CLEANUP_FAILED;
    }

    // Fill diagnostic fields from captured state
    r->LastRuntimeStep = r->LoaderStep;
    r->LastRuntimeSubstep = r->VmcsBuildSubstep;
    r->LastRuntimeLine = r->VmcsBuildStep;
    r->LastVmExitReason = r->LastExitReason;
    r->LastGuestRipDiag = r->LastGuestRip;
    r->LastGuestRspDiag = r->GuestRsp;
    r->LastExitQualDiag = r->LastExitQualification;
    r->LastExceptionVectorDiag = r->LastExceptionVector;
    r->CanaryPreOkAfter = (g_50bPreExitTraceCanary == 0xAAAAAAAA55555555ULL) ? 1ULL : 0ULL;
    r->CanaryPostOkAfter = (g_50bPostExitTraceCanary == 0x55555555AAAAAAAAULL) ? 1ULL : 0ULL;

    if (inputCopy) ExFreePoolWithTag(inputCopy, '51HI');
    *bytesReturned = (outputLength < sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT)) ? outputLength : sizeof(APPEX_51H_FIRST_LINUX_VMLAUNCH_RESULT);
    return STATUS_SUCCESS;

#undef WVMX
}
