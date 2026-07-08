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

#define IOCTL_APPEX_5A_VMXONOFF CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef struct _APPEX_5A_VMXONOFF_INPUT {
    unsigned int Version;
    unsigned int Size;
    unsigned int RuntimeEnableOnce;
    unsigned int Reserved;
} APPEX_5A_VMXONOFF_INPUT;

typedef struct _APPEX_5A_VMXONOFF_INPUT* PAPPEX_5A_VMXONOFF_INPUT;
typedef struct _APPEX_5A_VMXONOFF_RESULT* PAPPEX_5A_VMXONOFF_RESULT;

typedef struct _APPEX_5A_VMXONOFF_RESULT {
    unsigned int Version;
    unsigned int Size;

    unsigned int RuntimeRequested;
    unsigned int RuntimeEnabled;
    unsigned int BlockedByGate;

    unsigned int ServiceEntered;
    unsigned int AdapterEntered;
    unsigned int BridgeEntered;

    unsigned int VmxonAttempted;
    unsigned int VmxonSucceeded;
    unsigned int VmxoffAttempted;
    unsigned int VmxoffSucceeded;

    unsigned int VmlaunchAttempted;
    unsigned int VmresumeAttempted;
    unsigned int VmreadAttempted;
    unsigned int VmcsConfigured;

    unsigned int CleanupAttempted;
    unsigned int CleanupSucceeded;

    unsigned int FinalAllow;
    unsigned int FinalHardBlock;

    unsigned int ErrorStage;
    unsigned int ErrorCode;
    unsigned int Reserved0;
    unsigned int Reserved1;
} APPEX_5A_VMXONOFF_RESULT;

#ifdef __cplusplus
}
#endif
