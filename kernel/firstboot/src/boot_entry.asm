; 5.0A Kernel Entry
bits 64
extern kernel_main
global _start
_start:
    mov     rsp, 0x6000
    call    kernel_main
    hlt
    jmp     $
