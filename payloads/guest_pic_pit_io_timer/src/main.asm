; 4.9Q PIC/PIT I/O Timer - .text section (GPA 0x0000)
; Serial: A + T×5 + L + R = ATTTTTLR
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

    ; ---- Program PIC master ----
    ; ICW1: init, ICW4 needed, cascade
    mov     dx, 0x20
    mov     al, 0x11
    out     dx, al
    ; ICW2: master base vector = 0x20
    mov     dx, 0x21
    mov     al, 0x20
    out     dx, al
    ; ICW3: slave on IRQ2
    mov     dx, 0x21
    mov     al, 0x04
    out     dx, al
    ; ICW4: x86 mode
    mov     dx, 0x21
    mov     al, 0x01
    out     dx, al
    ; OCW1: mask all except IRQ0 (0xFE = ~bit0)
    mov     dx, 0x21
    mov     al, 0xFE
    out     dx, al

    ; ---- Program PIT channel 0 ----
    mov     dx, 0x43
    mov     al, 0x36
    out     dx, al
    mov     dx, 0x40
    mov     al, 5
    out     dx, al
    mov     dx, 0x40
    mov     al, 0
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
