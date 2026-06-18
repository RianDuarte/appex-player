#include "vm-manager/BootManager.hpp"
#include "vm-manager/VirtualMemory.hpp"
#include "engine-core/Logger.hpp"
#include <fstream>
#include <cstring>
#include <bit>

namespace appex {

// bzImage header offsets (from Linux kernel documentation)
struct BzImageHeader {
    uint8_t setupSects;         // 0x1F1 - Size of setup sectors
    uint16_t rootFlags;         // 0x1F2
    uint16_t sysSize;           // 0x1F4
    uint16_t ramSize;           // 0x1F6
    uint16_t vidMode;           // 0x1F8
    uint16_t rootDev;           // 0x1FA
    uint16_t bootFlag;          // 0x1FE - 0xAA55
    uint16_t jump;              // 0x200 - Jump instruction
    uint32_t header;            // 0x202 - "HdrS" signature
    uint16_t version;           // 0x206 - Boot protocol version
    uint32_t realmodeSwtch;     // 0x208
    uint16_t startSysSeg;       // 0x20C
    uint16_t kernelVersion;     // 0x20E
    uint8_t typeOfLoader;       // 0x210
    uint8_t loadFlags;          // 0x211
    uint16_t setupMoveSize;     // 0x212
    uint32_t code32Start;       // 0x214 - Protected mode entry point (in 16-byte paras)
    uint32_t ramdiskImage;      // 0x218 - Ramdisk image GPA
    uint32_t ramdiskSize;       // 0x21C - Ramdisk size
    uint32_t cmdLinePtr;        // 0x228 - Command line GPA
    uint32_t initrdAddrMax;     // 0x22C - Maximum address for initrd
    uint32_t kernelAlignment;   // 0x230
    uint8_t relocatableKernel;  // 0x234
    uint8_t minAlignment;       // 0x235
    uint16_t xloadFlags;        // 0x236
    uint64_t prefAddress;       // 0x258 - Preferred load address (64-bit)
    uint64_t initSize;          // 0x260 - Total kernel size
};

static_assert(sizeof(BzImageHeader) <= 0x280, "BzImageHeader too large");

// Page table entry manipulation
constexpr uint64_t PAGE_PRESENT = 1;
constexpr uint64_t PAGE_WRITABLE = 2;
constexpr uint64_t PAGE_USER = 4;
constexpr uint64_t PAGE_LARGE = 0x80;
constexpr uint64_t PAGE_NX = 0x8000000000000000ULL;
constexpr uint64_t PATTR_2MB = 0x400000;

BootManager::BootManager() {
    Reset();
}

BootManager::~BootManager() = default;

void BootManager::SetCmdline(const std::string& cmdline) {
    m_cmdline = cmdline;
}

bool BootManager::LoadKernel(VirtualMemory* memory, const std::string& kernelPath) {
    std::ifstream file(kernelPath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open kernel file: {}", kernelPath);
        return false;
    }

    size_t size = file.tellg();
    file.seekg(0);

    m_kernelData.resize(size);
    file.read(reinterpret_cast<char*>(m_kernelData.data()), size);

    if (file.gcount() != static_cast<std::streamsize>(size)) {
        LOG_ERROR("Failed to read kernel file: {} (read {} of {})",
                  kernelPath, file.gcount(), size);
        m_kernelData.clear();
        return false;
    }

    file.close();
    LOG_INFO("Kernel loaded from file: {} ({} bytes)", kernelPath, size);

    return LoadBzImage(memory, m_kernelData.data(), m_kernelData.size());
}

bool BootManager::LoadKernelFromMemory(VirtualMemory* memory, const void* data, size_t size) {
    m_kernelData.resize(size);
    memcpy(m_kernelData.data(), data, size);

    LOG_INFO("Kernel loaded from memory ({} bytes)", size);
    return LoadBzImage(memory, m_kernelData.data(), m_kernelData.size());
}

bool BootManager::LoadRamdisk(VirtualMemory* memory, const std::string& ramdiskPath) {
    std::ifstream file(ramdiskPath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open ramdisk file: {}", ramdiskPath);
        return false;
    }

    size_t size = file.tellg();
    file.seekg(0);

    m_ramdiskData.resize(size);
    file.read(reinterpret_cast<char*>(m_ramdiskData.data()), size);

    if (file.gcount() != static_cast<std::streamsize>(size)) {
        LOG_ERROR("Failed to read ramdisk file: {}", ramdiskPath);
        m_ramdiskData.clear();
        return false;
    }

    file.close();

    // Load ramdisk at 128MB in guest memory
    uint64_t ramdiskGpa = 0x8000000; // 128 MB
    memory->CopyToGuest(ramdiskGpa, m_ramdiskData.data(), m_ramdiskData.size());
    m_bootInfo.ramdiskGpa = ramdiskGpa;
    m_bootInfo.ramdiskSize = m_ramdiskData.size();

    LOG_INFO("Ramdisk loaded: {} bytes at GPA 0x{:X}", m_ramdiskData.size(), ramdiskGpa);
    return true;
}

bool BootManager::LoadRamdiskFromMemory(VirtualMemory* memory, const void* data, size_t size) {
    m_ramdiskData.resize(size);
    memcpy(m_ramdiskData.data(), data, size);

    uint64_t ramdiskGpa = 0x8000000;
    memory->CopyToGuest(ramdiskGpa, m_ramdiskData.data(), m_ramdiskData.size());
    m_bootInfo.ramdiskGpa = ramdiskGpa;
    m_bootInfo.ramdiskSize = size;

    LOG_INFO("Ramdisk loaded from memory: {} bytes at GPA 0x{:X}", size, ramdiskGpa);
    return true;
}

bool BootManager::PrepareBoot(VirtualMemory* memory) {
    // Set up 64-bit page tables
    if (!SetupPageTables(memory)) {
        LOG_ERROR("Failed to set up page tables");
        return false;
    }

    // Set up minimal ACPI tables
    if (!SetupAcpi(memory)) {
        LOG_WARN("ACPI setup failed (non-fatal)");
    }

    LOG_INFO("Boot preparation complete");
    return true;
}

bool BootManager::LoadBzImage(VirtualMemory* memory, const uint8_t* data, size_t size) {
    // Validate bzImage signature
    if (size < 0x200 || data[0x1FE] != 0x55 || data[0x1FF] != 0xAA) {
        LOG_ERROR("Invalid bzImage signature (no 0xAA55 at offset 0x1FE)");
        return false;
    }

    // Parse header
    const BzImageHeader* hdr = reinterpret_cast<const BzImageHeader*>(data + 0x1F1);

    if (hdr->header != 0x53726448) { // "HdrS"
        LOG_ERROR("Invalid bzImage header signature");
        return false;
    }

    uint32_t setupSectors = hdr->setupSects;
    if (setupSectors == 0) setupSectors = 4;

    uint32_t setupSize = setupSectors * 512;
    uint32_t payloadOffset = setupSize;
    uint32_t payloadSize = static_cast<uint32_t>(size - setupSize);

    // For relocatable kernel, prefer loading at 0x100000 (1MB)
    uint64_t loadGpa = 0x100000;

    // Check if kernel is relocatable
    bool relocatable = (hdr->loadFlags & 0x01) != 0;

    if (relocatable && hdr->prefAddress != 0) {
        loadGpa = hdr->prefAddress;
    }

    // Load setup sectors at 0x10000 (zero page + setup code)
    constexpr uint64_t ZERO_PAGE_GPA = 0x10000;
    memory->CopyToGuest(ZERO_PAGE_GPA, data, setupSize);

    // Load kernel body at loadGpa
    memory->CopyToGuest(loadGpa, data + payloadOffset, payloadSize);

    // Fill in boot parameters in zero page
    // Command line
    if (!m_cmdline.empty()) {
        uint64_t cmdlineGpa = ZERO_PAGE_GPA + 0x1000; // Right after zero page
        memory->CopyToGuest(cmdlineGpa, m_cmdline.c_str(), m_cmdline.size() + 1);

        // Set cmd_line_ptr at offset 0x228 from zero page base
        memory->WriteDword(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x228),
                           static_cast<uint32_t>(cmdlineGpa));
    }

