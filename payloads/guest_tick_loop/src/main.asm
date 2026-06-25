; 4.9I Tick Driven Guest Loop - .text section (GPA 0x0000)
; Serial: A + T + T + T + L + R = ATTTLR (ideal) or ATTTR (if L not reached)
; Flow:
;   1. OUT 'A'
;   2. init tick_count=0 at [0x0500]
;   3. write IDT gate vector 0x20
;   4. STI + NOP (enable interrupts)
;   5. LOOP: CPUID (trigger VM-exit, hypervisor may inject INT20)
;   6. check tick_count >= 3 → exit loop
;   7. OUT 'L' (loop completed)
;   8. OUT 'R', HLT
;
; Timer handler @ 0x0400 increments tick_count, OUT 'T', IRETQ
bits 64
org 0x0000

_start:
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al

    ; Init tick_count = 0 at GPA 0x0500 (.data section)
    mov     qword [0x0500], 0

    ; Write IDT gate for vector 0x20
    lea     rdi, [0x0A00]
    mov     rax, 0x00008E0000100400
    mov     qword [rdi], rax
    xor     rax, rax
    mov     qword [rdi + 8], rax

    ; Enable interrupts
    sti
    nop

tick_loop:
    ; Trigger VM-exit (CPUID). Hypervisor may inject INT20 if ticks pending.
    xor     eax, eax
    cpuid

    ; Check tick_count
    mov     rax, qword [0x0500]
    cmp     rax, 3
    jb      tick_loop               ; if tick_count < 3, continue loop

    ; Loop completed - all ticks received
    mov     dx, 0x3F8
    mov     al, 'L'
    out     dx, al

    ; Final output
    mov     al, 'R'
    out     dx, al

    hlt
    jmp     $
