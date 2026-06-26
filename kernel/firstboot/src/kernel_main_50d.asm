; 5.0D-ACPI-CONSUME1: Real Kernel ACPI Table Discovery
; Serial expected: KACPITTTTTDR
bits 64
org 0x0000

; ACPI addresses
RSDP_ADDR equ 0xF0000
RSDT_ADDR equ 0xF0100
MADT_ADDR equ 0xF0200
LAPIC_BASE equ 0xFEE00000
COM1      equ 0x3F8
TICK_ADDR equ 0x0500

; STATUS area for ACPI discovery results (GPA 0x0640)
STATUS_BASE equ 0x0640
STATUS_OFFSET_RSDP_FOUND    equ 0  ; 8 bytes
STATUS_OFFSET_RSDT_FOUND    equ 8
STATUS_OFFSET_MADT_FOUND    equ 16
STATUS_OFFSET_MADT_LAPIC_BASE equ 24
STATUS_OFFSET_MADT_IOAPIC_BASE equ 32
STATUS_OFFSET_CPU_LAPIC_FOUND equ 40
STATUS_OFFSET_CPU_LAPIC_ENABLED equ 48
STATUS_OFFSET_IOAPIC_FOUND equ 56

_start:
    ; Initialize stack
    mov rsp, 0x6000

    ; --- 'K' - Kernel Entry ---
    mov dx, COM1
    mov al, 'K'
    out dx, al

    ; --- 'A' - RSDP Validation ---
    mov esi, RSDP_ADDR
    mov eax, [esi]       ; First dword: "RSD " -> 0x20445352
    mov ebx, [esi + 4]   ; Second dword: "PTR " -> 0x20525450
    cmp eax, 0x20445352
    jne rsdp_fail
    cmp ebx, 0x20525450
    jne rsdp_fail
    ; RSDP signature OK
    mov byte [STATUS_BASE + STATUS_OFFSET_RSDP_FOUND], 1
    mov dx, COM1
    mov al, 'A'
    out dx, al
    jmp rsdp_done
rsdp_fail:
    mov byte [STATUS_BASE + STATUS_OFFSET_RSDP_FOUND], 0
    mov dx, COM1
    mov al, 'a'
    out dx, al
    hlt
rsdp_done:

    ; --- 'C' - RSDT Validation ---
    mov esi, RSDT_ADDR
    mov eax, [esi]       ; Signature "RSDT" -> 0x54445352
    cmp eax, 0x54445352
    jne rsdt_fail
    ; RSDT signature OK
    mov byte [STATUS_BASE + STATUS_OFFSET_RSDT_FOUND], 1
    mov dx, COM1
    mov al, 'C'
    out dx, al
    jmp rsdt_done
rsdt_fail:
    mov byte [STATUS_BASE + STATUS_OFFSET_RSDT_FOUND], 0
    mov dx, COM1
    mov al, 'c'
    out dx, al
    hlt
rsdt_done:

    ; --- 'P' - MADT/APIC Validation ---
    mov esi, MADT_ADDR
    mov eax, [esi]       ; Signature "APIC" -> 0x43495041
    cmp eax, 0x43495041
    jne madt_fail
    ; MADT signature OK
    mov byte [STATUS_BASE + STATUS_OFFSET_MADT_FOUND], 1
    ; Read LAPIC base from MADT offset 36 (0x24)
    mov eax, [esi + 36]
    mov [STATUS_BASE + STATUS_OFFSET_MADT_LAPIC_BASE], eax
    mov dx, COM1
    mov al, 'P'
    out dx, al
    jmp madt_done
madt_fail:
    mov byte [STATUS_BASE + STATUS_OFFSET_MADT_FOUND], 0
    mov dword [STATUS_BASE + STATUS_OFFSET_MADT_LAPIC_BASE], 0
    mov dx, COM1
    mov al, 'p'
    out dx, al
    hlt
