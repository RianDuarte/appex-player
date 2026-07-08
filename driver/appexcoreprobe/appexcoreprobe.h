// APPEXCoreProbe — Isolated Minimal Signed Driver Probe
// appexcoreprobe.h — IOCTL definitions and result structures
//
// BOOTFAST-CORE-MICRODRIVER-PROBE1
// This driver is isolated from the main APPEXHyper driver.
// No runtime, no VMX, no HyperPlatform, no APPEXHyper legacy code.

#pragma once

#define APPEX_COREPROBE_MAGIC 'PCXA'
#define APPEX_COREPROBE_VERSION 1

#define IOCTL_APPEX_COREPROBE_BUILD_IDENTITY \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900, METHOD_BUFFERED, FILE_ANY_ACCESS)

#define IOCTL_APPEX_COREPROBE_PING \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x901, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef struct _APPEX_COREPROBE_BUILD_IDENTITY {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    CHAR  DriverName[64];
    CHAR  PhaseName[96];
    CHAR  BuildId[128];
} APPEX_COREPROBE_BUILD_IDENTITY;
typedef APPEX_COREPROBE_BUILD_IDENTITY *PAPPEX_COREPROBE_BUILD_IDENTITY;

typedef struct _APPEX_COREPROBE_PING_RESULT {
    ULONG Size;
    ULONG Version;
    ULONG Magic;
    ULONG PingOk;
    ULONG RuntimeAllowed;
    ULONG FinalHardBlock;
    ULONGLONG Counter;
} APPEX_COREPROBE_PING_RESULT;
typedef APPEX_COREPROBE_PING_RESULT *PAPPEX_COREPROBE_PING_RESULT;
