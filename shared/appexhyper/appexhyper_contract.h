#ifndef APPEXHYPER_CONTRACT_H
#define APPEXHYPER_CONTRACT_H

#ifndef ULONG
typedef unsigned long ULONG;
#endif

#ifndef ULONGLONG
typedef unsigned long long ULONGLONG;
#endif

#ifndef CHAR
typedef char CHAR;
#endif

#define APPEXHYPER_CONTRACT_MAGIC 'HCPA'
#define APPEXHYPER_CONTRACT_VERSION 1
#define APPEXHYPER_CONTRACT_ABI_VERSION 7

#define APPEXHYPER_DEVICE_NAME_W L"\\Device\\APPEXHyper"
#define APPEXHYPER_SYMBOLIC_LINK_W L"\\DosDevices\\APPEXHyper"
#define APPEXHYPER_USER_PATH_W L"\\\\.\\APPEXHyper"

#define APPEXHYPER_DRIVER_NAME_A "APPEXHyper"
#define APPEXHYPER_SERVICE_NAME_A "APPEXHyper"

#define APPEXHYPER_PHASE_NAME_A "BOOTFAST-VMCS-CLEAN-WRITE-CONTROLS-HOST-GUEST-HLT1"

#define APPEXHYPER_IOCTL_FUNC_BUILD_IDENTITY 0x900
#define APPEXHYPER_IOCTL_FUNC_PING 0x901
#define APPEXHYPER_IOCTL_FUNC_GET_VERSION 0x902
#define APPEXHYPER_IOCTL_FUNC_GET_STATUS 0x906
#define APPEXHYPER_IOCTL_FUNC_GET_SAFETY_FLAGS 0x907
#define APPEXHYPER_IOCTL_FUNC_GET_BUILD_INFO 0x908
#define APPEXHYPER_IOCTL_FUNC_GET_ABI_SUMMARY 0x909
#define APPEXHYPER_IOCTL_FUNC_GET_VMX_CAPABILITY 0x90A
#define APPEXHYPER_IOCTL_FUNC_VMXON_OFF_BLOCKED_CHECK 0x90B
#define APPEXHYPER_IOCTL_FUNC_VMXON_OFF_ENABLED_ONCE  0x90C
#define APPEXHYPER_IOCTL_FUNC_GET_VMX_MSR_CAPS        0x90D
#define APPEXHYPER_IOCTL_FUNC_VMCS_ALLOC_LOAD_ONCE        0x90E
#define APPEXHYPER_IOCTL_FUNC_VMCS_WRITE_HLT_STATE_ONCE   0x90F
#define APPEXHYPER_IOCTL_FUNC_VMLAUNCH_HLT_ONCE           0x910

#ifndef CTL_CODE
#define CTL_CODE(DeviceType, Function, Method, Access) \
    (((DeviceType) << 16) | ((Access) << 14) | ((Function) << 2) | (Method))
#endif

#ifndef FILE_DEVICE_UNKNOWN
#define FILE_DEVICE_UNKNOWN 0x00000022
#endif

#ifndef METHOD_BUFFERED
#define METHOD_BUFFERED 0
#endif

#ifndef FILE_ANY_ACCESS
#define FILE_ANY_ACCESS 0
#endif

#define IOCTL_APPEXHYPER_BUILD_IDENTITY \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_BUILD_IDENTITY, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_PING \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_PING, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_GET_VERSION \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_GET_VERSION, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_GET_STATUS \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_GET_STATUS, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_GET_SAFETY_FLAGS \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_GET_SAFETY_FLAGS, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_GET_BUILD_INFO \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_GET_BUILD_INFO, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_GET_ABI_SUMMARY \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_GET_ABI_SUMMARY, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_GET_VMX_CAPABILITY \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_GET_VMX_CAPABILITY, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_VMXON_OFF_BLOCKED_CHECK \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_VMXON_OFF_BLOCKED_CHECK, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_VMXON_OFF_ENABLED_ONCE, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_GET_VMX_MSR_CAPS, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_VMCS_ALLOC_LOAD_ONCE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_VMCS_ALLOC_LOAD_ONCE, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_VMCS_WRITE_HLT_STATE_ONCE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_VMCS_WRITE_HLT_STATE_ONCE, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEXHYPER_VMLAUNCH_HLT_ONCE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_VMLAUNCH_HLT_ONCE, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef struct _APPEXHYPER_BUILD_IDENTITY {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    CHAR  DriverName[64];
    CHAR  PhaseName[96];
    CHAR  BuildId[128];
} APPEXHYPER_BUILD_IDENTITY;

