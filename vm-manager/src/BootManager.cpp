#include "vm-manager/BootManager.hpp"
#include "vm-manager/VirtualMemory.hpp"
#include "engine-core/Logger.hpp"
#include "engine-core/BootTracer.hpp"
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
    LOG_INFO("[AUDIT] BootManager::PrepareBoot");

    // [AUDIT] SetupPageTables
    LOG_INFO("[AUDIT] Step: SetupPageTables()");
    if (!SetupPageTables(memory)) {
        LOG_ERROR("[AUDIT] FAIL: SetupPageTables");
        return false;
    }
    LOG_INFO("[AUDIT] PASS: Page tables at GPA 0x{:X} (identity map 0-1GB, 2MB pages)",
             m_bootInfo.pagetableGpa);

    // [AUDIT] SetupAcpi
    if (!SetupAcpi(memory)) {
        LOG_WARN("[AUDIT] SetupAcpi failed");
    }

    LOG_INFO("[AUDIT] PASS: Boot preparation complete");
    return true;
}

bool BootManager::LoadBzImage(VirtualMemory* memory, const uint8_t* data, size_t size) {
    BOOT_TRACE_SIMPLE(BootEventType::KERNEL_READ);
    LOG_INFO("[AUDIT] BootManager::LoadBzImage: {} bytes", size);

    // Validate bzImage signature
    if (size < 0x200 || data[0x1FE] != 0x55 || data[0x1FF] != 0xAA) {
        LOG_ERROR("[AUDIT] FAIL: Invalid bzImage signature (no 0xAA55 at offset 0x1FE)");
        return false;
    }
    LOG_INFO("[AUDIT] PASS: bzImage boot flag 0xAA55");

    // Parse header
    const BzImageHeader* hdr = reinterpret_cast<const BzImageHeader*>(data + 0x1F1);

    if (hdr->header != 0x53726448) { // "HdrS"
        LOG_ERROR("[AUDIT] FAIL: Invalid bzImage header signature");
        return false;
    }
    LOG_INFO("[AUDIT] PASS: bzImage 'HdrS' signature");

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

    uint16_t version = hdr->version;
    uint32_t code32Start = hdr->code32Start;

    LOG_INFO("[AUDIT] setup_sectors={} setup_bytes={} payload_offset={} payload_size={}",
             setupSectors, setupSize, payloadOffset, payloadSize);
    LOG_INFO("[AUDIT] protocol=v{}.{} relocatable={} load_flags=0x{:02X}",
             version >> 8, version & 0xFF, relocatable, hdr->loadFlags);
    LOG_INFO("[AUDIT] code32_start=0x{:08X} pref_addr=0x{:016llX} load_gpa=0x{:X}",
             code32Start, (unsigned long long)hdr->prefAddress, loadGpa);

    // Load setup sectors at 0x10000 (zero page + setup code)
    constexpr uint64_t ZERO_PAGE_GPA = 0x10000;
    LOG_INFO("[AUDIT] Loading setup sectors at GPA 0x{:X}", ZERO_PAGE_GPA);
    memory->CopyToGuest(ZERO_PAGE_GPA, data, setupSize);

    // Load kernel body at loadGpa
    LOG_INFO("[AUDIT] Loading kernel body at GPA 0x{:X} ({} bytes)", loadGpa, payloadSize);
    memory->CopyToGuest(loadGpa, data + payloadOffset, payloadSize);

    // Fill in boot parameters in zero page
    // Command line
    if (!m_cmdline.empty()) {
        uint64_t cmdlineGpa = ZERO_PAGE_GPA + 0x1000;
        LOG_INFO("[AUDIT] Writing cmdline at GPA 0x{:X}: {}", cmdlineGpa, m_cmdline);
        memory->CopyToGuest(cmdlineGpa, m_cmdline.c_str(), m_cmdline.size() + 1);
        memory->WriteDword(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x228),
                           static_cast<uint32_t>(cmdlineGpa));
        LOG_INFO("[AUDIT] cmd_line_ptr at zero_page+0x228 = 0x{:X}",
                 static_cast<uint32_t>(cmdlineGpa));
    }

    // Set ramdisk info in zero page
    if (m_bootInfo.ramdiskSize > 0) {
        LOG_INFO("[AUDIT] ramdisk_gpa=0x{:X} ramdisk_size={} at zero_page+0x218/0x21C",
                 m_bootInfo.ramdiskGpa, m_bootInfo.ramdiskSize);
        memory->WriteDword(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x218),
                           static_cast<uint32_t>(m_bootInfo.ramdiskGpa));
        memory->WriteDword(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x21C),
                           static_cast<uint32_t>(m_bootInfo.ramdiskSize));
    }

    // Set video mode
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x1F8), 0xFFFF);

    // Set type of loader
    memory->WriteByte(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x210), 0xFF);

    // Set loadflags
    memory->WriteByte(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x211), 0x01);

    // Store boot info
    m_bootInfo.kernelLoadGpa = loadGpa;
    m_bootInfo.kernelSize = payloadSize;
    m_bootInfo.setupSectors = setupSectors;
    m_bootInfo.zeroPageGpa = ZERO_PAGE_GPA;
    m_bootInfo.bootFlags = hdr->loadFlags;

    LOG_INFO("[AUDIT] PASS: bzImage loaded at GPA 0x{:X} ({} bytes), zero_page at 0x{:X}",
             loadGpa, payloadSize, ZERO_PAGE_GPA);

    return true;
}

