/* 5.0A First Real Kernel Boot - kernel_main.c
 * Serial output: K + 5xT + D + R = KTTTTTDR
 * Timer handler is in separate handler.asm at GPA 0x0400
 */
typedef unsigned long long u64;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

#define COM1 0x3F8
#define RSDP_ADDR  0x000F0000ULL
#define RSDT_ADDR  0x000F0100ULL
#define MADT_ADDR  0x000F0200ULL
#define LAPIC_BASE 0xFEE00000ULL

volatile int tick_count = 0;

static void outb(u16 port, u8 val) {
    __asm {
        mov dx, word ptr [port]
        mov al, byte ptr [val]
        out dx, al
    }
}

void kernel_main(void) {
    u32 *ptr;
    u32 lapic_base;
    int i, sum;

    outb(COM1, 'K');

    /* Validate RSDP signature */
    ptr = (u32*)RSDP_ADDR;
    if (ptr[0] == 0x20445352 && ptr[1] == 0x20525450) {
        /* Valid RSDP */
    }
    /* Validate RSDT */
    ptr = (u32*)RSDT_ADDR;
    if (ptr[0] == 0x54445352) {
        /* Valid RSDT */
    }
    /* Validate MADT and extract LAPIC base */
    ptr = (u32*)MADT_ADDR;
    if (ptr[0] == 0x43495041) {
        lapic_base = ptr[9]; /* offset 36 */
    } else {
        lapic_base = 0xFEE00000;
    }

    /* CPUID leaf 1 */
    __asm {
        mov eax, 1
        cpuid
        mov dword ptr [i], eax
    }

    /* RDMSR IA32_APIC_BASE */
    __asm {
        mov ecx, 0x1B
        rdmsr
        mov dword ptr [i], eax
    }

    /* Program LAPIC Timer */
    *(volatile u32*)(LAPIC_BASE + 0x080) = 0;
    *(volatile u32*)(LAPIC_BASE + 0x0F0) = 0x000001FF;
    *(volatile u32*)(LAPIC_BASE + 0x3E0) = 3;
    *(volatile u32*)(LAPIC_BASE + 0x320) = 0x00000020;
    *(volatile u32*)(LAPIC_BASE + 0x380) = 5;

    __asm sti

    tick_count = 0;
    while (tick_count < 5) {
        __asm hlt
    }

    outb(COM1, 'D');
    outb(COM1, 'R');

    __asm hlt
    for (;;) {}
}
