#include "vm-manager/VirtioNet.hpp"
#include "engine-core/Logger.hpp"
#include <cstring>
#include <algorithm>

namespace appex {

// Config space for net (MAC address is at offset 0 of config)
constexpr uint32_t CFG_MAC = 0;       // 6 bytes
constexpr uint32_t CFG_STATUS = 3;    // 2 bytes at offset 6

VirtioNet::VirtioNet(uint64_t mmioGpa, uint32_t irq)
    : VirtioMmioDevice(VirtioDeviceType::Net, "virtio-net", mmioGpa, irq)
{
    m_queues.resize(2);
    m_queues[QUEUE_RECEIVE].index = QUEUE_RECEIVE;
    m_queues[QUEUE_RECEIVE].numMax = 64;
    m_queues[QUEUE_TRANSMIT].index = QUEUE_TRANSMIT;
    m_queues[QUEUE_TRANSMIT].numMax = 64;
}

VirtioNet::~VirtioNet() = default;

void VirtioNet::SetMacAddress(const uint8_t mac[6]) {
    memcpy(m_mac, mac, 6);
    memcpy(m_configMac, mac, 6);
}

void VirtioNet::HostSendPacket(const uint8_t* data, size_t size) {
    std::vector<uint8_t> packet(data, data + size);
    m_hostTxPackets.push(std::move(packet));
    ProcessReceiveQueue();
}

void VirtioNet::SetPacketReceivedCallback(PacketReceivedCallback cb) {
    m_packetCallback = std::move(cb);
}

uint64_t VirtioNet::GetDeviceFeatures() const {
    return VIRTIO_NET_F_MAC | VIRTIO_NET_F_STATUS;
}

void VirtioNet::HandleQueueNotify(uint32_t queueIndex) {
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

uint32_t VirtioNet::ConfigRead(uint32_t offset) {
    if (offset < 6) {
        return m_configMac[offset];
    }
    // Status at offset 6 (word)
    if (offset >= 6 && offset < 8) {
        return (offset == 6) ? (m_configStatus & 0xFF) :
               ((m_configStatus >> 8) & 0xFF);
    }
    return 0;
}

void VirtioNet::ConfigWrite(uint32_t offset, uint32_t value) {
    // MAC is read-only for guest
}

void VirtioNet::Reset() {
    VirtioMmioDevice::Reset();
    while (!m_hostTxPackets.empty()) m_hostTxPackets.pop();
}

void VirtioNet::ProcessReceiveQueue() {
    if (!m_queues[QUEUE_RECEIVE].ready) return;
    if (m_hostTxPackets.empty()) return;

    auto& q = m_queues[QUEUE_RECEIVE];

    uint16_t availIdx;
    ReadGuestMemory(&availIdx, q.availGpa + offsetof(VirtqAvail, idx), sizeof(uint16_t));

    while (m_lastAvailRx != availIdx && !m_hostTxPackets.empty()) {
        uint16_t descIndex;
        uint64_t ringEntryGpa = q.availGpa + offsetof(VirtqAvail, ring) +
                                (m_lastAvailRx % q.num) * sizeof(uint16_t);
        ReadGuestMemory(&descIndex, ringEntryGpa, sizeof(uint16_t));

        VirtqDesc desc;
        uint64_t descGpa = q.descGpa + descIndex * sizeof(VirtqDesc);
        ReadGuestMemory(&desc, descGpa, sizeof(VirtqDesc));

        if (desc.flags & VIRTQ_DESC_F_WRITE) {
            auto& packet = m_hostTxPackets.front();
            size_t copyLen = std::min(static_cast<size_t>(desc.len), packet.size());

            WriteGuestMemory(desc.addr, packet.data(), copyLen);
            AddUsedBuffer(QUEUE_RECEIVE, descIndex, static_cast<uint32_t>(copyLen));

            m_hostTxPackets.pop();
        }

        m_lastAvailRx++;
    }
}

void VirtioNet::ProcessTransmitQueue() {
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
            std::vector<uint8_t> packet(desc.len);
            ReadGuestMemory(packet.data(), desc.addr, desc.len);

            if (m_packetCallback) {
                m_packetCallback(packet.data(), packet.size());
            }

            LOG_DEBUG("[VirtioNet] TX packet: {} bytes", desc.len);
        }

        AddUsedBuffer(QUEUE_TRANSMIT, descIndex, 0);
        m_lastAvailTx++;
    }
}

} // namespace appex