bool BootManager::SetupPageTables(VirtualMemory* memory) {
    // Set up identity-mapped page tables for up to 2GB
    // PML4 -> PDPT -> PD -> 2MB pages
    // Layout:
    //   GPA 0x9000: PML4 table
    //   GPA 0xA000: PDPT table
    //   GPA 0xB000: Page directory 0 (covers 0-1GB, 512 entries)
    //   GPA 0xC000: Page directory 1 (covers 1GB-2GB, 512 entries)

    constexpr uint64_t PML4_GPA = 0x9000;
    constexpr uint64_t PDPT_GPA = 0xA000;
    constexpr uint64_t PD0_GPA = 0xB000;
    constexpr uint64_t PD1_GPA = 0xC000;

    // PML4 entry 0: points to PDPT
    memory->WriteQword(PML4_GPA, PDPT_GPA | PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER);
    for (uint64_t i = 8; i < 4096; i += 8)
        memory->WriteQword(PML4_GPA + i, 0);

    // PDPT entry 0: points to PD0 (0-1GB)
    memory->WriteQword(PDPT_GPA, PD0_GPA | PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER);
    // PDPT entry 1: points to PD1 (1GB-2GB)
    memory->WriteQword(PDPT_GPA + 8, PD1_GPA | PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER);
    for (uint64_t i = 16; i < 4096; i += 8)
        memory->WriteQword(PDPT_GPA + i, 0);

    // PD0: 512 entries, 0-1GB
    for (uint64_t i = 0; i < 512; i++) {
        uint64_t addr = i * PATTR_2MB;
        memory->WriteQword(PD0_GPA + i * 8,
            addr | PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER | PAGE_LARGE);
    }

    // PD1: 512 entries, 1GB-2GB
    for (uint64_t i = 0; i < 512; i++) {
        uint64_t addr = (512 + i) * PATTR_2MB;
        memory->WriteQword(PD1_GPA + i * 8,
            addr | PAGE_PRESENT | PAGE_WRITABLE | PAGE_USER | PAGE_LARGE);
    }

    m_bootInfo.pagetableGpa = PML4_GPA;

    LOG_INFO("[AUDIT] Page tables at GPA 0x{:X} (identity map 0-2GB, 2 PDs)", PML4_GPA);
    return true;
}