typedef struct _APPEXHYPER_PING_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG PingOk;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    ULONGLONG Counter;
} APPEXHYPER_PING_RESULT;

typedef struct _APPEXHYPER_VERSION_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG Major;
    ULONG Minor;
    ULONG Patch;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
} APPEXHYPER_VERSION_RESULT;

typedef struct _APPEXHYPER_STATUS_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG DriverLoaded;
    ULONG DeviceReady;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    ULONG VmxAvailableReported;
    ULONG VmxEnabled;
    ULONG VmcsAllocated;
    ULONG HyperPlatformLinked;
} APPEXHYPER_STATUS_RESULT;

typedef struct _APPEXHYPER_SAFETY_FLAGS_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    ULONG LegacyDriverCompiled;
    ULONG LegacyDriverLoaded;
    ULONG HyperPlatformLinked;
    ULONG VmxCodePresent;
    ULONG VmcsCodePresent;
    ULONG AndroidBootAllowed;
    ULONG Reserved;
} APPEXHYPER_SAFETY_FLAGS_RESULT;

typedef struct _APPEXHYPER_BUILD_INFO_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    CHAR DriverName[64];
    CHAR PhaseName[96];
    CHAR BuildId[128];
    CHAR SourceMode[64];
    CHAR SafetyMode[64];
} APPEXHYPER_BUILD_INFO_RESULT;

typedef struct _APPEXHYPER_VMX_CAPABILITY_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;

    ULONG CpuidVmxSupported;
    ULONG CpuidHypervisorPresent;

    ULONG FeatureControlMsrReadable;
    ULONG FeatureControlLocked;
    ULONG FeatureControlVmxInsideSmx;
    ULONG FeatureControlVmxOutsideSmx;

    ULONG VmxBasicMsrReadable;
    ULONGLONG VmxBasicRaw;
    ULONG VmxRevisionId;
    ULONG VmxRegionSize;
    ULONG VmxMemoryType;
    ULONG VmxTrueControlsSupported;

    ULONG VmxAllowedForNextPhase;
    ULONG VmxEnabled;
    ULONG VmcsAllocated;
    ULONG VmlaunchAllowed;
    ULONG AndroidBootAllowed;

    ULONG Reserved0;
    ULONG Reserved1;
} APPEXHYPER_VMX_CAPABILITY_RESULT;

#define APPEXHYPER_VMXON_STAGE_NONE              0
#define APPEXHYPER_VMXON_STAGE_BLOCKED           1
#define APPEXHYPER_VMXON_STAGE_CAPABILITY        2
#define APPEXHYPER_VMXON_STAGE_ALLOC             3
#define APPEXHYPER_VMXON_STAGE_REVISION          4
#define APPEXHYPER_VMXON_STAGE_CR4_SET           5
#define APPEXHYPER_VMXON_STAGE_VMXON             6
#define APPEXHYPER_VMXON_STAGE_VMXOFF            7
#define APPEXHYPER_VMXON_STAGE_CR4_RESTORE       8
#define APPEXHYPER_VMXON_STAGE_CLEANUP           9

