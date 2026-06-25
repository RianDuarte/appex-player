; 5.0B Kernel - LAPIC EOI + Exception-Safe
bits 64
org 0x0000

_start:
    mov rsp, 0x6000
    mov dx, 0x3F8
    mov al, 'K'
    out dx, al

    ; Install IDT gate 0x20 -> timer handler (0x0400)
    lea rdi, [0x0A00]
    mov rax, 0x00008E0000100400
    mov [rdi], rax
    xor rax, rax
    mov [rdi+8], rax

    ; Install exception handlers

    ; #PF vector 14 -> pf_handler
    lea rdi, [0x08E0]
    mov eax, pf_handler
    mov ecx, eax
    and ecx, 0xFFFF
    or ecx, 0x00100000
    shr eax, 16
    shl rax, 48
    or rcx, rax
    mov rax, 0x00000E0000000000
    or rcx, rax
    mov [rdi], rcx
    xor eax, eax
    mov [rdi+8], rax

    ; #GP vector 13 -> gp_handler
    lea rdi, [0x08C8]
    mov eax, gp_handler
    mov ecx, eax
    and ecx, 0xFFFF
    or ecx, 0x00100000
    shr eax, 16
    shl rax, 48
    or rcx, rax
    mov rax, 0x00000E0000000000
    or rcx, rax
    mov [rdi], rcx
    xor eax, eax
    mov [rdi+8], rax

    ; #UD vector 6 -> ud_handler
    lea rdi, [0x0870]
    mov eax, ud_handler
    mov ecx, eax
    and ecx, 0xFFFF
    or ecx, 0x00100000
    shr eax, 16
    shl rax, 48
    or rcx, rax
    mov rax, 0x00000E0000000000
    or rcx, rax
    mov [rdi], rcx
    xor eax, eax
    mov [rdi+8], rax

    ; #DF vector 8 -> df_handler
    lea rdi, [0x0880]
    mov eax, df_handler
    mov ecx, eax
    and ecx, 0xFFFF
    or ecx, 0x00100000
    shr eax, 16
    shl rax, 48
    or rcx, rax
    mov rax, 0x00000E0000000000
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
    nop
    mov al, 'R'
    out dx, al
    hlt
    jmp $

; Exception handlers - DO NOT output T, DO NOT increment tick_count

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

ud_handler:
    mov dx, 0x3F8
    mov al, 'U'
    out dx, al
    hlt

df_handler:
    mov dx, 0x3F8
    mov al, 'F'
    out dx, al
    hlt