    // Set ramdisk info in zero page
    if (m_bootInfo.ramdiskSize > 0) {
        memory->WriteDword(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x218),
                           static_cast<uint32_t>(m_bootInfo.ramdiskGpa));
        memory->WriteDword(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x21C),
                           static_cast<uint32_t>(m_bootInfo.ramdiskSize));
    }

    // Set video mode
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x1F8), 0xFFFF); // Ask BIOS

    // Set type of loader
    memory->WriteByte(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x210), 0xFF); // Loader unknown

    // Set loadflags
    memory->WriteByte(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x211), 0x01); // Loaded high

    // Store boot info
    m_bootInfo.kernelLoadGpa = loadGpa;
    m_bootInfo.kernelSize = payloadSize;
    m_bootInfo.setupSectors = setupSectors;
    m_bootInfo.zeroPageGpa = ZERO_PAGE_GPA;
    m_bootInfo.bootFlags = hdr->loadFlags;

    LOG_INFO("bzImage loaded: setup={} sectors, kernel={} bytes at GPA 0x{:X}",
             setupSectors, payloadSize, loadGpa);

    return true;
}

bool BootManager::SetupPageTables(VirtualMemory* memory) {
    // Set up identity-mapped page tables for the first 4GB
    // PML4 -> PDPT -> PD -> 2MB pages
    // Layout:
    //   GPA 0x9000: PML4 table
    //   GPA 0xA000: PDPT table
    //   GPA 0xB000: Page directory (512 entries covering 1GB each)

    constexpr uint64_t PML4_GPA = 0x9000;
    constexpr uint64_t PDPT_GPA = 0xA000;
    constexpr uint64_t PD_GPA = 0xB000;

    // PML4 entry: points to PDPT
    uint64_t pml4e = PDPT_GPA | PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER;
    memory->WriteQword(PML4_GPA, pml4e);
    // Zero rest of PML4 entries
    for (uint64_t i = 8; i < 4096; i += 8) {
        memory->WriteQword(PML4_GPA + i, 0);
    }

    // PDPT entry: points to PD
    // Map first 512GB (one PDPT entry covers 1GB with 2MB pages)
    uint64_t pdpte = PD_GPA | PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER;
    memory->WriteQword(PDPT_GPA, pdpte);
    // Zero rest of PDPT entries
    for (uint64_t i = 8; i < 4096; i += 8) {
        memory->WriteQword(PDPT_GPA + i, 0);
    }

    // Page directory: 512 entries, each maps 2MB
    // Map first 1GB (512 * 2MB)
    for (uint64_t i = 0; i < 512; i++) {
        uint64_t addr = i * PATTR_2MB;
        uint64_t pde = addr | PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER | PAGE_LARGE;
        memory->WriteQword(PD_GPA + i * 8, pde);
    }

    m_bootInfo.pagetableGpa = PML4_GPA;

    LOG_INFO("Page tables set up at GPA 0x{:X} (identity map 0-1GB)", PML4_GPA);
    return true;
}

