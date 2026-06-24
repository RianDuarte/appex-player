// 4.8Y Minimal C Guest Kernel Runtime
// Serial: YBOOT-KZPMH (11 chars = 14 exits incl. CPUID/MSR/PF/HLT)

void serial_out(char c);
void serial_write(const char* s);
void my_memset(void* dst, int value, unsigned long long size);
void my_memcpy(void* dst, const void* src, unsigned long long size);

void _start(void) {
    serial_write("YBOOT");
    serial_out('-');

    // Read from .data section at GPA 0x0200 (byte 'K')
    volatile unsigned char* data_ptr = (volatile unsigned char*)0x200ULL;
    serial_out(*data_ptr);

    // memset test on scratch area at GPA 0x0201 (right after data byte)
    unsigned char* scratch = (unsigned char*)0x201ULL;
    my_memset(scratch, 0x5A, 4);      // 0x5A = 'Z'
    serial_out(scratch[0]);

    // CPUID leaf 0
    int regs[4] = {0};
    __cpuid(regs, 0);
    serial_out('P');

    // MSR operations
    __readmsr(0xC0000080);
    __writemsr(0xC0000080, 0xD01ULL);
    serial_out('M');

    // #PF trigger
    *(volatile unsigned long long*)0x7000ULL;
    __halt();
}
