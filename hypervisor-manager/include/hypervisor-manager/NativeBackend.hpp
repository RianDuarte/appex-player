#pragma once
#include "engine-core/modules/IHypervisorBackend.hpp"
#include <cstdint>
#include <string>

namespace appex {

// Native hypervisor backend (VT-x / AMD-V).
// Primary backend - no dependency on Hyper-V or WHPX.
//
// WARNING: This backend is NOT IMPLEMENTED yet.
// It requires a kernel driver for VMX root mode operations.
// The driver development is tracked separately.
//
// Current status: STUB - returns errors for all operations.
// Will be implemented after the WHPX backend is fully validated.
class NativeBackend : public IHypervisorBackend {
public:
    NativeBackend();
    ~NativeBackend() override;

    // IHypervisorBackend
    bool Initialize() override;
    void Shutdown() override;

    bool CreatePartition(uint32_t cpuCount, uint64_t ramMB) override;
    bool DestroyPartition() override;

    bool MapMemory(void* hostVa, uint64_t gpa, size_t size) override;
    bool UnmapMemory(uint64_t gpa, size_t size) override;

    bool CreateVcpu(uint32_t index) override;
    bool DestroyVcpu(uint32_t index) override;
    bool RunVcpu(uint32_t index) override;
    bool RequestStopVcpu(uint32_t index) override;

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
    IVmExitHandler* m_exitHandler = nullptr;
};

} // namespace appex
