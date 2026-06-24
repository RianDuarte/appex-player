// 4.8Y Serial routines
void serial_out(char c) {
    __outbyte(0x3F8, (unsigned char)c);
}

void serial_write(const char* s) {
    while (*s) {
        __outbyte(0x3F8, (unsigned char)*s++);
    }
}
