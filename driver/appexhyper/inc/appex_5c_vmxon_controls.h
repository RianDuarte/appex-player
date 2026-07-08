#pragma once
#ifdef __cplusplus
extern "C" {
#endif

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

#define IOCTL_APPEX_5C_VMXON_CONTROLS CTL_CODE(FILE_DEVICE_UNKNOWN, 0x902, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define APPEX_5C_MAX_CYCLES 1

typedef struct _APPEX_5C_VMXON_CONTROLS_INPUT {
    unsigned int Version;
    unsigned int Size;
    unsigned int RuntimeEnableOnce;
    unsigned int RequestedCycles;
    unsigned int DesiredPinbased;
    unsigned int DesiredProcbased;
    unsigned int DesiredProcbased2;
    unsigned int DesiredExitControls;
    unsigned int DesiredEntryControls;
    unsigned int Reserved0;
    unsigned int Reserved1;
    unsigned int Reserved2;
} APPEX_5C_VMXON_CONTROLS_INPUT;

typedef struct _APPEX_5C_VMXON_CONTROLS_RESULT {
    unsigned int Version;
    unsigned int Size;

    unsigned int RuntimeRequested;
    unsigned int RuntimeEnabled;
    unsigned int BlockedByGate;

    unsigned int ServiceEntered;
    unsigned int AdapterEntered;
    unsigned int BridgeEntered;

    unsigned int CyclesRequested;
    unsigned int CyclesAttempted;
    unsigned int CyclesSucceeded;

    unsigned int VmxonAttempted;
    unsigned int VmxonSucceeded;
    unsigned int VmxoffAttempted;
    unsigned int VmxoffSucceeded;

    unsigned int VmlaunchAttempted;
    unsigned int VmresumeAttempted;
    unsigned int VmptrldAttempted;
    unsigned int VmclearAttempted;
    unsigned int VmreadAttempted;
    unsigned int VmwriteAttempted;
    unsigned int VmcsAllocated;
    unsigned int VmcsConfigured;

    unsigned int CpuidChecked;
    unsigned int VmxCpuidBitPresent;
    unsigned int HypervisorBitUnexpected;

    unsigned int FeatureControlRead;
    unsigned int FeatureControlLocked;
    unsigned int FeatureControlVmxOutsideSmx;

    unsigned int VmxBasicRead;
    unsigned int VmxBasicRevisionId;
    unsigned int VmxBasicMemoryType;
    unsigned int VmxBasicMemoryTypeValid;

    unsigned int PinbasedRead;
    unsigned int ProcbasedRead;
    unsigned int ExitCtlsRead;
    unsigned int EntryCtlsRead;
    unsigned int MiscRead;
    unsigned int Cr0FixedRead;
    unsigned int Cr4FixedRead;
    unsigned int VmcsEnumRead;
    unsigned int Procbased2Read;
    unsigned int EptVpidCapRead;
    unsigned int TruePinbasedRead;
    unsigned int TrueProcbasedRead;
    unsigned int TrueExitCtlsRead;
    unsigned int TrueEntryCtlsRead;
    unsigned int VmfuncRead;

    unsigned int TrueControlsAvailable;
    unsigned int EptSupported;
    unsigned int VpidSupported;
    unsigned int UnrestrictedGuestSupported;

    unsigned int PinbasedCandidate;
    unsigned int ProcbasedCandidate;
    unsigned int Procbased2Candidate;
    unsigned int ExitControlsCandidate;
    unsigned int EntryControlsCandidate;

    unsigned int PinbasedCandidateValid;
    unsigned int ProcbasedCandidateValid;
    unsigned int Procbased2CandidateValid;
    unsigned int ExitControlsCandidateValid;
    unsigned int EntryControlsCandidateValid;

    unsigned int AllowedMaskApplied;
    unsigned int CandidateValidationSucceeded;

    unsigned int CleanupAttempted;
    unsigned int CleanupSucceeded;

    unsigned int FinalAllow;
    unsigned int FinalHardBlock;

    unsigned int ErrorStage;
    unsigned int ErrorCode;
    unsigned int Reserved0;
    unsigned int Reserved1;
} APPEX_5C_VMXON_CONTROLS_RESULT;

typedef struct _APPEX_5C_VMXON_CONTROLS_INPUT* PAPPEX_5C_VMXON_CONTROLS_INPUT;
typedef struct _APPEX_5C_VMXON_CONTROLS_RESULT* PAPPEX_5C_VMXON_CONTROLS_RESULT;

#ifdef __cplusplus
}
#endif
