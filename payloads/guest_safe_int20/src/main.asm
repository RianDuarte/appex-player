; 4.9F Safe VM Entry INT20 Injection - .text section (GPA 0x0000)
; Serial: A + T + R = ATR
; Flow:
;   1. main outputs 'A'
;   2. main writes IDT gate for vector 0x20 -> timer_handler at 0x0400
;   3. main executes CPUID (triggers VM-exit)
;   4. hypervisor emulates CPUID, checks guest state safety
;   5. if safe, hypervisor injects external interrupt vector 0x20 via VM-entry
;   6. VMRESUME, CPU vectors through IDT to timer_handler at 0x0400
;   7. timer_handler outputs 'T', writes status, IRETQ
;   8. main continues, outputs 'R', HLT
;
; Key difference from 4.9E: NO 'int 0x20' in guest code.
; The interrupt is injected by the hypervisor after CPUID exit,
; WITH safety checks on guest state (IF, interruptibility, activity).
bits 64
org 0x0000

_start:
    ; Output 'A' - guest OS alive
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al

    ; Write IDT gate descriptor for vector 0x20
    ; IDT base = 0x0800, vector 0x20 entry = 0x0A00
    lea     rdi, [0x0A00]
    mov     rax, 0x00008E0000100400
    mov     qword [rdi], rax
    xor     rax, rax
    mov     qword [rdi + 8], rax

    ; Execute CPUID - triggers VM-exit (exit reason 0x0A)
    ; Hypervisor emulates CPUID, then checks safety and injects
    ; external interrupt vector 0x20 if all conditions are met.
    xor     eax, eax
    cpuid

    ; Output 'R' - returned successfully from injected interrupt
    mov     dx, 0x3F8
    mov     al, 'R'
    out     dx, al

    ; Halt - triggers VM-exit with reason 12 (HLT)
    hlt
    jmp     $
