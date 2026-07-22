#include "hypervisor-manager/WhpxBackend.hpp"
#include "engine-core/Logger.hpp"
#include "engine-core/BootTracer.hpp"
#include <cstring>
#include <format>

#pragma comment(lib, "whpx.lib")

namespace appex {

// Map of abstract register IDs to WHP register names
static constexpr uint32_t REG_COUNT = 41;
static const WHpRegisterName REG_MAP[REG_COUNT] = {
    WHpRegisterRa, WHpRegisterRb, WHpRegisterRc, WHpRegisterRd,
    WHpRegisterRsi, WHpRegisterRdi, WHpRegisterRbp, WHpRegisterRsp,
    WHpRegisterR8, WHpRegisterR9, WHpRegisterR10, WHpRegisterR11,
    WHpRegisterR12, WHpRegisterR13, WHpRegisterR14, WHpRegisterR15,
    WHpRegisterRip, WHpRegisterRflags,
    WHpRegisterCr0, WHpRegisterCr2, WHpRegisterCr3, WHpRegisterCr4, WHpRegisterCr8,
    WHpRegisterDr0, WHpRegisterDr1, WHpRegisterDr2, WHpRegisterDr3,
    WHpRegisterDr6, WHpRegisterDr7,
    WHpRegisterEfer,
    WHpRegisterCs, WHpRegisterDs, WHpRegisterEs, WHpRegisterFs,
    WHpRegisterGs, WHpRegisterSs,
    WHpRegisterGdtr, WHpRegisterIdtr,
    WHpRegisterLdtr, WHpRegisterTr
};

WhpxBackend::WhpxBackend() = default;
WhpxBackend::~WhpxBackend() { Shutdown(); }

bool WhpxBackend::Initialize() {
    if (m_initialized) {
        LOG_WARN("WhpxBackend already initialized");
        return true;
    }

    HRESULT hr = WHPXInitialize();
    if (FAILED(hr)) {
        LOG_ERROR("WHPXInitialize failed: 0x{:08X}", static_cast<uint32_t>(hr));
        return false;
    }

    m_initialized = true;
    LOG_INFO("WhpxBackend initialized (WHPX)");
    return true;
}

void WhpxBackend::Shutdown() {
    if (m_partition) DestroyPartition();

    if (m_initialized) {
        WHPXShutdown();
        m_initialized = false;
        LOG_INFO("WhpxBackend shutdown");
    }
}

bool WhpxBackend::CreatePartition(uint32_t cpuCount, uint64_t ramMB) {
    if (!m_initialized) {
        LOG_ERROR("WhpxBackend not initialized");
        return false;
    }

    if (m_partition) DestroyPartition();

    HRESULT hr = WHpCreatePartition(&m_partition);
    if (FAILED(hr) || !m_partition) {
        LOG_ERROR("WHpCreatePartition failed: 0x{:08X}", static_cast<uint32_t>(hr));
        return false;
    }

    m_cpuCount = cpuCount;
    m_ramMB = ramMB;
    m_vcpus.resize(cpuCount);

    return SetupPartition();
}

bool WhpxBackend::SetupPartition() {
    LOG_INFO("[AUDIT] WHPX: Setting processor count to {}", m_cpuCount);
    HRESULT hr = WHpSetPartitionProperty(
        m_partition, WHpPartitionPropertyProcessorCount,
        sizeof(m_cpuCount), &m_cpuCount);
    if (FAILED(hr)) {
        LOG_ERROR("[AUDIT] FAIL: Set processor count: 0x{:08X}", static_cast<uint32_t>(hr));
        return false;
    }
    LOG_INFO("[AUDIT] PASS: Processor count set");

    WHpExtendedVmExits ext = {};
    ext.X64CpuidExit = 1;
    ext.X64RdmsrExit = 1;
    ext.X64WrmsrExit = 1;
    ext.X64IoPortExit = 1;
    ext.X64HaltExit = 1;
    // Let WHPX handle APIC MMIO internally (EOI, ICR, LVT, timer)
    // ext.X64ApicWriteExit = 1; // DISABLED: WHPX emulates APIC internally
    // Do NOT intercept memory exceptions - let the guest handle #PF/#GP via its own IDT
    // ext.X64MemoryExceptionExit = 1; // REMOVED: was NOPing over page faults

    LOG_INFO("[AUDIT] WHPX: Setting extended VM exits: CPUID+MSR+IO+HLT+APIC+MEM");
    hr = WHpSetPartitionProperty(m_partition, WHpPartitionPropertyExtendedVmExits,
                                  sizeof(ext), &ext);
    if (FAILED(hr)) {
        LOG_ERROR("[AUDIT] FAIL: Set extended VM exits: 0x{:08X}", static_cast<uint32_t>(hr));
        return false;
    }
    LOG_INFO("[AUDIT] PASS: Extended VM exits configured");

    LOG_INFO("[AUDIT] WHPX: Calling WHpSetupPartition()...");
    hr = WHpSetupPartition(m_partition);
    if (FAILED(hr)) {
        LOG_ERROR("[AUDIT] FAIL: WHpSetupPartition: 0x{:08X}", static_cast<uint32_t>(hr));
        return false;
    }
    LOG_INFO("[AUDIT] PASS: WHPX partition setup complete");

    return true;
}

void WhpxBackend::DestroyPartition() {
    for (auto& vcpu : m_vcpus) {
        if (vcpu && vcpu->created) {
            WHpDeleteVirtualProcessor(vcpu->handle);
            vcpu->created = false;
        }
    }
    m_vcpus.clear();

    if (m_partition) {
        WHpDeletePartition(m_partition);
        m_partition = nullptr;
    }
}

bool WhpxBackend::MapMemory(void* hostVa, uint64_t gpa, size_t size) {
    if (!m_partition) return false;
    HRESULT hr = WHpMapGpaRange(m_partition, hostVa, gpa, size,
        WHpMapGpaRangeReadWrite | WHpMapGpaRangeKernelMode);
    return SUCCEEDED(hr);
}

bool WhpxBackend::UnmapMemory(uint64_t gpa, size_t size) {
    if (!m_partition) return false;
    HRESULT hr = WHpUnmapGpaRange(m_partition, gpa, size);
    return SUCCEEDED(hr);
}

bool WhpxBackend::CreateVcpu(uint32_t index) {
    if (!m_partition) return false;
    if (index >= m_vcpus.size()) return false;

    if (m_vcpus[index] && m_vcpus[index]->created) return true;

    auto state = std::make_unique<VcpuState>();
    HRESULT hr = WHpCreateVirtualProcessor(m_partition, &state->handle, index);
    if (FAILED(hr) || !state->handle) {
        LOG_ERROR("Failed to create VCPU {}: 0x{:08X}", index, static_cast<uint32_t>(hr));
        return false;
    }

    state->created = true;
    m_vcpus[index] = std::move(state);
    LOG_INFO("WhpxBackend VCPU {} created", index);
    return true;
}

bool WhpxBackend::DestroyVcpu(uint32_t index) {
    if (index >= m_vcpus.size() || !m_vcpus[index]) return false;
    if (m_vcpus[index]->created) {
        WHpDeleteVirtualProcessor(m_vcpus[index]->handle);
        m_vcpus[index]->created = false;
    }
    m_vcpus[index].reset();
    return true;
}

bool WhpxBackend::RunVcpu(uint32_t index) {
    if (index >= m_vcpus.size() || !m_vcpus[index] || !m_vcpus[index]->created) {
        LOG_ERROR("[AUDIT] WHPX: RunVcpu {} - VCPU not created", index);
        return false;
    }

    auto& state = m_vcpus[index];
    state->stopRequested = false;

    LOG_INFO("[AUDIT] WHPX: RunVcpu {} starting execution loop", index);

    uint64_t exitCount = 0;
    uint64_t sameRipCount = 0;
    uint64_t lastRip = 0;
    uint64_t firstRip = 0;
    uint64_t lastExitCount = 0;
    uint64_t startTime = 0;
    bool firstExit = true;
    bool stallReported = false;
    QueryPerformanceFrequency(reinterpret_cast<LARGE_INTEGER*>(&m_qpcFreq));
    QueryPerformanceCounter(reinterpret_cast<LARGE_INTEGER*>(&startTime));

    while (!state->stopRequested) {
        WHpRunVpExitContext whpCtx = {};
        memset(&whpCtx, 0, sizeof(whpCtx));

        HRESULT hr = WHpRunVirtualProcessor(state->handle, &whpCtx);
        if (FAILED(hr)) {
            if (hr == WHP_E_VP_RUN_PENDING_INTERRUPTION) {
                continue;
            }
            LOG_ERROR("[AUDIT] WHPX: WHpRunVirtualProcessor failed: 0x{:08X}",
                      static_cast<uint32_t>(hr));
            return false;
        }

        exitCount++;
        uint64_t currentRip = whpCtx.VpContext.rip;

        // Record VMEXIT in BootTracer (first 10000 exits only to save buffer)
        if (exitCount <= 10000) {
            BootEventType type = BootEventType::VMEXIT;
            switch (whpCtx.ExitReason) {
            case WHpRunVpExitReasonX64Cpuid:  type = BootEventType::CPUID; break;
            case WHpRunVpExitReasonX64Rdmsr:  type = BootEventType::RDMSR; break;
            case WHpRunVpExitReasonX64Wrmsr:  type = BootEventType::WRMSR; break;
            case WHpRunVpExitReasonX64Hlt:    type = BootEventType::HLT;   break;
            case WHpRunVpExitReasonX64IoPort: type = (whpCtx.IoPort.Direction == WHpIoPortAccessDirectionRead)
                                                      ? BootEventType::IO_READ : BootEventType::IO_WRITE; break;
            case WHpRunVpExitReasonMemoryAccess: type = BootEventType::MMIO_READ; break;
            case WHpRunVpExitReasonException: type = BootEventType::EXCEPTION; break;
            default: break;
            }
            if (exitCount <= 10 || (exitCount % 1000) == 0 || type == BootEventType::HLT) {
                BOOT_TRACE(type, currentRip, whpCtx.VpContext.rsp, whpCtx.VpContext.rflags,
                           whpCtx.VpContext.cr0, whpCtx.VpContext.cr3, whpCtx.VpContext.cr4, 0,
                           whpCtx.VpContext.rax, whpCtx.VpContext.rcx, whpCtx.VpContext.rdx, whpCtx.VpContext.rbx,
                           static_cast<uint64_t>(whpCtx.ExitReason), whpCtx.VpContext.exitQualification,
                           0, 0, 0, whpCtx.VpContext.cr2, 0,
                           whpCtx.VpContext.cs, whpCtx.VpContext.ds, whpCtx.VpContext.ss,
                           0, 0, 0, whpCtx.VpContext.instructionCount);
            }
        }

        // [DIAG] First exit: full dump
        if (firstExit) {
            firstExit = false;
            firstRip = currentRip;
            LOG_INFO("[DIAG] ===== FIRST VMEXIT =====");
            LOG_INFO("[DIAG] Exit #{}: reason={} ({})", exitCount,
                     TranslateExitReasonName(whpCtx.ExitReason),
                     static_cast<uint32_t>(whpCtx.ExitReason));
            LOG_INFO("[DIAG] Guest RIP=0x{:X}", currentRip);
            LOG_INFO("[DIAG] Exit qualification=0x{:016X}", whpCtx.VpContext.exitQualification);

            // Instruction bytes at RIP (read from guest memory is tricky here,
            // but WHPX provides instruction count)
            LOG_INFO("[DIAG] Instruction length={}", whpCtx.VpContext.instructionCount);

            // CPU state at exit
            LOG_INFO("[DIAG] RAX=0x{:016X} RBX=0x{:016X}", whpCtx.VpContext.rax, whpCtx.VpContext.rbx);
            LOG_INFO("[DIAG] RCX=0x{:016X} RDX=0x{:016X}", whpCtx.VpContext.rcx, whpCtx.VpContext.rdx);
            LOG_INFO("[DIAG] RSI=0x{:016X} RDI=0x{:016X}", whpCtx.VpContext.rsi, whpCtx.VpContext.rdi);
            LOG_INFO("[DIAG] RBP=0x{:016X} RSP=0x{:016X}", whpCtx.VpContext.rbp, whpCtx.VpContext.rsp);
            LOG_INFO("[DIAG] CR0=0x{:016X} CR3=0x{:016X} CR4=0x{:016X}",
                     whpCtx.VpContext.cr0, whpCtx.VpContext.cr3, whpCtx.VpContext.cr4);

            // First 5 exits get full dump
        } else if (exitCount <= 5) {
            LOG_INFO("[DIAG] Exit #{}: reason={} RIP=0x{:X} qual=0x{:X} len={}",
                     exitCount,
                     TranslateExitReasonName(whpCtx.ExitReason),
                     currentRip,
                     whpCtx.VpContext.exitQualification,
                     whpCtx.VpContext.instructionCount);
        }

        // [DIAG] RIP progress tracking
        if (currentRip == lastRip) {
            sameRipCount++;
        } else {
            if (exitCount <= 10 || sameRipCount >= 10) {
                LOG_INFO("[DIAG] RIP progress: 0x{:X} -> 0x{:X} (exit #{}, {} same-RIP exits)",
                         lastRip, currentRip, exitCount, sameRipCount);
            }
            sameRipCount = 0;
            lastRip = currentRip;
        }

        // [DIAG] Stall detection
        if (sameRipCount >= 1000 && !stallReported) {
            stallReported = true;
            LOG_ERROR("[DIAG] ===== STALL DETECTED =====");
            LOG_ERROR("[DIAG] RIP stuck at 0x{:X} for {} consecutive exits", currentRip, sameRipCount);
            LOG_ERROR("[DIAG] Last exit reason: {} ({})",
                      TranslateExitReasonName(whpCtx.ExitReason),
                      static_cast<uint32_t>(whpCtx.ExitReason));
            LOG_ERROR("[DIAG] Exit qualification: 0x{:016X}", whpCtx.VpContext.exitQualification);
            LOG_ERROR("[DIAG] Total exits: {}", exitCount);

            // Try to dump VMCS-like state for debugging
            LOG_ERROR("[DIAG] RAX=0x{:016X} RBX=0x{:016X} RCX=0x{:016X} RDX=0x{:016X}",
                      whpCtx.VpContext.rax, whpCtx.VpContext.rbx,
                      whpCtx.VpContext.rcx, whpCtx.VpContext.rdx);
            LOG_ERROR("[DIAG] CR0=0x{:016X} CR3=0x{:016X} CR4=0x{:016X}",
                      whpCtx.VpContext.cr0, whpCtx.VpContext.cr3, whpCtx.VpContext.cr4);
        }

        // Direct exit handler (preferred) - passes raw WHP context + VP handle to VmExitHandler
        if (m_directExitFn) {
            if (!m_directExitFn(m_directExitCtx, state->handle, whpCtx)) {
                LOG_INFO("[AUDIT] WHPX: Direct handler requested stop at exit #{}", exitCount);
                state->stopRequested = true;
            }
        } else if (m_exitHandler) {
            // Fallback: abstract IVmExitHandler path
            VmExitContext ctx = TranslateExitContext(whpCtx);
            if (!m_exitHandler->HandleExit(ctx)) {
                LOG_INFO("[AUDIT] WHPX: Exit handler requested stop at exit #{}", exitCount);
                state->stopRequested = true;
            }
        } else {
            LOG_WARN("[AUDIT] WHPX: No exit handler - stopping VCPU");
            break;
        }
    }

    // [DIAG] Execution summary
    LOG_INFO("[DIAG] ===== WHPX EXECUTION SUMMARY =====");
    LOG_INFO("[DIAG] Total VMEXITs: {}", exitCount);
    LOG_INFO("[DIAG] First RIP: 0x{:X}", firstRip);
    LOG_INFO("[DIAG] Last RIP:  0x{:X}", lastRip);
    LOG_INFO("[DIAG] RIP advanced: {}", exitCount > 0 && lastRip != firstRip);
    LOG_INFO("[DIAG] Stall detected: {}", stallReported);
    LOG_INFO("[DIAG] Same-RIP max count: {}", sameRipCount);

    LOG_INFO("[AUDIT] WHPX: VCPU {} completed: {} exits total", index, exitCount);
    return true;
}

bool WhpxBackend::RequestStopVcpu(uint32_t index) {
    if (index >= m_vcpus.size() || !m_vcpus[index]) return false;
    m_vcpus[index]->stopRequested = true;
    return true;
}

bool WhpxBackend::SetRegisters(uint32_t vcpuIndex, const CpuRegisters& regs) {
    if (vcpuIndex >= m_vcpus.size() || !m_vcpus[vcpuIndex] || !m_vcpus[vcpuIndex]->created) {
        return false;
    }

    uint64_t values[REG_COUNT] = {
        regs.rax, regs.rbx, regs.rcx, regs.rdx,
        regs.rsi, regs.rdi, regs.rbp, regs.rsp,
        regs.r8, regs.r9, regs.r10, regs.r11,
        regs.r12, regs.r13, regs.r14, regs.r15,
        regs.rip, regs.rflags,
        regs.cr0, regs.cr2, regs.cr3, regs.cr4, regs.cr8,
        regs.dr0, regs.dr1, regs.dr2, regs.dr3,
        regs.dr6, regs.dr7,
        regs.efer,
        regs.cs, regs.ds, regs.es, regs.fs, regs.gs, regs.ss,
        regs.gdtr, regs.idtr, regs.ldtr, regs.tr
    };

    HRESULT hr = WHpSetVirtualProcessorRegisters(
        m_vcpus[vcpuIndex]->handle, REG_MAP, REG_COUNT, values);
    return SUCCEEDED(hr);
}

bool WhpxBackend::GetRegisters(uint32_t vcpuIndex, CpuRegisters& regs) {
    if (vcpuIndex >= m_vcpus.size() || !m_vcpus[vcpuIndex] || !m_vcpus[vcpuIndex]->created) {
        return false;
    }

    uint64_t values[REG_COUNT] = {0};
    HRESULT hr = WHpGetVirtualProcessorRegisters(
        m_vcpus[vcpuIndex]->handle, REG_MAP, REG_COUNT, values);
    if (FAILED(hr)) return false;

    size_t i = 0;
    regs.rax = values[i++]; regs.rbx = values[i++];
    regs.rcx = values[i++]; regs.rdx = values[i++];
    regs.rsi = values[i++]; regs.rdi = values[i++];
    regs.rbp = values[i++]; regs.rsp = values[i++];
    regs.r8 = values[i++]; regs.r9 = values[i++];
    regs.r10 = values[i++]; regs.r11 = values[i++];
    regs.r12 = values[i++]; regs.r13 = values[i++];
    regs.r14 = values[i++]; regs.r15 = values[i++];
    regs.rip = values[i++]; regs.rflags = values[i++];
    regs.cr0 = values[i++]; regs.cr2 = values[i++];
    regs.cr3 = values[i++]; regs.cr4 = values[i++];
    regs.cr8 = values[i++];
    regs.dr0 = values[i++]; regs.dr1 = values[i++];
    regs.dr2 = values[i++]; regs.dr3 = values[i++];
    regs.dr6 = values[i++]; regs.dr7 = values[i++];
    regs.efer = values[i++];
    regs.cs = values[i++]; regs.ds = values[i++];
    regs.es = values[i++]; regs.fs = values[i++];
    regs.gs = values[i++]; regs.ss = values[i++];
    regs.gdtr = values[i++]; regs.idtr = values[i++];
    regs.ldtr = values[i++]; regs.tr = values[i++];
    return true;
}

bool WhpxBackend::SetRegister(uint32_t vcpuIndex, uint32_t regId, uint64_t value) {
    if (vcpuIndex >= m_vcpus.size() || !m_vcpus[vcpuIndex] || !m_vcpus[vcpuIndex]->created) {
        return false;
    }
    if (regId >= REG_COUNT) return false;
    WHpRegisterName name = REG_MAP[regId];
    HRESULT hr = WHpSetVirtualProcessorRegisters(
        m_vcpus[vcpuIndex]->handle, &name, 1, &value);
    return SUCCEEDED(hr);
}

bool WhpxBackend::GetRegister(uint32_t vcpuIndex, uint32_t regId, uint64_t& value) {
    if (vcpuIndex >= m_vcpus.size() || !m_vcpus[vcpuIndex] || !m_vcpus[vcpuIndex]->created) {
        return false;
    }
    if (regId >= REG_COUNT) return false;
    WHpRegisterName name = REG_MAP[regId];
    HRESULT hr = WHpGetVirtualProcessorRegisters(
        m_vcpus[vcpuIndex]->handle, &name, 1, &value);
    return SUCCEEDED(hr);
}

HypervisorBackendType WhpxBackend::GetType() const {
    return HypervisorBackendType::WHPX;
}

HypervisorCapabilities WhpxBackend::GetCapabilities() const {
    HypervisorCapabilities caps;
    caps.available = m_initialized;
    caps.maxCpuCount = 64;
    caps.maxRamMB = 1024 * 1024;  // 1TB
    caps.supportsPause = true;
    caps.supportsSnapshots = true;
    caps.supportsInterruptInjection = true;
    caps.name = "WHPX";
    caps.version = "2.0";
    return caps;
}

void WhpxBackend::SetExitHandler(IVmExitHandler* handler) {
    m_exitHandler = handler;
}

void WhpxBackend::SetDirectExitHandler(DirectExitFn fn, void* context) {
    m_directExitFn = fn;
    m_directExitCtx = context;
}

bool WhpxBackend::InjectInterrupt(uint32_t vcpuIndex, uint8_t vector) {
    if (vcpuIndex >= m_vcpus.size() || !m_vcpus[vcpuIndex] || !m_vcpus[vcpuIndex]->created) {
        return false;
    }
    WHpInterruptControl ctrl = {};
    ctrl.InterruptType = 0;   // WHpInterruptTypeFixed
    ctrl.InterruptVector = vector;
    HRESULT hr = WHpSetVirtualProcessorInterrupt(m_vcpus[vcpuIndex]->handle, &ctrl);
    return SUCCEEDED(hr);
}

WHPX_PARTITION_HANDLE WhpxBackend::GetPartitionHandle() const {
    return m_partition;
}

bool WhpxBackend::IsAvailable() {
    HMODULE mod = LoadLibraryW(L"whpx.dll");
    if (!mod) return false;
    FreeLibrary(mod);
    return true;
}

VmExitReason WhpxBackend::TranslateExitReason(WHpRunVpExitReason whpReason) {
    switch (whpReason) {
        case WHpRunVpExitReasonX64Hlt:    return VmExitReason::HLT;
        case WHpRunVpExitReasonX64Cpuid:  return VmExitReason::CPUID;
        case WHpRunVpExitReasonX64Rdmsr:  return VmExitReason::RDMSR;
        case WHpRunVpExitReasonX64Wrmsr:  return VmExitReason::WRMSR;
        case WHpRunVpExitReasonX64IoPort: {
            return VmExitReason::IO_READ;
        }
        case WHpRunVpExitReasonMemoryAccess: return VmExitReason::MMIO_READ;
        case WHpRunVpExitReasonException:    return VmExitReason::EXCEPTION;
        default: return VmExitReason::UNKNOWN;
    }
}

const char* WhpxBackend::TranslateExitReasonName(WHpRunVpExitReason whpReason) {
    switch (whpReason) {
        case WHpRunVpExitReasonX64Hlt:    return "HLT";
        case WHpRunVpExitReasonX64Cpuid:  return "CPUID";
        case WHpRunVpExitReasonX64Rdmsr:  return "RDMSR";
        case WHpRunVpExitReasonX64Wrmsr:  return "WRMSR";
        case WHpRunVpExitReasonX64IoPort: return "IO_PORT";
        case WHpRunVpExitReasonMemoryAccess: return "MEMORY_ACCESS";
        case WHpRunVpExitReasonException:    return "EXCEPTION";
        case WHpRunVpExitReasonX64ApicWrite: return "APIC_WRITE";
        case WHpRunVpExitReasonX64InterruptWindow: return "INTERRUPT_WINDOW";
        case WHpRunVpExitReasonX64MsrApicEoi: return "APIC_EOI";
        case WHpRunVpExitReasonX64TaskPriority: return "TASK_PRIORITY";
        case WHpRunVpExitReasonUnsupported: return "UNSUPPORTED";
        default: return "UNKNOWN";
    }
}

VmExitContext WhpxBackend::TranslateExitContext(const WHpRunVpExitContext& whp) {
    VmExitContext ctx{};
    ctx.rip = whp.VpContext.rip;
    ctx.instructionLength = whp.VpContext.instructionCount;
    ctx.rax = whp.VpContext.rax;
    ctx.rbx = whp.VpContext.rbx;
    ctx.rcx = whp.VpContext.rcx;
    ctx.rdx = whp.VpContext.rdx;

    switch (whp.ExitReason) {
        case WHpRunVpExitReasonX64Hlt:
            ctx.reason = VmExitReason::HLT;
            break;

        case WHpRunVpExitReasonX64Cpuid:
            ctx.reason = VmExitReason::CPUID;
            ctx.cpuidLeaf = static_cast<uint32_t>(whp.VpContext.rax);
            ctx.cpuidSubleaf = static_cast<uint32_t>(whp.VpContext.rcx);
            break;

        case WHpRunVpExitReasonX64Rdmsr:
            ctx.reason = VmExitReason::RDMSR;
            ctx.msr = static_cast<uint32_t>(whp.VpContext.rcx);
            break;

        case WHpRunVpExitReasonX64Wrmsr:
            ctx.reason = VmExitReason::WRMSR;
            ctx.msr = static_cast<uint32_t>(whp.VpContext.rcx);
            ctx.msrValue = whp.VpContext.rax | (whp.VpContext.rdx << 32);
            break;

        case WHpRunVpExitReasonX64IoPort:
            ctx.ioPort = static_cast<uint16_t>(whp.IoPort.PortNumber);
            ctx.ioSize = static_cast<uint32_t>(whp.IoPort.AccessSize);
            ctx.ioData = static_cast<uint32_t>(whp.IoPort.Data);
            ctx.reason = (whp.IoPort.Direction == WHpIoPortAccessDirectionRead)
                         ? VmExitReason::IO_READ : VmExitReason::IO_WRITE;
            break;

        case WHpRunVpExitReasonMemoryAccess:
            ctx.mmioGpa = whp.MemoryAccess.Gpa;
            ctx.mmioSize = 1 << whp.MemoryAccess.AccessSize;
            ctx.reason = (whp.MemoryAccess.AccessType == WHpMemoryAccessTypeRead)
                         ? VmExitReason::MMIO_READ : VmExitReason::MMIO_WRITE;
            ctx.instructionLength = whp.MemoryAccess.InstructionLength;
            break;

        case WHpRunVpExitReasonException:
            ctx.reason = VmExitReason::EXCEPTION;
            ctx.exceptionVector = whp.Exception.ExceptionVector;
            ctx.exceptionErrorCode = whp.Exception.ErrorCode;
            break;

        default:
            ctx.reason = VmExitReason::UNKNOWN;
            break;
    }

    return ctx;
}

} // namespace appex
