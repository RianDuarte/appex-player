#pragma once
#include "engine-core/modules/IVmManager.hpp"
#include "engine-core/modules/IHypervisorBackend.hpp"
#include "engine-core/EventBus.hpp"
#include "VirtualMemory.hpp"
#include "VmExitHandler.hpp"
#include "BootManager.hpp"
#include "HealthMonitor.hpp"
#include "VirtioMmioDevice.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <atomic>
#include <thread>

namespace appex {

class VmManager : public IVmManager, public IVmExitHandler {
public:
    explicit VmManager(EventBus* eventBus);
    ~VmManager() override;

    // IVmManager
    bool Initialize(const VmConfig& config) override;
    void Shutdown() override;

    bool CreateVm() override;
    bool Boot() override;
    bool ShutdownVm() override;
    bool Reset() override;

    VmState GetState() const override;
    VmInfo GetInfo() const override;

    bool SetCpuCount(uint32_t count) override;
    bool SetRamSize(uint64_t mb) override;

    bool CreateSnapshot(const std::string& name) override;
    bool RestoreSnapshot(const std::string& name) override;
    std::vector<std::string> ListSnapshots() override;

    void SetCrashCallback(CrashCallback cb) override;
    void SetStateChangeCallback(StateChangeCallback cb) override;

    // IVmExitHandler
    bool HandleExit(const VmExitContext& ctx) override;

    // Sub-component access
    IHypervisorBackend* GetHypervisor() const;
    VirtualMemory* GetMemory();
    VmExitHandler* GetExitHandler();
    BootManager* GetBootManager();
    HealthMonitor* GetHealthMonitor();

    // Framebuffer info (for Win32 display window)
    struct FramebufferInfo {
        static constexpr uint64_t GPA = 0x7F800000; // Just below 2GB
        static constexpr uint32_t WIDTH = 1920;
        static constexpr uint32_t HEIGHT = 1080;
        static constexpr uint32_t BPP = 32;
        static constexpr uint32_t SIZE = WIDTH * HEIGHT * (BPP / 8); // ~8MB
        void* hostVa = nullptr;
    };
    const FramebufferInfo& GetFramebufferInfo() const { return m_fbInfo; }
    void SetFramebufferHostVa(void* va) { m_fbInfo.hostVa = va; }

    // Virtio device access
    std::vector<VirtioMmioDevice*> GetVirtioDevices() const;
    VirtioMmioDevice* GetVirtioDevice(const std::string& name) const;

    template<typename T>
    T* GetVirtioDeviceAs(const std::string& name) const {
        return static_cast<T*>(GetVirtioDevice(name));
    }

    // State management
    void TransitionTo(VmState newState);
    void OnCrash(const std::string& reason);

private:
    EventBus* m_eventBus;
    VmConfig m_config;
    VmInfo m_info;
    std::atomic<VmState> m_state{ VmState::UNINITIALIZED };

    // Hypervisor backend (abstracted - can be Native or WHPX)
    std::unique_ptr<IHypervisorBackend> m_hypervisor;

    // Framebuffer info
    FramebufferInfo m_fbInfo;

    // Core components
    std::unique_ptr<VirtualMemory> m_memory;
    std::unique_ptr<VmExitHandler> m_exitHandler;
    std::unique_ptr<BootManager> m_boot;
    std::unique_ptr<HealthMonitor> m_health;

    // PIT timer IRQ injection thread
    std::atomic<bool> m_timerRunning{ false };
    std::thread m_timerThread;

    // Virtio devices
    std::unordered_map<std::string, std::unique_ptr<VirtioMmioDevice>> m_virtioDevices;

    // VCPU execution threads
    std::vector<std::thread> m_vcpuThreads;

    // Callbacks
    CrashCallback m_crashCallback;
    StateChangeCallback m_stateChangeCallback;

    bool SetupDevices();
    bool RunVcpu(uint32_t index);
    void EmitVmEvent(SystemEvent type);
};

} // namespace appex
