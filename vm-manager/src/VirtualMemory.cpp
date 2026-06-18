#include "vm-manager/VirtualMemory.hpp"
#include "engine-core/Logger.hpp"
#include <cstring>
#include <algorithm>

namespace appex {

VirtualMemory::VirtualMemory() = default;

VirtualMemory::~VirtualMemory() {
    Free();
}

bool VirtualMemory::Allocate(IHypervisorBackend* hypervisor, uint64_t ramMB) {
    if (m_allocated) {
        LOG_WARN("Memory already allocated, freeing first");
        Free();
    }

    m_hypervisor = hypervisor;
    m_totalSize = ramMB * 1024ULL * 1024ULL;

    void* hostMem = VirtualAlloc(nullptr, m_totalSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!hostMem) {
        LOG_ERROR("Failed to allocate {} MB RAM: error {}", ramMB, GetLastError());
        return false;
    }

    memset(hostMem, 0, m_totalSize);

    MemoryRegion region;
    region.gpa = 0;
    region.hostVa = hostMem;
    region.size = m_totalSize;
    region.mapped = false;

    // Map via hypervisor backend (abstracted - could be WHPX or Native)
    if (!m_hypervisor->MapMemory(hostMem, region.gpa, region.size)) {
        LOG_ERROR("Failed to map memory via hypervisor backend");
        VirtualFree(hostMem, 0, MEM_RELEASE);
        return false;
    }

    region.mapped = true;
    m_regions.push_back(region);
    m_allocated = true;

    LOG_INFO("Virtual memory allocated: {} MB at GPA 0x0 -> host VA 0x{:016X}",
             ramMB, reinterpret_cast<uintptr_t>(hostMem));
    return true;
}

void VirtualMemory::Free() {
    for (auto& region : m_regions) {
        if (region.mapped && m_hypervisor) {
            m_hypervisor->UnmapMemory(region.gpa, region.size);
        }
        if (region.hostVa) {
            VirtualFree(region.hostVa, 0, MEM_RELEASE);
        }
    }
    m_regions.clear();
    m_totalSize = 0;
    m_allocated = false;
    m_hypervisor = nullptr;
    LOG_INFO("Virtual memory freed");
}

bool VirtualMemory::IsAllocated() const {
    return m_allocated;
}

uint64_t VirtualMemory::GetBaseGpa() const {
    return m_regions.empty() ? 0 : m_regions[0].gpa;
}

uint64_t VirtualMemory::GetSize() const {
    return m_totalSize;
}

void* VirtualMemory::GetHostAddress(uint64_t gpa) const {
    auto* region = FindRegion(gpa);
    if (!region) return nullptr;
    return static_cast<uint8_t*>(region->hostVa) + (gpa - region->gpa);
}

uint64_t VirtualMemory::GetGpaFromHost(void* hostVa) const {
    for (const auto& region : m_regions) {
        uint8_t* start = static_cast<uint8_t*>(region.hostVa);
        uint8_t* end = start + region.size;
        uint8_t* va = static_cast<uint8_t*>(hostVa);
        if (va >= start && va < end) {
            return region.gpa + (va - start);
        }
    }
    return UINT64_MAX;
}

uint8_t VirtualMemory::ReadByte(uint64_t gpa) const {
    void* addr = GetHostAddress(gpa);
    if (!addr) {
        LOG_ERROR("ReadByte at invalid GPA 0x{:X}", gpa);
        return 0;
    }
    return *static_cast<uint8_t*>(addr);
}

void VirtualMemory::WriteByte(uint64_t gpa, uint8_t value) {
    void* addr = GetHostAddress(gpa);
    if (!addr) {
        LOG_ERROR("WriteByte at invalid GPA 0x{:X}", gpa);
        return;
    }
    *static_cast<uint8_t*>(addr) = value;
}

uint32_t VirtualMemory::ReadDword(uint64_t gpa) const {
    void* addr = GetHostAddress(gpa);
    if (!addr) {
        LOG_ERROR("ReadDword at invalid GPA 0x{:X}", gpa);
        return 0;
    }
    return *static_cast<uint32_t*>(addr);
}

void VirtualMemory::WriteDword(uint64_t gpa, uint32_t value) {
    void* addr = GetHostAddress(gpa);
    if (!addr) {
        LOG_ERROR("WriteDword at invalid GPA 0x{:X}", gpa);
        return;
    }
    *static_cast<uint32_t*>(addr) = value;
}

uint64_t VirtualMemory::ReadQword(uint64_t gpa) const {
    void* addr = GetHostAddress(gpa);
    if (!addr) {
        LOG_ERROR("ReadQword at invalid GPA 0x{:X}", gpa);
        return 0;
    }
    return *static_cast<uint64_t*>(addr);
}

void VirtualMemory::WriteQword(uint64_t gpa, uint64_t value) {
    void* addr = GetHostAddress(gpa);
    if (!addr) {
        LOG_ERROR("WriteQword at invalid GPA 0x{:X}", gpa);
        return;
    }
    *static_cast<uint64_t*>(addr) = value;
}

void VirtualMemory::CopyToGuest(uint64_t dstGpa, const void* src, size_t size) {
    void* dst = GetHostAddress(dstGpa);
    if (!dst) {
        LOG_ERROR("CopyToGuest at invalid GPA 0x{:X}", dstGpa);
        return;
    }
    memcpy(dst, src, size);
}

void VirtualMemory::CopyFromGuest(void* dst, uint64_t srcGpa, size_t size) {
    void* src = GetHostAddress(srcGpa);
    if (!src) {
        LOG_ERROR("CopyFromGuest at invalid GPA 0x{:X}", srcGpa);
        return;
    }
    memcpy(dst, src, size);
}

MemoryRegion* VirtualMemory::FindRegion(uint64_t gpa) {
    for (auto& region : m_regions) {
        if (gpa >= region.gpa && gpa < region.gpa + region.size) {
            return &region;
        }
    }
    return nullptr;
}

const MemoryRegion* VirtualMemory::FindRegion(uint64_t gpa) const {
    for (const auto& region : m_regions) {
        if (gpa >= region.gpa && gpa < region.gpa + region.size) {
            return &region;
        }
    }
    return nullptr;
}

} // namespace appex
