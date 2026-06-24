; 4.9A Timer Interrupt Injection - .text section (GPA 0x0000)
; Serial: A + T + R = ATR
; Flow: main outputs 'A', takes interrupt, timer handler outputs 'T',
;        IRET returns to main, main outputs 'R', HLT
bits 64
org 0x0000

_start:
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al

    xor     eax, eax
    cpuid

    mov     dx, 0x3F8
    mov     al, 'R'
    out     dx, al

    hlt
