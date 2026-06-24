// 4.8Z Guest Kernel - all inline, no function calls
// .text(0x0000) .handler(0x0300) .data(0x0400) .bss(0x0500) .status(0x0600)

void _start(void) {
    // serial_write "ZB-KZCMH" inline
    __outbyte(0x3F8, 'Z');
    __outbyte(0x3F8, 'B');
    __outbyte(0x3F8, '-');

    // Read data byte from GPA 0x0400
    volatile unsigned char* dp = (volatile unsigned char*)0x400ULL;
    __outbyte(0x3F8, *dp);

    // memset manual on bss GPA 0x0500
    unsigned char* b = (unsigned char*)0x500ULL;
    for (int i = 0; i < 4; i++) b[i] = 0x5A;
    __outbyte(0x3F8, b[0]);

    // CPUID leaf 0
    int r[4] = {0};
    __cpuid(r, 0);
    __outbyte(0x3F8, 'C');

    // MSR operations
    __readmsr(0xC0000080);
    __writemsr(0xC0000080, 0xD01ULL);
    __outbyte(0x3F8, 'M');

    // Write status at GPA 0x0600
    volatile unsigned long long* st = (volatile unsigned long long*)0x600ULL;
    st[0] = 0x5A5A5A5AC0FFEE42ULL;

    // #PF trigger
    *(volatile unsigned long long*)0x7000ULL;
    __halt();
}
