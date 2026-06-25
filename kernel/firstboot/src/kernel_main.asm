; 5.0A-FIX16c Kernel - no LAPIC MMIO (vLAPIC pre-initialized by IOCTL)
bits 64
org 0x0000

_start:
    mov rsp, 0x6000
    mov dx, 0x3F8
    mov al, 'K'
    out dx, al

    ; Install IDT gate 0x20 -> handler (0x0400)
    lea rdi, [0x0A00]
    mov rax, 0x00008E0000100400
    mov [rdi], rax
    xor rax, rax
    mov [rdi+8], rax

    ; Install IDT gate 14 (#PF) -> pf_handler
    lea rdi, [0x08E0]
    mov eax, pf_handler
    mov ecx, eax
    and ecx, 0xFFFF
    or ecx, 0x00100000
    shr eax, 16
    shl rax, 48
    or rcx, rax
    mov rax, 0x80000E0000000000
    or rcx, rax
    mov [rdi], rcx
    xor eax, eax
    mov [rdi+8], rax

    ; Enable interrupts, init tick counter
    sti
    nop
    mov dword [0x0500], 0

tick_loop:
    mov eax, [0x0500]
    cmp eax, 5
    jae done
    hlt
    jmp tick_loop

done:
    mov dx, 0x3F8
    mov al, 'D'
    out dx, al
    mov al, 'R'
    out dx, al
    hlt
    jmp $

pf_handler:
    mov dx, 0x3F8
    mov al, 'P'
    out dx, al
    hlt

gp_handler:
    mov dx, 0x3F8
    mov al, 'G'
    out dx, al
    hlt