typedef struct _APPEXHYPER_VMXON_OFF_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;

    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;

    ULONG RequestedEnabledOnce;
    ULONG BlockedByDefault;
    ULONG VmxAllowedForNextPhase;

    ULONG CpuidVmxSupported;
    ULONG FeatureControlLocked;
    ULONG FeatureControlVmxOutsideSmx;
    ULONG VmxBasicReadable;
    ULONG VmxRevisionId;
    ULONG VmxRegionSize;
    ULONG VmxMemoryType;

    ULONG VmxonRegionAllocated;
    ULONG VmxonRevisionWritten;
    ULONG Cr4VmxeSetAttempted;
    ULONG Cr4VmxeSetSucceeded;

    ULONG VmxonAttempted;
    ULONG VmxonSucceeded;
    ULONG VmxoffAttempted;
    ULONG VmxoffSucceeded;

    ULONG Cr4Restored;
    ULONG VmxonRegionFreed;

    ULONG VmxEnabledFinal;
    ULONG VmcsAllocatedFinal;
    ULONG VmlaunchAllowed;
    ULONG AndroidBootAllowed;

    ULONG ErrorStage;
    ULONG NtStatus;

    ULONGLONG Cr4Before;
    ULONGLONG Cr4AfterSet;
    ULONGLONG Cr4AfterRestore;
    ULONGLONG VmxonPhysicalAddress;
} APPEXHYPER_VMXON_OFF_RESULT;

#define APPEXHYPER_MSR_CAPS_STAGE_NONE               0
#define APPEXHYPER_MSR_CAPS_STAGE_CAPABILITY         1
#define APPEXHYPER_MSR_CAPS_STAGE_BASIC              2
#define APPEXHYPER_MSR_CAPS_STAGE_CONTROL_READ       3
#define APPEXHYPER_MSR_CAPS_STAGE_EPT_VPID           4
#define APPEXHYPER_MSR_CAPS_STAGE_CR_FIXED           5
#define APPEXHYPER_MSR_CAPS_STAGE_PLANNING           6

typedef struct _APPEXHYPER_VMX_CONTROL_MSR_PAIR {
    ULONG Msr;
    ULONG Readable;
    ULONG Allowed0;
    ULONG Allowed1;
    ULONGLONG Raw;
} APPEXHYPER_VMX_CONTROL_MSR_PAIR;

typedef struct _APPEXHYPER_VMX_MSR_CAPS_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;

    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;

    ULONG VmxAllowedForNextPhase;
    ULONG VmxEnabled;
    ULONG VmcsAllocated;
    ULONG VmlaunchAllowed;
    ULONG AndroidBootAllowed;

    ULONG VmxBasicTrueControlsSupported;

    APPEXHYPER_VMX_CONTROL_MSR_PAIR PinBased;
    APPEXHYPER_VMX_CONTROL_MSR_PAIR PrimaryProcessorBased;
    APPEXHYPER_VMX_CONTROL_MSR_PAIR ExitControls;
    APPEXHYPER_VMX_CONTROL_MSR_PAIR EntryControls;

    APPEXHYPER_VMX_CONTROL_MSR_PAIR TruePinBased;
    APPEXHYPER_VMX_CONTROL_MSR_PAIR TruePrimaryProcessorBased;
    APPEXHYPER_VMX_CONTROL_MSR_PAIR TrueExitControls;
    APPEXHYPER_VMX_CONTROL_MSR_PAIR TrueEntryControls;

    ULONG SecondaryControlsAvailable;
    APPEXHYPER_VMX_CONTROL_MSR_PAIR SecondaryProcessorBased;

    ULONG EptVpidCapReadable;
    ULONGLONG EptVpidCapRaw;

    ULONG Cr0Fixed0Readable;
    ULONG Cr0Fixed1Readable;
    ULONG Cr4Fixed0Readable;
    ULONG Cr4Fixed1Readable;
    ULONGLONG Cr0Fixed0Raw;
    ULONGLONG Cr0Fixed1Raw;
    ULONGLONG Cr4Fixed0Raw;
    ULONGLONG Cr4Fixed1Raw;

    ULONG PlannedPinBasedControls;
    ULONG PlannedPrimaryProcessorControls;
    ULONG PlannedSecondaryProcessorControls;
    ULONG PlannedExitControls;
    ULONG PlannedEntryControls;

    ULONG PlannedControlsValid;
    ULONG ErrorStage;
    ULONG NtStatus;
} APPEXHYPER_VMX_MSR_CAPS_RESULT;

