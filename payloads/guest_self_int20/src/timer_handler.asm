; 4.9E Timer Handler (GPA 0x0400) - Self INT20 Handler Validation
; Called via IDT gate vector 0x20 when guest executes 'int 0x20'
; Outputs 'T', writes status magic, returns via IRETQ
;
; Safety: NO VM-entry interrupt injection. This handler is reached
; purely through the guest's IDT gate, written by the guest itself.
bits 64
org 0x0400

timer_handler:
    ; Save registers used
    push    rax
    push    rdx

    ; Output 'T' to serial (COM1, port 0x3F8)
    mov     dx, 0x3F8
    mov     al, 'T'
    out     dx, al

    ; Write status magic to .status section at GPA 0x0640
    ; 0x49E51F20 = "49E Self INT20" marker
    mov     rax, 0x49E5314531463230
    mov     qword [0x0640], rax

    ; Restore registers
    pop     rdx
    pop     rax

    ; Return from interrupt - pops RIP:CS:RFLAGS:RSP:SS
    iretq
