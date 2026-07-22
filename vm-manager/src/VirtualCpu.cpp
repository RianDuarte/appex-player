#include "vm-manager/VirtualCpu.hpp"
#include "vm-manager/VmExitHandler.hpp"
#include "engine-core/Logger.hpp"
#include <cstring>
#include <format>

namespace appex {

static const WHpRegisterName WHP_REGISTER_MAP[] = {
    WHpRegisterRa,    WHpRegisterRb,    WHpRegisterRc,    WHpRegisterRd,
    WHpRegisterRsi,   WHpRegisterRdi,   WHpRegisterRbp,   WHpRegisterRsp,
    WHpRegisterR8,    WHpRegisterR9,    WHpRegisterR10,   WHpRegisterR11,
    WHpRegisterR12,   WHpRegisterR13,   WHpRegisterR14,   WHpRegisterR15,
    WHpRegisterRip,   WHpRegisterRflags,
    WHpRegisterCr0,   WHpRegisterCr2,   WHpRegisterCr3,   WHpRegisterCr4,   WHpRegisterCr8,
    WHpRegisterDr0,   WHpRegisterDr1,   WHpRegisterDr2,   WHpRegisterDr3,
    WHpRegisterDr6,   WHpRegisterDr7,
    WHpRegisterEfer,
    WHpRegisterCs,    WHpRegisterDs,    WHpRegisterEs,    WHpRegisterFs,
    WHpRegisterGs,    WHpRegisterSs,
    WHpRegisterGdtr,  WHpRegisterIdtr,
    WHpRegisterLdtr,  WHpRegisterTr
};

VirtualCpu::VirtualCpu(uint32_t index) : m_index(index) {}

VirtualCpu::~VirtualCpu() {
    Destroy();
}

void VirtualCpu::Attach(WHPX_VP_HANDLE vp) {
    // Adopt an existing VP handle without taking ownership.
    // The caller (WhpxBackend) retains ownership and must destroy it.
    // Never call Destroy() on an attached VP.
    m_vp = vp;
    m_attached = true; // Prevent Destroy() from freeing the VP
}

bool VirtualCpu::Create(WHPX_PARTITION_HANDLE partition) {
    if (m_vp) {
        LOG_WARN("VCPU {} already created", m_index);
        return true;
    }

    HRESULT hr = WHpCreateVirtualProcessor(partition, &m_vp, m_index);
    if (FAILED(hr) || !m_vp) {
        LOG_ERROR("WHpCreateVirtualProcessor[{}] failed: 0x{:08X}",
                  m_index, static_cast<uint32_t>(hr));
        return false;
    }

    LOG_INFO("VCPU {} created", m_index);
    return true;
}

void VirtualCpu::Destroy() {
    if (m_vp && !m_attached) {
        WHpDeleteVirtualProcessor(m_vp);
    }
    m_vp = nullptr;
    m_attached = false;
}
}

uint32_t VirtualCpu::GetIndex() const {
    return m_index;
}

bool VirtualCpu::SetRegisters(const CpuRegisters& regs) {
    if (!m_vp) return false;

    // Write all registers at once
    std::vector<WHpRegisterName> names;
    std::vector<uint64_t> values;

    auto addReg = [&](WHpRegisterName name, uint64_t value) {
        names.push_back(name);
        values.push_back(value);
    };

    addReg(WHpRegisterRa, regs.rax);
    addReg(WHpRegisterRb, regs.rbx);
    addReg(WHpRegisterRc, regs.rcx);
    addReg(WHpRegisterRd, regs.rdx);
    addReg(WHpRegisterRsi, regs.rsi);
    addReg(WHpRegisterRdi, regs.rdi);
    addReg(WHpRegisterRbp, regs.rbp);
    addReg(WHpRegisterRsp, regs.rsp);
    addReg(WHpRegisterR8, regs.r8);
    addReg(WHpRegisterR9, regs.r9);
    addReg(WHpRegisterR10, regs.r10);
    addReg(WHpRegisterR11, regs.r11);
    addReg(WHpRegisterR12, regs.r12);
    addReg(WHpRegisterR13, regs.r13);
    addReg(WHpRegisterR14, regs.r14);
    addReg(WHpRegisterR15, regs.r15);
    addReg(WHpRegisterRip, regs.rip);
    addReg(WHpRegisterRflags, regs.rflags);
    addReg(WHpRegisterCr0, regs.cr0);
    addReg(WHpRegisterCr2, regs.cr2);
    addReg(WHpRegisterCr3, regs.cr3);
    addReg(WHpRegisterCr4, regs.cr4);
    addReg(WHpRegisterCr8, regs.cr8);
    addReg(WHpRegisterDr0, regs.dr0);
    addReg(WHpRegisterDr1, regs.dr1);
    addReg(WHpRegisterDr2, regs.dr2);
    addReg(WHpRegisterDr3, regs.dr3);
    addReg(WHpRegisterDr6, regs.dr6);
    addReg(WHpRegisterDr7, regs.dr7);
    addReg(WHpRegisterEfer, regs.efer);
    addReg(WHpRegisterCs, regs.cs);
    addReg(WHpRegisterDs, regs.ds);
    addReg(WHpRegisterEs, regs.es);
    addReg(WHpRegisterFs, regs.fs);
    addReg(WHpRegisterGs, regs.gs);
    addReg(WHpRegisterSs, regs.ss);
    addReg(WHpRegisterGdtr, regs.gdtr);
    addReg(WHpRegisterIdtr, regs.idtr);
    addReg(WHpRegisterLdtr, regs.ldtr);
    addReg(WHpRegisterTr, regs.tr);

    HRESULT hr = WHpSetVirtualProcessorRegisters(
        m_vp, names.data(), static_cast<DWORD>(names.size()), values.data()
    );

    if (FAILED(hr)) {
        LOG_ERROR("Failed to set VCPU {} registers: 0x{:08X}",
                  m_index, static_cast<uint32_t>(hr));
        return false;
    }

    return true;
}

