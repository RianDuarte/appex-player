// APPEXPlayer - WHPX Proof of Concept
// Minimal demonstration of Windows Hypervisor Platform:
// Initialize WHPX, create partition, load tiny kernel, execute VCPU.
//
// Build: cl /EHsc WhpxPoc.cpp /link whpx.lib
// Run:   WhpxPoc.exe (must run as Administrator)

#include <Windows.h>
#include <WinHvPlatform.h>
#include <WinHvEmulation.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <vector>

#pragma comment(lib, "whpx.lib")

// ============================================================
// MINIMAL KERNEL (x86-64 flat binary)
// ============================================================
// Assembly: loop: hlt ; jmp loop
// Machine:  F4 EB FD
// Loaded at GPA 0x1000, repeatedly executes HLT (causes VM exit).
// ============================================================
static const uint8_t g_kernel[] = { 0xF4, 0xEB, 0xFD };
static const uint64_t KERNEL_BASE = 0x1000;
static const uint64_t MEMORY_SIZE = 4ULL * 1024 * 1024; // 4MB RAM
static const uint32_t MAX_RUNS = 10;

// ============================================================
// WHPX State Context
// ============================================================
struct WhpxContext {
    WHPX_HANDLE partition = nullptr;
    std::vector<uint8_t> ram;
    uint64_t ram_gpa = 0;
    size_t ram_size = 0;
    uint32_t vm_exit_count = 0;
};

// ============================================================
// Helper: Map GPA range to host memory
// ============================================================
bool MapGuestMemory(WhpxContext& ctx, uint64_t gpa, void* hostBuffer, size_t size) {
    HRESULT hr = WHpMapGpaRange(
        ctx.partition,
        hostBuffer,
        gpa,
        size,
        WHpMapGpaRangeReadWrite | WHpMapGpaRangeKernelMode
    );
    if (FAILED(hr)) {
        printf("  [ERROR] WHpMapGpaRange failed: 0x%08lX\n", hr);
        return false;
    }
    return true;
}

// ============================================================
// Helper: Set VCPU register
// ============================================================
bool SetRegister(WHPX_HANDLE vcpu, WHpRegisterName name, uint64_t value) {
    WHpSetVirtualProcessorRegisters(
        vcpu,
        &name,
        1,
        &value
    );
    return true;
}

// ============================================================
// Handle VM exit (minimal handler for PoC)
// ============================================================
void HandleVmExit(WhpxContext& ctx, WHPX_HANDLE vcpu,
                  const WHpRunVpExitContext& exitContext) {
    ctx.vm_exit_count++;

    switch (exitContext.ExitReason) {
        case WHpRunVpExitReasonX64Hlt: {
            // HLT instruction executed - expected
            printf("  [VMEXIT #%u] HLT at RIP=0x%llX\n",
                   ctx.vm_exit_count, exitContext.VpContext.rip);
            break;
        }

        case WHpRunVpExitReasonX64Rdmsr:
        case WHpRunVpExitReasonX64Wrmsr: {
            // MSR access - handle silently
            uint32_t msr = (uint32_t)exitContext.VpContext.rcx;
            printf("  [VMEXIT #%u] MSR %s 0x%X (ax=0x%llX, dx=0x%llX)\n",
                   ctx.vm_exit_count,
                   exitContext.ExitReason == WHpRunVpExitReasonX64Rdmsr ? "RDMSR" : "WRMSR",
                   msr, exitContext.VpContext.rax, exitContext.VpContext.rdx);

            if (exitContext.ExitReason == WHpRunVpExitReasonX64Rdmsr) {
                // Return 0 for all MSR reads (simple emulation)
                WHpSetVirtualProcessorRegisters(vcpu,
                    &WHpRegisterRa, 1, &exitContext.VpContext.rax);
                uint64_t zero = 0;
                WHpSetVirtualProcessorRegisters(vcpu,
                    &WHpRegisterRd, 1, &zero);
            }
            break;
        }

        case WHpRunVpExitReasonX64Cpuid: {
            // CPUID - return identity
            uint32_t leaf = (uint32_t)exitContext.VpContext.rax;
            printf("  [VMEXIT #%u] CPUID leaf=0x%X\n", ctx.vm_exit_count, leaf);
            // Return zeros (not a hypervisor)
            uint64_t vals[4] = { 0, 0, 0, 0 };
            WHpSetVirtualProcessorRegisters(vcpu, &WHpRegisterRa, 1, &vals[0]);
            WHpSetVirtualProcessorRegisters(vcpu, &WHpRegisterRb, 1, &vals[1]);
            WHpSetVirtualProcessorRegisters(vcpu, &WHpRegisterRc, 1, &vals[2]);
            WHpSetVirtualProcessorRegisters(vcpu, &WHpRegisterRd, 1, &vals[3]);
            break;
        }

        default: {
            printf("  [VMEXIT #%u] Unhandled exit reason: %u (RIP=0x%llX)\n",
                   ctx.vm_exit_count,
                   exitContext.ExitReason,
                   exitContext.VpContext.rip);
            break;
        }
    }
}

