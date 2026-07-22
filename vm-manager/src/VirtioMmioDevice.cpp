#include "vm-manager/VirtioMmioDevice.hpp"
#include "engine-core/Logger.hpp"
#include <cstring>
#include <algorithm>

namespace appex {

VirtioMmioDevice::VirtioMmioDevice(VirtioDeviceType type, const std::string& name,
                                    uint64_t mmioGpa, uint32_t irq)
    : m_type(type)
    , m_name(name)
    , m_mmioGpa(mmioGpa)
    , m_irq(irq)
{
    m_magic = 0x74726976;       // 'virt' - virtio magic
    m_version = 0x2;            // Legacy MMIO version
    m_vendorId = 0x1AF4;       // Red Hat (virtio vendor)
    m_deviceId = static_cast<uint32_t>(type); // 2=block, 1=net, 3=console
    m_queues.resize(2);
    for (size_t i = 0; i < m_queues.size(); i++) {
        m_queues[i].index = static_cast<uint32_t>(i);
        m_queues[i].numMax = 256; // Maximum queue size
    }
}

VirtioMmioDevice::~VirtioMmioDevice() = default;

VirtioDeviceType VirtioMmioDevice::GetType() const { return m_type; }
const std::string& VirtioMmioDevice::GetName() const { return m_name; }
uint64_t VirtioMmioDevice::GetMmioGpa() const { return m_mmioGpa; }
uint64_t VirtioMmioDevice::GetMmioSize() const { return m_mmioSize; }
uint32_t VirtioMmioDevice::GetIrq() const { return m_irq; }

uint32_t VirtioMmioDevice::MmioRead(uint32_t offset) {
    static bool firstMagic = true;
    if (firstMagic && offset == static_cast<uint32_t>(VirtioMmioReg::MagicValue)) {
        firstMagic = false;
        LOG_INFO("[DIAG] ===== FIRST VirtIO MMIO READ: {} magic=0x{:08X} @ GPA 0x{:X} =====",
                 m_name, m_magic, m_mmioGpa);
    }
    switch (static_cast<VirtioMmioReg>(offset)) {
        case VirtioMmioReg::MagicValue:
            return m_magic;

        case VirtioMmioReg::Version:
            return m_version;

        case VirtioMmioReg::DeviceID:
            return m_deviceId;

        case VirtioMmioReg::VendorID:
            return m_vendorId;

        case VirtioMmioReg::DeviceFeatures: {
            uint64_t features = GetDeviceFeatures();
            if (m_deviceFeaturesSel == 0)
                return static_cast<uint32_t>(features);
            else
                return static_cast<uint32_t>(features >> 32);
        }

        case VirtioMmioReg::DriverFeatures:
            // Readback of what driver wrote (with selection)
            return 0;

        case VirtioMmioReg::QueueNumMax:
            if (m_queueSel < m_queues.size())
                return m_queues[m_queueSel].numMax;
            return 0;

        case VirtioMmioReg::QueueReady:
            if (m_queueSel < m_queues.size())
                return m_queues[m_queueSel].ready ? 1 : 0;
            return 0;

        case VirtioMmioReg::InterruptStatus:
            return m_interruptStatus;

        case VirtioMmioReg::Status:
            return m_status;

        default:
            // Check config space
            if (offset >= static_cast<uint32_t>(VirtioMmioReg::Config)) {
                return ConfigRead(offset - static_cast<uint32_t>(VirtioMmioReg::Config));
            }
            LOG_DEBUG("[{}] MMIO read at offset 0x{:X} (unhandled)", m_name, offset);
            return 0;
    }
}

void VirtioMmioDevice::MmioWrite(uint32_t offset, uint32_t value) {
    switch (static_cast<VirtioMmioReg>(offset)) {
        case VirtioMmioReg::DeviceFeaturesSel:
            m_deviceFeaturesSel = value;
            break;

        case VirtioMmioReg::DriverFeatures:
            if (m_driverFeaturesSel == 0)
                ; // Low 32 bits of driver features
            break;

        case VirtioMmioReg::DriverFeaturesSel:
            m_driverFeaturesSel = value;
            break;

        case VirtioMmioReg::QueueSel:
            m_queueSel = value;
            break;

        case VirtioMmioReg::QueueNum:
            if (m_queueSel < m_queues.size()) {
                m_queues[m_queueSel].num = std::min(value, m_queues[m_queueSel].numMax);
            }
            break;

        case VirtioMmioReg::QueueReady:
            if (m_queueSel < m_queues.size()) {
                m_queues[m_queueSel].ready = (value != 0);
                if (m_queues[m_queueSel].ready) {
                    SetupQueue(m_queueSel);
                }
            }
            break;

        case VirtioMmioReg::QueueNotify:
            if (value < m_queues.size()) {
                HandleQueueNotify(value);
            }
            break;

        case VirtioMmioReg::InterruptACK:
            m_interruptStatus &= ~value;
            break;

        case VirtioMmioReg::Status:
            m_status = value & 0xFF;
            if (m_status == 0) {
                Reset();
            }
            break;

        case VirtioMmioReg::QueueDescLow:
            if (m_queueSel < m_queues.size())
                m_queues[m_queueSel].descGpa =
                    (m_queues[m_queueSel].descGpa & 0xFFFFFFFF00000000ULL) | value;
            break;

        case VirtioMmioReg::QueueDescHigh:
            if (m_queueSel < m_queues.size())
                m_queues[m_queueSel].descGpa =
                    (m_queues[m_queueSel].descGpa & 0x00000000FFFFFFFFULL) |
                    (static_cast<uint64_t>(value) << 32);
            break;

        case VirtioMmioReg::QueueDriverLow:
            if (m_queueSel < m_queues.size())
                m_queues[m_queueSel].availGpa =
                    (m_queues[m_queueSel].availGpa & 0xFFFFFFFF00000000ULL) | value;
            break;

        case VirtioMmioReg::QueueDriverHigh:
            if (m_queueSel < m_queues.size())
                m_queues[m_queueSel].availGpa =
                    (m_queues[m_queueSel].availGpa & 0x00000000FFFFFFFFULL) |
                    (static_cast<uint64_t>(value) << 32);
            break;

        case VirtioMmioReg::QueueDeviceLow:
            if (m_queueSel < m_queues.size())
                m_queues[m_queueSel].usedGpa =
                    (m_queues[m_queueSel].usedGpa & 0xFFFFFFFF00000000ULL) | value;
            break;

        case VirtioMmioReg::QueueDeviceHigh:
            if (m_queueSel < m_queues.size())
                m_queues[m_queueSel].usedGpa =
                    (m_queues[m_queueSel].usedGpa & 0x00000000FFFFFFFFULL) |
                    (static_cast<uint64_t>(value) << 32);
            break;

        default:
            // Config space
            if (offset >= static_cast<uint32_t>(VirtioMmioReg::Config)) {
                ConfigWrite(offset - static_cast<uint32_t>(VirtioMmioReg::Config), value);
            } else {
                LOG_DEBUG("[{}] MMIO write at offset 0x{:X} = 0x{:X} (unhandled)",
                          m_name, offset, value);
            }
            break;
    }
}

void VirtioMmioDevice::Reset() {
    m_status = 0;
    m_interruptStatus = 0;
    m_deviceFeaturesSel = 0;
    m_driverFeaturesSel = 0;
    m_queueSel = 0;
    for (auto& q : m_queues) {
        q.ready = false;
        q.num = 0;
        q.descGpa = 0;
        q.availGpa = 0;
        q.usedGpa = 0;
    }
    LOG_INFO("[{}] Device reset", m_name);
}

uint64_t VirtioMmioDevice::GetDeviceFeatures() const {
    return 0;
}

uint64_t VirtioMmioDevice::GetDriverFeatures() const {
    return 0;
}

bool VirtioMmioDevice::IsDriverOk() const {
    return (m_status & VIRTIO_STATUS_DRIVER_OK) != 0;
}

bool VirtioMmioDevice::SetupQueue(uint32_t index) {
    if (index >= m_queues.size()) {
        LOG_ERROR("[{}] Invalid queue index {}", m_name, index);
        return false;
    }

    auto& q = m_queues[index];

    // Validate addresses
    if (q.descGpa == 0 || q.availGpa == 0 || q.usedGpa == 0) {
        LOG_ERROR("[{}] Queue {} has zero GPA (desc=0x{:X}, avail=0x{:X}, used=0x{:X})",
                  m_name, index, q.descGpa, q.availGpa, q.usedGpa);
        return false;
    }

    LOG_INFO("[{}] Queue {} ready: desc=0x{:X}, avail=0x{:X}, used=0x{:X}, num={}",
             m_name, index, q.descGpa, q.availGpa, q.usedGpa, q.num);

    return true;
}

VirtqDesc VirtioMmioDevice::ReadDescriptor(uint32_t index) {
    VirtqDesc desc = {};
    if (m_queues.empty()) return desc;
    auto& q = m_queues[0];
    uint64_t descGpa = q.descGpa + index * sizeof(VirtqDesc);
    ReadGuestMemory(&desc, descGpa, sizeof(VirtqDesc));
    return desc;
}

void VirtioMmioDevice::AddUsedBuffer(uint32_t queueIndex, uint32_t descIndex, uint32_t len) {
    if (queueIndex >= m_queues.size()) return;
    auto& q = m_queues[queueIndex];
    if (!q.ready) return;

    // Read current used ring index
    uint16_t usedIdx;
    ReadGuestMemory(&usedIdx, q.usedGpa + offsetof(VirtqUsed, idx), sizeof(uint16_t));

    // Write used element (must wrap around the ring)
    uint16_t usedSlot = usedIdx % q.num;
    VirtqUsedElem elem;
    elem.id = descIndex;
    elem.len = len;
    uint64_t usedElemGpa = q.usedGpa + sizeof(VirtqUsed) + usedSlot * sizeof(VirtqUsedElem);
    WriteGuestMemory(usedElemGpa, &elem, sizeof(VirtqUsedElem));

    // Update used index (memory barrier implied by VM-exit)
    usedIdx++;
    WriteGuestMemory(q.usedGpa + offsetof(VirtqUsed, idx), &usedIdx, sizeof(uint16_t));

    // Signal interrupt
    SignalInterrupt();
}

void VirtioMmioDevice::SignalInterrupt() {
    m_interruptStatus |= VIRTIO_INTERRUPT_USED_RING;
    if (m_irqCallback) {
        m_irqCallback(); // Inject IRQ via WhpxBackend
    }
}

uint8_t VirtioMmioDevice::ReadGuestByte(uint64_t gpa) {
    if (m_readByte) return m_readByte(gpa);
    return 0;
}

void VirtioMmioDevice::WriteGuestByte(uint64_t gpa, uint8_t value) {
    if (m_writeByte) m_writeByte(gpa, value);
}

void VirtioMmioDevice::ReadGuestMemory(void* dst, uint64_t srcGpa, size_t size) {
    if (m_readMem) m_readMem(dst, srcGpa, size);
}

void VirtioMmioDevice::WriteGuestMemory(uint64_t dstGpa, const void* src, size_t size) {
    if (m_writeMem) m_writeMem(dstGpa, src, size);
}

uint32_t VirtioMmioDevice::ConfigRead(uint32_t offset) {
    return 0;
}

void VirtioMmioDevice::ConfigWrite(uint32_t offset, uint32_t value) {
    // Most devices don't have writable config
}

} // namespace appex
