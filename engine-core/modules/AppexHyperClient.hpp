#pragma once

#include "engine-core/Types.hpp"
#include <string>
#include <memory>

namespace appex {

struct DriverStatusSnapshot {
    bool DriverAvailable = false;
    bool DeviceOpen = false;
    bool AbiOk = false;
    std::string DriverName;
    std::string PhaseName;
    std::string BuildId;
    uint32_t VersionMajor = 0;
    uint32_t VersionMinor = 0;
    uint32_t VersionPatch = 0;
    bool RuntimeAllowed = false;
    bool FinalHardBlock = false;
    bool VmxEnabled = false;
    bool VmcsAllocated = false;
    bool HyperPlatformLinked = false;
    bool AndroidBootAllowed = false;
    bool PingOk = false;
    uint64_t PingCounter = 0;

    // VMX capability
    bool VmxCapabilityQueried = false;
    bool CpuidVmxSupported = false;
    bool CpuidHypervisorPresent = false;
    bool FeatureControlLocked = false;
    bool FeatureControlVmxOutsideSmx = false;
    bool VmxBasicReadable = false;
    uint64_t VmxBasicRaw = 0;
    uint32_t VmxRevisionId = 0;
    uint32_t VmxRegionSize = 0;
    uint32_t VmxMemoryType = 0;
    bool VmxTrueControlsSupported = false;
    bool VmxAllowedForNextPhase = false;

    uint32_t LastErrorCode = 0;
    std::string LastErrorMessage;
    std::string Timestamp;
};

class AppexHyperClient {
public:
    AppexHyperClient();
    ~AppexHyperClient();

    bool Open();
    void Close();
    bool IsAvailable() const;

    DriverStatusSnapshot GetFullStatusSnapshot();

private:
    class Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace appex