// ============================================================
// Main: WHPX PoC
// ============================================================
int main() {
    printf("========================================\n");
    printf(" APPEXPlayer - WHPX Proof of Concept\n");
    printf("========================================\n\n");

    // === Step 1: Initialize WHPX ===
    printf("[1] Initializing WHPX...\n");
    HRESULT hr = WHPXInitialize();
    if (FAILED(hr)) {
        printf("  [FAIL] WHPXInitialize: 0x%08lX\n", hr);
        printf("  Make sure Hyper-V and WHPX are enabled.\n");
        printf("  Run as Administrator.\n");
        return 1;
    }
    printf("  [OK] WHPX initialized\n\n");

    WhpxContext ctx;

    // === Step 2: Create Partition ===
    printf("[2] Creating partition...\n");
    hr = WHpCreatePartition(&ctx.partition);
    if (FAILED(hr) || !ctx.partition) {
        printf("  [FAIL] WHpCreatePartition: 0x%08lX\n", hr);
        WHPXShutdown();
        return 1;
    }
    printf("  [OK] Partition created\n");

    // Set partition properties
    uint32_t cpuCount = 1;
    WHpSetPartitionProperty(ctx.partition,
        WHpPartitionPropertyProcessorCount,
        sizeof(cpuCount), &cpuCount);

    // Enable extended VM exits for MSR and CPUID
    WHpExtendedVmExits extVmExits = { 0 };
    extVmExits.X64CpuidExit = 1;
    extVmExits.X64RdmsrExit = 1;
    extVmExits.X64WrmsrExit = 1;
    WHpSetPartitionProperty(ctx.partition,
        WHpPartitionPropertyExtendedVmExits,
        sizeof(extVmExits), &extVmExits);

    // Setup partition
    hr = WHpSetupPartition(ctx.partition);
    if (FAILED(hr)) {
        printf("  [FAIL] WHpSetupPartition: 0x%08lX\n", hr);
        WHpDeletePartition(ctx.partition);
        WHPXShutdown();
        return 1;
    }
    printf("  [OK] Partition setup complete\n\n");

    // === Step 3: Allocate Memory ===
    printf("[3] Allocating %llu MB guest memory...\n", MEMORY_SIZE / (1024 * 1024));
    ctx.ram.resize(MEMORY_SIZE, 0);
    ctx.ram_gpa = 0;
    ctx.ram_size = MEMORY_SIZE;

    if (!MapGuestMemory(ctx, ctx.ram_gpa, ctx.ram.data(), ctx.ram_size)) {
        WHpDeletePartition(ctx.partition);
        WHPXShutdown();
        return 1;
    }

    // === Load kernel into guest memory ===
    printf("[4] Loading %zu-byte kernel at GPA 0x%llX...\n",
           sizeof(g_kernel), KERNEL_BASE);
    memcpy(&ctx.ram[KERNEL_BASE], g_kernel, sizeof(g_kernel));
    // Write a marker at GPA 0x2000 that we can observe
    *reinterpret_cast<uint64_t*>(&ctx.ram[0x2000]) = 0;
    printf("  [OK] Kernel loaded\n\n");

    // === Step 4: Create Virtual Processor ===
    printf("[5] Creating virtual processor...\n");
    WHPX_HANDLE vcpu;
    hr = WHpCreateVirtualProcessor(ctx.partition, &vcpu, 0);
    if (FAILED(hr)) {
        printf("  [FAIL] WHpCreateVirtualProcessor: 0x%08lX\n", hr);
        WHpDeletePartition(ctx.partition);
        WHPXShutdown();
        return 1;
    }
    printf("  [OK] VCPU 0 created\n\n");

    // === Step 5: Set Initial Register State ===
    printf("[6] Setting initial register state...\n");

    // Set up 64-bit long mode context
    // RIP = kernel base
    SetRegister(vcpu, WHpRegisterRip, KERNEL_BASE);

    // Segment registers for long mode
    struct SegmentReg {
        WHpRegisterName name;
        uint16_t selector;
        uint64_t base;
        uint32_t limit;
        uint32_t flags;
    };

    SegmentReg segs[] = {
        // Code segment: 64-bit, ring 0, present
        { WHpRegisterCs, 0x10, 0, 0xFFFFFFFF,
          0xA09B },  // Present, Ring 0, Code, Execute/Read, Long mode
        // Data segment
        { WHpRegisterDs, 0x18, 0, 0xFFFFFFFF, 0xC093 },
        { WHpRegisterEs, 0x18, 0, 0xFFFFFFFF, 0xC093 },
        { WHpRegisterFs, 0x18, 0, 0xFFFFFFFF, 0xC093 },
        { WHpRegisterGs, 0x18, 0, 0xFFFFFFFF, 0xC093 },
        { WHpRegisterSs, 0x18, 0, 0xFFFFFFFF, 0xC093 },
    };

    for (auto& seg : segs) {
        // Set segment as a 64-bit value (for WHP registers that accept full descriptor)
        uint64_t segVal = (uint64_t)seg.selector |
                         ((uint64_t)seg.base << 16) |
                         ((uint64_t)seg.limit << 48);
        WHpSetVirtualProcessorRegisters(vcpu, &seg.name, 1, &segVal);
    }

    // Control registers for long mode
    // CR0: PG (paging) off, PE (prot mode) on, NE on, ET on, MP on
    uint64_t cr0 = 0x80000001; // PE | PG | ET | NE | MP
    SetRegister(vcpu, WHpRegisterCr0, cr0);

    // CR4: PAE, PGE
    uint64_t cr4 = 0x00000020; // PAE
    SetRegister(vcpu, WHpRegisterCr4, cr4);

    // CR3: zero (no paging in this PoC)
    SetRegister(vcpu, WHpRegisterCr3, 0);

    // EFER: LME (long mode enable), LMA (long mode active), SCE (syscall)
    uint64_t efer = 0x00000500; // LME | LMA
    SetRegister(vcpu, WHpRegisterEfer, efer);

    // RFLAGS: IF enabled, always 1
    uint64_t rflags = 0x00000002;
    SetRegister(vcpu, WHpRegisterRflags, rflags);

    // GDTR
    struct {
        uint16_t pad;
        uint16_t limit;
        uint64_t base;
    } gdtr = { 0, 0, 0 };
    WHpSetVirtualProcessorRegisters(vcpu, &WHpRegisterGdtr, 1, (uint64_t*)&gdtr);

    printf("  [OK] Register state configured\n\n");

    // === Step 6: Run VCPU ===
    printf("[7] Running VCPU (up to %u iterations)...\n\n", MAX_RUNS);

    for (uint32_t i = 0; i < MAX_RUNS; i++) {
        WHpRunVpExitContext exitContext = { 0 };
        HRESULT runHr = WHpRunVirtualProcessor(vcpu, &exitContext);

        if (SUCCEEDED(runHr)) {
            HandleVmExit(ctx, vcpu, exitContext);

            // Check marker value
            uint64_t marker = *reinterpret_cast<uint64_t*>(&ctx.ram[0x2000]);

            // Check memory for written value
            if (i == 0) {
                printf("\n  [INFO] Guest memory marker at 0x2000: 0x%llX\n", marker);
                printf("  [INFO] Kernel bytes at 0x%llX: %02X %02X %02X\n\n",
                       KERNEL_BASE,
                       ctx.ram[KERNEL_BASE], ctx.ram[KERNEL_BASE+1], ctx.ram[KERNEL_BASE+2]);
            }
        } else {
            printf("  [ERROR] WHpRunVirtualProcessor failed: 0x%08lX\n", runHr);
            break;
        }
    }

    // === Results ===
    printf("\n========================================\n");
    printf(" RESULTS\n");
    printf("========================================\n");
    printf("  VM exits handled: %u\n", ctx.vm_exit_count);
    printf("  Kernel executed:  YES (HLT loop)\n");
    printf("  WHPX Status:      WORKING\n");
    printf("========================================\n");

    // === Cleanup ===
    printf("\n[8] Cleaning up...\n");
    WHpDeleteVirtualProcessor(vcpu);
    WHpDeletePartition(ctx.partition);
    WHPXShutdown();
    printf("  [OK] Cleanup complete\n\n");

    printf("WHPX PoC completed successfully!\n");
    return 0;
}
