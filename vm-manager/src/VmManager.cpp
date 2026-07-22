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
    LOG_INFO("[AUDIT] VmManager::Initialize cpu={} ram={}MB", config.cpuCount, config.ramMB);

    // [AUDIT] STEP 1: Probe hypervisor backends
    LOG_INFO("[AUDIT] Step 1: HypervisorManager::Probe()");
    auto probe = HypervisorManager::Probe();
    LOG_INFO("[AUDIT] Probe result: recommended={} reason={} whpx={} native={}",
             static_cast<int>(probe.recommended),
             probe.recommendationReason,
             probe.whpxProbe.available,
             probe.nativeProbe.available);

    // [AUDIT] STEP 2: Create backend
    LOG_INFO("[AUDIT] Step 2: HypervisorManager::CreateBest()");
    m_hypervisor = HypervisorManager::CreateBest(probe);
    if (!m_hypervisor) {
        LOG_ERROR("[AUDIT] FAIL: No backend created: {}",
                  HypervisorManager::GetErrorMessage(probe));
        TransitionTo(VmState::ERROR);
        return false;
    }
    LOG_INFO("[AUDIT] PASS: Backend created: type={}", static_cast<int>(m_hypervisor->GetType()));

    // [AUDIT] STEP 3: Initialize backend
    LOG_INFO("[AUDIT] Step 3: m_hypervisor->Initialize()");
    if (!m_hypervisor->Initialize()) {
        LOG_ERROR("[AUDIT] FAIL: Backend initialization");
        TransitionTo(VmState::ERROR);
        return false;
    }
    LOG_INFO("[AUDIT] PASS: Backend initialized");

    // Set this VmManager as the exit handler for the backend
    LOG_INFO("[AUDIT] Step 4: SetExitHandler()");
    m_hypervisor->SetExitHandler(this);

    // Create core components
    LOG_INFO("[AUDIT] Step 5: Creating core components");
    m_memory = std::make_unique<VirtualMemory>();
    m_exitHandler = std::make_unique<VmExitHandler>(m_memory.get());
    m_boot = std::make_unique<BootManager>();
    m_health = std::make_unique<HealthMonitor>(this);
    LOG_INFO("[AUDIT] PASS: Components created");

    TransitionTo(VmState::CREATED);
    LOG_INFO("[AUDIT] PASS: VmManager initialized");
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
        LOG_ERROR("[AUDIT] FAIL: Cannot create VM - invalid state {}", static_cast<int>(m_state.load()));
        return false;
    }

    if (!m_hypervisor) {
        LOG_ERROR("[AUDIT] FAIL: No hypervisor backend");
        TransitionTo(VmState::ERROR);
        return false;
    }

    LOG_INFO("[AUDIT] VmManager::CreateVm cpu={} ram={}MB",
             m_config.cpuCount, m_config.ramMB);

    // [AUDIT] STEP 1: Create partition
    LOG_INFO("[AUDIT] Step 1: m_hypervisor->CreatePartition({}, {} MB)",
             m_config.cpuCount, m_config.ramMB);
    if (!m_hypervisor->CreatePartition(m_config.cpuCount, m_config.ramMB)) {
        LOG_ERROR("[AUDIT] FAIL: CreatePartition");
        TransitionTo(VmState::ERROR);
        return false;
    }
    LOG_INFO("[AUDIT] PASS: Partition created");

    // [AUDIT] STEP 2: Allocate and map memory
    LOG_INFO("[AUDIT] Step 2: m_memory->Allocate({} MB)", m_config.ramMB);
    if (!m_memory->Allocate(m_hypervisor.get(), m_config.ramMB)) {
        LOG_ERROR("[AUDIT] FAIL: Memory allocation");
        TransitionTo(VmState::ERROR);
        return false;
    }
    LOG_INFO("[AUDIT] PASS: Memory allocated and mapped");

    // [AUDIT] STEP 3: Create VCPUs
    LOG_INFO("[AUDIT] Step 3: Creating {} VCPUs", m_config.cpuCount);
    for (uint32_t i = 0; i < m_config.cpuCount; i++) {
        LOG_INFO("[AUDIT]   Creating VCPU {}", i);
        if (!m_hypervisor->CreateVcpu(i)) {
            LOG_ERROR("[AUDIT] FAIL: CreateVcpu {}", i);
            TransitionTo(VmState::ERROR);
            return false;
        }
    }
    LOG_INFO("[AUDIT] PASS: VCPUs created");

    // [AUDIT] STEP 4: Register APIC MMIO range
    LOG_INFO("[AUDIT] Step 4: Register APIC MMIO @ GPA 0x{:X}", APIC_BASE);
    m_exitHandler->RegisterMmioRange(APIC_BASE, APIC_SIZE,
        [](uint64_t gpa, uint32_t) -> uint64_t { return 0; },
        [](uint64_t gpa, uint64_t value, uint32_t) {
        });

    // [AUDIT] STEP 5: Setup Virtio devices
    LOG_INFO("[AUDIT] Step 5: SetupDevices()");
    SetupDevices();

    LOG_INFO("[AUDIT] PASS: VmManager::CreateVm complete");
    return true;
}

