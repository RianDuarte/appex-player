// APPEXPlayer - BOOTFAST offline VMX lifecycle contract
#pragma once

#if defined(_KERNEL_MODE) || defined(_NTDDK_)
#include <ntddk.h>
#else
#include <stdint.h>
#ifndef _Out_
#define _Out_
#endif
#ifndef _In_
#define _In_
#endif
#ifndef _Inout_
#define _Inout_
#endif
typedef void *PVOID;
typedef uint8_t BOOLEAN;
typedef int32_t NTSTATUS;
typedef uint16_t UINT16;
typedef uint32_t UINT32;
typedef uint64_t UINT64;
typedef uintptr_t ULONG_PTR;
typedef void VOID;
typedef struct _PHYSICAL_ADDRESS {
    int64_t QuadPart;
} PHYSICAL_ADDRESS;
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_BOOTFAST_VMX_MAGIC       0x4150504558424656ULL
#define APPEX_BOOTFAST_VMX_VERSION     1
#define APPEX_BOOTFAST_HOST_STACK_SIZE 0x8000
#define APPEX_BOOTFAST_GUEST_MEM_SIZE  0x4000

#define APPEX_BOOTFAST_ABORT_NONE              0
#define APPEX_BOOTFAST_ABORT_INVALID_INPUT     1
#define APPEX_BOOTFAST_ABORT_BAD_STATE         2
#define APPEX_BOOTFAST_ABORT_ALLOCATION_FAILED 3
#define APPEX_BOOTFAST_ABORT_GATE_CLOSED       4
#define APPEX_BOOTFAST_ABORT_HARDBLOCK_ACTIVE  5
#define APPEX_BOOTFAST_ABORT_NOT_PASSIVE       6
#define APPEX_BOOTFAST_ABORT_NOT_CPU0          7
#define APPEX_BOOTFAST_ABORT_VMXON_FAILED      8
#define APPEX_BOOTFAST_ABORT_VMCS_FAILED       9
#define APPEX_BOOTFAST_ABORT_VMLAUNCH_FAILED   10
#define APPEX_BOOTFAST_ABORT_UNEXPECTED_EXIT   11

#define APPEX_BOOTFAST_3A_VERSION       1
#define APPEX_BOOTFAST_3A_INPUT_MAGIC   0x4150505842463341ULL
#define APPEX_BOOTFAST_3A_ACK_MAGIC     0x3341564D584F4E21ULL

typedef struct _APPEX_BOOTFAST_VMX_REGION {
    PVOID Va;
    PHYSICAL_ADDRESS Pa;
    UINT32 Size;
    UINT32 RevisionId;
    UINT32 Valid;
} APPEX_BOOTFAST_VMX_REGION;

typedef struct _APPEX_BOOTFAST_HOST_STATE {
    UINT64 Cr0;
    UINT64 Cr3;
    UINT64 Cr4;
    UINT64 Rsp;
    UINT64 Rip;
    UINT16 Cs;
    UINT16 Ds;
    UINT16 Es;
    UINT16 Ss;
    UINT16 Fs;
    UINT16 Gs;
    UINT16 Tr;
    UINT64 GdtrBase;
    UINT16 GdtrLimit;
    UINT64 IdtrBase;
    UINT16 IdtrLimit;
    UINT64 SysenterCs;
    UINT64 SysenterEsp;
    UINT64 SysenterEip;
} APPEX_BOOTFAST_HOST_STATE;

typedef struct _APPEX_BOOTFAST_GUEST_STATE {
    UINT64 Cr0;
    UINT64 Cr3;
    UINT64 Cr4;
    UINT64 Rsp;
    UINT64 Rip;
    UINT64 Rflags;
    UINT16 Cs;
    UINT16 Ds;
    UINT16 Es;
    UINT16 Ss;
} APPEX_BOOTFAST_GUEST_STATE;