// -------------------------------------------------------------------
// ACPI table generation (based on crosvm acpi_tables/src/sdt.rs)
// -------------------------------------------------------------------

// ACPI table header (common to all tables)
struct [[gnu::packed]] AcpiHeader {
    char signature[4];
    uint32_t length;
    uint8_t  revision;
    uint8_t  checksum;
    char     oem_id[6];
    char     oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creator_revision;
};

// RSDP (Root System Description Pointer)
struct [[gnu::packed]] Rsdp {
    char     signature[8];     // "RSD PTR "
    uint8_t  checksum;
    char     oem_id[6];
    uint8_t  revision;
    uint32_t rsdt_address;     // 32-bit physical address of RSDT
    uint32_t length;           // RSDP length (36 for v2)
    uint64_t xsdt_address;     // 64-bit XSDT address (optional)
    uint8_t  extended_checksum;
    uint8_t  reserved[3];
};

// RSDT (Root System Description Table)
struct [[gnu::packed]] Rsdt {
    AcpiHeader header;         // signature = "RSDT"
    uint32_t   entries[8];     // pointers to other tables
};

// MADT (Multiple APIC Description Table)
struct [[gnu::packed]] Madt {
    AcpiHeader header;         // signature = "APIC"
    uint32_t   lapic_address;  // LAPIC MMIO base (0xFEE00000)
    uint32_t   flags;          // PC-AT compatibility (bit 0)
    // Followed by entry structures
};

// MADT entry types
struct [[gnu::packed]] MadtEntryHeader {
    uint8_t type;
    uint8_t length;
};

// MADT Local APIC entry (type 0)
struct [[gnu::packed]] MadtLocalApic {
    MadtEntryHeader header;  // type=0, length=8
    uint8_t  processor_id;   // ACPI processor ID
    uint8_t  apic_id;        // APIC ID
    uint32_t flags;          // bit 0 = enabled
};

// MADT I/O APIC entry (type 1)
struct [[gnu::packed]] MadtIoApic {
    MadtEntryHeader header;  // type=1, length=12
    uint8_t  ioapic_id;
    uint8_t  reserved;
    uint32_t ioapic_address; // IOAPIC MMIO base (0xFEC00000)
    uint32_t gsi_base;       // Global System Interrupt base
};

// FADT (Fixed ACPI Description Table)
struct [[gnu::packed]] Fadt {
    AcpiHeader header;         // signature = "FACP"
    uint32_t   firmware_ctrl;  // FACS address
    uint32_t   dsdt;           // DSDT address
    uint8_t    _reserved1;
    uint8_t    preferred_pm_profile;
    uint16_t   sci_int;
    uint32_t   smi_cmd;
    uint8_t    acpi_enable;
    uint8_t    acpi_disable;
    uint8_t    s4bios_req;
    uint8_t    pstate_cnt;
    uint32_t   pm1a_evt_blk;
    uint32_t   pm1b_evt_blk;
    uint32_t   pm1a_cnt_blk;
    uint32_t   pm1b_cnt_blk;
    uint32_t   pm2_cnt_blk;
    uint32_t   pm_tmr_blk;
    uint32_t   gpe0_blk;
    uint32_t   gpe1_blk;
    uint8_t    pm1_evt_len;
    uint8_t    pm1_cnt_len;
    uint8_t    pm2_cnt_len;
    uint8_t    pm_tmr_len;
    uint8_t    gpe0_blk_len;
    uint8_t    gpe1_blk_len;
    uint8_t    gpe1_base;
    uint8_t    _reserved2;
    uint16_t   plvl2_lat;
    uint16_t   plvl3_lat;
    uint16_t   flush_size;
    uint16_t   flush_stride;
    uint8_t    duty_offset;
    uint8_t    duty_width;
    uint8_t    day_alrm;
    uint8_t    mon_alrm;
    uint8_t    century;
    uint16_t   iapc_boot_arch;
    uint8_t    _reserved3;
    uint32_t   flags;
    uint8_t    reset_reg[12];
    uint8_t    reset_value;
    uint16_t   arm_boot_arch;
    uint8_t    minor_version;
    uint64_t   x_firmware_ctrl;
    uint64_t   x_dsdt;
    uint8_t    x_pm1a_evt_blk[12];
    uint8_t    x_pm1b_evt_blk[12];
    uint8_t    x_pm1a_cnt_blk[12];
    uint8_t    x_pm1b_cnt_blk[12];
    uint8_t    x_pm2_cnt_blk[12];
    uint8_t    x_pm_tmr_blk[12];
    uint8_t    x_gpe0_blk[12];
    uint8_t    x_gpe1_blk[12];
};

