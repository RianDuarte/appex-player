#include "vm-manager/VirtioSerial.hpp"
#include "engine-core/Logger.hpp"
#include <cstring>

namespace appex {

// Console features
constexpr uint64_t VIRTIO_CONSOLE_F_SIZE = (1ULL << 0);

VirtioSerial::VirtioSerial(uint64_t mmioGpa, uint32_t irq)
    : VirtioMmioDevice(VirtioDeviceType::Console, "virtio-serial", mmioGpa, irq)
{
    m_queues.resize(2);
    m_queues[QUEUE_RECEIVE].index = QUEUE_RECEIVE;
    m_queues[QUEUE_RECEIVE].numMax = 64;
    m_queues[QUEUE_TRANSMIT].index = QUEUE_TRANSMIT;
    m_queues[QUEUE_TRANSMIT].numMax = 64;
}

VirtioSerial::~VirtioSerial() = default;

void VirtioSerial::HostWrite(const uint8_t* data, size_t size) {
    std::vector<uint8_t> buf(data, data + size);
    m_hostTxBuffer.push(std::move(buf));

    // Try to send immediately
    ProcessReceiveQueue();
}

void VirtioSerial::HostWriteString(const std::string& str) {
    HostWrite(reinterpret_cast<const uint8_t*>(str.data()), str.size());
}

void VirtioSerial::SetGuestReadCallback(GuestReadCallback cb) {
    m_guestReadCallback = std::move(cb);
}

uint64_t VirtioSerial::GetDeviceFeatures() const {
    return VIRTIO_CONSOLE_F_SIZE;
}

void VirtioSerial::HandleQueueNotify(uint32_t queueIndex) {
    if (!IsDriverOk()) return;

    switch (queueIndex) {
        case QUEUE_RECEIVE:
            ProcessReceiveQueue();
            break;
        case QUEUE_TRANSMIT:
            ProcessTransmitQueue();
            break;
    }
}

void VirtioSerial::Reset() {
    VirtioMmioDevice::Reset();
    while (!m_hostTxBuffer.empty()) m_hostTxBuffer.pop();
    m_guestRxBuffer.clear();
}

bool VirtioSerial::HasGuestData() const {
    return !m_guestRxBuffer.empty();
}

size_t VirtioSerial::GetGuestDataSize() const {
    return m_guestRxBuffer.size();
}

void VirtioSerial::ProcessReceiveQueue() {
    if (!m_queues[QUEUE_RECEIVE].ready) return;
    if (m_hostTxBuffer.empty()) return;

    auto& q = m_queues[QUEUE_RECEIVE];

    uint16_t availIdx;
    ReadGuestMemory(&availIdx, q.availGpa + offsetof(VirtqAvail, idx), sizeof(uint16_t));

    while (m_lastAvailRx != availIdx && !m_hostTxBuffer.empty()) {
        uint16_t descIndex;
        uint64_t ringEntryGpa = q.availGpa + offsetof(VirtqAvail, ring) +
                                (m_lastAvailRx % q.num) * sizeof(uint16_t);
        ReadGuestMemory(&descIndex, ringEntryGpa, sizeof(uint16_t));

        VirtqDesc desc;
        uint64_t descGpa = q.descGpa + descIndex * sizeof(VirtqDesc);
        ReadGuestMemory(&desc, descGpa, sizeof(VirtqDesc));

        if (desc.flags & VIRTQ_DESC_F_WRITE) {
            auto& data = m_hostTxBuffer.front();
            size_t copyLen = std::min(static_cast<size_t>(desc.len), data.size());

            WriteGuestMemory(desc.addr, data.data(), copyLen);
            AddUsedBuffer(QUEUE_RECEIVE, descIndex, static_cast<uint32_t>(copyLen));

            m_hostTxBuffer.pop();
        }

        m_lastAvailRx++;
    }
}

void VirtioSerial::ProcessTransmitQueue() {
    if (!m_queues[QUEUE_TRANSMIT].ready) return;

    auto& q = m_queues[QUEUE_TRANSMIT];

    uint16_t availIdx;
    ReadGuestMemory(&availIdx, q.availGpa + offsetof(VirtqAvail, idx), sizeof(uint16_t));

    while (m_lastAvailTx != availIdx) {
        uint16_t descIndex;
        uint64_t ringEntryGpa = q.availGpa + offsetof(VirtqAvail, ring) +
                                (m_lastAvailTx % q.num) * sizeof(uint16_t);
        ReadGuestMemory(&descIndex, ringEntryGpa, sizeof(uint16_t));

        VirtqDesc desc;
        uint64_t descGpa = q.descGpa + descIndex * sizeof(VirtqDesc);
        ReadGuestMemory(&desc, descGpa, sizeof(VirtqDesc));

        if (!(desc.flags & VIRTQ_DESC_F_WRITE)) {
            std::vector<uint8_t> buffer(desc.len);
            ReadGuestMemory(buffer.data(), desc.addr, desc.len);

            m_guestRxBuffer.insert(m_guestRxBuffer.end(), buffer.begin(), buffer.end());

            if (m_guestReadCallback) {
                m_guestReadCallback(buffer.data(), buffer.size());
            }

            if (desc.len == 1) {
                LOG_DEBUG("[SERIAL] {}", static_cast<char>(buffer[0]));
            } else {
                std::string text(buffer.begin(), buffer.end());
                while (!text.empty() && (text.back() == '\n' || text.back() == '\r')) {
                    text.pop_back();
                }
                if (!text.empty()) {
                    LOG_INFO("[SERIAL] {}", text);
                }
            }
        }

        AddUsedBuffer(QUEUE_TRANSMIT, descIndex, 0);
        m_lastAvailTx++;
    }
}

} // namespace appex