#define APPEXHYPER_VMCS_STAGE_NONE             0
#define APPEXHYPER_VMCS_STAGE_CAPABILITY       1
#define APPEXHYPER_VMCS_STAGE_MSR_CAPS         2
#define APPEXHYPER_VMCS_STAGE_VMXON_ALLOC      3
#define APPEXHYPER_VMCS_STAGE_VMCS_ALLOC       4
#define APPEXHYPER_VMCS_STAGE_REVISION         5
#define APPEXHYPER_VMCS_STAGE_CR4_SET          6
#define APPEXHYPER_VMCS_STAGE_VMXON            7
#define APPEXHYPER_VMCS_STAGE_VMCLEAR          8
#define APPEXHYPER_VMCS_STAGE_VMPTRLD          9
#define APPEXHYPER_VMCS_STAGE_VMXOFF           10
#define APPEXHYPER_VMCS_STAGE_CR4_RESTORE      11
#define APPEXHYPER_VMCS_STAGE_CLEANUP          12

#define APPEXHYPER_VMCS_WRITE_STAGE_NONE               0
#define APPEXHYPER_VMCS_WRITE_STAGE_CAPABILITY         1
#define APPEXHYPER_VMCS_WRITE_STAGE_MSR_CAPS           2
#define APPEXHYPER_VMCS_WRITE_STAGE_VMXON_ALLOC        3
#define APPEXHYPER_VMCS_WRITE_STAGE_VMCS_ALLOC         4
#define APPEXHYPER_VMCS_WRITE_STAGE_REVISION           5
#define APPEXHYPER_VMCS_WRITE_STAGE_GUEST_PAGE         6
#define APPEXHYPER_VMCS_WRITE_STAGE_CR4_SET            7
#define APPEXHYPER_VMCS_WRITE_STAGE_VMXON              8
#define APPEXHYPER_VMCS_WRITE_STAGE_VMCLEAR            9
#define APPEXHYPER_VMCS_WRITE_STAGE_VMPTRLD            10
#define APPEXHYPER_VMCS_WRITE_STAGE_VMWRITE            11
#define APPEXHYPER_VMCS_WRITE_STAGE_VMREAD             12
#define APPEXHYPER_VMCS_WRITE_STAGE_VMXOFF             13
#define APPEXHYPER_VMCS_WRITE_STAGE_CR4_RESTORE        14
#define APPEXHYPER_VMCS_WRITE_STAGE_CLEANUP            15

typedef struct _APPEXHYPER_VMCS_ALLOC_LOAD_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;

    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;

    ULONG VmxAllowedForNextPhase;
    ULONG MsrCapsValid;

    ULONG VmxRevisionId;
    ULONG VmxRegionSize;
    ULONG VmxMemoryType;

    ULONG VmxonRegionAllocated;
    ULONG VmxonRevisionWritten;
    ULONG VmxonAttempted;
    ULONG VmxonSucceeded;

    ULONG VmcsRegionAllocated;
    ULONG VmcsRevisionWritten;
    ULONG VmcsClearAttempted;
    ULONG VmcsClearSucceeded;
    ULONG VmcsLoadAttempted;
    ULONG VmcsLoadSucceeded;

    ULONG VmxoffAttempted;
    ULONG VmxoffSucceeded;

    ULONG Cr4VmxeSetAttempted;
    ULONG Cr4VmxeSetSucceeded;
    ULONG Cr4Restored;

    ULONG VmxonRegionFreed;
    ULONG VmcsRegionFreed;

    ULONG VmxEnabledFinal;
    ULONG VmcsAllocatedFinal;
    ULONG VmcsLoadedFinal;
    ULONG VmlaunchAllowed;
    ULONG AndroidBootAllowed;

    ULONG ErrorStage;
    ULONG NtStatus;

    ULONGLONG Cr4Before;
    ULONGLONG Cr4AfterSet;
    ULONGLONG Cr4AfterRestore;

    ULONGLONG VmxonPhysicalAddress;
    ULONGLONG VmcsPhysicalAddress;
} APPEXHYPER_VMCS_ALLOC_LOAD_RESULT;

