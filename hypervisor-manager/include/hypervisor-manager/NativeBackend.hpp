#pragma once
#include "engine-core/modules/IHypervisorBackend.hpp"
#include <Windows.h>

namespace appex {

// User-mode interface to appexhyper.sys driver.
//
// This backend communicates with the kernel driver to:
//   - Detect CPU virtualization capabilities
//   - Eventually activate VMX and manage VCPUs
//
// Current status: Driver communication works (PING, VERSION, CAPABILITIES).
// VMX operations (CreatePartition, CreateVcpu, etc.) are NOT yet implemented.
// They require VMXON which will be added in a later phase.
class NativeBackend : public IHypervisorBackend {
public:
    NativeBackend();
    ~NativeBackend() override;

    // IHypervisorBackend
    bool Initialize() override;
    void Shutdown() override;

    // Partition operations — NOT YET IMPLEMENTED
    bool CreatePartition(uint32_t cpuCount, uint64_t ramMB) override;
    bool DestroyPartition() override;

    // Memory operations — NOT YET IMPLEMENTED
    bool MapMemory(void* hostVa, uint64_t gpa, size_t size) override;
    bool UnmapMemory(uint64_t gpa, size_t size) override;

    // VCPU operations — NOT YET IMPLEMENTED
    bool CreateVcpu(uint32_t index) override;
    bool DestroyVcpu(uint32_t index) override;
    bool RunVcpu(uint32_t index) override;
    bool RequestStopVcpu(uint32_t index) override;

    // Register operations — NOT YET IMPLEMENTED
    bool SetRegisters(uint32_t vcpuIndex, const CpuRegisters& regs) override;
    bool GetRegisters(uint32_t vcpuIndex, CpuRegisters& regs) override;
    bool SetRegister(uint32_t vcpuIndex, uint32_t regId, uint64_t value) override;
    bool GetRegister(uint32_t vcpuIndex, uint32_t regId, uint64_t& value) override;

    HypervisorBackendType GetType() const override;
    HypervisorCapabilities GetCapabilities() const override;
    void SetExitHandler(IVmExitHandler* handler) override;

    // Detection
    static bool IsAvailable();

private:
    HANDLE m_driverHandle;
    HypervisorCapabilities m_caps;
    IVmExitHandler* m_exitHandler = nullptr;
};

// Forward-declare driver IOCTL definitions (matching appexhyper.h)
#define IOCTL_APPEX_PING             CTL_CODE(FILE_DEVICE_UNKNOWN, 0x800, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_VERSION      CTL_CODE(FILE_DEVICE_UNKNOWN, 0x801, METHOD_BUFFERED, FILE_ANY_ACCESS)
#define IOCTL_APPEX_GET_CAPABILITIES CTL_CODE(FILE_DEVICE_UNKNOWN, 0x802, METHOD_BUFFERED, FILE_ANY_ACCESS)

#pragma pack(push, 1)
typedef struct _APPEX_PING_INPUT {
    ULONG  Magic;
    LARGE_INTEGER Timestamp;
} APPEX_PING_INPUT;

typedef struct _APPEX_PING_OUTPUT {
    ULONG   Magic;
    NTSTATUS DriverStatus;
    LARGE_INTEGER Timestamp;
    ULONG   ProcessId;
    ULONG   ThreadId;
} APPEX_PING_OUTPUT;

typedef struct _APPEX_DRIVER_VERSION {
    USHORT Major;
    USHORT Minor;
    USHORT Patch;
    USHORT Reserved;
    WCHAR  BuildDate[32];
    WCHAR  BuildTime[32];
} APPEX_DRIVER_VERSION;

typedef struct _APPEX_CPU_CAPABILITIES {
    BOOLEAN VmxSupported;
    BOOLEAN EptSupported;
    BOOLEAN UnrestrictedGuestSupported;
    BOOLEAN ApicvSupported;
    BOOLEAN Page1GSupported;
    BOOLEAN Page2MSupported;
    BOOLEAN MpxSupported;
    BOOLEAN SvpSupported;
    BOOLEAN NptSupported;
    BOOLEAN NripSupported;
    BOOLEAN NxSupported;
    BOOLEAN X2ApicSupported;
    BOOLEAN SmepSupported;
    BOOLEAN SmapSupported;
    BOOLEAN UmipSupported;
    BOOLEAN FeatureControlLocked;
    BOOLEAN FeatureControlVmxEnabled;
    UINT32  Stepping;
    UINT32  Model;
    UINT32  Family;
    UINT32  Type;
    UINT32  ExtendedFamily;
    UINT32  ExtendedModel;
    CHAR    VendorString[13];
    CHAR    BrandString[49];
    UINT32  MaxLeaf;
    UINT32  MaxExtendedLeaf;
    BOOLEAN RunningUnderHypervisor;
    CHAR    HypervisorVendor[13];
} APPEX_CPU_CAPABILITIES;
#pragma pack(pop)

#define APPEX_USERMODE_PATH L"\\\\.\\AppexHyper"

} // namespace appex