// Compute ACPI checksum (all bytes must sum to 0)
static void AcpiSetChecksum(void* table, uint32_t length) {
    uint8_t* bytes = (uint8_t*)table;
    // Find checksum byte (offset 9 for ACPI header)
    bytes[9] = 0;
    uint8_t sum = 0;
    for (uint32_t i = 0; i < length; i++) {
        sum += bytes[i];
    }
    bytes[9] = (uint8_t)(0x100 - sum); // sum + checksum = 0 mod 256
}

bool BootManager::SetupAcpi(VirtualMemory* memory) {
    LOG_INFO("[AUDIT] SetupAcpi: generating ACPI tables");

    // Layout:
    //   PA 0xF0000: RSDP (36 bytes)
    //   PA 0xF0100: RSDT (header + 3 entries = 36 + 12 = 48 bytes)
    //   PA 0xF0200: MADT (header + LAPIC + IOAPIC = 44 + 8 + 12 = 64 bytes)
    //   PA 0xF0300: FADT (244 bytes, ACPI v2)
    //   PA 0xF0400: [future: DSDT]

    // ---- RSDP @ 0xF0000 ----
    Rsdp rsdp = {};
    memcpy(rsdp.signature, "RSD PTR ", 8);
    rsdp.revision = 2;        // v2 (supports XSDT, but we use RSDT)
    rsdp.rsdt_address = 0xF0100;
    rsdp.length = sizeof(Rsdp);
    memcpy(rsdp.oem_id, "APPEX ", 6);
    // Extended checksum covers entire RSDP
    rsdp.checksum = 0;
    {
        uint8_t sum = 0;
        for (size_t i = 0; i < 20; i++) sum += ((uint8_t*)&rsdp)[i];
        rsdp.checksum = (uint8_t)(0x100 - sum);
    }
    memory->CopyToGuest(0xF0000, &rsdp, sizeof(rsdp));
    LOG_INFO("[AUDIT]   RSDP @ 0xF0000 (revision=2, RSDT=0xF0100)");

    // ---- RSDT @ 0xF0100 ----
    Rsdt rsdt = {};
    memcpy(rsdt.header.signature, "RSDT", 4);
    rsdt.header.revision = 1;
    memcpy(rsdt.header.oem_id, "APPEX ", 6);
    memcpy(rsdt.header.oem_table_id, "APPEXRSDT", 9);
    rsdt.header.oem_revision = 1;
    rsdt.header.creator_id = 0x58505041; // "APPX"
    rsdt.header.creator_revision = 1;
    // Pointers to MADT and FADT
    rsdt.entries[0] = 0xF0200; // MADT
    rsdt.entries[1] = 0xF0300; // FADT
    rsdt.header.length = sizeof(AcpiHeader) + 2 * sizeof(uint32_t);
    AcpiSetChecksum(&rsdt, rsdt.header.length);
    memory->CopyToGuest(0xF0100, &rsdt, rsdt.header.length);
    LOG_INFO("[AUDIT]   RSDT @ 0xF0100 (MADT=0xF0200, FADT=0xF0300)");

    // ---- MADT @ 0xF0200 ----
    uint8_t madtBuf[128];
    memset(madtBuf, 0, sizeof(madtBuf));
    auto* madt = (Madt*)madtBuf;
    memcpy(madt->header.signature, "APIC", 4);
    madt->header.revision = 3;
    memcpy(madt->header.oem_id, "APPEX ", 6);
    memcpy(madt->header.oem_table_id, "APPEXMADT", 9);
    madt->header.oem_revision = 1;
    madt->header.creator_id = 0x58505041;
    madt->header.creator_revision = 1;
    madt->lapic_address = 0xFEE00000;
    madt->flags = 1; // PC-AT compatible dual-8259

    // LAPIC entry for CPU0
    uint32_t offset = sizeof(Madt);
    auto* lapic = (MadtLocalApic*)(madtBuf + offset);
    lapic->header.type = 0;        // Local APIC
    lapic->header.length = 8;
    lapic->processor_id = 0;
    lapic->apic_id = 0;
    lapic->flags = 1;              // enabled
    offset += 8;

    // IOAPIC entry
    auto* ioapic = (MadtIoApic*)(madtBuf + offset);
    ioapic->header.type = 1;       // I/O APIC
    ioapic->header.length = 12;
    ioapic->ioapic_id = 1;
    ioapic->ioapic_address = 0xFEC00000;
    ioapic->gsi_base = 0;
    offset += 12;

    madt->header.length = offset;
    AcpiSetChecksum(madtBuf, madt->header.length);
    memory->CopyToGuest(0xF0200, madtBuf, madt->header.length);
    LOG_INFO("[AUDIT]   MADT @ 0xF0200 (LAPIC@0xFEE00000, IOAPIC@0xFEC00000)");

    // ---- FADT @ 0xF0300 ----
    Fadt fadt = {};
    memcpy(fadt.header.signature, "FACP", 4);
    fadt.header.revision = 4;      // ACPI v2+
    memcpy(fadt.header.oem_id, "APPEX ", 6);
    memcpy(fadt.header.oem_table_id, "APPEXFADT", 9);
    fadt.header.oem_revision = 1;
    fadt.header.creator_id = 0x58505041;
    fadt.header.creator_revision = 1;
    fadt.dsdt = 0;                  // No DSDT
    // Minimal hardware-reduced ACPI (no legacy HW)
    fadt.flags = 0x00048200;        // WBINVD+PROC_C1+SLP_BUTTON+RTC_S4
    fadt.iapc_boot_arch = 0;        // No legacy devices
    fadt.header.length = sizeof(Fadt);
    AcpiSetChecksum(&fadt, fadt.header.length);
    memory->CopyToGuest(0xF0300, &fadt, fadt.header.length);
    LOG_INFO("[AUDIT]   FADT @ 0xF0300 (reduced ACPI, no legacy HW)");

    LOG_INFO("[AUDIT] PASS: ACPI tables generated (4 tables, ~380 bytes)");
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

bool BootManager::SetupFramebuffer(VirtualMemory* memory) {
    // Configure simple framebuffer in boot_params.screen_info
    // Kernel's simplefb driver picks this up and creates /dev/fb0
    // Layout matches Linux arch/x86/include/uapi/asm/bootparam.h
    //
    // Framebuffer at GPA 0x7F800000 (just below 2GB), 1920x1080x32bpp
    constexpr uint64_t ZERO_PAGE_GPA = 0x10000;
    constexpr uint32_t FB_BASE = 0x7F800000;
    constexpr uint16_t FB_WIDTH = 1920;
    constexpr uint16_t FB_HEIGHT = 1080;
    constexpr uint16_t FB_DEPTH = 32;

    // screen_info is at offset 0x00 of boot_params (zero page)
    // Only set the relevant fields, leave rest zeroed

    // orig_video_isVGA at screen_info+0x0F = 0x1000F: VID=1 (VGA present)
    memory->WriteByte(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x0F), 0x01);

    // lfb_width at screen_info+0x12 = 0x10012
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x12), FB_WIDTH);
    // lfb_height at screen_info+0x14 = 0x10014
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x14), FB_HEIGHT);
    // lfb_depth at screen_info+0x16 = 0x10016
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x16), FB_DEPTH);
    // lfb_base at screen_info+0x18 = 0x10018
    memory->WriteDword(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x18), FB_BASE);
    // lfb_size at screen_info+0x1C = 0x1001C
    memory->WriteDword(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x1C),
                       static_cast<uint32_t>(FB_WIDTH * FB_HEIGHT * (FB_DEPTH / 8)));
    // lfb_linelength at screen_info+0x22 = 0x10022
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x22),
                      static_cast<uint16_t>(FB_WIDTH * (FB_DEPTH / 8)));
    // red_size/pos at screen_info+0x23 = 0x10023 (8,16)
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x23), (16 << 8) | 8);
    // green_size/pos at screen_info+0x25 = 0x10025 (8,8)
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x25), (8 << 8) | 8);
    // blue_size/pos at screen_info+0x27 = 0x10027 (8,0)
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x27), (0 << 8) | 8);
    // rsvd_size/pos at screen_info+0x29 = 0x10029 (8,24)
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x29), (24 << 8) | 8);
    // pages at screen_info+0x2F = 0x1002F
    memory->WriteWord(static_cast<uint32_t>(ZERO_PAGE_GPA + 0x2F), 1);

    LOG_INFO("[AUDIT] Framebuffer configured: {}x{}x{} @ GPA 0x{:X}",
             FB_WIDTH, FB_HEIGHT, FB_DEPTH, FB_BASE);
    return true;
}

