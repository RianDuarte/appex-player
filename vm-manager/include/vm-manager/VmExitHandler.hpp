#pragma once
#include "engine-core/Types.hpp"
#include <Windows.h>
#include <WinHvPlatform.h>
#include <WinHvEmulation.h>
#include <functional>
#include <unordered_map>

namespace appex {

// Forward declarations
class VirtualMemory;
class VirtualCpu;

// I/O port handler callback
using IoReadHandler = std::function<uint32_t(uint16_t port, uint32_t size)>;
using IoWriteHandler = std::function<void(uint16_t port, uint32_t value, uint32_t size)>;

// MMIO handler callback
using MmioReadHandler = std::function<uint64_t(uint64_t gpa, uint32_t size)>;
using MmioWriteHandler = std::function<void(uint64_t gpa, uint64_t value, uint32_t size)>;

class VmExitHandler {
public:
    VmExitHandler(VirtualMemory* memory);
    ~VmExitHandler() = default;

    // Handle a VM exit
    bool HandleExit(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);

    // I/O port registration
    void RegisterIoPort(uint16_t port, IoReadHandler readHandler, IoWriteHandler writeHandler);
    void RegisterIoRange(uint16_t start, uint16_t end, IoReadHandler readHandler, IoWriteHandler writeHandler);

    // MMIO registration
    void RegisterMmioRange(uint64_t gpa, uint64_t size, MmioReadHandler readHandler, MmioWriteHandler writeHandler);

    // Default handlers
    void SetDefaultIoHandler(IoReadHandler readHandler, IoWriteHandler writeHandler);
    void SetDefaultMmioHandler(MmioReadHandler readHandler, MmioWriteHandler writeHandler);

    // Statistics
    uint64_t GetHaltCount() const;
    uint64_t GetCpuidCount() const;
    uint64_t GetMsrCount() const;
    uint64_t GetIoCount() const;

private:
    VirtualMemory* m_memory;

    // Stats
    uint64_t m_haltCount = 0;
    uint64_t m_cpuidCount = 0;
    uint64_t m_msrCount = 0;
    uint64_t m_ioCount = 0;

    // I/O handlers
    std::unordered_map<uint16_t, std::pair<IoReadHandler, IoWriteHandler>> m_ioHandlers;
    IoReadHandler m_defaultIoRead;
    IoWriteHandler m_defaultIoWrite;

    // MMIO handlers
    struct MmioRange {
        uint64_t base;
        uint64_t size;
        MmioReadHandler readHandler;
        MmioWriteHandler writeHandler;
        bool operator<(const MmioRange& other) const { return base < other.base; }
    };
    std::vector<MmioRange> m_mmioRanges;
    MmioReadHandler m_defaultMmioRead;
    MmioWriteHandler m_defaultMmioWrite;

    // Handlers for specific exit reasons
    bool HandleHlt(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);
    bool HandleCpuid(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);
    bool HandleMsrRead(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);
    bool HandleMsrWrite(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);
    bool HandleIoRead(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);
    bool HandleIoWrite(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);
    bool HandleMemoryAccess(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);
    bool HandleException(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);
    bool HandleUnhandled(VirtualCpu* cpu, const WHpRunVpExitContext& ctx);

    MmioRange* FindMmioRange(uint64_t gpa);
};

} // namespace appex