madt_done:

    ; --- 'I' - MADT Entry Scan ---
    ; Scan MADT entries after the fixed header (offset 44 = 36 + 8 for entry header area)
    ; Actually entries start at offset 44 (after 36-byte fixed header + 8 reserved bytes...)
    ; Standard: offset 0-35 fixed header (36 bytes), offset 36-39 Local APIC Address,
    ; offset 40-43 Flags. Entries start at offset 44.
    mov esi, MADT_ADDR
    mov edi, 44             ; Start of MADT entries
    xor ecx, ecx            ; Entry counter
    xor r8d, r8d            ; CPU LAPIC found flag
    xor r9d, r9d            ; IOAPIC found flag
    xor r10d, r10d          ; CPU LAPIC enabled flag
    xor r11d, r11d          ; IOAPIC base value

entry_loop:
    cmp edi, 256            ; Safety: max MADT size
    jge entries_done
    mov al, [esi + edi]     ; Entry type
    cmp al, 0               ; Type 0 = LAPIC
    je check_lapic
    cmp al, 1               ; Type 1 = IOAPIC
    je check_ioapic
    cmp al, 0xFF            ; End marker?
    je entries_done
    jmp next_entry

check_lapic:
    mov bl, [esi + edi + 4] ; Flags (bit 0 = enabled)
    inc r8d                 ; LAPIC found
    test bl, 1
    jz lapic_not_enabled
    inc r10d                ; LAPIC enabled
lapic_not_enabled:
    jmp next_entry

check_ioapic:
    mov eax, [esi + edi + 4] ; IOAPIC address
    mov r11d, eax
    inc r9d                 ; IOAPIC found
    jmp next_entry

next_entry:
    movzx eax, byte [esi + edi + 1] ; Entry length
    cmp eax, 0
    je entries_done
    add edi, eax
    inc ecx
    cmp ecx, 64             ; Safety max entries
    jl entry_loop

entries_done:
    ; Store results in STATUS area
    mov [STATUS_BASE + STATUS_OFFSET_CPU_LAPIC_FOUND], r8d
    mov [STATUS_BASE + STATUS_OFFSET_CPU_LAPIC_ENABLED], r10d
    mov [STATUS_BASE + STATUS_OFFSET_IOAPIC_FOUND], r9d
    mov [STATUS_BASE + STATUS_OFFSET_MADT_IOAPIC_BASE], r11d

    ; Check all ACPI entries valid: CPU LAPIC found + enabled, IOAPIC found
    test r8d, r8d
    jz entries_fail
    test r10d, r10d
    jz entries_fail
    test r9d, r9d
    jz entries_fail
    ; Check LAPIC base
    cmp dword [STATUS_BASE + STATUS_OFFSET_MADT_LAPIC_BASE], LAPIC_BASE
    jne entries_fail
    ; Check IOAPIC base
    cmp r11d, 0xFEC00000
    jne entries_fail

    ; All MADT entries OK
    mov dx, COM1
    mov al, 'I'
    out dx, al
    jmp entries_done_label

entries_fail:
    mov dx, COM1
    mov al, 'i'
    out dx, al
    hlt
entries_done_label:

    ; --- Install IDT gate 0x20 -> timer handler (0x0400) ---
    lea rdi, [0x0A00]
    mov rax, 0x00008E0000100400
    mov [rdi], rax
    xor rax, rax
    mov [rdi+8], rax

    ; Install exception handlers (#PF, #GP, #UD, #DF)
    ; #PF vector 14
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

    ; #GP vector 13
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

    ; #UD vector 6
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

    ; #DF vector 8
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
    mov dword [TICK_ADDR], 0

tick_loop:
    mov eax, [TICK_ADDR]
    cmp eax, 5
    jae done
    hlt
    jmp tick_loop

done:
    mov dx, COM1
    mov al, 'D'
    out dx, al
    nop
    mov al, 'R'
    out dx, al
    hlt
    jmp $

; Exception handlers

pf_handler:
    mov dx, COM1
    mov al, 'P'
    out dx, al
    hlt

gp_handler:
    mov dx, COM1
    mov al, 'G'
    out dx, al
    hlt

ud_handler:
    mov dx, COM1
    mov al, 'U'
    out dx, al
    hlt

df_handler:
    mov dx, COM1
    mov al, 'F'
    out dx, al
    hlt
