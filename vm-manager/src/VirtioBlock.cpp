#include "vm-manager/VirtioBlock.hpp"
#include "engine-core/Logger.hpp"
#include <cstring>
#include <fstream>

namespace appex {

// Block device features
constexpr uint64_t VIRTIO_BLK_F_SIZE_MAX  = (1ULL << 1);
constexpr uint64_t VIRTIO_BLK_F_SEG_MAX   = (1ULL << 2);
constexpr uint64_t VIRTIO_BLK_F_BLK_SIZE  = (1ULL << 6);
constexpr uint64_t VIRTIO_BLK_F_FLUSH     = (1ULL << 9);
constexpr uint64_t VIRTIO_BLK_F_DISCARD   = (1ULL << 13);
constexpr uint64_t VIRTIO_BLK_F_WRITE_ZEROES = (1ULL << 14);

// Status codes
constexpr uint8_t VIRTIO_BLK_S_OK        = 0;
constexpr uint8_t VIRTIO_BLK_S_IOERR     = 1;
constexpr uint8_t VIRTIO_BLK_S_UNSUPP    = 2;

// Config space offsets (in 32-bit words from config start)
constexpr uint32_t CFG_CAPACITY_LOW  = 0;  // Capacity (low 32 bits)
constexpr uint32_t CFG_CAPACITY_HIGH = 1; // Capacity (high 32 bits)
constexpr uint32_t CFG_SIZE_MAX      = 2;  // Max segment size
constexpr uint32_t CFG_SEG_MAX       = 3;  // Max segment count
constexpr uint32_t CFG_BLK_SIZE      = 4;  // Block size

VirtioBlock::VirtioBlock(uint64_t mmioGpa, uint32_t irq)
    : VirtioMmioDevice(VirtioDeviceType::Block, "virtio-block", mmioGpa, irq)
{
    // Block needs only 1 queue
    m_queues.resize(1);
    m_queues[0].index = 0;
    m_queues[0].numMax = 128;
}

VirtioBlock::~VirtioBlock() = default;

bool VirtioBlock::LoadImage(const std::string& path) {
    m_imagePath = path;

    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        LOG_ERROR("[VirtioBlock] Failed to open image: {}", path);
        return false;
    }

    m_capacity = static_cast<uint64_t>(file.tellg());
    file.seekg(0);

    m_imageData.resize(static_cast<size_t>(m_capacity));
    file.read(reinterpret_cast<char*>(m_imageData.data()),
              static_cast<std::streamsize>(m_capacity));

    if (file.good() || file.eof()) {
        file.close();
        m_sectorCount = m_capacity / m_sectorSize;
        m_configCapacity = m_sectorCount;

        LOG_INFO("[VirtioBlock] Loaded image: {} ({} sectors, {} bytes)",
                 path, m_sectorCount, m_capacity);
        return true;
    }

    LOG_ERROR("[VirtioBlock] Failed to read image: {}", path);
    m_imageData.clear();
    m_capacity = 0;
    return false;
}

bool VirtioBlock::LoadImageFromMemory(const void* data, size_t size) {
    m_imagePath = "<memory>";
    m_imageData.resize(size);
    memcpy(m_imageData.data(), data, size);
    m_capacity = size;
    m_sectorCount = m_capacity / m_sectorSize;
    m_configCapacity = m_sectorCount;

    LOG_INFO("[VirtioBlock] Loaded image from memory: {} bytes, {} sectors",
             size, m_sectorCount);
    return true;
}

uint64_t VirtioBlock::GetCapacity() const { return m_capacity; }
uint64_t VirtioBlock::GetSectorCount() const { return m_sectorCount; }
const std::string& VirtioBlock::GetImagePath() const { return m_imagePath; }

uint64_t VirtioBlock::GetDeviceFeatures() const {
    return VIRTIO_BLK_F_SIZE_MAX | VIRTIO_BLK_F_SEG_MAX |
           VIRTIO_BLK_F_BLK_SIZE | VIRTIO_BLK_F_FLUSH;
}

void VirtioBlock::HandleQueueNotify(uint32_t queueIndex) {
    if (queueIndex != 0) return;
    if (!m_queues[0].ready) return;

    auto& q = m_queues[0];

    // Read available ring index
    uint16_t availIdx;
    ReadGuestMemory(&availIdx, q.availGpa + offsetof(VirtqAvail, idx), sizeof(uint16_t));

    // Read last seen index

    // Process all new descriptors
    while (m_lastAvailIdx != availIdx) {
        // Get descriptor index from available ring
        uint16_t descIndex;
        uint64_t ringEntryGpa = q.availGpa + offsetof(VirtqAvail, ring) +
                                (m_lastAvailIdx % q.num) * sizeof(uint16_t);
        ReadGuestMemory(&descIndex, ringEntryGpa, sizeof(uint16_t));

        ProcessRequest(descIndex);

        m_lastAvailIdx++;
    }
}