bool VmManager::Boot() {
    if (m_state.load() != VmState::CREATED) {
        LOG_ERROR("[AUDIT] FAIL: Cannot boot - state={}", static_cast<int>(m_state.load()));
        return false;
    }

    TransitionTo(VmState::BOOTING);
    LOG_INFO("[AUDIT] VmManager::Boot started");

    // [AUDIT] STEP 1: Load kernel
    LOG_INFO("[AUDIT] Step 1: Loading kernel from '{}'", m_config.kernelPath);
    if (!m_config.kernelPath.empty()) {
        if (!m_boot->LoadKernel(m_memory.get(), m_config.kernelPath)) {
            LOG_ERROR("[AUDIT] FAIL: LoadKernel");
            TransitionTo(VmState::ERROR);
            return false;
        }
        LOG_INFO("[AUDIT] PASS: Kernel loaded, entry=0x{:X}", m_boot->GetEntryPoint());
    } else {
        LOG_ERROR("[AUDIT] FAIL: No kernel path configured");
        TransitionTo(VmState::ERROR);
        return false;
    }

    // [AUDIT] STEP 2: Load ramdisk
    if (!m_config.ramdiskPath.empty()) {
        LOG_INFO("[AUDIT] Step 2: Loading ramdisk from '{}'", m_config.ramdiskPath);
        if (!m_boot->LoadRamdisk(m_memory.get(), m_config.ramdiskPath)) {
            LOG_ERROR("[AUDIT] FAIL: LoadRamdisk");
            TransitionTo(VmState::ERROR);
            return false;
        }
        LOG_INFO("[AUDIT] PASS: Ramdisk loaded at GPA 0x{:X}, size={}",
                 m_boot->GetBootInfo().ramdiskGpa, m_boot->GetBootInfo().ramdiskSize);
    } else {
        LOG_INFO("[AUDIT] Step 2: Skipped (no ramdisk)");
    }

    // [AUDIT] STEP 3: Load system image into VirtioBlock
    if (!m_config.systemImagePath.empty()) {
        LOG_INFO("[AUDIT] Step 3: Loading system image into VirtioBlock");
        auto* block = GetVirtioDeviceAs<VirtioBlock>("block");
        if (block) {
            if (block->LoadImage(m_config.systemImagePath)) {
                LOG_INFO("[AUDIT] PASS: System image loaded, {} sectors, {} MB",
                         block->GetSectorCount(), block->GetCapacity() / (1024*1024));
            } else {
                LOG_ERROR("[AUDIT] FAIL: System image load failed");
            }
        } else {
            LOG_ERROR("[AUDIT] FAIL: VirtioBlock device not found");
        }
    } else {
        LOG_INFO("[AUDIT] Step 3: Skipped (no system image)");
    }

    // [AUDIT] STEP 4: Set cmdline
    LOG_INFO("[AUDIT] Step 4: Building kernel cmdline");
    std::string cmdline =
        "console=ttyS0,115200 "
        "console=tty0 "
        "androidboot.hardware=appex "
        "androidboot.selinux=permissive ";
    if (!m_config.systemImagePath.empty()) {
        cmdline += "root=/dev/vda ro ";
    } else {
        cmdline += "root=/dev/ram0 ";
    }
    cmdline +=
        "virtio_mmio.device=4K@0xFEB00000:5 "
        "virtio_mmio.device=4K@0xFEB00200:6 "
        "virtio_mmio.device=4K@0xFEB00400:7 "
        "quiet ";
    LOG_INFO("[AUDIT] Cmdline: {}", cmdline);
    m_boot->SetCmdline(cmdline);

    // [AUDIT] STEP 5: Prepare boot (page tables + ACPI)
    LOG_INFO("[AUDIT] Step 5: PrepareBoot()");
    if (!m_boot->PrepareBoot(m_memory.get())) {
        LOG_ERROR("[AUDIT] FAIL: PrepareBoot");
        TransitionTo(VmState::ERROR);
        return false;
    }
    LOG_INFO("[AUDIT] PASS: Boot prepared (page tables at GPA 0x{:X})",
             m_boot->GetBootInfo().pagetableGpa);

    // [AUDIT] STEP 6: Write GDT
    LOG_INFO("[AUDIT] Step 6: Writing GDT at GPA 0x800");
    constexpr uint64_t GDT_GPA = 0x800;
    m_memory->WriteQword(GDT_GPA, 0);
    m_memory->WriteQword(GDT_GPA + 8, 0x00CF9B000000FFFF);
    m_memory->WriteQword(GDT_GPA + 16, 0x00CF93000000FFFF);
    LOG_INFO("[AUDIT] PASS: GDT written (null, code32, data32)");

    // [AUDIT] STEP 7: Set registers
    uint64_t entryPoint = m_boot->GetEntryPoint();
    LOG_INFO("[AUDIT] Step 7: Setting VCPU registers (entry=0x{:X})", entryPoint);

    for (uint32_t i = 0; i < m_config.cpuCount; i++) {
        CpuRegisters regs{};
        regs.rip = entryPoint;
        regs.rflags = 0x00000002;
        regs.cs = 0x08;      // GDT index 1: 32-bit code segment
        regs.ds = 0x10;      // GDT index 2: 32-bit data segment
        regs.es = 0x10;
        regs.fs = 0x10;
        regs.gs = 0x10;
        regs.ss = 0x10;
        regs.cr0 = 0x00000001; // PE=1, PG=0 (protected mode, no paging)
        regs.cr4 = 0;
        regs.cr3 = 0;
        regs.efer = 0;         // No long mode yet
        regs.gdtr = GDT_GPA;   // GDT base address
        regs.rsp = 0xFFE00000; // Stack at top of 2MB-64KB

        LOG_INFO("[AUDIT]   VCPU {}: RIP=0x{:X} CR0=0x{:X} CR3=0x{:X} RSP=0x{:X} CS={} DS={}",
                 i, regs.rip, regs.cr0, regs.cr3, regs.rsp, regs.cs, regs.ds);

        if (!m_hypervisor->SetRegisters(i, regs)) {
            LOG_ERROR("[AUDIT] FAIL: SetRegisters VCPU {}", i);
            TransitionTo(VmState::ERROR);
            return false;
        }
        LOG_INFO("[AUDIT] PASS: VCPU {} registers set", i);
    }

    LOG_INFO("[AUDIT] PASS: All registers configured");
    EmitVmEvent(SystemEvent::VM_BOOT_PROGRESS);

    // [AUDIT] STEP 8: Run VCPU
    LOG_INFO("[AUDIT] Step 8: m_hypervisor->RunVcpu(0)");
    LOG_INFO("[AUDIT] ===== ENTERING WHPX EXECUTION LOOP =====");
    TransitionTo(VmState::RUNNING);
    m_hypervisor->RunVcpu(0);
    LOG_INFO("[AUDIT] ===== WHPX EXECUTION LOOP EXITED =====");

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
