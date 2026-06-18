#include "vm-manager/WhpxContext.hpp"
#include "engine-core/Logger.hpp"
#include <format>

namespace appex {

WhpxContext::WhpxContext() = default;

WhpxContext::~WhpxContext() {
    Shutdown();
}

bool WhpxContext::Initialize() {
    if (m_initialized) {
        LOG_WARN("WhpxContext already initialized");
        return true;
    }

    HRESULT hr = WHPXInitialize();
    if (FAILED(hr)) {
        LOG_ERROR("WHPXInitialize failed: 0x{:08X}", static_cast<uint32_t>(hr));
        m_initialized = false;
        return false;
    }

    m_initialized = true;
    LOG_INFO("WHPX initialized successfully");
    return true;
}

void WhpxContext::Shutdown() {
    if (m_partition) {
        DestroyPartition();
    }

    if (m_initialized) {
        WHPXShutdown();
        m_initialized = false;
        LOG_INFO("WHPX shutdown complete");
    }
}

bool WhpxContext::IsInitialized() const {
    return m_initialized;
}

bool WhpxContext::CreatePartition(uint32_t cpuCount, uint64_t ramMB) {
    if (!m_initialized) {
        LOG_ERROR("Cannot create partition: WHPX not initialized");
        return false;
    }

    if (m_partition) {
        LOG_WARN("Partition already exists, destroying first");
        DestroyPartition();
    }

    HRESULT hr = WHpCreatePartition(&m_partition);
    if (FAILED(hr) || !m_partition) {
        LOG_ERROR("WHpCreatePartition failed: 0x{:08X}", static_cast<uint32_t>(hr));
        return false;
    }

    m_cpuCount = cpuCount;
    m_ramMB = ramMB;

    LOG_INFO("Partition created: {} CPUs, {} MB RAM", cpuCount, ramMB);
    return true;
}

bool WhpxContext::SetupPartition() {
    if (!m_partition) {
        LOG_ERROR("Cannot setup partition: not created");
        return false;
    }

    // Set CPU count
    HRESULT hr = WHpSetPartitionProperty(
        m_partition,
        WHpPartitionPropertyProcessorCount,
        sizeof(m_cpuCount),
        &m_cpuCount
    );
    if (FAILED(hr)) {
        LOG_ERROR("Failed to set processor count: 0x{:08X}", static_cast<uint32_t>(hr));
        return false;
    }

    // Enable extended VM exits
    WHpExtendedVmExits extVmExits = {};
    extVmExits.X64CpuidExit = 1;
    extVmExits.X64RdmsrExit = 1;
    extVmExits.X64WrmsrExit = 1;
    extVmExits.X64IoPortExit = 1;
    extVmExits.X64HaltExit = 1;
    extVmExits.X64ApicWriteExit = 1;
    extVmExits.X64MemoryExceptionExit = 1;

    hr = WHpSetPartitionProperty(
        m_partition,
        WHpPartitionPropertyExtendedVmExits,
        sizeof(extVmExits),
        &extVmExits
    );
    if (FAILED(hr)) {
        LOG_ERROR("Failed to set extended VM exits: 0x{:08X}", static_cast<uint32_t>(hr));
        return false;
    }

    // Exception exit bitmap: NOT configured (let the guest handle its own exceptions).
    // Intercepting exceptions requires proper re-injection which is complex.
    // The kernel manages its own IDT and exception handling.

    // Setup partition (finalize configuration)
    hr = WHpSetupPartition(m_partition);
    if (FAILED(hr)) {
        LOG_ERROR("WHpSetupPartition failed: 0x{:08X}", static_cast<uint32_t>(hr));
        return false;
    }

    LOG_INFO("Partition setup complete: {} CPUs, extended exits enabled", m_cpuCount);
    return true;
}

void WhpxContext::DestroyPartition() {
    if (m_partition) {
        WHpDeletePartition(m_partition);
        m_partition = nullptr;
        LOG_INFO("Partition destroyed");
    }
}

WHPX_PARTITION_HANDLE WhpxContext::GetPartitionHandle() const {
    return m_partition;
}

WhpxCapabilities WhpxContext::ProbeCapabilities() {
    WhpxCapabilities caps = {};

    HRESULT hr = WHPXInitialize();
    if (FAILED(hr)) {
        caps.available = false;
        caps.errorMessage = std::format("WHPXInitialize failed: 0x{:08X}", static_cast<uint32_t>(hr));
        return caps;
    }

    caps.available = true;

    // Probe max CPU count
    WHPX_PARTITION_HANDLE probePartition = nullptr;
    hr = WHpCreatePartition(&probePartition);
    if (SUCCEEDED(hr) && probePartition) {
        // Get partition capabilities
        uint64_t maxCpus = 0;
        uint32_t propSize = sizeof(maxCpus);
        hr = WHpGetPartitionProperty(
            probePartition,
            WHpPartitionPropertyProcessorCount,
            &propSize,
            &maxCpus
        );
        if (SUCCEEDED(hr)) {
            caps.maxCpuCount = static_cast<uint32_t>(maxCpus);
        }

        // Try setting various configs to probe capabilities
        uint32_t testCpu = 1;
        WHpSetPartitionProperty(
            probePartition,
            WHpPartitionPropertyProcessorCount,
            sizeof(testCpu),
            &testCpu
        );

        WHpExtendedVmExits testExits = {};
        testExits.X64CpuidExit = 1;
        testExits.X64IoPortExit = 1;
        WHpSetPartitionProperty(
            probePartition,
            WHpPartitionPropertyExtendedVmExits,
            sizeof(testExits),
            &testExits
        );

        WHpDeletePartition(probePartition);
    }

    // Get OS version info for WHPX version
    caps.apiVersionMajor = 2;  // WHPX API v2 on Windows 10 20H1+
    caps.apiVersionMinor = 0;

    WHPXShutdown();

    if (caps.errorMessage.empty()) {
        caps.errorMessage = "WHPX available";
    }

    return caps;
}

} // namespace appex
