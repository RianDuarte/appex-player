#pragma once
#include "engine-core/modules/IHypervisorBackend.hpp"
#include <memory>
#include <string>

namespace appex {

// Detection result for each backend
struct BackendProbeResult {
    bool available = false;
    std::string name;
    std::string version;
    std::string errorMessage;
    int priority = 0;  // Higher = preferred
};

// Full system probe
struct SystemProbeResult {
    bool cpuVtxSupported = false;
    bool cpuAmdVSupported = false;
    bool hyperVEnabled = false;
    bool whpxAvailable = false;
    bool nativePossible = false;  // VT-x available but Hyper-V off
    std::string osVersion;

    BackendProbeResult nativeProbe;
    BackendProbeResult whpxProbe;

    HypervisorBackendType recommended = HypervisorBackendType::NONE;
    std::string recommendationReason;
};

// HypervisorManager: probes available backends and creates the best one.
//
// Priority:
//   1. NativeBackend (VT-x/AMD-V direct, no Hyper-V dependency)
//   2. WhpxBackend (WHXP via Hyper-V, if available)
//   3. None (error)
//
// Usage:
//   auto probe = HypervisorManager::Probe();
//   auto backend = HypervisorManager::CreateBest(probe);
//   if (backend) { backend->Initialize(); }
class HypervisorManager {
public:
    // Probe all available backends
    static SystemProbeResult Probe();

    // Create the best available backend based on probe result
    static std::unique_ptr<IHypervisorBackend> CreateBest(const SystemProbeResult& probe);

    // Create a specific backend by type
    static std::unique_ptr<IHypervisorBackend> Create(HypervisorBackendType type);

    // Get human-readable error message for probe result
    static std::string GetErrorMessage(const SystemProbeResult& probe);

private:
    // Probe individual backends
    static BackendProbeResult ProbeNative();
    static BackendProbeResult ProbeWhpx();

    // CPU feature detection
    static bool CheckCpuVtx();
    static bool CheckCpuAmdV();
    static bool CheckHyperVEnabled();
};

} // namespace appex