typedef struct _APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;

    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;

    ULONG VmxAllowedForNextPhase;
    ULONG MsrCapsValid;

    ULONG VmxRevisionId;
    ULONG VmxRegionSize;
    ULONG VmxMemoryType;

    ULONG VmxonRegionAllocated;
    ULONG VmxonRevisionWritten;
    ULONG VmxonAttempted;
    ULONG VmxonSucceeded;

    ULONG VmcsRegionAllocated;
    ULONG VmcsRevisionWritten;
    ULONG VmcsClearAttempted;
    ULONG VmcsClearSucceeded;
    ULONG VmcsLoadAttempted;
    ULONG VmcsLoadSucceeded;

    ULONG GuestPageAllocated;
    ULONG GuestHltWritten;

    ULONG ControlsWritten;
    ULONG HostStateWritten;
    ULONG GuestStateWritten;

    ULONG VmwriteAttempted;
    ULONG VmwriteSucceededCount;
    ULONG VmwriteFailedCount;

    ULONG VmreadAttempted;
    ULONG VmreadSucceededCount;
    ULONG VmreadFailedCount;

    ULONG VmxoffAttempted;
    ULONG VmxoffSucceeded;

    ULONG Cr4VmxeSetAttempted;
    ULONG Cr4VmxeSetSucceeded;
    ULONG Cr4Restored;

    ULONG GuestPageFreed;
    ULONG VmxonRegionFreed;
    ULONG VmcsRegionFreed;

    ULONG VmxEnabledFinal;
    ULONG VmcsAllocatedFinal;
    ULONG VmcsLoadedFinal;
    ULONG VmlaunchAllowed;
    ULONG AndroidBootAllowed;

    ULONG ErrorStage;
    ULONG NtStatus;
    ULONG VmwriteFailedField;
    ULONG VmwriteFailedStatus;
    ULONGLONG VmwriteFailedValue;

    ULONGLONG Cr4Before;
    ULONGLONG Cr4AfterSet;
    ULONGLONG Cr4AfterRestore;

    ULONGLONG VmxonPhysicalAddress;
    ULONGLONG VmcsPhysicalAddress;
    ULONGLONG GuestPhysicalAddress;
    ULONGLONG GuestVirtualAddress;

    ULONGLONG GuestRip;
    ULONGLONG GuestRsp;
    ULONGLONG HostRip;
    ULONGLONG HostRsp;
} APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT;

typedef struct _APPEXHYPER_ABI_SUMMARY {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG AbiVersion;
    ULONG BuildIdentitySize;
    ULONG PingResultSize;
    ULONG VersionResultSize;
    ULONG StatusResultSize;
    ULONG SafetyFlagsResultSize;
    ULONG BuildInfoResultSize;
    ULONG VmxCapabilityResultSize;
    ULONG VmxonOffResultSize;
    ULONG VmxMsrCapsResultSize;
    ULONG VmcsAllocLoadResultSize;
    ULONG VmcsWriteHltStateResultSize;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
} APPEXHYPER_ABI_SUMMARY;

