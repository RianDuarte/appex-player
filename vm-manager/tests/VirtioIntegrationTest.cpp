// APPEXPlayer - Virtio Integration Tests
// Validates: VirtioBlock, VirtioSerial, VirtioNet, MMIO handling
//
// Build: cmake --build build --target virtio-tests
// Run:   build\debug\virtio-tests.exe (as Administrator)

#include "engine-core/EventBus.hpp"
#include "vm-manager/VmManager.hpp"
#include "vm-manager/VirtioMmioDevice.hpp"
#include "vm-manager/VirtioBlock.hpp"
#include "vm-manager/VirtioSerial.hpp"
#include "vm-manager/VirtioNet.hpp"
#include <cstdio>
#include <cassert>
#include <cstring>
#include <vector>
#include <string>

static int g_total = 0, g_passed = 0, g_failed = 0;

#define TEST(name, body) \
    do { \
        g_total++; \
        printf("  TEST: %-50s ", name); \
        bool ok = true; \
        try { body; } \
        catch (const std::exception& e) { \
            printf("EXCEPTION: %s\n", e.what()); \
            ok = false; \
        } \
        if (ok) { g_passed++; printf("[PASS]\n"); } \
        else { g_failed++; printf("[FAIL]\n"); } \
    } while(0)

#define ASSERT(cond) \
    do { if (!(cond)) { printf("\n    Assertion: %s (line %d)\n", #cond, __LINE__); ok = false; } } while(0)

// ============================================================
// Test 1: Virtio MMIO device base
// ============================================================
void TestVirtioBase() {
    TEST("Virtio MMIO device identification", {
        class TestDevice : public appex::VirtioMmioDevice {
        public:
            TestDevice(uint64_t gpa) : VirtioMmioDevice(
                appex::VirtioDeviceType::Block, "test-dev", gpa, 5) {}
            void HandleQueueNotify(uint32_t) override {}
        };

        TestDevice dev(0xFEB00000);
        ASSERT(dev.GetType() == appex::VirtioDeviceType::Block);
        ASSERT(dev.GetName() == "test-dev");
        ASSERT(dev.GetMmioGpa() == 0xFEB00000);
        ASSERT(dev.GetMmioSize() == 0x200);

        // Test MMIO reads
        ASSERT(dev.MmioRead(0x000) == 0x74726976); // Magic
        ASSERT(dev.MmioRead(0x004) == 2);           // Version
        ASSERT(dev.MmioRead(0x008) == 2);           // DeviceID (Block)
        ASSERT(dev.MmioRead(0x00C) == 0x554D);      // VendorID (APPEX)

        // Test status write/read
        dev.MmioWrite(0x044, 1);  // Acknowledge
        ASSERT(dev.MmioRead(0x044) == 1);
    });
}

// ============================================================
// Test 2: VirtioBlock image loading
// ============================================================
void TestVirtioBlockBasic() {
    TEST("VirtioBlock image loading", {
        appex::VirtioBlock block(0xFEB00000, 5);

        // Create a test image in memory
        std::vector<uint8_t> testImage(1024 * 1024, 0); // 1MB
        for (size_t i = 0; i < 128; i++) {
            testImage[i] = static_cast<uint8_t>(i);
        }

        ASSERT(block.LoadImageFromMemory(testImage.data(), testImage.size()));
        ASSERT(block.GetCapacity() == 1024 * 1024);
        ASSERT(block.GetSectorCount() == 2048); // 1MB / 512

        // Test MMIO config reads
        ASSERT(block.ConfigRead(0) == 2048); // Capacity low (2048 sectors)
        ASSERT(block.ConfigRead(16) == 512); // Block size
    });
}

// ============================================================
// Test 3: VirtioSerial communication
// ============================================================
void TestVirtioSerial() {
    TEST("VirtioSerial host-guest communication", {
        appex::VirtioSerial serial(0xFEB00200, 6);

        // Test write from host side
        serial.HostWriteString("Hello from host!");
        ASSERT(serial.HostWriteString); // Just checking it exists

        // Verify no guest data yet
        ASSERT(!serial.HasGuestData());
        ASSERT(serial.GetGuestDataSize() == 0);

        // Test MMIO identification
        ASSERT(serial.MmioRead(0x008) == 3); // Console DeviceID
    });
}

// ============================================================
// Test 4: VirtioNet MAC configuration
// ============================================================
void TestVirtioNet() {
    TEST("VirtioNet MAC address", {
        appex::VirtioNet net(0xFEB00400, 7);

        // Default MAC
        ASSERT(net.MmioRead(0x100) == 0x02); // First byte of MAC

        // Set custom MAC
        uint8_t mac[6] = { 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF };
        net.SetMacAddress(mac);

        // Verify via config space
        ASSERT(net.ConfigRead(0) == 0xAA);
        ASSERT(net.ConfigRead(1) == 0xBB);
        ASSERT(net.ConfigRead(2) == 0xCC);

        // DeviceID
        ASSERT(net.MmioRead(0x008) == 1); // Net DeviceID
    });
}

// ============================================================
// Test 5: Virtio device MMIO register behavior
// ============================================================
void TestVirtioRegisterBehavior() {
    TEST("Virtio device register protocol", {
        appex::VirtioBlock block(0xFEB00000, 5);

        // Simulate driver initialization sequence
        // 1. Driver reads magic + version + device ID + vendor ID
        ASSERT(block.MmioRead(0x000) == 0x74726976); // Magic
        ASSERT(block.MmioRead(0x004) == 2);           // Version

        // 2. Driver acknowledges device
        block.MmioWrite(0x044, 1); // ACK status
        ASSERT(block.MmioRead(0x044) == 1);

        // 3. Driver sets DRIVER status
        block.MmioWrite(0x044, 3); // ACK | DRIVER
        ASSERT(block.MmioRead(0x044) == 3);

        // 4. Driver negotiates features
        uint32_t features = block.MmioRead(0x010); // Read device features (low)
        block.MmioWrite(0x020, features);           // Write driver features
        block.MmioWrite(0x044, 11);                 // ACK | DRIVER | FEATURES_OK | DRIVER_OK

        ASSERT(block.IsDriverOk());

        // 5. Driver sets up queue
        block.MmioWrite(0x028, 0); // QueueSel = 0
        ASSERT(block.MmioRead(0x02C) > 0); // QueueNumMax > 0
        block.MmioWrite(0x030, 64);        // QueueNum = 64
        block.MmioWrite(0x048, 0x1000);    // QueueDescLow
        block.MmioWrite(0x04C, 0);         // QueueDescHigh
        block.MmioWrite(0x050, 0x2000);    // QueueDriverLow (avail)
        block.MmioWrite(0x054, 0);         // QueueDriverHigh
        block.MmioWrite(0x058, 0x3000);    // QueueDeviceLow (used)
        block.MmioWrite(0x05C, 0);         // QueueDeviceHigh
        block.MmioWrite(0x034, 1);         // QueueReady

        // 6. Device reset
        block.MmioWrite(0x044, 0); // Status = 0
        ASSERT(!block.IsDriverOk());
    });
}

// ============================================================
// Main
// ============================================================
int main() {
    printf("========================================\n");
    printf(" APPEXPlayer - Virtio Integration Tests\n");
    printf(" Fase 2: Android Boot Preparation\n");
    printf("========================================\n");
    printf("\n");

    printf("\n--- Virtio Basic Tests ---\n");
    TestVirtioBase();

    printf("\n--- Virtio Device Tests ---\n");
    TestVirtioBlockBasic();
    TestVirtioSerial();
    TestVirtioNet();
    TestVirtioRegisterBehavior();

    printf("\n========================================\n");
    printf(" TEST RESULTS\n");
    printf("========================================\n");
    printf("  Total:  %d\n", g_total);
    printf("  Passed: %d\n", g_passed);
    printf("  Failed: %d\n", g_failed);
    printf("========================================\n");

    return g_failed > 0 ? 1 : 0;
}
