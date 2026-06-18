// APPEXPlayer - Native Hypervisor Driver
// Shared header: used by both driver (appexhyper.sys) and user-mode (NativeBackend)
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define APPEX_DEVICE_NAME          L"\\Device\\AppexHyper"
#define APPEX_SYMBOLIC_LINK_NAME   L"\\DosDevices\\AppexHyper"
#define APPEX_USERMODE_PATH        L"\\\\.\\AppexHyper"

// IOCTL codes
#define IOCTL_APPEX_PING             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VERSION      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_CAPABILITIES CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)

// Driver version
#define APPEX_DRIVER_VERSION_MAJOR 0
#define APPEX_DRIVER_VERSION_MINOR 1
#define APPEX_DRIVER_VERSION_PATCH 0

typedef struct _APPEX_DRIVER_VERSION {
    USHORT Major;
    USHORT Minor;
    USHORT Patch;
    USHORT Reserved;
    WCHAR  BuildDate[32];
    WCHAR  BuildTime[32];
} APPEX_DRIVER_VERSION;
typedef APPEX_DRIVER_VERSION *PAPPEX_DRIVER_VERSION;

// CPU capabilities (detected at driver load)
typedef struct _APPEX_CPU_CAPABILITIES {
    // Intel VMX
    BOOLEAN VmxSupported;
    BOOLEAN EptSupported;
    BOOLEAN UnrestrictedGuestSupported;
    BOOLEAN ApicvSupported;
    BOOLEAN Page1GSupported;
    BOOLEAN Page2MSupported;
    BOOLEAN MpxSupported;
    // AMD SVM
    BOOLEAN SvpSupported;
    BOOLEAN NptSupported;
    BOOLEAN NripSupported;
    // Common
    BOOLEAN NxSupported;
    BOOLEAN X2ApicSupported;
    BOOLEAN SmepSupported;
    BOOLEAN SmapSupported;
    BOOLEAN UmipSupported;
    // CPU identification
    UINT32  Stepping;
    UINT32  Model;
    UINT32  Family;
    UINT32  Type;
    UINT32  ExtendedFamily;
    UINT32  ExtendedModel;
    CHAR    VendorString[13];
    CHAR    BrandString[49];  // 48 chars + null terminator
    // Feature limits
    UINT32  MaxLeaf;
    UINT32  MaxExtendedLeaf;
    // Hypervisor detection
    BOOLEAN RunningUnderHypervisor;
    CHAR    HypervisorVendor[13];
} APPEX_CPU_CAPABILITIES;
typedef APPEX_CPU_CAPABILITIES *PAPPEX_CPU_CAPABILITIES;

// IOCTL structures
typedef struct _APPEX_PING_INPUT {
    ULONG  Magic;       // Must be 0x41505045 ("APPE")
    LARGE_INTEGER Timestamp;
} APPEX_PING_INPUT;
typedef APPEX_PING_INPUT *PAPPEX_PING_INPUT;

typedef struct _APPEX_PING_OUTPUT {
    ULONG   Magic;
    NTSTATUS DriverStatus;
    LARGE_INTEGER Timestamp;
    HANDLE  ProcessId;   // PsGetCurrentProcessId() returns HANDLE
    HANDLE  ThreadId;    // PsGetCurrentThreadId() returns HANDLE
} APPEX_PING_OUTPUT;
typedef APPEX_PING_OUTPUT *PAPPEX_PING_OUTPUT;

#ifdef __cplusplus
}
#endif
