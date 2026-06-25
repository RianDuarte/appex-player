; 4.9I Timer Handler (GPA 0x0400) - increments tick_count in .data
; Called via IDT gate vector 0x20 when hypervisor injects tick
bits 64
org 0x0400

timer_handler:
    push    rax
    push    rdx

    ; Output 'T'
    mov     dx, 0x3F8
    mov     al, 'T'
    out     dx, al

    ; Increment tick_count at GPA 0x0500
    inc     qword [0x0500]

    ; Write status magic
    mov     rax, 0x49E5314531463230
    mov     qword [0x0640], rax

    pop     rdx
    pop     rax
    iretq