typedef struct _APPEX_BOOTFAST_VCPU {
    UINT64 Magic;
    UINT32 Version;
    UINT32 CpuIndex;
    UINT32 Initialized;

    APPEX_BOOTFAST_VMX_REGION Vmxon;
    APPEX_BOOTFAST_VMX_REGION Vmcs;

    APPEX_BOOTFAST_HOST_STATE Host;
    APPEX_BOOTFAST_GUEST_STATE Guest;

    PVOID HostStackVa;
    UINT32 HostStackSize;
    UINT64 HostRsp;

    PVOID GuestMemoryVa;
    PHYSICAL_ADDRESS GuestMemoryPa;
    UINT32 GuestMemorySize;

    UINT32 VmxonPrepared;
    UINT32 VmcsPrepared;
    UINT32 HostStatePrepared;
    UINT32 GuestStatePrepared;
    UINT32 ControlsPrepared;
    UINT32 ReadyForVmxon;
    UINT32 ReadyForVmcsSetup;
    UINT32 ReadyForVmlaunch;

    UINT32 VmxonAttempted;
    UINT32 VmlaunchAttempted;
    UINT32 VmresumeAttempted;
    UINT32 VmexitObserved;

    UINT32 CleanupStarted;
    UINT32 CleanupCompleted;
    UINT32 VmxoffDone;
    UINT32 ResourcesFreed;

    NTSTATUS LastStatus;
    UINT32 AbortReason;
} APPEX_BOOTFAST_VCPU;

typedef struct _APPEX_BOOTFAST_3A_INPUT {
    UINT32 Version;
    UINT32 Size;
    UINT64 Magic;
    UINT64 AckMagic;
    UINT32 EnableOnce;
    UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only;
    UINT32 RequireNoVmlaunch;
    UINT32 RequireNoVmresume;
    UINT32 RequireNoVmwrite;
} APPEX_BOOTFAST_3A_INPUT;

typedef APPEX_BOOTFAST_3A_INPUT *PAPPEX_BOOTFAST_3A_INPUT;

typedef struct _APPEX_BOOTFAST_3A_RESULT {
    UINT32 Version;
    UINT32 Size;

    UINT32 GateInitial;
    UINT32 HardBlockInitial;

    UINT32 CpuIndex;
    UINT32 PassiveLevelObserved;
    UINT32 AffinityPinned;

    UINT32 VmxonAttempted;
    UINT32 VmxonSucceeded;
    UINT32 VmxoffAttempted;
    UINT32 VmxoffSucceeded;

    UINT32 VmlaunchAttempted;
    UINT32 VmresumeAttempted;
    UINT32 VmwriteAttempted;
    UINT32 VmexitObserved;

    UINT32 CleanupStarted;
    UINT32 CleanupCompleted;
    UINT32 ResourcesFreed;

    UINT32 GateFinal;
    UINT32 HardBlockFinal;

    NTSTATUS Status;
    UINT32 AbortReason;
} APPEX_BOOTFAST_3A_RESULT;

typedef APPEX_BOOTFAST_3A_RESULT *PAPPEX_BOOTFAST_3A_RESULT;

NTSTATUS
AppexBootfastVcpuInitialize(
    _Out_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT32 CpuIndex
);

BOOLEAN
AppexBootfastVcpuValidate(
    _In_ const APPEX_BOOTFAST_VCPU* Vcpu
);

NTSTATUS
AppexBootfastPrepareVmxonRegionOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT32 RevisionId
);

NTSTATUS
AppexBootfastPrepareVmcsRegionOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT32 RevisionId
);

NTSTATUS
AppexBootfastPrepareHostStateOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu
);

NTSTATUS
AppexBootfastPrepareGuestStateOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT64 GuestRip,
    _In_ UINT64 GuestRsp
);

NTSTATUS
AppexBootfastPrepareControlsOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu
);

BOOLEAN
AppexBootfastIsReadyForVmxon(
    _In_ const APPEX_BOOTFAST_VCPU* Vcpu
);

BOOLEAN
AppexBootfastIsReadyForVmcsSetup(
    _In_ const APPEX_BOOTFAST_VCPU* Vcpu
);

BOOLEAN
AppexBootfastIsReadyForVmlaunch(
    _In_ const APPEX_BOOTFAST_VCPU* Vcpu
);

VOID
AppexBootfastVcpuAbort(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu,
    _In_ UINT32 AbortReason,
    _In_ NTSTATUS Status
);

VOID
AppexBootfastVcpuCleanupOffline(
    _Inout_ APPEX_BOOTFAST_VCPU* Vcpu
);

#if defined(_KERNEL_MODE) || defined(_NTDDK_)
NTSTATUS
AppexBootfast3aHandleIoctl(
    _In_opt_ const APPEX_BOOTFAST_3A_INPUT* Input,
    _In_ UINT32 InputLength,
    _Out_ APPEX_BOOTFAST_3A_RESULT* Result
);

NTSTATUS
AppexBootfast3aRunVmxonVmxoffOnce(
    _Out_ APPEX_BOOTFAST_3A_RESULT* Result
);
#endif

#define APPEX_BOOTFAST_3B2_VERSION       1
#define APPEX_BOOTFAST_3B2_INPUT_MAGIC   0x4150505842463342ULL
#define APPEX_BOOTFAST_3B2_ACK_MAGIC     0x3342324C41484C54ULL

