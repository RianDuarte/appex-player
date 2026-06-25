; 4.9Q Timer Handler (GPA 0x0400) with EOI
bits 64
org 0x0400

timer_handler:
    push    rax
    push    rdx
    mov     dx, 0x3F8
    mov     al, 'T'
    out     dx, al
    inc     qword [0x0500]
    mov     dx, 0x20
    mov     al, 0x20
    out     dx, al
    mov     rax, 0x49E5314531463230
    mov     qword [0x0640], rax
    pop     rdx
    pop     rax
    iretq
