#ifndef GUEST_INTRINSICS_H
#define GUEST_INTRINSICS_H

static inline void serial_out(char c) {
    __outbyte(0x3F8, (unsigned char)c);
}

static inline void cpuid_leaf0(void) {
    int regs[4] = {0};
    __cpuid(regs, 0);
}

static inline unsigned long long rdmsr_efer(void) {
    return __readmsr(0xC0000080);
}

static inline void wrmsr_efer(unsigned long long val) {
    __writemsr(0xC0000080, val);
}

static inline void hlt(void) {
    __halt();
}

#endif