typedef struct _APPEX_BOOTFAST_3B2_INPUT {
    UINT32 Version;
    UINT32 Size;
    UINT64 Magic;
    UINT64 AckMagic;
    UINT32 EnableOnce;
    UINT32 AcknowledgeRisk;
    UINT32 RequireCpu0Only;
    UINT32 RequireOneVmlaunch;
    UINT32 RequireOneHltExit;
    UINT32 RequireNoVmresume;
    UINT32 RequireNoLoop;
    UINT32 RequireNo4Hlt;
} APPEX_BOOTFAST_3B2_INPUT;

typedef APPEX_BOOTFAST_3B2_INPUT *PAPPEX_BOOTFAST_3B2_INPUT;

typedef struct _APPEX_BOOTFAST_3B2_RUNTIME_RESULT {
    UINT32 Version;
    UINT32 Size;
    UINT32 GateInitial;
    UINT32 HardBlockInitial;
    UINT32 CpuIndex;
    UINT32 PassiveLevelObserved;
    UINT32 AffinityPinned;
    UINT32 GuestContractValid;
    UINT32 VmcsPreflightValid;
    UINT32 HostVaRipRspBlocked;
    UINT32 HostStateReuseBlocked;
    UINT32 VmxonAttempted;
    UINT32 VmxonSucceeded;
    UINT32 VmcsAllocated;
    UINT32 VmclearAttempted;
    UINT32 VmclearSucceeded;
    UINT32 VmptrldAttempted;
    UINT32 VmptrldSucceeded;
    UINT32 GuestMemoryAllocated;
    UINT32 GuestGdtInstalled;
    UINT32 GuestTssInstalled;
    UINT32 Guest1HltInstalled;
    UINT32 VmwriteAttempted;
    UINT32 VmwriteSucceeded;
    UINT32 VmwriteFailedCount;
    UINT32 VmlaunchAttempted;
    UINT32 VmlaunchSucceeded;
    UINT32 VmexitObserved;
    UINT32 VmexitReason;
    UINT32 HltExitObserved;
    UINT32 VmresumeAttempted;
    UINT32 LoopEntered;
    UINT32 FourHltUsed;
    UINT32 VmxoffAttempted;
    UINT32 VmxoffSucceeded;
    UINT32 CleanupStarted;
    UINT32 CleanupCompleted;
    UINT32 ResourcesFreed;
    UINT32 GateFinal;
    UINT32 HardBlockFinal;
    NTSTATUS Status;
    UINT32 AbortReason;
    UINT64 VmInstructionError;
    UINT64 ExitQualification;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 GuestCr0;
    UINT64 GuestCr3;
    UINT64 GuestCr4;
    UINT64 GuestEfer;
    UINT64 Cr0Fixed0;
    UINT64 Cr0Fixed1;
    UINT64 Cr4Fixed0;
    UINT64 Cr4Fixed1;
    UINT64 GuestCr0Raw;
    UINT64 GuestCr0Fixed;
    UINT64 GuestCr4Raw;
    UINT64 GuestCr4Fixed;
    UINT32 GuestCsAccessRights;
    UINT32 GuestDsAccessRights;
    UINT32 GuestEsAccessRights;
    UINT32 GuestSsAccessRights;
    UINT32 GuestTrAccessRights;
    UINT32 GuestLdtrAccessRights;
    UINT64 GuestGdtrBase;
    UINT16 GuestGdtrLimit;
    UINT64 GuestIdtrBase;
    UINT16 GuestIdtrLimit;
    UINT32 GuestStateDiagValid;
    UINT32 GuestStateDiagBlockedReason;
} APPEX_BOOTFAST_3B2_RUNTIME_RESULT;

typedef APPEX_BOOTFAST_3B2_RUNTIME_RESULT *PAPPEX_BOOTFAST_3B2_RUNTIME_RESULT;

#if defined(_KERNEL_MODE) || defined(_NTDDK_)
NTSTATUS
AppexBootfast3b2HandleIoctl(
    _In_opt_ const APPEX_BOOTFAST_3B2_INPUT* Input,
    _In_ UINT32 InputLength,
    _Out_ APPEX_BOOTFAST_3B2_RUNTIME_RESULT* Result
);

NTSTATUS
AppexBootfast3b2RunVmlaunch1HltOnce(
    _Out_ APPEX_BOOTFAST_3B2_RUNTIME_RESULT* Result
);
#endif

#ifdef __cplusplus
}
#endif
