#include "engine-core/Engine.hpp"
#include "engine-core/Logger.hpp"
#include "engine-core/EventBus.hpp"
#include "vm-manager/VmManager.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <thread>
#include <cstdint>

namespace fs = std::filesystem;

static constexpr const char* BLISSOS_DIR = "android-system/blissos_images";
static constexpr const char* BLISSOS_KERNEL = "android-system/blissos_images/kernel";
static constexpr const char* BLISSOS_INITRD = "android-system/blissos_images/initrd.img";
static constexpr const char* BLISSOS_SYSTEM = "android-system/blissos_images/system.img";

// bzImage validation constants
static constexpr uint16_t BOOT_FLAG_MAGIC = 0xAA55;
static constexpr uint32_t HDRS_SIGNATURE = 0x53726448; // "HdrS"

static bool ValidateBzImage(const char* path, uint64_t& entryPoint) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) {
        printf("[VALIDATE] Cannot open kernel file: %s\n", path);
        return false;
    }

    fseek(f, 0, SEEK_END);
    uint64_t fileSize = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (fileSize < 0x200) {
        printf("[VALIDATE] Kernel too small (%llu bytes, need >= 512)\n", fileSize);
        fclose(f);
        return false;
    }

    auto buf = std::make_unique<uint8_t[]>(fileSize);
    fread(buf.get(), 1, fileSize, f);
    fclose(f);

    // Check 0xAA55 at offset 0x1FE
    uint16_t bootFlag;
    memcpy(&bootFlag, buf.get() + 0x1FE, 2);
    printf("[VALIDATE] Boot flag at 0x1FE: 0x%04X (expected 0xAA55)\n", bootFlag);
    if (bootFlag != BOOT_FLAG_MAGIC) {
        printf("[VALIDATE] FAIL: Not a valid bzImage (no 0xAA55)\n");
        return false;
    }

    // Check "HdrS" at offset 0x202
    uint32_t headerSig;
    memcpy(&headerSig, buf.get() + 0x202, 4);
    printf("[VALIDATE] Header signature at 0x202: 0x%08X (expected 0x53726448 'HdrS')\n", headerSig);
    if (headerSig != HDRS_SIGNATURE) {
        printf("[VALIDATE] FAIL: Not a valid bzImage (no 'HdrS' signature)\n");
        return false;
    }

    uint8_t setupSects = buf[0x1F1];
    if (setupSects == 0) setupSects = 4;
    uint32_t payloadOffset = setupSects * 512;
    uint32_t payloadSize = (uint32_t)(fileSize - payloadOffset);

    uint8_t loadFlags = buf[0x211];
    bool relocatable = (loadFlags & 0x01) != 0;

    uint32_t code32Start;
    memcpy(&code32Start, buf.get() + 0x214, 4);

    uint16_t version;
    memcpy(&version, buf.get() + 0x206, 2);

    uint64_t prefAddress = 0;
    if (fileSize >= 0x260) {
        memcpy(&prefAddress, buf.get() + 0x258, 8);
    }

    printf("[VALIDATE] File size:        %llu bytes\n", fileSize);
    printf("[VALIDATE] Setup sectors:    %u (%u bytes)\n", setupSects, payloadOffset);
    printf("[VALIDATE] Payload offset:   %u bytes\n", payloadOffset);
    printf("[VALIDATE] Payload size:     %u bytes\n", payloadSize);
    printf("[VALIDATE] Boot protocol:    v%u.%u\n", version >> 8, version & 0xFF);
    printf("[VALIDATE] Code32 start:     0x%08X\n", code32Start);
    printf("[VALIDATE] Relocatable:      %s\n", relocatable ? "YES" : "NO");
    printf("[VALIDATE] Pref address:     0x%016llX\n", (unsigned long long)prefAddress);
    printf("[VALIDATE] Load flags:       0x%02X\n", loadFlags);

    // Determine entry point
    if (relocatable && prefAddress != 0) {
        entryPoint = prefAddress;
    } else {
        entryPoint = 0x100000;
    }
    printf("[VALIDATE] Entry point:      0x%llX\n", (unsigned long long)entryPoint);

    return true;
}

