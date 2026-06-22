#pragma once

#include "appex_device.h"

// Fase 4.6E: Clean VM-exit context — explicit per-vCPU register save area.
// The ASM stub saves general-purpose registers here before calling the C
// dispatch handler, avoiding fragile global breadcrumb dependencies.
typedef struct _APPEX_VMEXIT_CONTEXT {
    // General-purpose registers (pushed by stub, in order)
    UINT64 Rax;
    UINT64 Rbx;
    UINT64 Rcx;
    UINT64 Rdx;
    UINT64 Rsi;
    UINT64 Rdi;
    UINT64 Rbp;
    UINT64 R8;
    UINT64 R9;
    UINT64 R10;
    UINT64 R11;
    UINT64 R12;
    UINT64 R13;
    UINT64 R14;
    UINT64 R15;

    // VMCS exit information (read by stub via VMREAD)
    UINT64 ExitReason;
    UINT64 ExitQualification;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 GuestRflags;
    UINT64 InstructionLength;

    // Host return information
    UINT64 HostRspBeforeLaunch;
    UINT64 HostRspAfterExit;
    UINT64 ReturnStatus;           // 0=VM-exit, 1=VMfailValid, 2=VMfailInvalid
    UINT64 CpuIndex;
} APPEX_VMEXIT_CONTEXT;
typedef APPEX_VMEXIT_CONTEXT *PAPPEX_VMEXIT_CONTEXT;

#define APPEX_VMEXIT_CONTEXT_SIZE sizeof(APPEX_VMEXIT_CONTEXT)

// Per-VM-exit dispatch function type — called by the dispatcher based on
// ExitReason. Implementations receive the saved context and can read VMCS
// fields or modify guest state.
typedef NTSTATUS (*PAPPEX_VMEXIT_DISPATCH)(
    PAPPEX_VMEXIT_CONTEXT Context,
    PVOID DispatchContext
);

// Maximum number of registered exit dispatch handlers
#define APPEX_MAX_VMEXIT_DISPATCH 64

// Fase 4.6E: VM-exit path plan query — no-launch audit of the new launch path.
typedef struct _APPEX_VMEXIT_PATH_PLAN {
    // Struct sizes for user-mode validation
    UINT32  ContextStructSize;     // sizeof(APPEX_VMEXIT_CONTEXT)
    UINT32  PlanStructSize;        // sizeof(APPEX_VMEXIT_PATH_PLAN)
    UINT32  MaxDispatchHandlers;

    // Addresses of the new clean path stubs (0 if not yet prepared)
    UINT64  LaunchEnterAsmAddr;    // AppexVmxLaunchEnterAsm
    UINT64  LaunchReturnAsmAddr;   // AppexVmxLaunchReturnAsm
    UINT64  NewExitStubAsmAddr;    // AppexVmExitNewStubAsm
    UINT64  ExitDispatchAddr;      // AppexVmExitDispatch

    // Addresses of existing (legacy) stubs — kept for compatibility
    UINT64  LegacyExitStubAddr;    // AppexVmexitStubAsm
    UINT64  LegacySafeStubAddr;    // AppexVmexitSafeStubAsm
    UINT64  LegacyStage0StubAddr;  // AppexVmexitStage0StubAsm
    UINT64  LegacyStage0AStubAddr; // AppexVmexitStage0ANoVmxoffStubAsm
    UINT64  LegacyStage0BStubAddr; // AppexVmexitStage0BVmxoffStubAsm
    UINT64  LegacyStage0CStubAddr; // AppexVmexitStage0CRestoreStateStubAsm
    UINT64  LegacyStage1StubAddr;  // AppexVmexitStage1ExitReasonStubAsm
    UINT64  LegacyStage2StubAddr;  // AppexVmexitStage2AdvanceRipStubAsm
    UINT64  LegacyLaunchEnterAddr; // AppexVmlaunchSafeEnterAsm
    UINT64  GuestCpuidCodeAddr;    // AppexGuestCpuidCodeAsm

    // Host stack / per-CPU state audit
    UINT64  PerCpuHostStackBase;   // First allocated host stack VA
    UINT32  PerCpuHostStackCount;  // Number of processors with host stack
    UINT32  AvailableProcessorCount;

    // Flags
    UINT64  Flags;

    // Async result buffer (legacy)
    UINT64  LegacyResultPtrAddr;   // Address of g_VmlaunchResultPtr
    UINT64  LegacyOrigRspAddr;     // Address of g_VmlaunchOrigRsp
    UINT64  LegacyContRipAddr;     // Address of g_VmlaunchContRip

    // New path planned addresses (future, 0 = not yet written)
    UINT64  PlannedNewStubAddr;
    UINT64  PlannedNewDispatchAddr;
    UINT64  PlannedTeardownAddr;
} APPEX_VMEXIT_PATH_PLAN;
typedef APPEX_VMEXIT_PATH_PLAN *PAPPEX_VMEXIT_PATH_PLAN;

// VM-exit path plan flags
#define APPEX_VMEXIT_PLAN_FLAG_NEW_EXIT_PATH_PREPARED   0x00000001ULL
#define APPEX_VMEXIT_PLAN_FLAG_USES_PER_CPU_VCPU_STATE  0x00000002ULL
#define APPEX_VMEXIT_PLAN_FLAG_USES_VMCS_PLAN           0x00000004ULL
#define APPEX_VMEXIT_PLAN_FLAG_USES_GLOBAL_BREADCRUMB   0x00000008ULL
#define APPEX_VMEXIT_PLAN_FLAG_NO_RUNTIME_EXECUTED      0x00000010ULL
#define APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0A_BLOCKED   0x00000020ULL
#define APPEX_VMEXIT_PLAN_FLAG_LEGACY_STAGE0B_BLOCKED   0x00000040ULL
#define APPEX_VMEXIT_PLAN_FLAG_LEGACY_VMLAUNCH_BLOCKED  0x00000080ULL
#define APPEX_VMEXIT_PLAN_FLAG_HAS_PER_CPU_HOST_STACK   0x00000100ULL
#define APPEX_VMEXIT_PLAN_FLAG_HAS_GUEST_CODE_REGION    0x00000200ULL
#define APPEX_VMEXIT_PLAN_FLAG_NEW_STUB_NEEDED          0x00000400ULL
#define APPEX_VMEXIT_PLAN_FLAG_NEW_DISPATCH_NEEDED      0x00000800ULL
#define APPEX_VMEXIT_PLAN_FLAG_NEW_TEARDOWN_NEEDED      0x00001000ULL

// Forward declarations for VM-exit path functions
NTSTATUS AppexQueryVmexitPathPlanNoLaunch(
    APPEX_DEVICE_EXTENSION* DevExt,
    PAPPEX_VMEXIT_PATH_PLAN Plan
);