void VirtioBlock::ProcessRequest(uint32_t descIndex) {
    // Read the request descriptor chain
    // Header descriptor (read-only, contains type + sector)
    // Data descriptor(s) (write-only for read, read-only for write)
    // Status descriptor (write-only, 1 byte)

    // Read first descriptor (header)
    VirtqDesc desc;
    uint64_t descGpa = m_queues[0].descGpa + descIndex * sizeof(VirtqDesc);
    ReadGuestMemory(&desc, descGpa, sizeof(VirtqDesc));

    // Read header
    VirtioBlockReqHeader header;
    ReadGuestMemory(&header, desc.addr, sizeof(VirtioBlockReqHeader));

    // Follow chain for data and status
    uint32_t currentIdx = descIndex;
    uint64_t dataGpa = 0;
    uint32_t dataLen = 0;
    uint8_t* statusPtr = nullptr;

    // Walk descriptor chain
    while (desc.flags & VIRTQ_DESC_F_NEXT) {
        currentIdx = desc.next;
        descGpa = m_queues[0].descGpa + currentIdx * sizeof(VirtqDesc);
        ReadGuestMemory(&desc, descGpa, sizeof(VirtqDesc));

        if (desc.flags & VIRTQ_DESC_F_WRITE) {
            // Status descriptor (usually last, 1 byte)
            if (desc.len == 1) {
                // This is the status byte - store its GPA
                // We'll write the status directly
                statusPtr = reinterpret_cast<uint8_t*>(desc.addr);
            } else {
                // Data buffer (write) - for read requests
                dataGpa = desc.addr;
                dataLen = desc.len;
            }
        } else {
            // Data buffer (read) - for write requests
            dataGpa = desc.addr;
            dataLen = desc.len;
        }
    }

    uint8_t status = VIRTIO_BLK_S_OK;

    // If we found a write-only 1-byte descriptor, it's the status
    // Otherwise, the last descriptor in chain is the status

    switch (static_cast<BlockReqType>(header.type)) {
        case BlockReqType::Read: {
            if (dataGpa == 0) {
                status = VIRTIO_BLK_S_IOERR;
                break;
            }
            uint64_t offset = header.sector * m_sectorSize;
            if (offset + dataLen > m_capacity) {
                status = VIRTIO_BLK_S_IOERR;
                break;
            }
            WriteGuestMemory(dataGpa, &m_imageData[offset], dataLen);
            break;
        }

        case BlockReqType::Write: {
            if (dataGpa == 0) {
                status = VIRTIO_BLK_S_IOERR;
                break;
            }
            uint64_t offset = header.sector * m_sectorSize;
            if (offset + dataLen > m_capacity) {
                status = VIRTIO_BLK_S_IOERR;
                break;
            }
            ReadGuestMemory(&m_imageData[offset], dataGpa, dataLen);
            break;
        }

        case BlockReqType::Flush:
            // No-op for raw image (already synchronous)
            break;

        case BlockReqType::GetID: {
            // Return device serial number
            const char* serial = "APPEXBLK001";
            size_t serialLen = strlen(serial);
            if (dataLen > 0) {
                size_t copyLen = std::min(static_cast<size_t>(dataLen), serialLen);
                WriteGuestMemory(dataGpa, serial, copyLen);
            }
            break;
        }

        default:
            status = VIRTIO_BLK_S_UNSUPP;
            LOG_DEBUG("[VirtioBlock] Unsupported request type: {}", header.type);
            break;
    }

    // Write status byte
    // Find the status descriptor - usually the last write-only descriptor with len=1
    // Re-walk to find it properly
    uint32_t walkIdx = descIndex;
    bool found = false;

    while (!found) {
        VirtqDesc walkDesc;
        uint64_t walkDescGpa = m_queues[0].descGpa + walkIdx * sizeof(VirtqDesc);
        ReadGuestMemory(&walkDesc, walkDescGpa, sizeof(VirtqDesc));

        if (!(walkDesc.flags & VIRTQ_DESC_F_NEXT)) {
            // Last descriptor - should be status (len=1, write-only)
            if (walkDesc.len == 1 && (walkDesc.flags & VIRTQ_DESC_F_WRITE)) {
                WriteGuestMemory(walkDesc.addr, &status, 1);
            }
            found = true;
        } else {
            walkIdx = walkDesc.next;
        }
    }

    // Add to used ring
    AddUsedBuffer(0, descIndex, sizeof(VirtioBlockRespHeader));
}

uint32_t VirtioBlock::ConfigRead(uint32_t offset) {
    switch (offset / 4) {
        case CFG_CAPACITY_LOW:
            return static_cast<uint32_t>(m_configCapacity & 0xFFFFFFFF);
        case CFG_CAPACITY_HIGH:
            return static_cast<uint32_t>((m_configCapacity >> 32) & 0xFFFFFFFF);
        case CFG_SIZE_MAX:
            return m_sectorSize; // Max segment size = block size
        case CFG_SEG_MAX:
            return 4; // Max 4 segments per request
        case CFG_BLK_SIZE:
            return m_sectorSize;
        default:
            return 0;
    }
}

void VirtioBlock::ConfigWrite(uint32_t offset, uint32_t value) {
    // Block config is read-only
}

void VirtioBlock::Reset() {
    VirtioMmioDevice::Reset();
    // Keep image data loaded
}

} // namespace appex
