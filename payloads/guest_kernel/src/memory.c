// 4.8Y Memory routines (non-intrinsic names)
void my_memset(void* dst, int value, unsigned long long size) {
    unsigned char* d = (unsigned char*)dst;
    while (size--) {
        *d++ = (unsigned char)value;
    }
}

void my_memcpy(void* dst, const void* src, unsigned long long size) {
    unsigned char* d = (unsigned char*)dst;
    const unsigned char* s = (const unsigned char*)src;
    while (size--) {
        *d++ = *s++;
    }
}
