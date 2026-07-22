#pragma once
#include "engine-core/Types.hpp"
#include <string>
#include <vector>
#include <memory>
#include <cstdint>

namespace appex {

class VirtualMemory;

struct BootParams {
    std::string kernelPath;
    std::string ramdiskPath;
    std::string cmdline;
    uint64_t kernelEntry = 0;      // GPA of kernel entry point (filled by loader)
    uint64_t kernelSize = 0;       // Size of kernel in bytes
    uint64_t ramdiskGpa = 0;       // GPA where ramdisk is loaded
    uint64_t ramdiskSize = 0;      // Size of ramdisk in bytes
    uint64_t dtbGpa = 0;           // GPA of device tree blob (if used)
    uint64_t pagetableGpa = 0;     // GPA of page tables (if used)
    bool is64Bit = true;           // Whether to boot in 64-bit mode
};

struct BootInfo {
    uint64_t kernelLoadGpa;
    uint64_t kernelSize;
    uint64_t ramdiskGpa;
    uint64_t ramdiskSize;
    uint64_t cmdlineGpa;
    uint64_t zeroPageGpa;
    uint32_t setupSectors;
    uint16_t bootFlags;
};

class BootManager {
public:
    BootManager();
    ~BootManager();

    // Load kernel from bzImage file
    bool LoadKernel(VirtualMemory* memory, const std::string& kernelPath);
    bool LoadKernelFromMemory(VirtualMemory* memory, const void* data, size_t size);

    // Load ramdisk
    bool LoadRamdisk(VirtualMemory* memory, const std::string& ramdiskPath);
    bool LoadRamdiskFromMemory(VirtualMemory* memory, const void* data, size_t size);

    // Set command line
    void SetCmdline(const std::string& cmdline);

    // Prepare boot state for 64-bit mode
    bool PrepareBoot(VirtualMemory* memory);

    // Get boot info
    const BootInfo& GetBootInfo() const;
    uint64_t GetEntryPoint() const;

    // Cleanup
    void Reset();

    // Parse bzImage header
    static bool ParseBzImageHeader(const uint8_t* data, size_t size,
                                   uint32_t& setupSectors,
                                   uint32_t& payloadOffset,
                                   uint32_t& payloadLength);

private:
    BootInfo m_bootInfo = {};
    std::string m_cmdline;
    std::vector<uint8_t> m_kernelData;
    std::vector<uint8_t> m_ramdiskData;

    // bzImage loading
    bool LoadBzImage(VirtualMemory* memory, const uint8_t* data, size_t size);

    // Setup 64-bit page tables
    bool SetupPageTables(VirtualMemory* memory);

    // Setup ACPI / DTB
    bool SetupAcpi(VirtualMemory* memory);

    // Setup framebuffer info in boot params (for simplefb)
    bool SetupFramebuffer(VirtualMemory* memory);

    // Setup E820 memory map in boot params
    bool SetupE820(VirtualMemory* memory, uint64_t ramMB);
};

} // namespace appex
