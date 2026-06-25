; 4.9H Controlled Periodic INT20 Timer Ticks - .text section (GPA 0x0000)
; Serial: A + T + T + T + R = ATTTR
; Flow:
;   1. OUT 'A', STI, NOP
;   2. CPUID #1 → hypervisor injects INT20 → handler OUT 'T' → IRETQ
;   3. CPUID #2 → hypervisor injects INT20 → handler OUT 'T' → IRETQ
;   4. CPUID #3 → hypervisor injects INT20 → handler OUT 'T' → IRETQ
;   5. OUT 'R', HLT
bits 64
org 0x0000

_start:
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al

    ; Write IDT gate for vector 0x20
    lea     rdi, [0x0A00]
    mov     rax, 0x00008E0000100400
    mov     qword [rdi], rax
    xor     rax, rax
    mov     qword [rdi + 8], rax

    ; Enable interrupts
    sti
    nop

    ; CPUID #1 - tick 1
    xor     eax, eax
    cpuid

    ; CPUID #2 - tick 2
    xor     eax, eax
    cpuid

    ; CPUID #3 - tick 3
    xor     eax, eax
    cpuid

    mov     dx, 0x3F8
    mov     al, 'R'
    out     dx, al

    hlt
    jmp     $
