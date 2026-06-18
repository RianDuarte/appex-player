#pragma once
#include "VirtioMmioDevice.hpp"
#include <string>
#include <vector>
#include <functional>
#include <queue>
#include <cstdint>

namespace appex {

// Virtio network device
// Basic network: MAC-based, raw packet forwarding
// Future: TAP adapter integration, NAT
class VirtioNet : public VirtioMmioDevice {
public:
    VirtioNet(uint64_t mmioGpa, uint32_t irq);
    ~VirtioNet() override;

    // Set MAC address
    void SetMacAddress(const uint8_t mac[6]);

    // Send packet to guest
    void HostSendPacket(const uint8_t* data, size_t size);

    // Receive callback (guest → host)
    using PacketReceivedCallback = std::function<void(const uint8_t* data, size_t size)>;
    void SetPacketReceivedCallback(PacketReceivedCallback cb);

    // Overrides
    void HandleQueueNotify(uint32_t queueIndex) override;
    uint64_t GetDeviceFeatures() const override;
    uint32_t ConfigRead(uint32_t offset) override;
    void ConfigWrite(uint32_t offset, uint32_t value) override;
    void Reset() override;

private:
    static constexpr uint32_t QUEUE_RECEIVE = 0;  // Host → Guest
    static constexpr uint32_t QUEUE_TRANSMIT = 1; // Guest → Host

    // Process receive queue
    void ProcessReceiveQueue();
    // Process transmit queue
    void ProcessTransmitQueue();

    // MAC address (stored in config space)
    uint8_t m_mac[6] = { 0x02, 0x00, 0x00, 0x00, 0x00, 0x01 };

    // Queue tracking (per-instance)
    uint16_t m_lastAvailRx = 0;
    uint16_t m_lastAvailTx = 0;

    // Packet buffers
    std::queue<std::vector<uint8_t>> m_hostTxPackets;
    PacketReceivedCallback m_packetCallback;

    // Features
    static constexpr uint64_t VIRTIO_NET_F_MAC = (1ULL << 5);
    static constexpr uint64_t VIRTIO_NET_F_STATUS = (1ULL << 16);

    // Config space
    uint8_t m_configMac[6] = {};
    uint16_t m_configStatus = 1; // Link up
};

} // namespace appex
