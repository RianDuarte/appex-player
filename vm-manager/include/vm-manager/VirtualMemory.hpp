#pragma once
#include "engine-core/Types.hpp"
#include "engine-core/modules/IHypervisorBackend.hpp"
#include <Windows.h>
#include <vector>
#include <cstdint>

namespace appex {

struct MemoryRegion {
    uint64_t gpa;
    void* hostVa;
    size_t size;
    bool mapped;
};

class VirtualMemory {
public:
    VirtualMemory();
    ~VirtualMemory();

    // Takes IHypervisorBackend instead of WHPX_PARTITION_HANDLE
    bool Allocate(IHypervisorBackend* hypervisor, uint64_t ramMB);
    void Free();

    bool IsAllocated() const;
    uint64_t GetBaseGpa() const;
    uint64_t GetSize() const;

    void* GetHostAddress(uint64_t gpa) const;
    uint64_t GetGpaFromHost(void* hostVa) const;

    uint8_t ReadByte(uint64_t gpa) const;
    void WriteByte(uint64_t gpa, uint8_t value);
    uint32_t ReadDword(uint64_t gpa) const;
    void WriteDword(uint64_t gpa, uint32_t value);
    uint64_t ReadQword(uint64_t gpa) const;
    void WriteQword(uint64_t gpa, uint64_t value);
    uint16_t ReadWord(uint64_t gpa) const;
    void WriteWord(uint64_t gpa, uint16_t value);

    void CopyToGuest(uint64_t dstGpa, const void* src, size_t size);
    void CopyFromGuest(void* dst, uint64_t srcGpa, size_t size);

private:
    IHypervisorBackend* m_hypervisor = nullptr;
    std::vector<MemoryRegion> m_regions;
    uint64_t m_totalSize = 0;
    bool m_allocated = false;

    MemoryRegion* FindRegion(uint64_t gpa);
    const MemoryRegion* FindRegion(uint64_t gpa) const;
};

} // namespace appex