static bool ValidateRamdisk(const char* path) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) {
        printf("[VALIDATE] Cannot open ramdisk: %s\n", path);
        return false;
    }
    fseek(f, 0, SEEK_END);
    uint64_t size = ftell(f);
    fclose(f);

    printf("[VALIDATE] Ramdisk size: %llu bytes (%.1f MB)\n",
        size, (double)size / (1024 * 1024));

    if (size < 1024) {
        printf("[VALIDATE] FAIL: Ramdisk too small\n");
        return false;
    }

    // Check for gzip magic (1F 8B) or cpio magic (0707)
    f = nullptr;
    fopen_s(&f, path, "rb");
    uint8_t magic[4] = {0};
    fread(magic, 1, 4, f);
    fclose(f);

    printf("[VALIDATE] Ramdisk magic:    %02X %02X %02X %02X",
        magic[0], magic[1], magic[2], magic[3]);
    if (magic[0] == 0x1F && magic[1] == 0x8B) {
        printf(" (gzip compressed)\n");
    } else if (magic[0] == 0x07 && magic[1] == 0x07) {
        printf(" (cpio archive)\n");
    } else {
        printf("\n");
    }

    return true;
}

static bool ValidateSystemImage(const char* path) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f) {
        printf("[VALIDATE] Cannot open system image: %s\n", path);
        return false;
    }
    fseek(f, 0, SEEK_END);
    uint64_t size = ftell(f);
    fclose(f);

    printf("[VALIDATE] System image:     %s\n", path);
    printf("[VALIDATE] System size:      %llu bytes (%.1f MB)\n",
        size, (double)size / (1024 * 1024));

    if (size < 1024 * 1024) {
        printf("[VALIDATE] WARNING: System image very small (< 1 MB)\n");
    }

    return true;
}