bool VirtualCpu::GetRegisters(CpuRegisters& regs) const {
    if (!m_vp) return false;

    std::vector<WHpRegisterName> names;
    std::vector<uint64_t> values;

    auto addReg = [&](WHpRegisterName name) {
        names.push_back(name);
        values.push_back(0);
    };

    addReg(WHpRegisterRa); addReg(WHpRegisterRb);
    addReg(WHpRegisterRc); addReg(WHpRegisterRd);
    addReg(WHpRegisterRsi); addReg(WHpRegisterRdi);
    addReg(WHpRegisterRbp); addReg(WHpRegisterRsp);
    addReg(WHpRegisterR8); addReg(WHpRegisterR9);
    addReg(WHpRegisterR10); addReg(WHpRegisterR11);
    addReg(WHpRegisterR12); addReg(WHpRegisterR13);
    addReg(WHpRegisterR14); addReg(WHpRegisterR15);
    addReg(WHpRegisterRip); addReg(WHpRegisterRflags);
    addReg(WHpRegisterCr0); addReg(WHpRegisterCr2);
    addReg(WHpRegisterCr3); addReg(WHpRegisterCr4);
    addReg(WHpRegisterCr8);
    addReg(WHpRegisterDr0); addReg(WHpRegisterDr1);
    addReg(WHpRegisterDr2); addReg(WHpRegisterDr3);
    addReg(WHpRegisterDr6); addReg(WHpRegisterDr7);
    addReg(WHpRegisterEfer);
    addReg(WHpRegisterCs); addReg(WHpRegisterDs);
    addReg(WHpRegisterEs); addReg(WHpRegisterFs);
    addReg(WHpRegisterGs); addReg(WHpRegisterSs);
    addReg(WHpRegisterGdtr); addReg(WHpRegisterIdtr);
    addReg(WHpRegisterLdtr); addReg(WHpRegisterTr);

    HRESULT hr = WHpGetVirtualProcessorRegisters(
        m_vp, names.data(), static_cast<DWORD>(names.size()), values.data()
    );

    if (FAILED(hr)) {
        LOG_ERROR("Failed to get VCPU {} registers: 0x{:08X}",
                  m_index, static_cast<uint32_t>(hr));
        return false;
    }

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

bool VirtualCpu::SetRegister(WHpRegisterName name, uint64_t value) {
    if (!m_vp) return false;

    HRESULT hr = WHpSetVirtualProcessorRegisters(m_vp, &name, 1, &value);
    if (FAILED(hr)) {
        LOG_ERROR("Failed to set register on VCPU {}: 0x{:08X}",
                  m_index, static_cast<uint32_t>(hr));
        return false;
    }
    return true;
}

bool VirtualCpu::GetRegister(WHpRegisterName name, uint64_t& value) const {
    if (!m_vp) return false;

    HRESULT hr = WHpGetVirtualProcessorRegisters(m_vp, &name, 1, &value);
    if (FAILED(hr)) {
        LOG_ERROR("Failed to get register from VCPU {}: 0x{:08X}",
                  m_index, static_cast<uint32_t>(hr));
        return false;
    }
    return true;
}

void VirtualCpu::RequestStop() {
    m_stopRequested = true;
    LOG_INFO("VCPU {} stop requested", m_index);
}

bool VirtualCpu::IsStopRequested() const {
    return m_stopRequested;
}

bool VirtualCpu::Run() {
    if (!m_vp) {
        LOG_ERROR("Cannot run VCPU {}: not created", m_index);
        return false;
    }

    m_running = true;
    m_stopRequested = false;
    m_exitCount = 0;
    m_instructionCount = 0;

    LOG_INFO("VCPU {} starting execution", m_index);

    while (m_running && !m_stopRequested) {
        WHpRunVpExitContext exitContext = {};
        memset(&exitContext, 0, sizeof(exitContext));

        HRESULT hr = WHpRunVirtualProcessor(m_vp, &exitContext);

        if (FAILED(hr)) {
            if (hr == WHP_E_VP_RUN_PENDING_INTERRUPTION) {
                // No pending interrupt, continue
                continue;
            }
            LOG_ERROR("WHpRunVirtualProcessor[{}] failed: 0x{:08X}",
                      m_index, static_cast<uint32_t>(hr));
            m_running = false;
            return false;
        }

        m_exitCount++;
        m_instructionCount += exitContext.VpContext.instructionCount;

        if (m_exitHandler) {
            if (!m_exitHandler->HandleExit(this, exitContext)) {
                LOG_WARN("VCPU {} exit handler requested stop", m_index);
                m_running = false;
                break;
            }
        } else {
            LOG_WARN("VCPU {}: no exit handler installed, stopping", m_index);
            m_running = false;
            break;
        }
    }

    LOG_INFO("VCPU {} stopped after {} exits (stopRequested={})",
             m_index, m_exitCount, m_stopRequested.load());
    return true;
}

bool VirtualCpu::IsRunning() const {
    return m_running;
}

void VirtualCpu::SetExitHandler(VmExitHandler* handler) {
    m_exitHandler = handler;
}

uint64_t VirtualCpu::GetExitCount() const {
    return m_exitCount;
}

uint64_t VirtualCpu::GetInstructionCount() const {
    return m_instructionCount;
}

} // namespace appex
