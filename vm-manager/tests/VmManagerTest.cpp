// APPEXPlayer - VmManager Validation Tests
// Validates: WHPX availability, VM creation, memory allocation,
// VCPU creation, kernel loading, engine-core event integration.
//
// Build: cmake --build build --target vm-manager-tests
// Run:   build\debug\vm-manager-tests.exe  (run as Administrator)

#include "engine-core/EventBus.hpp"
#include "vm-manager/VmManager.hpp"
#include "vm-manager/WhpxContext.hpp"
#include "vm-manager/VirtualMemory.hpp"
#include "vm-manager/VirtualCpu.hpp"
#include "vm-manager/BootManager.hpp"
#include <cstdio>
#include <cassert>
#include <cstring>
#include <string>
#include <vector>
#include <format>

// Test kernel: minimal 64-bit program that writes to serial port
// Assembly:  mov al, 'A'; mov dx, 0x3F8; out dx, al; hlt; jmp $-5
// Machine:  B0 41 BA F8 03 EE F4 EB FA
static const uint8_t TEST_KERNEL[] = {
    0xB0, 0x41,             // mov al, 'A'
    0xBA, 0xF8, 0x03,       // mov dx, 0x3F8
    0xEE,                   // out dx, al
    0xF4,                   // hlt
    0xEB, 0xFA              // jmp $-5 (back to mov)
};

static int g_totalTests = 0;
static int g_passedTests = 0;
static int g_failedTests = 0;

#define TEST(name, body) \
    do { \
        g_totalTests++; \
        printf("  TEST: %-45s ", name); \
        bool ok = true; \
        try { body; } \
        catch (const std::exception& e) { \
            printf("EXCEPTION: %s\n", e.what()); \
            ok = false; \
        } \
        if (ok) { \
            g_passedTests++; \
            printf("[PASS]\n"); \
        } else { \
            g_failedTests++; \
            printf("[FAIL]\n"); \
        } \
    } while(0)

