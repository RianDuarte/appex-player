#pragma once
#include "VirtioMmioDevice.hpp"
#include <string>
#include <vector>
#include <fstream>

namespace appex {

// Virtio block device
// Supports: read, write, flush, get device ID
// Image format: RAW (flat binary)
class VirtioBlock : public VirtioMmioDevice {
public:
    VirtioBlock(uint64_t mmioGpa, uint32_t irq);
    ~VirtioBlock() override;

    // Load image file
    bool LoadImage(const std::string& path);
    bool LoadImageFromMemory(const void* data, size_t size);

    // Accessors
    uint64_t GetCapacity() const; // In bytes
    uint64_t GetSectorCount() const;
    const std::string& GetImagePath() const;

    // Overrides
    void HandleQueueNotify(uint32_t queueIndex) override;
    uint64_t GetDeviceFeatures() const override;

    // Config space
    uint32_t ConfigRead(uint32_t offset) override;
    void ConfigWrite(uint32_t offset, uint32_t value) override;

    void Reset() override;

private:
    // Block request types
    enum class BlockReqType : uint32_t {
        Read    = 0,
        Write   = 1,
        Flush   = 4,
        GetID   = 8
    };

    // Block request header
    struct VirtioBlockReqHeader {
        uint32_t type;      // BlockReqType
        uint32_t reserved;
        uint64_t sector;    // Start sector
    };

    // Block response header
    struct VirtioBlockRespHeader {
        uint8_t status;     // 0 = OK, 1 = IO Error, 2 = Unsupported
    };

    // Process a single block request
    void ProcessRequest(uint32_t descIndex);

    // Queue tracking (not static - each instance has its own)
    uint16_t m_lastAvailIdx = 0;

    // Image file
    std::string m_imagePath;
    std::vector<uint8_t> m_imageData;
    uint64_t m_capacity = 0;      // In bytes
    uint32_t m_sectorSize = 512;
    uint64_t m_sectorCount = 0;

    // Config space
    uint64_t m_configCapacity = 0;  // Exposed via config space (in 512-byte units)
};

} // namespace appex
