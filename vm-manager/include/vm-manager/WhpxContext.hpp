#pragma once
#include "engine-core/Types.hpp"
#include <Windows.h>
#include <WinHvPlatform.h>
#include <WinHvEmulation.h>
#include <string>
#include <memory>
#include <functional>

namespace appex {

struct WhpxCapabilities {
    bool available = false;
    uint32_t maxCpuCount = 0;
    uint64_t maxRamMB = 0;
    uint32_t partitionVersion = 0;
    uint32_t apiVersionMajor = 0;
    uint32_t apiVersionMinor = 0;
    std::string errorMessage;
};

class WhpxContext {
public:
    WhpxContext();
    ~WhpxContext();

    bool Initialize();
    void Shutdown();

    bool IsInitialized() const;

    bool CreatePartition(uint32_t cpuCount, uint64_t ramMB);
    bool SetupPartition();
    void DestroyPartition();

    WHPX_PARTITION_HANDLE GetPartitionHandle() const;

    static WhpxCapabilities ProbeCapabilities();

private:
    WHPX_PARTITION_HANDLE m_partition = nullptr;
    bool m_initialized = false;
    uint32_t m_cpuCount = 0;
    uint64_t m_ramMB = 0;
};

} // namespace appex
