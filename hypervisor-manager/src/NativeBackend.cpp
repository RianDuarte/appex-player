#include "hypervisor-manager/NativeBackend.hpp"
#include "engine-core/Logger.hpp"

namespace appex {

NativeBackend::NativeBackend() = default;
NativeBackend::~NativeBackend() { Shutdown(); }

bool NativeBackend::Initialize() {
    LOG_WARN("NativeBackend: NOT IMPLEMENTED - requires kernel driver");
    return false;
}

void NativeBackend::Shutdown() {}

bool NativeBackend::CreatePartition(uint32_t, uint64_t) { return false; }
bool NativeBackend::DestroyPartition() { return false; }
bool NativeBackend::MapMemory(void*, uint64_t, size_t) { return false; }
bool NativeBackend::UnmapMemory(uint64_t, size_t) { return false; }
bool NativeBackend::CreateVcpu(uint32_t) { return false; }
bool NativeBackend::DestroyVcpu(uint32_t) { return false; }
bool NativeBackend::RunVcpu(uint32_t) { return false; }
bool NativeBackend::RequestStopVcpu(uint32_t) { return false; }
bool NativeBackend::SetRegisters(uint32_t, const CpuRegisters&) { return false; }
bool NativeBackend::GetRegisters(uint32_t, CpuRegisters&) { return false; }
bool NativeBackend::SetRegister(uint32_t, uint32_t, uint64_t) { return false; }
bool NativeBackend::GetRegister(uint32_t, uint32_t, uint64_t&) { return false; }

HypervisorBackendType NativeBackend::GetType() const {
    return HypervisorBackendType::NATIVE_VTX;
}

HypervisorCapabilities NativeBackend::GetCapabilities() const {
    HypervisorCapabilities caps{};
    caps.available = false;
    caps.name = "Native VT-x/AMD-V";
    caps.version = "0.0.0 (not implemented)";
    return caps;
}

void NativeBackend::SetExitHandler(IVmExitHandler*) {}

bool NativeBackend::IsAvailable() {
    // Check for VMX or SVM support via CPUID
    int info[4] = {0};
#if defined(__GNUC__) || defined(__clang__)
    __asm__ __volatile__(
        "cpuid"
        : "=a"(info[0]), "=b"(info[1]), "=c"(info[2]), "=d"(info[3])
        : "a"(1), "c"(0)
    );
#else
    info[2] = 0;
#endif
    bool vmx = (info[2] & (1 << 5)) != 0;
    bool svm = (info[2] & (1 << 2)) != 0;

    // Native backend is available if CPU supports virtualization AND
    // Hyper-V is NOT enabled (otherwise VT-x is taken by Hyper-V)
    // Check if Hyper-V is in control of VT-x
    // This requires checking MSR 0x3A (IA32_FEATURE_CONTROL)
    // For now, just report CPU capability
    return vmx || svm;
}

} // namespace appex
