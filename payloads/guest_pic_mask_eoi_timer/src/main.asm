; 4.9R PIC Mask + EOI Timer
bits 64
org 0x0000
_start:
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al
    mov     qword [0x0500], 0
    mov     qword [0x0508], 0
    lea     rdi, [0x0A00]
    mov     rax, 0x00008E0000100400
    mov     qword [rdi], rax
    xor     rax, rax
    mov     qword [rdi + 8], rax
    ; Init PIC
    mov     dx, 0x20
    mov     al, 0x11
    out     dx, al
    mov     dx, 0x21
    mov     al, 0x20
    out     dx, al
    mov     dx, 0x21
    mov     al, 0x04
    out     dx, al
    mov     dx, 0x21
    mov     al, 0x01
    out     dx, al
    ; Mask all IRQs
    mov     dx, 0x21
    mov     al, 0xFF
    out     dx, al
    ; Program PIT
    mov     dx, 0x43
    mov     al, 0x36
    out     dx, al
    mov     dx, 0x40
    mov     al, 5
    out     dx, al
    mov     dx, 0x40
    mov     al, 0
    out     dx, al
    ; Unmask IRQ0 only
    mov     dx, 0x21
    mov     al, 0xFE
    out     dx, al
    sti
    nop
tick_loop:
    mov     rax, qword [0x0500]
    mov     rbx, qword [0x0510]
    cmp     rax, rbx
    jae     done
    hlt
    jmp     tick_loop
done:
    mov     qword [0x0508], 1
    mov     dx, 0x3F8
    mov     al, 'L'
    out     dx, al
    mov     al, 'R'
    out     dx, al
    hlt
    jmp     $
