; 4.9O PIT I/O Ports Programming - .text section (GPA 0x0000)
; Serial: A + T×5 + L + R = ATTTTTLR
; Flow: OUT 'A', program PIT via I/O ports, STI+NOP, HLT loop
bits 64
org 0x0000

_start:
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al

    mov     qword [0x0500], 0   ; tick_count = 0
    mov     qword [0x0508], 0   ; done_flag = 0

    lea     rdi, [0x0A00]
    mov     rax, 0x00008E0000100400
    mov     qword [rdi], rax
    xor     rax, rax
    mov     qword [rdi + 8], rax

    ; Program PIT channel 0: command 0x36 (ch0, lobyte/hibyte, mode 3)
    mov     dx, 0x43
    mov     al, 0x36
    out     dx, al

    ; PIT reload value = 5 (low byte)
    mov     dx, 0x40
    mov     al, 5
    out     dx, al

    ; PIT reload value = 0 (high byte) → total reload = 0x0005 = 5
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
