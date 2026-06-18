#pragma once
#include "VirtioMmioDevice.hpp"
#include <string>
#include <vector>
#include <functional>
#include <queue>

namespace appex {

// Virtio console/serial device
// Used for: Android console, agent communication
class VirtioSerial : public VirtioMmioDevice {
public:
    VirtioSerial(uint64_t mmioGpa, uint32_t irq);
    ~VirtioSerial() override;

    // Write data to guest (host → guest)
    void HostWrite(const uint8_t* data, size_t size);
    void HostWriteString(const std::string& str);

    // Read callback (guest → host)
    using GuestReadCallback = std::function<void(const uint8_t* data, size_t size)>;
    void SetGuestReadCallback(GuestReadCallback cb);

    // Overrides
    void HandleQueueNotify(uint32_t queueIndex) override;
    uint64_t GetDeviceFeatures() const override;
    void Reset() override;

    // Check if guest has data for host
    bool HasGuestData() const;
    size_t GetGuestDataSize() const;

private:
    // Two queues: receive (host→guest) and transmit (guest→host)
    static constexpr uint32_t QUEUE_RECEIVE = 0;  // Host → Guest
    static constexpr uint32_t QUEUE_TRANSMIT = 1; // Guest → Host

    // Process receive queue (host has data to send to guest)
    void ProcessReceiveQueue();
    // Process transmit queue (guest has data to send to host)
    void ProcessTransmitQueue();

    // Queue tracking (per-instance, not static)
    uint16_t m_lastAvailRx = 0;
    uint16_t m_lastAvailTx = 0;

    // Buffers
    std::queue<std::vector<uint8_t>> m_hostTxBuffer;  // Host data waiting to be sent to guest
    std::vector<uint8_t> m_guestRxBuffer;             // Guest data received from guest
    GuestReadCallback m_guestReadCallback;

    // Max size per message
    static constexpr size_t MAX_MSG_SIZE = 4096;
};

} // namespace appex
