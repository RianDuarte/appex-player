#include "vm-manager/VmExitHandler.hpp"
#include "vm-manager/VirtualMemory.hpp"
#include "vm-manager/VirtualCpu.hpp"
#include "engine-core/Logger.hpp"
#include "engine-core/BootTracer.hpp"
#include <algorithm>

namespace appex {

VmExitHandler::VmExitHandler(VirtualMemory* memory)
    : m_memory(memory)
{
    // Default I/O handlers
    m_defaultIoRead = [](uint16_t port, uint32_t size) -> uint32_t {
        LOG_DEBUG("[IO] Unhandled read @ port 0x{:X} size={}", port, size);
        return 0xFFFFFFFF;
    };
    m_defaultIoWrite = [](uint16_t port, uint32_t value, uint32_t size) {
        LOG_DEBUG("[IO] Unhandled write @ port 0x{:X} value=0x{:X} size={}", port, value, size);
    };

    // Default MMIO handlers (log unknown accesses)
    m_defaultMmioRead = [](uint64_t gpa, uint32_t size) -> uint64_t {
        LOG_DEBUG("[MMIO] Unhandled read @ GPA 0x{:X} size={}", gpa, size);
        return 0;
    };
    m_defaultMmioWrite = [](uint64_t gpa, uint64_t value, uint32_t size) {
        LOG_DEBUG("[MMIO] Unhandled write @ GPA 0x{:X} value=0x{:X} size={}", gpa, value, size);
    };

    // Register COM1 UART 16550A (0x3F8-0x3FF)
    // Based on crosvm devices/src/serial.rs and Cloud Hypervisor devices/src/legacy/serial.rs
    // Implements minimal subset needed for Linux serial8250 probe + serial output
    // COM1 UART 16550A (0x3F8-0x3FF)
    RegisterIoRange(0x3F8, 0x3FF,
        [this](uint16_t port, uint32_t) -> uint32_t {
            return m_uart.Read(static_cast<uint8_t>(port - 0x3F8));
        },
        [this](uint16_t port, uint32_t value, uint32_t) {
            uint8_t offset = static_cast<uint8_t>(port - 0x3F8);
            uint8_t val8 = static_cast<uint8_t>(value & 0xFF);
            if (offset == 0 && !(m_uart.lcr & 0x80)) {
                static bool firstSerial = true;
                if (firstSerial && val8 != '\r' && val8 != '\n') {
                    firstSerial = false;
                    LOG_INFO("[DIAG] ===== FIRST SERIAL OUTPUT DETECTED =====");
                }
                putchar(static_cast<char>(val8));
                if (val8 == '\n') fflush(stdout);
            }
            m_uart.Write(offset, val8);
        }
    );

    // PIT (8254) ports (0x40-0x43) - accept writes for kernel compatibility
    // Based on Firecracker devices/src/legacy/pit.rs
    // Counter 0 generates IRQ0 (system timer)
    auto pitRead = [this](uint16_t port, uint32_t) -> uint32_t {
        static bool first = true;
        if (first) { first = false; LOG_INFO("[DIAG] ===== FIRST PIT READ port=0x{:X} =====", port); }
        return m_pit.Read(static_cast<uint8_t>(port - 0x40));
    };
    auto pitWrite = [this](uint16_t port, uint32_t value, uint32_t) {
        static bool first = true;
        if (first) { first = false; LOG_INFO("[DIAG] ===== FIRST PIT WRITE port=0x{:X} value=0x{:X} =====", port, value); }
        m_pit.Write(static_cast<uint8_t>(port - 0x40), static_cast<uint8_t>(value & 0xFF));
    };
    RegisterIoPort(0x40, pitRead, pitWrite); // Counter 0 data
    RegisterIoPort(0x41, pitRead, pitWrite); // Counter 1 data
    RegisterIoPort(0x42, pitRead, pitWrite); // Counter 2 data
    RegisterIoPort(0x43, pitRead, pitWrite); // Mode/Command

    // CMOS/RTC (0x70-0x71)
    // Based on Firecracker devices/src/legacy/cmos.rs
    RegisterIoPort(0x70,
        [this](uint16_t, uint32_t) -> uint32_t { return m_cmos.index; },
        [this](uint16_t, uint32_t value, uint32_t) { m_cmos.WriteIndex(static_cast<uint8_t>(value & 0xFF)); });
    RegisterIoPort(0x71,
        [this](uint16_t, uint32_t) -> uint32_t { return m_cmos.ReadData(); },
        [this](uint16_t, uint32_t value, uint32_t) { m_cmos.WriteData(static_cast<uint8_t>(value & 0xFF)); });

    LOG_INFO("[AUDIT] VmExitHandler: COM1 UART + PIT + CMOS registered");
}

bool VmExitHandler::HandleExit(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    static uint64_t lastSummaryCount = 0;

    // Log summary every 1000 exits
    if (m_haltCount + m_cpuidCount + m_msrCount + m_ioCount >= lastSummaryCount + 1000) {
        lastSummaryCount = m_haltCount + m_cpuidCount + m_msrCount + m_ioCount;
        LOG_INFO("[DIAG] Exit summary: HLT={} CPUID={} MSR={} IO={}",
                 m_haltCount, m_cpuidCount, m_msrCount, m_ioCount);
    }

    switch (ctx.ExitReason) {
        case WHpRunVpExitReasonX64Hlt:
            return HandleHlt(cpu, ctx);

        case WHpRunVpExitReasonX64Cpuid:
            return HandleCpuid(cpu, ctx);

        case WHpRunVpExitReasonX64Rdmsr:
            return HandleMsrRead(cpu, ctx);

        case WHpRunVpExitReasonX64Wrmsr:
            return HandleMsrWrite(cpu, ctx);

        case WHpRunVpExitReasonX64IoPort:
            if (ctx.IoPort.Direction == WHpIoPortAccessDirectionRead) {
                return HandleIoRead(cpu, ctx);
            } else {
                return HandleIoWrite(cpu, ctx);
            }

        case WHpRunVpExitReasonMemoryAccess:
            return HandleMemoryAccess(cpu, ctx);

        case WHpRunVpExitReasonException:
            return HandleException(cpu, ctx);

        default:
            return HandleUnhandled(cpu, ctx);
    }
}

void VmExitHandler::RegisterIoPort(uint16_t port,
                                     IoReadHandler readHandler,
                                     IoWriteHandler writeHandler) {
    m_ioHandlers[port] = { std::move(readHandler), std::move(writeHandler) };
}

void VmExitHandler::RegisterIoRange(uint16_t start, uint16_t end,
                                      IoReadHandler readHandler,
                                      IoWriteHandler writeHandler) {
    for (uint16_t port = start; port <= end; port++) {
        m_ioHandlers[port] = { readHandler, writeHandler };
    }
}

void VmExitHandler::RegisterMmioRange(uint64_t gpa, uint64_t size,
                                        MmioReadHandler readHandler,
                                        MmioWriteHandler writeHandler) {
    m_mmioRanges.push_back({ gpa, size, std::move(readHandler), std::move(writeHandler) });
    std::sort(m_mmioRanges.begin(), m_mmioRanges.end(),
              [](const MmioRange& a, const MmioRange& b) { return a.base < b.base; });
}

void VmExitHandler::SetDefaultIoHandler(IoReadHandler readHandler,
                                          IoWriteHandler writeHandler) {
    m_defaultIoRead = std::move(readHandler);
    m_defaultIoWrite = std::move(writeHandler);
}

void VmExitHandler::SetDefaultMmioHandler(MmioReadHandler readHandler,
                                            MmioWriteHandler writeHandler) {
    m_defaultMmioRead = std::move(readHandler);
    m_defaultMmioWrite = std::move(writeHandler);
}

uint64_t VmExitHandler::GetHaltCount() const { return m_haltCount; }
uint64_t VmExitHandler::GetCpuidCount() const { return m_cpuidCount; }
uint64_t VmExitHandler::GetMsrCount() const { return m_msrCount; }
uint64_t VmExitHandler::GetIoCount() const { return m_ioCount; }

bool VmExitHandler::HandleHlt(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    m_haltCount++;

    // Advance RIP past the HLT instruction (HLT is 1 byte: 0xF4)
    uint64_t newRip = ctx.VpContext.rip + 1;
    cpu->SetRegister(WHpRegisterRip, newRip);

    // HLT in a VM does not power down the CPU; it just waits for the next interrupt.
    // Since we don't have interrupt injection yet, we yield to host.
    // The VCPU will be re-entered by the next timer tick or external event.
    // Returning true = continue execution (the VM will re-enter and likely HLT again,
    // which is correct behavior - spinning on HLT is how Linux idle loop works).
    //
    // Future: When APIC is implemented, HLT should be a "wait for interrupt" that
    // suspends the VCPU until an interrupt is injected.
    if (m_haltCount % 10000 == 1) {
        LOG_DEBUG("HLT #{} at RIP 0x{:X}, advancing to 0x{:X}",
                  m_haltCount, ctx.VpContext.rip, newRip);
    }

    return true; // Continue execution - HLT is just a hint, not a halt
}

bool VmExitHandler::HandleCpuid(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    m_cpuidCount++;

    uint32_t leaf = static_cast<uint32_t>(ctx.VpContext.rax);
    uint32_t subleaf = static_cast<uint32_t>(ctx.VpContext.rcx);

    // [DIAG] Log first 20 CPUID calls
    if (m_cpuidCount <= 20) {
        LOG_INFO("[DIAG] CPUID #{:04}: leaf=0x{:08X} subleaf=0x{:08X} RIP=0x{:X}",
                 m_cpuidCount, leaf, subleaf, ctx.VpContext.rip);
    }

    uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0;

    switch (leaf) {
        case 0x00: // CPUID vendor
            eax = 0x16; // Maximum leaf
            ebx = 0x756E6547; // "Genu" (GenuineIntel)
            ecx = 0x6C65746E; // "ntel"
            edx = 0x49656E69; // "ineI"
            break;

        case 0x01: // CPU features
            eax = 0x000A06F2; // Family 6, Model 10, Stepping 2
            ebx = 0x00100800; // Brand index, CLFLUSH, logical CPUs
            ecx = 0x7FDAFBBF; // Feature flags ECX (bit21=0: no x2APIC, WHPX handles xAPIC MMIO)
            edx = 0xBFEBFBFF; // Feature flags EDX (SSE2, etc.)
            break;

        case 0x02: // Cache and TLB
            eax = 0x76035A01;
            ebx = 0x00F0B3FF;
            ecx = 0x00000000;
            edx = 0x00C10000;
            break;

        case 0x03: // Processor serial number (deprecated)
            eax = 0;
            ebx = 0;
            ecx = 0;
            edx = 0;
            break;

        case 0x04: // Cache parameters
            eax = 0x1C004121;
            ebx = 0x01C0003F;
            ecx = 0x0000003F;
            edx = 0x00000001;
            break;

        case 0x05: // MONITOR/MWAIT
            eax = 0x00000001;
            ebx = 0x00000040;
            ecx = 0x00000040;
            edx = 0x00000001;
            break;

        case 0x06: // Thermal and power management
            eax = 0x00000077;
            ebx = 0x00000002;
            ecx = 0x00000009;
            edx = 0x00000000;
            break;

        case 0x07: // Structured extended features
            eax = 0x00000000;
            ebx = 0x009C6FBF;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x08: // DCA (Direct Cache Access) - not supported
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x09: // DCA
            eax = 0x00000001;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x0A: // Performance monitoring
            eax = 0x07300803;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x0B: // Extended topology enumeration
            eax = 0x00000001;
            ebx = 0x00000001;
            ecx = 0x00000100;
            edx = 0x00000001;
            break;

        case 0x0D: // XSAVE features
            eax = 0x00000007;
            ebx = 0x00000340;
            ecx = 0x00000340;
            edx = 0x00000000;
            break;

        case 0x0F: // QoS monitoring
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x10: // QoS enforcement
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x12: // SGX
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x14: // Intel PT
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x15: // Timestamp counter
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x16: // Processor frequency
            eax = 0x00000E50; // 3.66 GHz base
            ebx = 0x00000E50; // 3.66 GHz max
            ecx = 0x00000064; // 100 MHz bus
            edx = 0x00000000;
            break;

        case 0x40000000: // Hypervisor leaf - return 0 (not a hypervisor)
        case 0x40000001:
        case 0x40000002:
        case 0x40000003:
        case 0x40000004:
        case 0x40000005:
        case 0x40000006:
        case 0x40000007:
        case 0x40000008:
        case 0x40000009:
        case 0x4000000A:
        case 0x4000000B:
        case 0x4000000C:
        case 0x4000000D:
        case 0x4000000E:
        case 0x4000000F:
        case 0x40000010:
            eax = 0; ebx = 0; ecx = 0; edx = 0;
            break;

        case 0x80000000: // Extended CPUID
            eax = 0x8000001F;
            ebx = 0x756E6547;
            ecx = 0x6C65746E;
            edx = 0x49656E69;
            break;

        case 0x80000001: // Extended features
            eax = 0x000A06F2;
            ebx = 0x10000000;
            ecx = 0x000001FD;
            edx = 0x2C100800;
            break;

        case 0x80000002: // Processor name string
        case 0x80000003:
        case 0x80000004:
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x80000005: // L1 cache
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x80000006: // L2 cache
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x02006040;
            edx = 0x00000000;
            break;

        case 0x80000007: // Advanced power management
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000001;
            edx = 0x00000000;
            break;

        case 0x80000008: // Address size
            eax = 0x00003028; // 40-bit physical, 48-bit virtual
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x8000000A: // SVM features
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x80000019: // TLB 1GB
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x8000001A: // Performance optimization
            eax = 0x00000002;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        case 0x8000001D: // Cache properties (topology)
            // Linux iterates subleaves 0-31; return zeros = unknown cache
            eax = 0; ebx = 0; ecx = 0; edx = 0;
            break;

        case 0x8000001E: // Extended topology
            eax = 0; ebx = 0; ecx = 0; edx = 0;
            break;

        case 0x8000001F: // SEV
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        default:
            if (m_cpuidCount <= 20) {
                LOG_INFO("[DIAG] CPUID unhandled leaf 0x{:X}", leaf);
            }
            eax = 0; ebx = 0; ecx = 0; edx = 0;
            break;
    }

    BOOT_TRACE(BootEventType::CPUID, ctx.VpContext.rip, ctx.VpContext.rsp, 0, 0, 0, 0, 0,
               leaf, subleaf, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
               ctx.VpContext.cs, ctx.VpContext.ds, ctx.VpContext.ss);

    // [DIAG] Log CPUID results for first 20
    if (m_cpuidCount <= 20) {
        LOG_INFO("[DIAG] CPUID #{:04}: leaf=0x{:08X} subleaf=0x{:X} -> EAX=0x{:08X} EBX=0x{:08X} ECX=0x{:08X} EDX=0x{:08X}",
                 m_cpuidCount, leaf, subleaf, eax, ebx, ecx, edx);
    }

    cpu->SetRegister(WHpRegisterRa, eax);
    cpu->SetRegister(WHpRegisterRb, ebx);
    cpu->SetRegister(WHpRegisterRc, ecx);
    cpu->SetRegister(WHpRegisterRd, edx);

    return true; // Continue execution
}

bool VmExitHandler::HandleMsrRead(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    m_msrCount++;
    uint32_t msr = static_cast<uint32_t>(ctx.VpContext.rcx);

    uint64_t value = 0;

    // Check MSR store first (written values take priority)
    auto it = m_msrStore.find(msr);
    if (it != m_msrStore.end()) {
        value = it->second;
    } else {
        // Fall back to hardcoded defaults
        switch (msr) {
            case 0x00000010: { // IA32_TSC - return QPC-based time
                LARGE_INTEGER qpc, freq;
                QueryPerformanceCounter(&qpc);
                QueryPerformanceFrequency(&freq);
                // Return approximate TSC value: QPC * 2MHz equiv
                value = (uint64_t)(qpc.QuadPart * 2000000ULL / freq.QuadPart);
                break;
            }
            case 0x0000001B: value = 0xFEE00000 | (1 << 11); break; // IA32_APIC_BASE
            case 0x0000003A: value = 0x00000005; break; // IA32_FEATURE_CONTROL
            case 0x0000008B: value = 0; break; // IA32_BIOS_SIGN_ID
            case 0x000000FE: value = 0x00000500; break; // IA32_MTRRCAP
            case 0x00000174: case 0x00000175: case 0x00000176: value = 0; break;
            case 0x0000017E: value = 0x00000004; break; // IA32_MCG_CAP
            case 0x0000017F: value = 0; break; // IA32_MCG_STATUS
            case 0x0000010A: value = 0; break; // IA32_ARCH_CAPABILITIES (no mitigations)
            case 0x0000010B: value = 0; break; // IA32_FLUSH_CMD
            case 0x000001B0: value = 6; break; // IA32_ENERGY_PERF_BIAS (normal)
            case 0x000001D9: value = 0; break; // IA32_DEBUGCTL
            case 0x000001A0: value = 0x00400840; break; // IA32_MISC_ENABLE (SSE3+FASTSTR+ENF)
            case 0x00000277: value = 0x0007040600070406ULL; break; // IA32_PAT
            case 0x000002FF: value = 0x0000000C; break; // IA32_MTRR_DEF_TYPE (WB, enabled)
            case 0xC0000080: value = 0x00000500; break; // IA32_EFER (LME|LMA)
            default: break;
        }
    }

    if (m_msrCount <= 10) {
        LOG_DEBUG("[AUDIT] RDMSR 0x{:04X} = 0x{:016X} (stored={})", msr, value,
                 it != m_msrStore.end() ? 1 : 0);
    }

    cpu->SetRegister(WHpRegisterRa, value & 0xFFFFFFFF);
    cpu->SetRegister(WHpRegisterRd, (value >> 32) & 0xFFFFFFFF);
    return true;
}

bool VmExitHandler::HandleMsrWrite(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    m_msrCount++;
    uint32_t msr = static_cast<uint32_t>(ctx.VpContext.rcx);
    uint64_t value = ctx.VpContext.rax | (ctx.VpContext.rdx << 32);

    // Store written value for read-after-write coherence
    m_msrStore[msr] = value;

    if (m_msrCount <= 10) {
        LOG_DEBUG("[AUDIT] WRMSR 0x{:04X} = 0x{:016X}", msr, value);
    }
    return true;
}

bool VmExitHandler::HandleIoRead(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    m_ioCount++;
    uint16_t port = static_cast<uint16_t>(ctx.IoPort.PortNumber);
    uint32_t size = static_cast<uint32_t>(ctx.IoPort.AccessSize);

    auto it = m_ioHandlers.find(port);
    uint32_t value;
    if (it != m_ioHandlers.end()) {
        value = it->second.first(port, size);
    } else {
        value = m_defaultIoRead(port, size);
    }

    // Store result in RAX (lower bits)
    uint64_t rax;
    cpu->GetRegister(WHpRegisterRa, rax);
    rax = (rax & ~((1ULL << (size * 8)) - 1)) | value;
    cpu->SetRegister(WHpRegisterRa, rax);

    if (port >= 0x20 && port <= 0x40) {
        // Skip logging common PIC ports
    } else {
        LOG_DEBUG("I/O READ  port 0x{:X} size {} = 0x{:X}", port, size, value);
    }
    return true;
}

bool VmExitHandler::HandleIoWrite(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    m_ioCount++;
    uint16_t port = static_cast<uint16_t>(ctx.IoPort.PortNumber);
    uint32_t size = static_cast<uint32_t>(ctx.IoPort.AccessSize);
    uint32_t value = static_cast<uint32_t>(ctx.IoPort.Data);

    auto it = m_ioHandlers.find(port);
    if (it != m_ioHandlers.end()) {
        it->second.second(port, value, size);
    } else {
        m_defaultIoWrite(port, value, size);
    }

    if (port >= 0x20 && port <= 0x40) {
        // Skip logging common PIC ports
    } else {
        LOG_DEBUG("I/O WRITE port 0x{:X} size {} = 0x{:X}", port, size, value);
    }
    return true;
}

bool VmExitHandler::HandleMemoryAccess(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    uint64_t gpa = ctx.MemoryAccess.Gpa;
    uint32_t size = 1 << ctx.MemoryAccess.AccessSize;

    MmioRange* range = FindMmioRange(gpa);
    if (range) {
        if (ctx.MemoryAccess.AccessType == WHpMemoryAccessTypeRead) {
            uint64_t value = range->readHandler(gpa, size);
            cpu->SetRegister(WHpRegisterRa, value);
        } else {
            uint64_t rax;
            cpu->GetRegister(WHpRegisterRa, rax);
            range->writeHandler(gpa, rax, size);
        }

        // Advance RIP past the faulting instruction
        // WHPX provides instruction length in MemoryAccess.InstructionLength
        uint64_t newRip = ctx.VpContext.rip + ctx.MemoryAccess.InstructionLength;
        cpu->SetRegister(WHpRegisterRip, newRip);

        LOG_DEBUG("MMIO {} at GPA 0x{:X}, size {}, RIP 0x{:X} -> 0x{:X}",
                  (ctx.MemoryAccess.AccessType == WHpMemoryAccessTypeRead) ? "READ" : "WRITE",
                  gpa, size, ctx.VpContext.rip, newRip);

        return true;
    }

    // Not an MMIO region - genuine memory access fault
    LOG_WARN("Unhandled memory access at GPA 0x{:X}, size {}, type {} (RIP=0x{:X})",
             gpa, size, ctx.MemoryAccess.AccessType, ctx.VpContext.rip);
    return true; // Continue execution (skip faulting instruction)
}

bool VmExitHandler::HandleException(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    uint32_t vector = ctx.Exception.ExceptionVector;

    // Note: X64MemoryExceptionExit was removed (Commit 4, Fix 2).
    // Exceptions now go directly to the guest IDT.
    // This handler will only be called for explicitly-set exception bitmaps.

    if (vector == 14) {
        // Page fault - full diagnostic dump
        LOG_ERROR("[DIAG] ===== PAGE FAULT =====");
        LOG_ERROR("[DIAG] Vector=#PF(14) ErrorCode=0x{:X} RIP=0x{:X}",
                  ctx.Exception.ErrorCode, ctx.VpContext.rip);
        LOG_ERROR("[DIAG] CR2=0x{:X}", ctx.VpContext.cr2);
        LOG_ERROR("[DIAG] Error code: P={} W={} U={} R={} I={} PK={} SS={}",
                  (ctx.Exception.ErrorCode >> 0) & 1,
                  (ctx.Exception.ErrorCode >> 1) & 1,
                  (ctx.Exception.ErrorCode >> 2) & 1,
                  (ctx.Exception.ErrorCode >> 3) & 1,
                  (ctx.Exception.ErrorCode >> 4) & 1,
                  (ctx.Exception.ErrorCode >> 5) & 1,
                  (ctx.Exception.ErrorCode >> 6) & 1);
    } else {
        LOG_WARN("[DIAG] Exception #{} ErrorCode=0x{:X} RIP=0x{:X}",
                 vector, ctx.Exception.ErrorCode, ctx.VpContext.rip);
    }

    // Advance RIP (should not happen since exceptions go to guest IDT now)
    uint64_t newRip = ctx.VpContext.rip + ctx.VpContext.instructionCount;
    cpu->SetRegister(WHpRegisterRip, newRip);

    return true;
}

bool VmExitHandler::HandleUnhandled(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    LOG_WARN("Unhandled VM exit reason: {} on VCPU {} at RIP 0x{:X}",
             static_cast<uint32_t>(ctx.ExitReason),
             cpu->GetIndex(),
             ctx.VpContext.rip);
    // For unhandled exits, advance RIP by instruction count and continue
    // instead of stopping. This allows the VM to potentially recover.
    uint64_t newRip = ctx.VpContext.rip + ctx.VpContext.instructionCount;
    cpu->SetRegister(WHpRegisterRip, newRip);
    return true; // Continue execution instead of stopping
}

VmExitHandler::MmioRange* VmExitHandler::FindMmioRange(uint64_t gpa) {
    for (auto& range : m_mmioRanges) {
        if (gpa >= range.base && gpa < range.base + range.size) {
            return &range;
        }
    }
    return nullptr;
}

} // namespace appex
