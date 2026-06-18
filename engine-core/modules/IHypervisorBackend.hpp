#pragma once
#include "engine-core/Types.hpp"
#include <cstdint>
#include <memory>
#include <functional>

namespace appex {

// CPU register state (platform-independent)
struct CpuRegisters {
    uint64_t rax, rbx, rcx, rdx;
    uint64_t rsi, rdi, rbp, rsp;
    uint64_t r8, r9, r10, r11;
    uint64_t r12, r13, r14, r15;
    uint64_t rip, rflags;
    uint64_t cr0, cr2, cr3, cr4, cr8;
    uint64_t dr0, dr1, dr2, dr3, dr6, dr7;
    uint64_t efer;
    uint64_t cs, ds, es, fs, gs, ss;
    uint64_t gdtr, idtr;
    uint64_t ldtr, tr;
};

// Backend types
enum class HypervisorBackendType {
    NONE,
    NATIVE_VTX,   // Direct VT-x/AMD-V (no Hyper-V dependency)
    WHPX          // Windows Hypervisor Platform
};

// Backend capabilities
struct HypervisorCapabilities {
    bool available = false;
    uint32_t maxCpuCount = 0;
    uint64_t maxRamMB = 0;
    bool supportsPause = false;
    bool supportsSnapshots = false;
    bool supportsInterruptInjection = false;
    std::string name;
    std::string version;
};

// VM exit reasons (abstracted from platform)
enum class VmExitReason {
    UNKNOWN,
    HLT,
    CPUID,
    RDMSR,
    WRMSR,
    IO_READ,
    IO_WRITE,
    MMIO_READ,
    MMIO_WRITE,
    EXCEPTION,
    INTERRUPT,
    PAUSED
};

// VM exit context (platform-independent)
struct VmExitContext {
    VmExitReason reason;
    uint64_t rip;
    uint64_t instructionLength;

    // CPUID
    uint32_t cpuidLeaf = 0;
    uint32_t cpuidSubleaf = 0;

    // MSR
    uint32_t msr = 0;
    uint64_t msrValue = 0;

    // I/O port
    uint16_t ioPort = 0;
    uint32_t ioSize = 0;
    uint32_t ioData = 0;

    // MMIO
    uint64_t mmioGpa = 0;
    uint32_t mmioSize = 0;
    uint64_t mmioValue = 0;

    // Exception
    uint32_t exceptionVector = 0;
    uint32_t exceptionErrorCode = 0;

    // Register state at exit (for resumed execution)
    uint64_t rax, rbx, rcx, rdx;
    uint64_t rsi, rdi, rbp, rsp;
};

// VM exit handler (called by backend when guest exits)
class IVmExitHandler {
public:
    virtual ~IVmExitHandler() = default;
    virtual bool HandleExit(const VmExitContext& ctx) = 0;
};

// Hypervisor backend interface
// All backends (Native, WHPX, etc.) implement this interface.
// VmManager depends ONLY on this interface.
class IHypervisorBackend {
public:
    virtual ~IHypervisorBackend() = default;

    // Lifecycle
    virtual bool Initialize() = 0;
    virtual void Shutdown() = 0;

    // Partition / VM
    virtual bool CreatePartition(uint32_t cpuCount, uint64_t ramMB) = 0;
    virtual bool DestroyPartition() = 0;

    // Memory
    virtual bool MapMemory(void* hostVa, uint64_t gpa, size_t size) = 0;
    virtual bool UnmapMemory(uint64_t gpa, size_t size) = 0;

    // VCPU
    virtual bool CreateVcpu(uint32_t index) = 0;
    virtual bool DestroyVcpu(uint32_t index) = 0;
    virtual bool RunVcpu(uint32_t index) = 0;
    virtual bool RequestStopVcpu(uint32_t index) = 0;

    // Registers
    virtual bool SetRegisters(uint32_t vcpuIndex, const CpuRegisters& regs) = 0;
    virtual bool GetRegisters(uint32_t vcpuIndex, CpuRegisters& regs) = 0;
    virtual bool SetRegister(uint32_t vcpuIndex, uint32_t regId, uint64_t value) = 0;
    virtual bool GetRegister(uint32_t vcpuIndex, uint32_t regId, uint64_t& value) = 0;

    // Metadata
    virtual HypervisorBackendType GetType() const = 0;
    virtual HypervisorCapabilities GetCapabilities() const = 0;

    // Exit handler
    virtual void SetExitHandler(IVmExitHandler* handler) = 0;
};

} // namespace appex
