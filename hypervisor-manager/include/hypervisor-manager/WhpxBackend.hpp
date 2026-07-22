#pragma once
#include "engine-core/modules/IHypervisorBackend.hpp"
#include <Windows.h>
#include <WinHvPlatform.h>
#include <WinHvEmulation.h>
#include <string>
#include <vector>
#include <memory>
#include <atomic>

namespace appex {

// WHPX backend implementation.
// Used when Hyper-V / WHPX is available on the system.
// This is an OPTIONAL backend, not the primary one.
class WhpxBackend : public IHypervisorBackend {
public:
    WhpxBackend();
    ~WhpxBackend() override;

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

    // Exit handler callback (bypasses abstract IVmExitHandler for direct WHP context dispatch)
    // Parameters: user context, VP handle, WHP exit context
    using DirectExitFn = bool (*)(void* context, WHPX_VP_HANDLE vp, const WHpRunVpExitContext& ctx);
    void SetDirectExitHandler(DirectExitFn fn, void* context);
    bool InjectInterrupt(uint32_t vcpuIndex, uint8_t vector);

    // WHPX-specific helpers (not part of interface)
    WHPX_PARTITION_HANDLE GetPartitionHandle() const;
    static bool IsAvailable();

private:
    // VCPU thread state
    struct VcpuState {
        WHPX_VP_HANDLE handle = nullptr;
        std::atomic<bool> stopRequested{ false };
        bool created = false;
    };

    WHPX_PARTITION_HANDLE m_partition = nullptr;
    bool m_initialized = false;
    uint32_t m_cpuCount = 0;
    uint64_t m_ramMB = 0;
    std::vector<std::unique_ptr<VcpuState>> m_vcpus;
    IVmExitHandler* m_exitHandler = nullptr;
    DirectExitFn m_directExitFn = nullptr;
    void* m_directExitCtx = nullptr;
    uint64_t m_qpcFreq = 0;

    // Map WHPX register IDs to abstract register IDs
    static WHpRegisterName MapRegId(uint32_t regId);
    static uint32_t MapRegName(WHpRegisterName name);

    // Translate WHPX exit to abstract exit
    VmExitReason TranslateExitReason(WHpRunVpExitReason whpReason);
    VmExitContext TranslateExitContext(const WHpRunVpExitContext& ctx);
    static const char* TranslateExitReasonName(WHpRunVpExitReason whpReason);

    // Partition setup
    bool SetupPartition();
};

} // namespace appex