// clang-format off
bool BootManager::SetupE820(VirtualMemory* memory, uint64_t ramMB) {
    // E820 entry: base(8) + length(8) + type(4) = 20 bytes
    // Table at zero_page + 0x2D0
    constexpr uint64_t ZERO_PAGE_GPA = 0x10000;
    constexpr uint64_t E820_TABLE_OFFSET = 0x2D0;
    constexpr uint64_t E820_ENTRY_SIZE = 20;
    constexpr uint64_t E820_COUNT_OFFSET = 0x1E8;

    uint64_t ramBytes = ramMB * 1024ULL * 1024ULL;
    uint32_t entryIndex = 0;
    uint64_t tableBase = ZERO_PAGE_GPA + E820_TABLE_OFFSET;

    auto writeE820 = [&](uint64_t base, uint64_t length, uint32_t type) {
        uint64_t offset = tableBase + entryIndex * E820_ENTRY_SIZE;
        memory->WriteQword(offset, base);
        memory->WriteQword(offset + 8, length);
        memory->WriteDword(static_cast<uint32_t>(offset + 16), type);
        entryIndex++;
    };

    // Entry 0: 0-4KB (real mode IVT/BDA) - reserved
    writeE820(0x00000000, 0x00001000, 2); // E820_RESERVED
    // Entry 1: 4KB-640KB - usable
    writeE820(0x00001000, 0x0009F000, 1); // E820_USABLE
    // Entry 2: 640KB-1MB (EBDA + BIOS) - reserved
    writeE820(0x0009F000, 0x00061000, 2); // E820_RESERVED
    // Entry 3: 1MB to RAM end - usable
    writeE820(0x00100000, ramBytes - 0x100000, 1); // E820_USABLE
    // Entry 4: Framebuffer - reserved
    writeE820(0x7F800000, 0x00800000, 2); // E820_RESERVED
    // Entry 5: LAPIC MMIO - reserved
    writeE820(0xFEE00000, 0x00100000, 2); // E820_RESERVED

    memory->WriteByte(static_cast<uint32_t>(ZERO_PAGE_GPA + E820_COUNT_OFFSET),
                      static_cast<uint8_t>(entryIndex));

    LOG_INFO("[AUDIT] E820 map: {} entries written for {} MB RAM", entryIndex, ramMB);
    return true;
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
