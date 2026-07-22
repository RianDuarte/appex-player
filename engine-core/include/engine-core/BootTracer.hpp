#pragma once
#include <cstdint>
#include <cstdio>
#include <atomic>
#include <cstring>

namespace appex {

// ===================================================================
// Boot Trace Engine — lock-free ring buffer for 1M events
// ===================================================================

enum class BootEventType : uint32_t {
    CPU_RESET = 0,
    VMLAUNCH,
    FIRST_RIP,
    CR0_CHANGE,
    CR3_CHANGE,
    CR4_CHANGE,
    EFER_WRITE,
    CPUID,
    RDMSR,
    WRMSR,
    HLT,
    IO_READ,
    IO_WRITE,
    MMIO_READ,
    MMIO_WRITE,
    ACPI_ACCESS,
    E820_ACCESS,
    FRAMEBUFFER_ACCESS,
    UART_ACCESS,
    PIT_ACCESS,
    CMOS_ACCESS,
    VIRTIO_MMIO,
    VIRTIO_DESC,
    INTERRUPT,
    PAGE_FAULT,
    GP_FAULT,
    TRIPLE_FAULT,
    DISK_READ,
    DISK_WRITE,
    KERNEL_READ,
    INITRD_READ,
    BOOT_PARAMS_ACCESS,
    PRINTK,
    SCHEDULER,
    PID1,
    INIT,
    SERVICEMANAGER,
    SURFACEFLINGER,
    BOOT_ANIMATION,
    LAUNCHER,
    VMEXIT,
    EXCEPTION,
    MAX_EVENT_TYPE
};

struct BootTraceEvent {
    uint64_t    timestamp;      // QPC-based ms
    uint64_t    rip;
    uint64_t    rsp;
    uint64_t    rflags;
    uint64_t    cr0;
    uint64_t    cr2;
    uint64_t    cr3;
    uint64_t    cr4;
    uint64_t    efer;
    uint64_t    rax;
    uint64_t    rbx;
    uint64_t    rcx;
    uint64_t    rdx;
    uint16_t    cs;
    uint16_t    ds;
    uint16_t    es;
    uint16_t    fs;
    uint16_t    gs;
    uint16_t    ss;
    uint32_t    exit_reason;
    uint64_t    exit_qualification;
    uint64_t    gpa;            // Guest Physical Address
    uint64_t    gla;            // Guest Linear Address
    uint32_t    data_size;
    uint64_t    data_value;
    uint32_t    vector;
    BootEventType type;
    uint32_t    instruction_length;
};

class BootTracer {
public:
    static constexpr size_t BUFFER_SIZE = 1 << 20; // 1,048,576 events
    static constexpr size_t BUFFER_MASK = BUFFER_SIZE - 1;

    static BootTracer& Instance() {
        static BootTracer instance;
        return instance;
    }

    void Record(BootEventType type, uint64_t rip = 0, uint64_t rsp = 0,
                uint64_t rflags = 0, uint64_t cr0 = 0, uint64_t cr3 = 0,
                uint64_t cr4 = 0, uint64_t efer = 0, uint64_t rax = 0,
                uint64_t rcx = 0, uint64_t rdx = 0, uint64_t exit_reason = 0,
                uint64_t exit_qual = 0, uint64_t gpa = 0, uint32_t data_size = 0,
                uint64_t data_value = 0, uint32_t vector = 0,
                uint64_t cr2 = 0, uint64_t gla = 0, uint64_t rbx = 0,
                uint16_t cs = 0, uint16_t ds = 0, uint16_t ss = 0,
                uint16_t es = 0, uint16_t fs = 0, uint16_t gs = 0,
                uint32_t instr_len = 0)
    {
        size_t head = m_head.load(std::memory_order_relaxed);
        size_t next = (head + 1) & BUFFER_MASK;
        // If buffer full, overwrite oldest (lock-free single producer)
        m_tail.store(next, std::memory_order_release);
        auto& ev = m_buffer[head];
        ev.type = type;
        ev.timestamp = GetMs();
        ev.rip = rip;
        ev.rsp = rsp;
        ev.rflags = rflags;
        ev.cr0 = cr0;
        ev.cr2 = cr2;
        ev.cr3 = cr3;
        ev.cr4 = cr4;
        ev.efer = efer;
        ev.rax = rax;
        ev.rbx = rbx;
        ev.rcx = rcx;
        ev.rdx = rdx;
        ev.cs = cs;
        ev.ds = ds;
        ev.es = es;
        ev.fs = fs;
        ev.gs = gs;
        ev.ss = ss;
        ev.exit_reason = static_cast<uint32_t>(exit_reason);
        ev.exit_qualification = exit_qual;
        ev.gpa = gpa;
        ev.gla = gla;
        ev.data_size = data_size;
        ev.data_value = data_value;
        ev.vector = vector;
        ev.instruction_length = instr_len;
        m_head.store(next, std::memory_order_release);
    }

    void DumpAll(FILE* output) const {
        fprintf(output, "\n");
        fprintf(output, "================================================================\n");
        fprintf(output, "                     BOOT TRACE DUMP\n");
        fprintf(output, "================================================================\n");
        fprintf(output, " Total events: %zu\n\n", Count());

        if (Count() == 0) { fprintf(output, " (no events recorded)\n"); return; }

        size_t tail = m_tail.load(std::memory_order_acquire);
        size_t head = m_head.load(std::memory_order_acquire);
        size_t count = 0;

        for (size_t i = tail; i != head; i = (i + 1) & BUFFER_MASK) {
            const auto& ev = m_buffer[i];
            PrintEvent(output, ev, count);
            count++;
            if (count >= 1000) { // Limit output to 1000 events
                fprintf(output, " ... (%zu more events truncated)\n", Count() - count);
                break;
            }
        }
        fprintf(output, "================================================================\n");
        fflush(output);
    }