int main() {
    printf("========================================\n");
    printf(" APPEXPlayer v0.1.0 - BOOT AUDIT\n");
    printf("========================================\n\n");

    // ================================================================
    // PHASE 2: VALIDATE BLISSOS FILES
    // ================================================================
    printf("--- PHASE 1: VALIDATE BLISSOS IMAGES ---\n\n");

    bool kernelFound = fs::exists(BLISSOS_KERNEL);
    bool initrdFound = fs::exists(BLISSOS_INITRD);
    bool systemFound = fs::exists(BLISSOS_SYSTEM);

    printf("[FILES] BlissOS directory: %s\n", BLISSOS_DIR);
    printf("[FILES] kernel:            %s\n", kernelFound ? "FOUND" : "NOT FOUND");
    printf("[FILES] initrd.img:        %s\n", initrdFound ? "FOUND" : "NOT FOUND");
    printf("[FILES] system.img:        %s\n", systemFound ? "FOUND" : "NOT FOUND");

    if (!kernelFound) {
        printf("\n[ABORT] Kernel not found. Run extract_blissos.ps1 first:\n");
        printf("  cd tests\\boot\n");
        printf("  powershell -ExecutionPolicy Bypass -File extract_blissos.ps1\n\n");
        return 1;
    }

    uint64_t kernelEntryPoint = 0;
    printf("\n--- VALIDATE KERNEL ---\n");
    if (!ValidateBzImage(BLISSOS_KERNEL, kernelEntryPoint)) {
        printf("[ABORT] Invalid kernel format\n");
        return 1;
    }
    printf("[OK] Kernel validated\n");

    if (initrdFound) {
        printf("\n--- VALIDATE RAMDISK ---\n");
        if (!ValidateRamdisk(BLISSOS_INITRD)) {
            printf("[WARN] Ramdisk validation failed, continuing without\n");
            initrdFound = false;
        } else {
            printf("[OK] Ramdisk validated\n");
        }
    }

    if (systemFound) {
        printf("\n--- VALIDATE SYSTEM IMAGE ---\n");
        if (!ValidateSystemImage(BLISSOS_SYSTEM)) {
            printf("[WARN] System image validation failed, continuing without\n");
            systemFound = false;
        } else {
            printf("[OK] System image validated\n");
        }
    }

    // ================================================================
    // PHASE 1: ENGINE INIT
    // ================================================================
    printf("\n--- PHASE 2: ENGINE INIT ---\n\n");

    appex::Engine engine;
    if (!engine.Initialize()) {
        printf("[FAIL] Engine::Initialize() returned false\n");
        return 1;
    }
    printf("[PASS] Engine::Initialize()\n");

    // ================================================================
    // PHASE 1: VM MANAGER INIT
    // ================================================================
    printf("\n--- PHASE 3: VM MANAGER INIT ---\n\n");

    appex::VmConfig config;
    config.cpuCount = 2;
    config.ramMB = 2048;
    config.kernelPath = BLISSOS_KERNEL;
    config.ramdiskPath = initrdFound ? BLISSOS_INITRD : "";
    config.systemImagePath = systemFound ? BLISSOS_SYSTEM : "";

    printf("[CONFIG] cpuCount=%u ramMB=%llu\n", config.cpuCount, (unsigned long long)config.ramMB);
    printf("[CONFIG] kernel=%s\n", config.kernelPath.c_str());
    printf("[CONFIG] ramdisk=%s\n", config.ramdiskPath.empty() ? "(none)" : config.ramdiskPath.c_str());
    printf("[CONFIG] systemImage=%s\n", config.systemImagePath.empty() ? "(none)" : config.systemImagePath.c_str());
    printf("[CONFIG] kernelEntryPoint=0x%llX\n", (unsigned long long)kernelEntryPoint);

    appex::VmManager vm(engine.GetEventBus());

    printf("[STEP] calling VmManager::Initialize()...\n");
    fflush(stdout);
    if (!vm.Initialize(config)) {
        printf("[FAIL] VmManager::Initialize() returned false\n");
        return 1;
    }
    printf("[PASS] VmManager::Initialize()\n");
    fflush(stdout);

    // ================================================================
    // PHASE 1: CREATE VM
    // ================================================================
    printf("\n--- PHASE 4: CREATE VM ---\n\n");

    printf("[STEP] calling VmManager::CreateVm()...\n");
    fflush(stdout);
    if (!vm.CreateVm()) {
        printf("[FAIL] VmManager::CreateVm() returned false\n");
        printf("[INFO] This likely means WHPX backend failed.\n");

        auto* hv = vm.GetHypervisor();
        if (hv) {
            auto caps = hv->GetCapabilities();
            printf("[INFO] Backend: %s (available=%d)\n", caps.name.c_str(), caps.available);
        } else {
            printf("[INFO] No hypervisor backend created\n");
        }
        return 1;
    }
    printf("[PASS] VmManager::CreateVm()\n");

    // Print Virtio devices
    auto devices = vm.GetVirtioDevices();
    printf("[INFO] Virtio devices: %zu\n", devices.size());

    // ================================================================
    // PHASE 1: BOOT
    // ================================================================
    printf("\n--- PHASE 5: BOOT ---\n\n");
    printf("[STEP] calling VmManager::Boot()...\n");
    printf("[INFO] This will start WHPX execution loop.\n");
    printf("[INFO] Serial output from Android kernel will appear below.\n");
    printf("[INFO] If no output appears for 30 seconds, boot is blocked.\n\n");
    fflush(stdout);

    if (!vm.Boot()) {
        printf("[FAIL] VmManager::Boot() returned false\n");

        auto state = vm.GetState();
        printf("[INFO] VM state after failure: %d\n", (int)state);
        return 1;
    }

    printf("\n========================================\n");
    printf("[DONE] Boot function returned.\n");
    printf("[INFO] VM state: %d\n", (int)vm.GetState());
    printf("========================================\n");
    return 0;
}
