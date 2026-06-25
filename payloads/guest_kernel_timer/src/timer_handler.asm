; 4.9B Timer Handler - .timer_handler section (GPA 0x0400)
; Outputs 'T', then IRET back to main
bits 64
org 0x0400

timer_handler:
    push    rax
    push    rdx
    mov     dx, 0x3F8
    mov     al, 'T'
    out     dx, al
    mov     qword [0x0600], 0x21  ; write minimal status
    pop     rdx
    pop     rax
    iretq
