#include "hypervisor-manager/NativeBackend.hpp"
#include "engine-core/Logger.hpp"
#include <Windows.h>

namespace appex {

// ============================================================
// NativeBackend - User-mode interface to appexhyper.sys
//
// Communicates with the kernel driver via IOCTL to:
//   - Verify driver is loaded (PING)
//   - Get driver version
//   - Detect CPU virtualization capabilities
//
// VMX activation will be added in a later phase.
// ============================================================

NativeBackend::NativeBackend()
    : m_driverHandle(INVALID_HANDLE_VALUE)
{
}

NativeBackend::~NativeBackend() {
    Shutdown();
}

bool NativeBackend::Initialize() {
    LOG_INFO("NativeBackend: Opening %ls", APPEX_USERMODE_PATH);

    m_driverHandle = CreateFileW(
        APPEX_USERMODE_PATH,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (m_driverHandle == INVALID_HANDLE_VALUE) {
        DWORD err = GetLastError();
        LOG_ERROR("NativeBackend: Failed to open driver (error %lu)", err);

        switch (err) {
            case ERROR_FILE_NOT_FOUND:
                LOG_ERROR("Driver not installed. Install appexhyper.sys first.");
                break;
            case ERROR_ACCESS_DENIED:
                LOG_ERROR("Access denied. Run as Administrator.");
                break;
            default:
                LOG_ERROR("Unknown error opening driver.");
                break;
        }
        return false;
    }

    // Verify driver with PING
    DWORD bytesReturned = 0;
    APPEX_PING_INPUT pingInput;
    APPEX_PING_OUTPUT pingOutput;

    pingInput.Magic = 0x41505045; // "APPE"
    QueryPerformanceCounter(&pingInput.Timestamp);

    BOOL pingOk = DeviceIoControl(
        m_driverHandle,
        IOCTL_APPEX_PING,
        &pingInput, sizeof(pingInput),
        &pingOutput, sizeof(pingOutput),
        &bytesReturned,
        NULL
    );

    if (!pingOk || pingOutput.Magic != 0x41505045) {
        LOG_ERROR("NativeBackend: Driver PING failed");
        CloseHandle(m_driverHandle);
        m_driverHandle = INVALID_HANDLE_VALUE;
        return false;
    }

    // Get capabilities
    APPEX_CPU_CAPABILITIES caps;
    BOOL capsOk = DeviceIoControl(
        m_driverHandle,
        IOCTL_APPEX_GET_CAPABILITIES,
        NULL, 0,
        &caps, sizeof(caps),
        &bytesReturned,
        NULL
    );

    if (capsOk) {
        m_caps.available = caps.VmxSupported || caps.SvpSupported;
        m_caps.maxCpuCount = 64; // Will be refined later
        m_caps.maxRamMB = 1024 * 1024;
        m_caps.name = "Native VT-x/AMD-V";
        m_caps.version = "0.1.0 (driver)";

        LOG_INFO("NativeBackend: Driver initialized");
        LOG_INFO("NativeBackend: CPU: %s", caps.BrandString);
        LOG_INFO("NativeBackend: VMX=%s SVM=%s EPT=%s",
                 caps.VmxSupported ? "YES" : "NO",
                 caps.SvpSupported ? "YES" : "NO",
                 caps.EptSupported ? "YES" : "NO");
    } else {
        LOG_WARN("NativeBackend: Could not read CPU capabilities");
    }

    // Get version
    APPEX_DRIVER_VERSION version;
    BOOL verOk = DeviceIoControl(
        m_driverHandle,
        IOCTL_APPEX_GET_VERSION,
        NULL, 0,
        &version, sizeof(version),
        &bytesReturned,
        NULL
    );

    if (verOk) {
        LOG_INFO("NativeBackend: Driver v%u.%u.%u",
                 version.Major, version.Minor, version.Patch);
    }

    return true;
}

void NativeBackend::Shutdown() {
    if (m_driverHandle != INVALID_HANDLE_VALUE) {
        CloseHandle(m_driverHandle);
        m_driverHandle = INVALID_HANDLE_VALUE;
        LOG_INFO("NativeBackend: Driver handle closed");
    }
}

// ============================================================
// IHypervisorBackend (all operations require VMX — not yet implemented)
// ============================================================

bool NativeBackend::CreatePartition(uint32_t, uint64_t) {
    LOG_ERROR("NativeBackend: VMX not yet activated. CreatePartition unavailable.");
    return false;
}

bool NativeBackend::DestroyPartition() {
    LOG_ERROR("NativeBackend: DestroyPartition unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::MapMemory(void*, uint64_t, size_t) {
    LOG_ERROR("NativeBackend: MapMemory unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::UnmapMemory(uint64_t, size_t) {
    LOG_ERROR("NativeBackend: UnmapMemory unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::CreateVcpu(uint32_t) {
    LOG_ERROR("NativeBackend: CreateVcpu unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::DestroyVcpu(uint32_t) {
    LOG_ERROR("NativeBackend: DestroyVcpu unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::RunVcpu(uint32_t) {
    LOG_ERROR("NativeBackend: RunVcpu unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::RequestStopVcpu(uint32_t) {
    LOG_ERROR("NativeBackend: RequestStopVcpu unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::SetRegisters(uint32_t, const CpuRegisters&) {
    LOG_ERROR("NativeBackend: SetRegisters unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::GetRegisters(uint32_t, CpuRegisters&) {
    LOG_ERROR("NativeBackend: GetRegisters unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::SetRegister(uint32_t, uint32_t, uint64_t) {
    LOG_ERROR("NativeBackend: SetRegister unavailable (VMX inactive).");
    return false;
}

bool NativeBackend::GetRegister(uint32_t, uint32_t, uint64_t&) {
    LOG_ERROR("NativeBackend: GetRegister unavailable (VMX inactive).");
    return false;
}

HypervisorBackendType NativeBackend::GetType() const {
    return HypervisorBackendType::NATIVE_VTX;
}

HypervisorCapabilities NativeBackend::GetCapabilities() const {
    return m_caps;
}

void NativeBackend::SetExitHandler(IVmExitHandler*) {
    // Not yet implemented
}

bool NativeBackend::IsAvailable() {
    // Check if the driver device exists
    HANDLE h = CreateFileW(
        APPEX_USERMODE_PATH,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        0,
        NULL
    );

    if (h != INVALID_HANDLE_VALUE) {
        CloseHandle(h);
        return true;
    }
    return false;
}

} // namespace appex