bool BootManager::SetupAcpi(VirtualMemory* memory) {
    // Minimal ACPI RSDP at GPA 0xF0000 (typical BIOS area)
    // For now, skip ACPI - Linux can boot without it with device tree
    return true;
}

const BootInfo& BootManager::GetBootInfo() const {
    return m_bootInfo;
}

uint64_t BootManager::GetEntryPoint() const {
    // For bzImage booted from scratch (without real-mode setup code):
    // The 32-bit protected mode entry is at the start of the decompressed kernel.
    // Modern relocatable kernels have their 32-bit entry at the load address.
    //
    // In a real boot, the setup code (real-mode) reads code32_start from header
    // (offset 0x214, in 16-byte paragraphs) and jumps there.
    // Since we skip the real-mode setup and jump directly to protected mode,
    // we use code32_start as the entry point.
    //
    // For most kernels loaded at 0x100000, code32_start = 0x100000.
    // We read it from the kernel header for correctness, but fallback to
    // kernelLoadGpa if the value seems invalid.
    //
    // Read code32_start from zero page (stored at offset 0x214 from zero page base)
    // The header field is the ABSOLUTE physical address of the 32-bit entry.
    // We stored the header data at zeroPageGpa, so read from there.
    //
    // For now, use kernelLoadGpa (0x100000) which is the standard entry for
    // relocatable bzImage kernels in protected mode.
    return m_bootInfo.kernelLoadGpa;
}

void BootManager::Reset() {
    m_kernelData.clear();
    m_ramdiskData.clear();
    m_cmdline.clear();
    m_bootInfo = {};
}

bool BootManager::ParseBzImageHeader(const uint8_t* data, size_t size,
                                       uint32_t& setupSectors,
                                       uint32_t& payloadOffset,
                                       uint32_t& payloadLength) {
    if (size < 0x200) return false;
    if (data[0x1FE] != 0x55 || data[0x1FF] != 0xAA) return false;

    setupSectors = data[0x1F1];
    if (setupSectors == 0) setupSectors = 4;

    payloadOffset = setupSectors * 512;
    payloadLength = static_cast<uint32_t>(size - payloadOffset);

    return true;
}

} // namespace appex
