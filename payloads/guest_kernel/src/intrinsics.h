#ifndef INTRINSICS_H
#define INTRINSICS_H

static inline void outbyte(unsigned short port, unsigned char val) {
    __outbyte(port, val);
}

static inline void cpuid_leaf0(void) {
    int regs[4] = {0};
    __cpuid(regs, 0);
}

static inline unsigned long long rdmsr(unsigned long msr) {
    return __readmsr(msr);
}

static inline void wrmsr(unsigned long msr, unsigned long long val) {
    __writemsr(msr, val);
}

static inline void halt(void) {
    __halt();
}

#endif
