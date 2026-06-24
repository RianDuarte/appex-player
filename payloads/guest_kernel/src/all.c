// 4.8Y Minimal - stripped for testing
void _start(void) {
    __outbyte(0x3F8, 'Y');
    __outbyte(0x3F8, 'B');
    volatile unsigned char* dp = (volatile unsigned char*)0x300ULL;
    __outbyte(0x3F8, *dp);
    __outbyte(0x3F8, '-');
    unsigned char* sc = (unsigned char*)0x301ULL;
    for (int i = 0; i < 4; i++) sc[i] = 0x5A;
    __outbyte(0x3F8, sc[0]);
    __outbyte(0x3F8, 'P');
    int r[4] = {0};
    __cpuid(r, 0);
    __readmsr(0xC0000080);
    __writemsr(0xC0000080, 0xD01ULL);
    __outbyte(0x3F8, 'M');
    *(volatile unsigned long long*)0x7000ULL;
    __halt();
}
