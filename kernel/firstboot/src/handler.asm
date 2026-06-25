; 5.0A Timer Handler (GPA 0x0400)
bits 64
org 0x0400

timer_handler:
    push    rax
    push    rdx
    mov     dx, 0x3F8
    mov     al, 'T'
    out     dx, al
    inc     dword [0x0500]
    pop     rdx
    pop     rax
    iretq
