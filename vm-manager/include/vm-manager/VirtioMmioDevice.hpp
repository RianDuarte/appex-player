#pragma once
#include "engine-core/Types.hpp"
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <memory>

namespace appex {

// Virtio MMIO register offsets (from virtio 1.0 spec)
enum class VirtioMmioReg : uint32_t {
    MagicValue          = 0x000, // 0x74726976
    Version             = 0x004, // 2
    DeviceID            = 0x008,
    VendorID            = 0x00C, // PCI vendor ID
    DeviceFeatures      = 0x010,
    DeviceFeaturesSel   = 0x014,
    DriverFeatures      = 0x020,
    DriverFeaturesSel   = 0x024,
    QueueSel            = 0x028,
    QueueNumMax         = 0x02C,
    QueueNum             = 0x030,
    QueueReady          = 0x034,
    QueueNotify         = 0x038,
    InterruptStatus     = 0x03C,
    InterruptACK        = 0x040,
    Status              = 0x044,
    QueueDescLow        = 0x048,
    QueueDescHigh       = 0x04C,
    QueueDriverLow      = 0x050,
    QueueDriverHigh     = 0x054,
    QueueDeviceLow      = 0x058,
    QueueDeviceHigh     = 0x05C,
    Config              = 0x100  // Device-specific config starts here
};

// Virtio device IDs
enum class VirtioDeviceType : uint32_t {
    Net    = 1,
    Block  = 2,
    Console = 3,
    Entropy = 4,
    Gpu    = 16,
    Input  = 18,
    Sound  = 25
};

// Virtio descriptor flags
constexpr uint16_t VIRTQ_DESC_F_NEXT    = 1;
constexpr uint16_t VIRTQ_DESC_F_WRITE   = 2;
constexpr uint16_t VIRTQ_DESC_F_INDIRECT = 4;

// Virtio avail/used ring flags
constexpr uint16_t VIRTQ_AVAIL_F_NO_INTERRUPT = 1;
constexpr uint16_t VIRTQ_USED_F_NO_NOTIFY    = 1;

// Virtio device status
constexpr uint8_t VIRTIO_STATUS_ACK       = 1;
constexpr uint8_t VIRTIO_STATUS_DRIVER    = 2;
constexpr uint8_t VIRTIO_STATUS_DRIVER_OK = 4;
constexpr uint8_t VIRTIO_STATUS_FEATURES_OK = 8;
constexpr uint8_t VIRTIO_STATUS_NEEDS_RESET = 64;
constexpr uint8_t VIRTIO_STATUS_FAILED    = 128;

// Interrupt status bits
constexpr uint8_t VIRTIO_INTERRUPT_USED_RING = 1;
constexpr uint8_t VIRTIO_INTERRUPT_CONFIG    = 2;

// Magic value
constexpr uint32_t VIRTIO_MMIO_MAGIC = 0x74726976;
constexpr uint32_t VIRTIO_VENDOR_APPEX = 0x554D; // "MU"

// Virtio queue descriptor
struct VirtqDesc {
    uint64_t addr;      // Guest physical address of data buffer
    uint32_t len;       // Length of data buffer
    uint16_t flags;     // VIRTQ_DESC_F_*
    uint16_t next;      // Next descriptor in chain (if VIRTQ_DESC_F_NEXT)
};

// Virtio available ring
struct VirtqAvail {
    uint16_t flags;
    uint16_t idx;       // Index of next descriptor to use
    uint16_t ring[];    // Ring of descriptor indices
};

// Virtio used ring element
struct VirtqUsedElem {
    uint32_t id;        // Descriptor index
    uint32_t len;       // Bytes written
};

// Virtio used ring
struct VirtqUsed {
    uint16_t flags;
    uint16_t idx;
    VirtqUsedElem ring[];
};

// Memory-mapped virtio device interface
class VirtioMmioDevice {
public:
    VirtioMmioDevice(VirtioDeviceType type, const std::string& name,
                     uint64_t mmioGpa, uint32_t irq);
    virtual ~VirtioMmioDevice();

    // Accessors
    VirtioDeviceType GetType() const;
    const std::string& GetName() const;
    uint64_t GetMmioGpa() const;
    uint64_t GetMmioSize() const;
    uint32_t GetIrq() const;

    // MMIO read/write (called by VmExitHandler)
    virtual uint32_t MmioRead(uint32_t offset);
    virtual void MmioWrite(uint32_t offset, uint32_t value);

    // Reset device
    virtual void Reset();

    // Process queue (called when guest notifies)
    virtual void HandleQueueNotify(uint32_t queueIndex) = 0;

    // Features
    virtual uint64_t GetDeviceFeatures() const;
    virtual uint64_t GetDriverFeatures() const;

    // Status
    bool IsDriverOk() const;

protected:
    // Queue management
    bool SetupQueue(uint32_t index);
    VirtqDesc ReadDescriptor(uint32_t index);
    void AddUsedBuffer(uint32_t queueIndex, uint32_t descIndex, uint32_t len);
    void SignalInterrupt();

    // Guest memory access helpers
    uint8_t ReadGuestByte(uint64_t gpa);
    void WriteGuestByte(uint64_t gpa, uint8_t value);
    void ReadGuestMemory(void* dst, uint64_t srcGpa, size_t size);
    void WriteGuestMemory(uint64_t dstGpa, const void* src, size_t size);

    // Device-specific config read/write (override for custom config)
    virtual uint32_t ConfigRead(uint32_t offset);
    virtual void ConfigWrite(uint32_t offset, uint32_t value);

    // Members
    VirtioDeviceType m_type;
    std::string m_name;
    uint64_t m_mmioGpa;
    uint64_t m_mmioSize = 0x200;
    uint32_t m_irq;

    // MMIO register state
    uint32_t m_magic = VIRTIO_MMIO_MAGIC;
    uint32_t m_version = 2;
    uint32_t m_deviceId;
    uint32_t m_vendorId = VIRTIO_VENDOR_APPEX;
    uint32_t m_deviceFeaturesSel = 0;
    uint32_t m_driverFeaturesSel = 0;
    uint32_t m_queueSel = 0;
    uint32_t m_status = 0;
    uint32_t m_interruptStatus = 0;

    // Queue state
    struct VirtQueue {
        uint32_t index = 0;
        uint32_t numMax = 256;
        uint32_t num = 0;
        bool ready = false;
        uint64_t descGpa = 0;    // Descriptor table GPA
        uint64_t availGpa = 0;   // Available ring GPA
        uint64_t usedGpa = 0;    // Used ring GPA
        uint32_t notifyData = 0;
    };
    std::vector<VirtQueue> m_queues;

    // IRQ injection callback (set by VmManager, calls WhpxBackend::InjectInterrupt)
    std::function<void()> m_irqCallback;

    // Function to access guest memory (set by VmManager)
    std::function<uint8_t(uint64_t)> m_readByte;
    std::function<void(uint64_t, uint8_t)> m_writeByte;
    std::function<void(void*, uint64_t, size_t)> m_readMem;
    std::function<void(uint64_t, const void*, size_t)> m_writeMem;

public:
    void SetIrqCallback(std::function<void()> cb) { m_irqCallback = std::move(cb); }
};

} // namespace appex
