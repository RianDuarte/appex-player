; 5.0B Timer Handler (GPA 0x0400) - LAPIC EOI restored
bits 64
org 0x0400

timer_handler:
    push    rax
    push    rdx
    push    rcx
    mov     dx, 0x3F8
    mov     al, 'T'
    out     dx, al
    inc     dword [0x0500]
    ; 5.0B: LAPIC EOI write - write 0 to EOI register
    mov     rax, 0xFEE000B0
    mov     dword [rax], 0
    pop     rcx
    pop     rdx
    pop     rax
    iretq
