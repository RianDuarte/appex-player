; 4.9F Timer Handler (GPA 0x0400) - Safe VM Entry INT20 Injection
; Same handler as 4.9E - validated and proven.
; Outputs 'T', writes status magic, returns via IRETQ
bits 64
org 0x0400

timer_handler:
    push    rax
    push    rdx
    mov     dx, 0x3F8
    mov     al, 'T'
    out     dx, al
    mov     rax, 0x49E5314531463230
    mov     qword [0x0640], rax
    pop     rdx
    pop     rax
    iretq
