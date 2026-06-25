; 4.9J Tick Driven HLT Wake Loop - .text section (GPA 0x0000)
; Serial: A + T + T + T + L + R = ATTTLR
; Flow:
;   1. OUT 'A', init tick_count=0, set done_flag=0
;   2. Write IDT gate 0x20, STI, NOP
;   3. LOOP: check tick_count >= 3 → done
;   4. HLT (hypervisor intercepts, injects INT20 if pending>0)
;   5. Handler increments tick_count, OUT 'T', IRETQ
;   6. Guest resumes after HLT, jumps to loop
;   7. Done: set done_flag=1, OUT 'L', OUT 'R', HLT (final)
bits 64
org 0x0000

_start:
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al

    ; Init tick_count = 0 at GPA 0x0500
    mov     qword [0x0500], 0
    ; Init done_flag = 0 at GPA 0x0508
    mov     qword [0x0508], 0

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
    ; Check tick_count
    mov     rax, qword [0x0500]
    cmp     rax, 3
    jae     done

    ; Wait for tick - HLT causes VM-exit
    ; Hypervisor: if pending>0, inject INT20, VMRESUME (wake HLT)
    ;             if pending=0, final HLT → cleanup
    hlt
    jmp     tick_loop

done:
    ; Set done_flag = 1 at GPA 0x0508
    mov     qword [0x0508], 1

    mov     dx, 0x3F8
    mov     al, 'L'
    out     dx, al
    mov     al, 'R'
    out     dx, al

    ; Final HLT - hypervisor detects pending=0 → cleanup
    hlt
    jmp     $
