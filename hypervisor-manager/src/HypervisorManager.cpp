#include "hypervisor-manager/HypervisorManager.hpp"
#include "hypervisor-manager/WhpxBackend.hpp"
#include "hypervisor-manager/NativeBackend.hpp"
#include "engine-core/Logger.hpp"
#include <Windows.h>

namespace appex {

SystemProbeResult HypervisorManager::Probe() {
    SystemProbeResult result;

    // OS version
    result.osVersion = "Windows 10+";

    // CPU virtualization support
    result.cpuVtxSupported = CheckCpuVtx();
    result.cpuAmdVSupported = CheckCpuAmdV();

    // Hyper-V state
    result.hyperVEnabled = CheckHyperVEnabled();

    // Probe individual backends
    result.nativeProbe = ProbeNative();
    result.whpxProbe = ProbeWhpx();

    // Determine if native is possible (VT-x available, Hyper-V not locking it)
    result.nativePossible = (result.cpuVtxSupported || result.cpuAmdVSupported)
                            && !result.hyperVEnabled;

    // Recommendation: WHPX first (functional today), Native later (VMX stubs)
    if (result.whpxProbe.available) {
        result.recommended = HypervisorBackendType::WHPX;
        result.recommendationReason = "WHPX backend (functional - boots Android today)";
    } else if (result.nativeProbe.available && result.nativePossible) {
        result.recommended = HypervisorBackendType::NATIVE_VTX;
        result.recommendationReason = "Native backend (VMX operations still stubs - requires implementation)";
    } else if (result.cpuVtxSupported || result.cpuAmdVSupported) {
        result.recommended = HypervisorBackendType::NATIVE_VTX;
        result.recommendationReason = "CPU supports virtualization but no backend available. Enable Hyper-V + WHPX.";
    } else {
        result.recommended = HypervisorBackendType::NONE;
        result.recommendationReason = "CPU does not support hardware virtualization (VT-x/AMD-V required)";
    }

    return result;
}

std::unique_ptr<IHypervisorBackend> HypervisorManager::CreateBest(const SystemProbeResult& probe) {
    // WHPX first - fully functional, boots Android today
    if (probe.whpxProbe.available) {
        auto backend = std::make_unique<WhpxBackend>();
        LOG_INFO("Selected backend: WHPX (functional)");
        return backend;
    }

    // NativeBackend as fallback (VMX operations still stubs - TO BE IMPLEMENTED)
    if (probe.nativeProbe.available && probe.nativePossible) {
        auto backend = std::make_unique<NativeBackend>();
        LOG_INFO("Selected backend: Native VT-x/AMD-V (stub - VMX not yet active)");
        return backend;
    }

    LOG_ERROR("No hypervisor backend available: {}", probe.recommendationReason);
    return nullptr;
}

std::unique_ptr<IHypervisorBackend> HypervisorManager::Create(HypervisorBackendType type) {
    switch (type) {
        case HypervisorBackendType::NATIVE_VTX:
            return std::make_unique<NativeBackend>();

        case HypervisorBackendType::WHPX:
            if (WhpxBackend::IsAvailable()) {
                return std::make_unique<WhpxBackend>();
            }
            LOG_WARN("WHPX backend requested but WHPX is not available");
            return nullptr;

        default:
            return nullptr;
    }
}

std::string HypervisorManager::GetErrorMessage(const SystemProbeResult& probe) {
    if (probe.recommended != HypervisorBackendType::NONE) return {};

    std::string msg;
    if (!probe.cpuVtxSupported && !probe.cpuAmdVSupported) {
        msg = "CPU does not support hardware virtualization (VT-x/AMD-V required).\n"
              "Please check if virtualization is enabled in BIOS/UEFI.";
    } else if (probe.hyperVEnabled && !probe.whpxProbe.available) {
        msg = "Hyper-V is enabled but WHPX is not available.\n"
              "Try enabling Windows Hypervisor Platform in Windows Features.";
    } else {
        msg = probe.recommendationReason;
    }
    return msg;
}

BackendProbeResult HypervisorManager::ProbeNative() {
    BackendProbeResult result;
    result.name = "Native VT-x/AMD-V";
    result.priority = 10;

    if (!CheckCpuVtx() && !CheckCpuAmdV()) {
        result.available = true;  // Backend exists as code
        result.errorMessage = "CPU virtualization not supported";
        return result;
    }

    // Check if we have VT-x available (not taken by Hyper-V)
    if (CheckHyperVEnabled()) {
        result.available = true;  // Code exists
        result.errorMessage = "VT-x is controlled by Hyper-V; Native backend unavailable until Hyper-V is disabled";
        return result;
    }

    // Native backend exists but driver is not implemented
    result.available = true;  // Will be implemented
    result.version = "0.0.0 (driver pending)";
    result.errorMessage = "Native backend requires kernel driver (not yet implemented)";
    return result;
}

BackendProbeResult HypervisorManager::ProbeWhpx() {
    BackendProbeResult result;
    result.name = "WHPX";
    result.priority = 5;

    if (!WhpxBackend::IsAvailable()) {
        result.available = false;
        result.errorMessage = "whpx.dll not found. Enable Hyper-V + Windows Hypervisor Platform.";
        return result;
    }

    result.available = true;
    result.version = "2.0";
    return result;
}

bool HypervisorManager::CheckCpuVtx() {
    int info[4] = {0};
#if defined(__GNUC__) || defined(__clang__)
    __asm__ __volatile__(
        "cpuid"
        : "=a"(info[0]), "=b"(info[1]), "=c"(info[2]), "=d"(info[3])
        : "a"(1), "c"(0)
    );
#else
    __cpuidex(info, 1, 0);
#endif
    return (info[2] & (1 << 5)) != 0;  // ECX bit 5 = VMX
}

bool HypervisorManager::CheckCpuAmdV() {
    int info[4] = {0};
#if defined(__GNUC__) || defined(__clang__)
    __asm__ __volatile__(
        "cpuid"
        : "=a"(info[0]), "=b"(info[1]), "=c"(info[2]), "=d"(info[3])
        : "a"(0x80000001), "c"(0)
    );
#else
    __cpuidex(info, 0x80000001, 0);
#endif
    return (info[2] & (1 << 2)) != 0;  // ECX bit 2 = SVM
}

bool HypervisorManager::CheckHyperVEnabled() {
    // Check if Hyper-V is running by trying to open the hypervisor device
    HANDLE hvDevice = CreateFileW(L"\\\\.\\HyperV",
                                   GENERIC_READ, 0, nullptr,
                                   OPEN_EXISTING, 0, nullptr);
    if (hvDevice != INVALID_HANDLE_VALUE) {
        CloseHandle(hvDevice);
        return true;
    }

    // Check via Windows API
    // If we can detect a hypervisor via CPUID, it might be Hyper-V
    int info[4] = {0};
#if defined(__GNUC__) || defined(__clang__)
    __asm__ __volatile__(
        "cpuid"
        : "=a"(info[0]), "=b"(info[1]), "=c"(info[2]), "=d"(info[3])
        : "a"(1), "c"(0)
    );
#else
    __cpuidex(info, 1, 0);
#endif
    bool hypervisorPresent = (info[2] & (1 << 31)) != 0;

    // Also check for WHPX specifically
    if (hypervisorPresent) {
        // Could be Hyper-V or another hypervisor
        // Check for Hyper-V specific CPUID leaf
        int hvInfo[4] = {0};
#if defined(__GNUC__) || defined(__clang__)
        __asm__ __volatile__(
            "cpuid"
            : "=a"(hvInfo[0]), "=b"(hvInfo[1]), "=c"(hvInfo[2]), "=d"(hvInfo[3])
            : "a"(0x40000000), "c"(0)
        );
#else
        __cpuidex(hvInfo, 0x40000000, 0);
#endif
        // Check for "Microsoft Hv" signature
        if (hvInfo[1] == 0x7263694D && hvInfo[2] == 0x666F736F && hvInfo[3] == 0x76482074) {
            return true;
        }
    }

    return false;
}

} // namespace appex
