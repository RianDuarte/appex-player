; 4.9K Programmable Virtual Timer - .text section (GPA 0x0000)
; Serial: A + T×N + L + R (N = target_ticks at GPA 0x0510)
; Flow:
;   1. OUT 'A'
;   2. tick_count=0, done_flag=0 (target_ticks pre-filled by hypervisor at 0x0510)
;   3. Write IDT gate 0x20, STI, NOP
;   4. LOOP: read tick_count, read target_ticks
;   5. if tick_count >= target_ticks → done
;   6. HLT (hypervisor injects INT20 if pending>0)
;   7. Handler: OUT 'T', inc tick_count, IRETQ
;   8. jmp loop
;   9. done: done_flag=1, OUT 'L', OUT 'R', HLT final
bits 64
org 0x0000

_start:
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al

    mov     qword [0x0500], 0   ; tick_count = 0
    mov     qword [0x0508], 0   ; done_flag = 0
    ; target_ticks at 0x0510 is pre-filled by hypervisor

    lea     rdi, [0x0A00]
    mov     rax, 0x00008E0000100400
    mov     qword [rdi], rax
    xor     rax, rax
    mov     qword [rdi + 8], rax

    sti
    nop

tick_loop:
    mov     rax, qword [0x0500]     ; tick_count
    mov     rbx, qword [0x0510]     ; target_ticks
    cmp     rax, rbx
    jae     done

    hlt
    jmp     tick_loop

done:
    mov     qword [0x0508], 1       ; done_flag = 1
    mov     dx, 0x3F8
    mov     al, 'L'
    out     dx, al
    mov     al, 'R'
    out     dx, al
    hlt
    jmp     $