typedef struct _APPEXHYPER_VMLAUNCH_HLT_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;

    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;

    ULONG VmxAllowedForNextPhase;
    ULONG MsrCapsValid;

    ULONG VmxRevisionId;
    ULONG VmxRegionSize;
    ULONG VmxMemoryType;

    ULONG VmxonRegionAllocated;
    ULONG VmxonRevisionWritten;
    ULONG VmxonAttempted;
    ULONG VmxonSucceeded;

    ULONG VmcsRegionAllocated;
    ULONG VmcsRevisionWritten;
    ULONG VmcsClearAttempted;
    ULONG VmcsClearSucceeded;
    ULONG VmcsLoadAttempted;
    ULONG VmcsLoadSucceeded;

    ULONG GuestPageAllocated;
    ULONG GuestHltWritten;

    ULONG ControlsWritten;
    ULONG HostStateWritten;
    ULONG GuestStateWritten;

    ULONG VmwriteAttempted;
    ULONG VmwriteSucceededCount;
    ULONG VmwriteFailedCount;
    ULONG VmwriteFailedField;
    ULONG VmwriteFailedStatus;
    ULONGLONG VmwriteFailedValue;

    ULONG VmreadAttempted;
    ULONG VmreadSucceededCount;
    ULONG VmreadFailedCount;

    ULONG VmlaunchAttempted;
    ULONG VmlaunchSucceeded;
    ULONG VmexitOccurred;
    ULONG VmexitReason;
    ULONG VmexitReasonBasic;
    ULONG VmexitReasonValid;
    ULONG VmexitReasonExpectedHlt;

    ULONG VmInstructionErrorReadable;
    ULONG VmInstructionError;

    ULONG HltExitingRequested;
    ULONG HltExitingEnabled;
    ULONG PrimaryProcessorControlsFinal;

    ULONGLONG GuestRipAfterExit;
    ULONGLONG GuestRspAfterExit;
    ULONGLONG GuestRflagsAfterExit;

    ULONG VmxoffSucceeded;
    ULONG Cr4Restored;

    ULONG GuestPageFreed;
    ULONG VmxonRegionFreed;
    ULONG VmcsRegionFreed;

    ULONG ErrorStage;
    ULONG NtStatus;

    ULONGLONG GuestPhysicalAddress;
    ULONGLONG GuestVirtualAddress;
    ULONGLONG GuestRip;
    ULONGLONG GuestRsp;
    ULONGLONG HostRip;
    ULONGLONG HostRsp;

    ULONG PinBasedReadback;
    ULONG ExitControlsReadback;
    ULONG EntryControlsReadback;
    ULONG SecondaryProcessorReadback;
    ULONG ExceptionBitmapReadback;
    ULONG CR3TargetCountReadback;
    ULONGLONG GuestLinkPointerReadback;
    ULONG EntryIntrInfoReadback;

    ULONG PinBasedAdjusted;
    ULONG ExitControlsAdjusted;
    ULONG EntryControlsAdjusted;

    ULONG TertiarySupported;
    ULONG TertiaryRawLow;
    ULONG TertiaryRawHigh;
    ULONG TertiaryAdjusted;
    ULONG TertiaryReadback;
} APPEXHYPER_VMLAUNCH_HLT_RESULT;

typedef APPEXHYPER_BUILD_IDENTITY *PAPPEXHYPER_BUILD_IDENTITY;
typedef APPEXHYPER_PING_RESULT *PAPPEXHYPER_PING_RESULT;
typedef APPEXHYPER_VERSION_RESULT *PAPPEXHYPER_VERSION_RESULT;
typedef APPEXHYPER_STATUS_RESULT *PAPPEXHYPER_STATUS_RESULT;
typedef APPEXHYPER_SAFETY_FLAGS_RESULT *PAPPEXHYPER_SAFETY_FLAGS_RESULT;
typedef APPEXHYPER_BUILD_INFO_RESULT *PAPPEXHYPER_BUILD_INFO_RESULT;
typedef APPEXHYPER_VMX_CAPABILITY_RESULT *PAPPEXHYPER_VMX_CAPABILITY_RESULT;
typedef APPEXHYPER_VMXON_OFF_RESULT *PAPPEXHYPER_VMXON_OFF_RESULT;
typedef APPEXHYPER_VMX_CONTROL_MSR_PAIR *PAPPEXHYPER_VMX_CONTROL_MSR_PAIR;
typedef APPEXHYPER_VMX_MSR_CAPS_RESULT *PAPPEXHYPER_VMX_MSR_CAPS_RESULT;
typedef APPEXHYPER_VMCS_ALLOC_LOAD_RESULT *PAPPEXHYPER_VMCS_ALLOC_LOAD_RESULT;
typedef APPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT *PAPPEXHYPER_VMCS_WRITE_HLT_STATE_RESULT;
typedef APPEXHYPER_ABI_SUMMARY *PAPPEXHYPER_ABI_SUMMARY;

#endif
