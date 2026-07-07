#pragma once

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int       APPEX_U32;
typedef unsigned long long APPEX_U64;
typedef long               APPEX_NTSTATUS_COMPAT;

#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_VERSION 1U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT_SIZE 372U

#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GATE_INITIAL 8U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_HOST_CR0 156U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GUEST_CR0_DESIRED 196U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_PLAN3C_BUILT 276U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_VMLAUNCH_ATTEMPTED 316U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_CLEANUP_COMPLETED 332U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_GATE_FINAL 340U
#define APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_OFF_STATUS 348U

#pragma pack(push, 4)

typedef struct _APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT {
    APPEX_U32 Version;
    APPEX_U32 Size;

    APPEX_U32 GateInitial;
    APPEX_U32 HardBlockInitial;

    APPEX_U32 CpuIndex;
    APPEX_U32 PassiveLevelObserved;
    APPEX_U32 AffinityPinned;

    APPEX_U32 VmxBasicValid;
    APPEX_U32 TrueControlsAvailable;
    APPEX_U32 SecondaryControlsAvailable;
    APPEX_U32 UnrestrictedGuestAvailable;

    APPEX_U64 MsrVmxBasic;
    APPEX_U64 MsrVmxPinbasedCtls;
    APPEX_U64 MsrVmxProcbasedCtls;
    APPEX_U64 MsrVmxExitCtls;
    APPEX_U64 MsrVmxEntryCtls;
    APPEX_U64 MsrVmxTruePinbasedCtls;
    APPEX_U64 MsrVmxTrueProcbasedCtls;
    APPEX_U64 MsrVmxTrueExitCtls;
    APPEX_U64 MsrVmxTrueEntryCtls;
    APPEX_U64 MsrVmxProcbasedCtls2;

    APPEX_U64 Cr0Fixed0;
    APPEX_U64 Cr0Fixed1;
    APPEX_U64 Cr4Fixed0;
    APPEX_U64 Cr4Fixed1;

    APPEX_U64 HostCr0;
    APPEX_U64 HostCr3;
    APPEX_U64 HostCr4;
    APPEX_U64 HostEfer;
    APPEX_U64 HostPat;

    APPEX_U64 GuestCr0Desired;
    APPEX_U64 GuestCr0Final;
    APPEX_U64 GuestCr3Final;
    APPEX_U64 GuestCr4Desired;
    APPEX_U64 GuestCr4Final;
    APPEX_U64 GuestEferFinal;
    APPEX_U64 GuestPatFinal;

    APPEX_U32 GuestCr0FixedOk;
    APPEX_U32 GuestCr4FixedOk;
    APPEX_U32 GuestProtectedPagingOk;
    APPEX_U32 GuestSegmentsPlanOk;
    APPEX_U32 GuestTssPlanOk;
    APPEX_U32 GuestControlsPlanOk;

    APPEX_U32 Plan3cBuilt;
    APPEX_U32 Plan3cValid;
    APPEX_U32 Plan3cFieldCount;
    APPEX_U32 Plan3cGuestFields;
    APPEX_U32 Plan3cHostFields;
    APPEX_U32 Plan3cControlFields;

    APPEX_U32 VmxonAttempted;
    APPEX_U32 VmxonSucceeded;
    APPEX_U32 VmxoffAttempted;
    APPEX_U32 VmxoffSucceeded;

    APPEX_U32 VmlaunchAttempted;
    APPEX_U32 VmresumeAttempted;
    APPEX_U32 VmreadAttempted;

    APPEX_U32 CleanupStarted;
    APPEX_U32 CleanupCompleted;
    APPEX_U32 ResourcesFreed;

    APPEX_U32 GateFinal;
    APPEX_U32 HardBlockFinal;

    APPEX_NTSTATUS_COMPAT Status;
    APPEX_U32 AbortReason;

    APPEX_U32 ExpectedStructSizeKernel;
    APPEX_U32 ExpectedStructSizeUser;
    APPEX_U32 AbiLayoutOk;
    APPEX_U32 Reserved0;
} APPEX_BOOTFAST_3C_RUNTIME_PREFLIGHT_RESULT;

#pragma pack(pop)

#ifdef __cplusplus
}
#endif