    void DumpByType(FILE* output, BootEventType filter) const {
        if (Count() == 0) return;
        size_t tail = m_tail.load(std::memory_order_acquire);
        size_t head = m_head.load(std::memory_order_acquire);
        uint64_t count = 0;
        for (size_t i = tail; i != head; i = (i + 1) & BUFFER_MASK) {
            if (m_buffer[i].type == filter) {
                PrintEvent(output, m_buffer[i], count);
                count++;
                if (count >= 100) break;
            }
        }
    }

    size_t Count() const {
        size_t h = m_head.load(std::memory_order_acquire);
        size_t t = m_tail.load(std::memory_order_acquire);
        return (h - t) & BUFFER_MASK;
    }

    // Convenience wrappers
    void RecordCr0(uint64_t old_val, uint64_t new_val, uint64_t rip) {
        // CR changes are not intercepted by WHPX, so this is best-effort via VMEXIT context
    }

    void RecordSimple(BootEventType type) {
        Record(type);
    }

private:
    BootTracer() = default;

    static uint64_t GetMs() {
        static uint64_t freq = []() {
            LARGE_INTEGER f; QueryPerformanceFrequency(&f); return f.QuadPart;
        }();
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        return now.QuadPart * 1000ULL / freq;
    }

    static const char* TypeName(BootEventType type) {
        switch (type) {
        case BootEventType::CPU_RESET: return "CPU_RESET";
        case BootEventType::VMLAUNCH: return "VMLAUNCH";
        case BootEventType::FIRST_RIP: return "FIRST_RIP";
        case BootEventType::CR0_CHANGE: return "CR0_CHANGE";
        case BootEventType::CR3_CHANGE: return "CR3_CHANGE";
        case BootEventType::CR4_CHANGE: return "CR4_CHANGE";
        case BootEventType::EFER_WRITE: return "EFER_WRITE";
        case BootEventType::CPUID: return "CPUID";
        case BootEventType::RDMSR: return "RDMSR";
        case BootEventType::WRMSR: return "WRMSR";
        case BootEventType::HLT: return "HLT";
        case BootEventType::IO_READ: return "IO_READ";
        case BootEventType::IO_WRITE: return "IO_WRITE";
        case BootEventType::MMIO_READ: return "MMIO_READ";
        case BootEventType::MMIO_WRITE: return "MMIO_WRITE";
        case BootEventType::ACPI_ACCESS: return "ACPI_ACCESS";
        case BootEventType::E820_ACCESS: return "E820_ACCESS";
        case BootEventType::FRAMEBUFFER_ACCESS: return "FRAMEBUFFER";
        case BootEventType::UART_ACCESS: return "UART";
        case BootEventType::PIT_ACCESS: return "PIT";
        case BootEventType::CMOS_ACCESS: return "CMOS";
        case BootEventType::VIRTIO_MMIO: return "VIRTIO_MMIO";
        case BootEventType::VIRTIO_DESC: return "VIRTIO_DESC";
        case BootEventType::INTERRUPT: return "INTERRUPT";
        case BootEventType::PAGE_FAULT: return "PAGE_FAULT";
        case BootEventType::GP_FAULT: return "GP_FAULT";
        case BootEventType::TRIPLE_FAULT: return "TRIPLE_FAULT";
        case BootEventType::DISK_READ: return "DISK_READ";
        case BootEventType::DISK_WRITE: return "DISK_WRITE";
        case BootEventType::PRINTK: return "PRINTK";
        case BootEventType::PID1: return "PID1";
        case BootEventType::INIT: return "INIT";
        case BootEventType::VMEXIT: return "VMEXIT";
        case BootEventType::EXCEPTION: return "EXCEPTION";
        default: return "UNKNOWN";
        }
    }

    static void PrintEvent(FILE* f, const BootTraceEvent& ev, uint64_t index) {
        fprintf(f, "[%5llu] %-12s T=%6llums RIP=0x%016llX RSP=0x%016llX",
                (unsigned long long)index,
                TypeName(ev.type),
                (unsigned long long)ev.timestamp,
                (unsigned long long)ev.rip,
                (unsigned long long)ev.rsp);

        if (ev.cr0 || ev.cr3 || ev.cr4)
            fprintf(f, " CR0=0x%llX CR3=0x%llX CR4=0x%llX",
                    (unsigned long long)ev.cr0, (unsigned long long)ev.cr3, (unsigned long long)ev.cr4);
        if (ev.exit_reason)
            fprintf(f, " EXIT=0x%X QUAL=0x%llX", ev.exit_reason, (unsigned long long)ev.exit_qualification);
        if (ev.gpa)
            fprintf(f, " GPA=0x%llX", (unsigned long long)ev.gpa);
        if (ev.vector)
            fprintf(f, " VEC=%u", ev.vector);
        if (ev.data_size)
            fprintf(f, " DATA=0x%llX", (unsigned long long)ev.data_value);
        fprintf(f, "\n");
    }

    BootTraceEvent m_buffer[BUFFER_SIZE];
    std::atomic<size_t> m_head{ 0 };
    std::atomic<size_t> m_tail{ 0 };
};

// Shorthand macros
#define BOOT_TRACE(...)   appex::BootTracer::Instance().Record(__VA_ARGS__)
#define BOOT_TRACE_SIMPLE(t) appex::BootTracer::Instance().RecordSimple(t)

} // namespace appex
