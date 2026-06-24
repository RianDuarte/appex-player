// 4.8X Freestanding C Guest Payload - main
// Serial: XCPMH - reads byte from .data section at GPA 0x0200
// MSVC: cl.exe /c /GS- /GR- /EHs-c- /Oi /Zl /kernel main.c

void _start(void) {
    volatile unsigned char* data_ptr = (volatile unsigned char*)0x200ULL;
    __outbyte(0x3F8, 'X');
    __outbyte(0x3F8, *data_ptr);
    int regs[4] = {0};
    __cpuid(regs, 0);
    __outbyte(0x3F8, 'P');
    __readmsr(0xC0000080);
    __writemsr(0xC0000080, 0xD01ULL);
    __outbyte(0x3F8, 'M');
    *(volatile unsigned long long*)0x7000ULL;
    __halt();
}