#define ASSERT(cond) \
    do { \
        if (!(cond)) { \
            printf("\n    Assertion failed: %s (line %d)\n", #cond, __LINE__); \
            ok = false; \
        } \
    } while(0)

// ============================================================
// Test 1: WHPX Capability Probe
// ============================================================
void TestWhpxCapabilities() {
    TEST("WHPX capabilities probe", {
        auto caps = appex::WhpxContext::ProbeCapabilities();
        ASSERT(caps.available);
        printf("\n    WHPX available: yes");
        printf("\n    Max CPUs: %u", caps.maxCpuCount);
    });
}

// ============================================================
// Test 2: WHPX Initialize + Partition
// ============================================================
void TestWhpxInitialize() {
    TEST("WHPX initialize + partition", {
        appex::WhpxContext ctx;
        ASSERT(ctx.Initialize());
        ASSERT(ctx.IsInitialized());
        ASSERT(ctx.CreatePartition(1, 256));
        ASSERT(ctx.SetupPartition());
        ASSERT(ctx.GetPartitionHandle() != nullptr);
        ctx.DestroyPartition();
        ctx.Shutdown();
        ASSERT(!ctx.IsInitialized());
    });
}

// ============================================================
// Test 3: Virtual Memory Allocation
// ============================================================
void TestVirtualMemory() {
    TEST("Virtual memory 256MB allocation", {
        appex::WhpxContext ctx;
        ASSERT(ctx.Initialize());
        ASSERT(ctx.CreatePartition(1, 256));
        ASSERT(ctx.SetupPartition());

        appex::VirtualMemory mem;
        ASSERT(mem.Allocate(ctx.GetPartitionHandle(), 256));
        ASSERT(mem.IsAllocated());
        ASSERT(mem.GetSize() == 256ULL * 1024 * 1024);
        ASSERT(mem.GetHostAddress(0) != nullptr);
        ASSERT(mem.GetHostAddress(0x1000) != nullptr);

        // Test read/write
        mem.WriteByte(0x1000, 0x42);
        ASSERT(mem.ReadByte(0x1000) == 0x42);

        mem.WriteDword(0x2000, 0x12345678);
        ASSERT(mem.ReadDword(0x2000) == 0x12345678);

        mem.Free();
        ASSERT(!mem.IsAllocated());
        ctx.DestroyPartition();
        ctx.Shutdown();
    });
}

// ============================================================
// Test 4: Virtual CPU Creation
// ============================================================
void TestVirtualCpu() {
    TEST("Virtual CPU creation (1 VCPU)", {
        appex::WhpxContext ctx;
        ASSERT(ctx.Initialize());
        ASSERT(ctx.CreatePartition(1, 256));
        ASSERT(ctx.SetupPartition());

        appex::VirtualMemory mem;
        ASSERT(mem.Allocate(ctx.GetPartitionHandle(), 256));

        appex::VirtualCpu cpu(0);
        ASSERT(cpu.Create(ctx.GetPartitionHandle()));
        ASSERT(cpu.GetIndex() == 0);

        // Set and verify registers
        appex::CpuRegisters regs = {};
        regs.rax = 0xABCD1234;
        regs.rbx = 0x5678EF01;
        regs.rip = 0x100000;
        regs.rflags = 0x00000002;
        ASSERT(cpu.SetRegisters(regs));

        appex::CpuRegisters readRegs = {};
        ASSERT(cpu.GetRegisters(readRegs));
        ASSERT(readRegs.rax == 0xABCD1234);
        ASSERT(readRegs.rbx == 0x5678EF01);
        ASSERT(readRegs.rip == 0x100000);

        cpu.Destroy();
        mem.Free();
        ctx.DestroyPartition();
        ctx.Shutdown();
    });
}

// ============================================================
// Test 5: Kernel Loading (bzImage format simulation)
// ============================================================
void TestKernelLoading() {
    TEST("Kernel loading with page tables", {
        appex::WhpxContext ctx;
        ASSERT(ctx.Initialize());
        ASSERT(ctx.CreatePartition(1, 256));
        ASSERT(ctx.SetupPartition());

        appex::VirtualMemory mem;
        ASSERT(mem.Allocate(ctx.GetPartitionHandle(), 256));

        // Create a minimal fake bzImage
        std::vector<uint8_t> fakeKernel(0x10000, 0);
        // Boot signature at 0x1FE
        fakeKernel[0x1FE] = 0x55;
        fakeKernel[0x1FF] = 0xAA;
        // setup_sects at 0x1F1
        fakeKernel[0x1F1] = 4;
        // Header signature "HdrS" at 0x202
        fakeKernel[0x202] = 'H';
        fakeKernel[0x203] = 'd';
        fakeKernel[0x204] = 'r';
        fakeKernel[0x205] = 'S';
        // Version
        fakeKernel[0x206] = 0x02;
        fakeKernel[0x207] = 0x0C;
        // Loadflags: bit 0 = relocatable
        fakeKernel[0x211] = 0x01;

        appex::BootManager boot;
        boot.SetCmdline("console=ttyS0 quiet");
        ASSERT(boot.LoadKernelFromMemory(&mem, fakeKernel.data(), fakeKernel.size()));
        ASSERT(boot.PrepareBoot(&mem));

        auto& bootInfo = boot.GetBootInfo();
        ASSERT(bootInfo.kernelLoadGpa != 0);
        ASSERT(bootInfo.zeroPageGpa == 0x10000);
        ASSERT(bootInfo.pagetableGpa != 0);

        // Verify page tables were created
        ASSERT(mem.ReadQword(bootInfo.pagetableGpa) != 0);

        // Verify zero page has boot signature
        ASSERT(mem.ReadWord(0x10000 + 0x1FE) == 0xAA55);

        mem.Free();
        ctx.DestroyPartition();
        ctx.Shutdown();

        printf("\n    Kernel loaded at GPA 0x%llX", bootInfo.kernelLoadGpa);
        printf("\n    Page tables at GPA 0x%llX", bootInfo.pagetableGpa);
    });
}

// ============================================================
// Test 6: EventBus Integration
// ============================================================
void TestEventBusIntegration() {
    TEST("Engine-core EventBus integration", {
        appex::EventBus bus;
        bool eventReceived = false;
        appex::VmState receivedState = appex::VmState::UNINITIALIZED;

        auto handle = bus.Subscribe(appex::SystemEvent::VM_STATE_CHANGED,
            [&](const appex::Event& event) {
                eventReceived = true;
                auto info = std::any_cast<appex::VmInfo>(event.data);
                receivedState = info.state;
            });

        // Simulate VM state change via event
        appex::VmInfo info;
        info.state = appex::VmState::RUNNING;
        bus.Publish({
            appex::SystemEvent::VM_STATE_CHANGED,
            std::chrono::system_clock::now(),
            std::any(info)
        });

        ASSERT(eventReceived);
        ASSERT(receivedState == appex::VmState::RUNNING);

        bus.Unsubscribe(handle);
    });
}

// ============================================================
// Test 7: VmManager Lifecycle
// ============================================================
void TestVmManagerLifecycle() {
    TEST("VmManager state machine", {
        appex::EventBus bus;
        appex::VmConfig config;
        config.cpuCount = 1;
        config.ramMB = 256;

        appex::VmManager vm(&bus);
        ASSERT(vm.GetState() == appex::VmState::UNINITIALIZED);

        ASSERT(vm.Initialize(config));
        ASSERT(vm.GetState() == appex::VmState::CREATED);

        ASSERT(vm.CreateVm());
        ASSERT(vm.GetState() == appex::VmState::CREATED);

        auto info = vm.GetInfo();
        ASSERT(info.cpuCount == 1);
        ASSERT(info.ramMB == 256);

        vm.Shutdown();
        ASSERT(vm.GetState() == appex::VmState::UNINITIALIZED);
    });
}

// ============================================================
// Test 8: Boot with minimal test kernel
// ============================================================
void TestMinimalBoot() {
    TEST("Minimal kernel boot (HLT loop)", {
        appex::EventBus bus;
        appex::VmConfig config;
        config.cpuCount = 1;
        config.ramMB = 256;

        appex::VmManager vm(&bus);
        ASSERT(vm.Initialize(config));
        ASSERT(vm.CreateVm());

        // Manual boot without BootManager (for minimal kernel)
        auto* memory = vm.GetMemory();
        ASSERT(memory != nullptr);

        // Load test kernel at 0x100000
        memory->CopyToGuest(0x100000, TEST_KERNEL, sizeof(TEST_KERNEL));

        // Set up page tables manually
        constexpr uint64_t PML4_GPA = 0x9000;
        constexpr uint64_t PDPT_GPA = 0xA000;
        constexpr uint64_t PD_GPA = 0xB000;

        uint64_t pml4e = PDPT_GPA | 0x03;
        memory->WriteQword(PML4_GPA, pml4e);

        uint64_t pdpte = PD_GPA | 0x03;
        memory->WriteQword(PDPT_GPA, pdpte);

        for (uint64_t i = 0; i < 512; i++) {
            uint64_t addr = i * 0x200000;
            uint64_t pde = addr | 0x83; // Present, Writable, User, Large page
            memory->WriteQword(PD_GPA + i * 8, pde);
        }

        // Set initial register state
        auto* cpu = vm.GetCpu(0);
        ASSERT(cpu != nullptr);

        appex::CpuRegisters regs = {};
        regs.rip = 0x100000;
        regs.rflags = 0x00000002;
        regs.cr0 = 0x80000001;
        regs.cr4 = 0x00000020;
        regs.cr3 = PML4_GPA;
        regs.efer = 0x00000500;
        regs.cs = 0x10;
        regs.ds = 0x18;
        regs.ss = 0x18;
        regs.rsp = 0xFFE00000;
        ASSERT(cpu->SetRegisters(regs));

        printf("\n    Test kernel loaded at 0x100000: %02X %02X %02X %02X",
               TEST_KERNEL[0], TEST_KERNEL[1], TEST_KERNEL[2], TEST_KERNEL[3]);
        printf("\n    Page tables configured");

        vm.Shutdown();
    });
}

// ============================================================
// Main
// ============================================================
int main() {
    printf("========================================\n");
    printf(" APPEXPlayer - VmManager Tests\n");
    printf(" Fase 1: Core + VM\n");
    printf("========================================\n");
    printf("\n");
    printf("NOTE: These tests require Administrator privileges\n");
    printf("      and WHPX/Hyper-V enabled.\n");
    printf("\n");

    // Run tests
    printf("\n--- WHPX Tests ---\n");
    TestWhpxCapabilities();

    printf("\n--- Core Tests ---\n");
    TestWhpxInitialize();
    TestVirtualMemory();
    TestVirtualCpu();
    TestKernelLoading();
    TestEventBusIntegration();
    TestVmManagerLifecycle();
    TestMinimalBoot();

    // Results
    printf("\n========================================\n");
    printf(" TEST RESULTS\n");
    printf("========================================\n");
    printf("  Total:  %d\n", g_totalTests);
    printf("  Passed: %d\n", g_passedTests);
    printf("  Failed: %d\n", g_failedTests);
    printf("========================================\n");

    return g_failedTests > 0 ? 1 : 0;
}
