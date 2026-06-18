#include "vm-manager/VmManager.hpp"
#include "hypervisor-manager/HypervisorManager.hpp"
#include "vm-manager/VirtioMmioDevice.hpp"
#include "vm-manager/VirtioBlock.hpp"
#include "vm-manager/VirtioSerial.hpp"
#include "vm-manager/VirtioNet.hpp"
#include "engine-core/Logger.hpp"
#include <format>

namespace appex {

constexpr uint64_t VIRTIO_MMIO_BASE = 0xFEB00000;
constexpr uint64_t VIRTIO_MMIO_STRIDE = 0x200;
constexpr uint64_t APIC_BASE = 0xFEE00000;
constexpr uint64_t APIC_SIZE = 0x1000;

VmManager::VmManager(EventBus* eventBus)
    : m_eventBus(eventBus)
{
    m_state.store(VmState::UNINITIALIZED);
}

VmManager::~VmManager() { Shutdown(); }

bool VmManager::Initialize(const VmConfig& config) {
    m_config = config;
    LOG_INFO("VmManager initializing: {} CPUs, {} MB RAM", config.cpuCount, config.ramMB);

    // Detect and create the best hypervisor backend
    auto probe = HypervisorManager::Probe();
    LOG_INFO("Hypervisor probe: {}", probe.recommendationReason);

    m_hypervisor = HypervisorManager::CreateBest(probe);
    if (!m_hypervisor) {
        LOG_ERROR("No hypervisor backend available: {}",
                  HypervisorManager::GetErrorMessage(probe));
        TransitionTo(VmState::ERROR);
        return false;
    }
    LOG_INFO("Using backend: {}", probe.recommendationReason);

    // Set this VmManager as the exit handler for the backend
    m_hypervisor->SetExitHandler(this);

    // Create core components
    m_memory = std::make_unique<VirtualMemory>();
    m_exitHandler = std::make_unique<VmExitHandler>(m_memory.get());
    m_boot = std::make_unique<BootManager>();
    m_health = std::make_unique<HealthMonitor>(this);

    TransitionTo(VmState::CREATED);
    LOG_INFO("VmManager initialized");
    return true;
}

void VmManager::Shutdown() {
    if (m_state.load() == VmState::UNINITIALIZED) return;

    LOG_INFO("VmManager shutting down");

    if (m_health) m_health->Stop();

    // Stop VCPU threads
    for (auto& thread : m_vcpuThreads) {
        if (thread.joinable()) thread.join();
    }
    m_vcpuThreads.clear();

    m_virtioDevices.clear();
    m_health.reset();
    m_boot.reset();
    m_exitHandler.reset();

    if (m_memory) m_memory->Free();

    // Shutdown hypervisor backend (regardless of type)
    if (m_hypervisor) {
        m_hypervisor->DestroyPartition();
        m_hypervisor->Shutdown();
    }
    m_hypervisor.reset();
    m_memory.reset();

    TransitionTo(VmState::UNINITIALIZED);
    LOG_INFO("VmManager shutdown complete");
}

bool VmManager::CreateVm() {
    if (m_state.load() != VmState::CREATED) {
        LOG_ERROR("Cannot create VM: invalid state {}", static_cast<int>(m_state.load()));
        return false;
    }

    LOG_INFO("Creating VM with backend: {}",
             (m_hypervisor ? "available" : "none"));

    if (!m_hypervisor) {
        LOG_ERROR("No hypervisor backend");
        TransitionTo(VmState::ERROR);
        return false;
    }

    // Initialize hypervisor
    if (!m_hypervisor->Initialize()) {
        LOG_ERROR("Failed to initialize hypervisor backend");
        TransitionTo(VmState::ERROR);
        return false;
    }

    // Create partition
    if (!m_hypervisor->CreatePartition(m_config.cpuCount, m_config.ramMB)) {
        LOG_ERROR("Failed to create partition");
        TransitionTo(VmState::ERROR);
        return false;
    }

    // Allocate and map memory
    if (!m_memory->Allocate(m_hypervisor.get(), m_config.ramMB)) {
        LOG_ERROR("Failed to allocate memory");
        TransitionTo(VmState::ERROR);
        return false;
    }

    // Create VCPUs via hypervisor backend
    for (uint32_t i = 0; i < m_config.cpuCount; i++) {
        if (!m_hypervisor->CreateVcpu(i)) {
            LOG_ERROR("Failed to create VCPU {}", i);
            TransitionTo(VmState::ERROR);
            return false;
        }
    }

    // Register APIC MMIO range
    m_exitHandler->RegisterMmioRange(APIC_BASE, APIC_SIZE,
        [](uint64_t gpa, uint32_t) -> uint64_t { return 0; },
        [](uint64_t gpa, uint64_t value, uint32_t) {
            // Accept APIC writes silently
        });

    // Create virtio devices
    SetupDevices();

    LOG_INFO("VM created: {} VCPUs, {} MB RAM", m_config.cpuCount, m_config.ramMB);
    return true;
}

bool VmManager::Boot() {
    if (m_state.load() != VmState::CREATED) {
        LOG_ERROR("Cannot boot: VM not created");
        return false;
    }

    TransitionTo(VmState::BOOTING);
    EmitVmEvent(SystemEvent::VM_STATE_CHANGED);
    LOG_INFO("Starting VM boot...");

    // Load kernel
    if (!m_config.kernelPath.empty()) {
        if (!m_boot->LoadKernel(m_memory.get(), m_config.kernelPath)) {
            LOG_ERROR("Failed to load kernel");
            TransitionTo(VmState::ERROR);
            return false;
        }
    }

    // Load ramdisk
    if (!m_config.ramdiskPath.empty()) {
        if (!m_boot->LoadRamdisk(m_memory.get(), m_config.ramdiskPath)) {
            LOG_ERROR("Failed to load ramdisk");
            TransitionTo(VmState::ERROR);
            return false;
        }
    }

    // Android kernel cmdline
    m_boot->SetCmdline(
        "console=ttyS0 "
        "androidboot.hardware=appex "
        "androidboot.selinux=permissive "
        "root=/dev/vda "
        "virtio_mmio.device=4K@0xFEB00000:5 "
        "virtio_mmio.device=4K@0xFEB00200:6 "
        "virtio_mmio.device=4K@0xFEB00400:7 "
        "quiet "
    );

    if (!m_boot->PrepareBoot(m_memory.get())) {
        LOG_ERROR("Failed to prepare boot");
        TransitionTo(VmState::ERROR);
        return false;
    }

    // Set up minimal GDT for 32-bit protected mode entry
    constexpr uint64_t GDT_GPA = 0x800;
    m_memory->WriteQword(GDT_GPA, 0);
    m_memory->WriteQword(GDT_GPA + 8, 0x00CF9B000000FFFF);
    m_memory->WriteQword(GDT_GPA + 16, 0x00CF93000000FFFF);

    // Set initial register state for 32-bit protected mode
    uint64_t entryPoint = m_boot->GetEntryPoint();
    LOG_INFO("Setting VCPU state for 32-bit entry at 0x{:X}", entryPoint);

    for (uint32_t i = 0; i < m_config.cpuCount; i++) {
        CpuRegisters regs{};
        regs.rip = entryPoint;
        regs.rflags = 0x00000002;
        regs.cs = 0x08;
        regs.ds = 0x10;
        regs.es = 0x10;
        regs.fs = 0x10;
        regs.gs = 0x10;
        regs.ss = 0x10;
        regs.cr0 = 0x00000001; // PE only
        regs.cr4 = 0;
        regs.cr3 = 0;
        regs.efer = 0;
        regs.gdtr = GDT_GPA;
        regs.rsp = 0xFFE00000;

        m_hypervisor->SetRegisters(i, regs);
    }

    EmitVmEvent(SystemEvent::VM_BOOT_PROGRESS);
    LOG_INFO("Boot state ready: entry=0x{:X}", entryPoint);
    return true;
}

bool VmManager::ShutdownVm() {
    VmState expected = VmState::RUNNING;
    if (!m_state.compare_exchange_strong(expected, VmState::STOPPING)) {
        return false;
    }

    LOG_INFO("Shutting down VM...");

    for (auto& thread : m_vcpuThreads) {
        if (thread.joinable()) thread.join();
    }
    m_vcpuThreads.clear();

    if (m_health) m_health->Stop();
    TransitionTo(VmState::STOPPED);
    EmitVmEvent(SystemEvent::VM_STATE_CHANGED);
    return true;
}

bool VmManager::Reset() { ShutdownVm(); return CreateVm(); }
VmState VmManager::GetState() const { return m_state.load(); }

VmInfo VmManager::GetInfo() const {
    VmInfo info = m_info;
    info.state = m_state.load();
    info.cpuCount = m_config.cpuCount;
    info.ramMB = m_config.ramMB;
    if (m_health) {
        auto h = m_health->GetStatus();
        info.uptimeMs = h.uptimeMs;
        info.hostCpuUsage = h.hostCpuUsage;
    }
    return info;
}

bool VmManager::SetCpuCount(uint32_t count) {
    if (m_state.load() != VmState::CREATED) return false;
    m_config.cpuCount = count;
    return true;
}

bool VmManager::SetRamSize(uint64_t mb) {
    if (m_state.load() != VmState::CREATED) return false;
    m_config.ramMB = mb;
    return true;
}

bool VmManager::CreateSnapshot(const std::string&) { return false; }
bool VmManager::RestoreSnapshot(const std::string&) { return false; }
std::vector<std::string> VmManager::ListSnapshots() { return {}; }

void VmManager::SetCrashCallback(CrashCallback cb) { m_crashCallback = std::move(cb); }
void VmManager::SetStateChangeCallback(StateChangeCallback cb) { m_stateChangeCallback = std::move(cb); }

IHypervisorBackend* VmManager::GetHypervisor() const { return m_hypervisor.get(); }
VirtualMemory* VmManager::GetMemory() { return m_memory.get(); }
VmExitHandler* VmManager::GetExitHandler() { return m_exitHandler.get(); }
BootManager* VmManager::GetBootManager() { return m_boot.get(); }
HealthMonitor* VmManager::GetHealthMonitor() { return m_health.get(); }

std::vector<VirtioMmioDevice*> VmManager::GetVirtioDevices() const {
    std::vector<VirtioMmioDevice*> devices;
    for (const auto& [name, dev] : m_virtioDevices) {
        devices.push_back(dev.get());
    }
    return devices;
}

VirtioMmioDevice* VmManager::GetVirtioDevice(const std::string& name) const {
    auto it = m_virtioDevices.find(name);
    return it != m_virtioDevices.end() ? it->second.get() : nullptr;
}

void VmManager::TransitionTo(VmState newState) {
    VmState oldState = m_state.exchange(newState);
    if (oldState != newState) {
        LOG_INFO("VM state: {} -> {}", static_cast<int>(oldState), static_cast<int>(newState));
        if (m_stateChangeCallback) m_stateChangeCallback(oldState, newState);
        EmitVmEvent(SystemEvent::VM_STATE_CHANGED);
    }
}

void VmManager::OnCrash(const std::string& reason) {
    LOG_CRITICAL("VM crash: {}", reason);
    TransitionTo(VmState::CRASHED);
    if (m_crashCallback) m_crashCallback(1);
}

void VmManager::EmitVmEvent(SystemEvent type) {
    if (!m_eventBus) return;
    m_eventBus->Publish({ type, std::chrono::system_clock::now(), std::make_any<VmInfo>(GetInfo()) });
}

// ============================================================
// IVmExitHandler implementation
// Dispatches abstract VM exits to the specific handler
// ============================================================
bool VmManager::HandleExit(const VmExitContext& ctx) {
    // Convert abstract exit to WHPX-specific handling
    // (this bridges the abstract IHypervisorBackend with our WHPX-based handlers)
    //
    // As of Phase 2.8, the actual exit handling is done by VmExitHandler
    // which works with WHPX-style contexts. The abstract interface
    // will be fully adopted once NativeBackend is implemented.
    //
    // For now, the WhpxBackend directly calls VmExitHandler internally.
    // This method is here for the abstract path.
    return m_exitHandler ? true : false;
}

void VmManager::SetupDevices() {
    uint64_t gpa = VIRTIO_MMIO_BASE;
    uint32_t irq = 5;

    auto block = std::make_unique<VirtioBlock>(gpa, irq);
    m_virtioDevices["block"] = std::move(block);
    gpa += VIRTIO_MMIO_STRIDE; irq++;

    auto net = std::make_unique<VirtioNet>(gpa, irq);
    m_virtioDevices["net"] = std::move(net);
    gpa += VIRTIO_MMIO_STRIDE; irq++;

    auto serial = std::make_unique<VirtioSerial>(gpa, irq);
    m_virtioDevices["serial"] = std::move(serial);

    // Register memory helpers and MMIO ranges for each device
    auto* self = this;
    for (auto& [name, device] : m_virtioDevices) {
        device->m_readByte = [self](uint64_t gpa) -> uint8_t {
            return self->m_memory->ReadByte(gpa);
        };
        device->m_writeByte = [self](uint64_t gpa, uint8_t val) {
            self->m_memory->WriteByte(gpa, val);
        };
        device->m_readMem = [self](void* dst, uint64_t src, size_t size) {
            self->m_memory->CopyFromGuest(dst, src, size);
        };
        device->m_writeMem = [self](uint64_t dst, const void* src, size_t size) {
            self->m_memory->CopyToGuest(dst, src, size);
        };

        m_exitHandler->RegisterMmioRange(
            device->GetMmioGpa(), device->GetMmioSize(),
            [device](uint64_t gpa, uint32_t size) -> uint64_t {
                return device->MmioRead(static_cast<uint32_t>(gpa - device->GetMmioGpa()));
            },
            [device](uint64_t gpa, uint64_t value, uint32_t size) {
                device->MmioWrite(static_cast<uint32_t>(gpa - device->GetMmioGpa()),
                                  static_cast<uint32_t>(value));
            }
        );
    }

    LOG_INFO("Virtio devices created: block, net, serial");
}

bool VmManager::RunVcpu(uint32_t index) {
    LOG_INFO("Starting VCPU {}", index);
    return m_hypervisor ? m_hypervisor->RunVcpu(index) : false;
}

} // namespace appex
