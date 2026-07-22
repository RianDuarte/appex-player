#pragma once
#include "engine-core/Types.hpp"
#include <Windows.h>
#include <WinHvPlatform.h>
#include <functional>
#include <memory>
#include <cstdint>

namespace appex {

class VmExitHandler;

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

class VirtualCpu {
public:
    explicit VirtualCpu(uint32_t index);
    ~VirtualCpu();

    bool Create(WHPX_PARTITION_HANDLE partition);
    void Attach(WHPX_VP_HANDLE vp);
    void Destroy();

    uint32_t GetIndex() const;

    bool SetRegisters(const CpuRegisters& regs);
    bool GetRegisters(CpuRegisters& regs) const;

    bool SetRegister(WHpRegisterName name, uint64_t value);
    bool GetRegister(WHpRegisterName name, uint64_t& value) const;

    bool Run();
    void RequestStop();
    bool IsRunning() const;

    void SetExitHandler(VmExitHandler* handler);

    uint64_t GetExitCount() const;
    uint64_t GetInstructionCount() const;

    bool IsStopRequested() const;

private:
    uint32_t m_index;
    WHPX_VP_HANDLE m_vp = nullptr;
    bool m_attached = false; // true if VP handle is owned externally
    std::atomic<bool> m_running{ false };
    std::atomic<bool> m_stopRequested{ false };
    uint64_t m_exitCount = 0;
    uint64_t m_instructionCount = 0;
    VmExitHandler* m_exitHandler = nullptr;

    void HandleExit(const WHpRunVpExitContext& ctx);
    static WHpRegisterName MapRegister(uint32_t index);
};

} // namespace appex
