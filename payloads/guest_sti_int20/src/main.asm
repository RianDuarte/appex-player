; 4.9G STI Enabled Safe VM Entry INT20 Injection - .text section (GPA 0x0000)
; Serial: A + T + R = ATR
; Flow:
;   1. main outputs 'A'
;   2. main writes IDT gate for vector 0x20
;   3. main executes STI + NOP (enable IF, consume STI blocking)
;   4. main executes CPUID (triggers VM-exit with IF=1)
;   5. hypervisor checks guest state (IF=1, no blocking, active)
;   6. hypervisor injects external interrupt vector 0x20 via VM-entry
;   7. VMRESUME, CPU vectors through IDT to timer_handler
;   8. timer_handler outputs 'T', IRETQ
;   9. main continues, outputs 'R', HLT
;
; Key: STI + NOP before CPUID ensures RFLAGS.IF=1 at VM-exit.
; NOP after STI consumes the STI blocking (IF delayed by 1 insn).
bits 64
org 0x0000

_start:
    ; Output 'A' - guest alive
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al

    ; Write IDT gate descriptor for vector 0x20
    lea     rdi, [0x0A00]
    mov     rax, 0x00008E0000100400
    mov     qword [rdi], rax
    xor     rax, rax
    mov     qword [rdi + 8], rax

    ; Enable interrupts (IF=1) and consume STI blocking
    sti
    nop

    ; Execute CPUID - triggers VM-exit (exit reason 0x0A)
    ; At this point: RFLAGS.IF=1, Interruptibility=0
    xor     eax, eax
    cpuid

    ; Output 'R' - returned from injected interrupt
    mov     dx, 0x3F8
    mov     al, 'R'
    out     dx, al

    hlt
    jmp     $
