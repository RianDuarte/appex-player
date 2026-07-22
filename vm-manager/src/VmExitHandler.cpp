#include "vm-manager/VmExitHandler.hpp"
#include "vm-manager/VirtualMemory.hpp"
#include "vm-manager/VirtualCpu.hpp"
#include "engine-core/Logger.hpp"
#include <algorithm>

namespace appex {

VmExitHandler::VmExitHandler(VirtualMemory* memory)
    : m_memory(memory)
{
    // Default I/O handlers: return -1 for reads, ignore writes
    m_defaultIoRead = [](uint16_t, uint32_t) -> uint32_t { return 0xFFFFFFFF; };
    m_defaultIoWrite = [](uint16_t, uint32_t, uint32_t) {};

    // Default MMIO handlers
    m_defaultMmioRead = [](uint64_t, uint32_t) -> uint64_t { return 0; };
    m_defaultMmioWrite = [](uint64_t, uint64_t, uint32_t) {};

    LOG_INFO("[AUDIT] VmExitHandler created (serial output via putchar)");
}

bool VmExitHandler::HandleExit(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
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
            ecx = 0x7FFAFBBF; // Feature flags ECX (SSE3, etc.)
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

        case 0x08: // Address sizes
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

        case 0x8000001F: // SEV
            eax = 0x00000000;
            ebx = 0x00000000;
            ecx = 0x00000000;
            edx = 0x00000000;
            break;

        default:
            LOG_DEBUG("Unhandled CPUID leaf 0x{:X}, subleaf 0x{:X}", leaf, subleaf);
            eax = 0; ebx = 0; ecx = 0; edx = 0;
            break;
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
    switch (msr) {
        case 0x00000010: // IA32_TSC
            value = 0;
            break;
        case 0x0000003A: // IA32_FEATURE_CONTROL
            value = 0x00000005; // Locked, VMX outside SMX
            break;
        case 0x0000008B: // IA32_BIOS_SIGN_ID
            value = 0;
            break;
        case 0x000000FE: // IA32_MTRRCAP
            value = 0x00000500;
            break;
        case 0x00000174: // IA32_SYSENTER_CS
        case 0x00000175: // IA32_SYSENTER_ESP
        case 0x00000176: // IA32_SYSENTER_EIP
            value = 0;
            break;
        case 0x0000017E: // IA32_MCG_CAP
            value = 0x00000004;
            break;
        case 0x0000017F: // IA32_MCG_STATUS
            value = 0;
            break;
        case 0xC0000080: // IA32_EFER
            value = 0x00000500; // LME | LMA (long mode)
            break;
        case 0xC0000081: // IA32_STAR
        case 0xC0000082: // IA32_LSTAR
        case 0xC0000083: // IA32_CSTAR
        case 0xC0000084: // IA32_FMASK
            value = 0;
            break;
        case 0xC0000100: // IA32_FS_BASE
        case 0xC0000101: // IA32_GS_BASE
        case 0xC0000102: // IA32_KERNEL_GS_BASE
            value = 0;
            break;
        case 0xC0000103: // IA32_TSC_AUX
            value = 0;
            break;
        case 0x00000277: // IA32_PAT
            value = 0x0007040600070406ULL;
            break;
        default:
            LOG_DEBUG("Unhandled RDMSR 0x{:X}", msr);
            break;
    }

    cpu->SetRegister(WHpRegisterRa, value & 0xFFFFFFFF);
    cpu->SetRegister(WHpRegisterRd, (value >> 32) & 0xFFFFFFFF);
    return true;
}

bool VmExitHandler::HandleMsrWrite(VirtualCpu* cpu, const WHpRunVpExitContext& ctx) {
    m_msrCount++;
    uint32_t msr = static_cast<uint32_t>(ctx.VpContext.rcx);
    uint64_t value = ctx.VpContext.rax | (ctx.VpContext.rdx << 32);

    LOG_DEBUG("WRMSR 0x{:X} = 0x{:016X}", msr, value);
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

    if (port == 0x3F8 || port == 0x2F8) {
        // Serial port output - print char + log
        char c = static_cast<char>(value & 0xFF);
        putchar(c);
        if (c == '\n') fflush(stdout);
    } else if (port >= 0x20 && port <= 0x40) {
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

    LOG_WARN("Exception #{} ({}V=0x{:X}) at RIP 0x{:X} on VCPU {}",
             vector,
             ctx.Exception.DeliverException ? "" : "error code not set: ",
             ctx.Exception.ErrorCode,
             ctx.VpContext.rip,
             cpu->GetIndex());

    // For now, advance RIP and continue.
    // The kernel handles exceptions through its own IDT.
    // If WHPX intercepted an exception, it means the exit bitmap was set.
    // We skip the faulting instruction (like a NOP) which is wrong but
    // prevents crashes until we properly remove exception interception.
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
