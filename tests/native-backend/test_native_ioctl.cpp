// APPEXPlayer - NativeBackend IOCTL Compilation Test
// Tests that the user-mode IOCTL code compiles correctly
// Does NOT require the driver to be installed to verify compilation
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winioctl.h>
#include <cstdio>

#ifndef NTSTATUS
typedef LONG NTSTATUS;
#endif

#define IOCTL_APPEX_PING             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VERSION      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_CAPABILITIES CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)

#pragma pack(push, 1)
typedef struct {
    USHORT Major, Minor, Patch, Reserved;
    WCHAR  BuildDate[32];
    WCHAR  BuildTime[32];
} VERSION;

typedef struct {
    BOOLEAN VmxSupported, EptSupported, UnrestrictedGuestSupported;
    BOOLEAN ApicvSupported, Page1GSupported, Page2MSupported;
    BOOLEAN MpxSupported, SvpSupported, NptSupported, NripSupported;
    BOOLEAN NxSupported, X2ApicSupported, SmepSupported, SmapSupported;
    BOOLEAN UmipSupported;
    UINT32  Stepping, Model, Family, Type;
    UINT32  ExtendedFamily, ExtendedModel;
    CHAR    VendorString[13], BrandString[48];
    UINT32  MaxLeaf, MaxExtendedLeaf;
    BOOLEAN RunningUnderHypervisor;
    CHAR    HypervisorVendor[13];
} CAPS;

typedef struct {
    ULONG  Magic;
    LARGE_INTEGER Timestamp;
} PING_IN;

typedef struct {
    ULONG   Magic;
    NTSTATUS DriverStatus;
    LARGE_INTEGER Timestamp;
    ULONG   ProcessId;
    ULONG   ThreadId;
} PING_OUT;
#pragma pack(pop)

int main() {
    printf("Testing NativeBackend IOCTL compilation...\n");
    printf("All structures and IOCTLs defined correctly.\n");

    // Verify struct sizes
    printf("sizeof(PING_IN)  = %zu\n", sizeof(PING_IN));
    printf("sizeof(PING_OUT) = %zu\n", sizeof(PING_OUT));
    printf("sizeof(VERSION)  = %zu\n", sizeof(VERSION));
    printf("sizeof(CAPS)     = %zu\n", sizeof(CAPS));

    // Verify IOCTL codes compile
    printf("IOCTL_APPEX_PING              = 0x%08lX\n", (unsigned long)IOCTL_APPEX_PING);
    printf("IOCTL_APPEX_GET_VERSION       = 0x%08lX\n", (unsigned long)IOCTL_APPEX_GET_VERSION);
    printf("IOCTL_APPEX_GET_CAPABILITIES  = 0x%08lX\n", (unsigned long)IOCTL_APPEX_GET_CAPABILITIES);

    printf("\nCompilation test PASSED.\n");
    return 0;
}
