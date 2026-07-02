; 5.0D-ACPI-CONSUME1: Real Kernel ACPI Table Discovery
; 5.0D-FIX3: Exception handlers installed BEFORE ACPI reads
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

; IDT base (GPA 0x0800)
IDT_BASE  equ 0x0800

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
    ; Initialize stack within the mapped page (0x5000-0x5FFF)
    mov rsp, 0x5FF8

    ; --- Install exception handlers FIRST (before any ACPI reads) ---
    ; IDT vector 14 (#PF) at IDT_BASE + 14*8 = 0x0800 + 0x70 = 0x0870
    lea rdi, [IDT_BASE + 0x70]
    mov eax, pf_handler
    mov ecx, eax
    and ecx, 0xFFFF
    or ecx, 0x00100000          ; present, ring0, interrupt gate
    shr eax, 16
    shl rax, 48
    or rcx, rax
    mov rax, 0x00008E0000000000 ; type=14 (64-bit interrupt gate), present=1
    or rcx, rax
    mov [rdi], rcx
    xor eax, eax
    mov [rdi+8], rax

    ; IDT vector 13 (#GP) at IDT_BASE + 13*8 = 0x0800 + 0x68 = 0x0868
    lea rdi, [IDT_BASE + 0x68]
    mov eax, gp_handler
    mov ecx, eax
    and ecx, 0xFFFF
    or ecx, 0x00100000
    shr eax, 16
    shl rax, 48
    or rcx, rax
    mov rax, 0x00008E0000000000
    or rcx, rax
    mov [rdi], rcx
    xor eax, eax
    mov [rdi+8], rax

    ; IDT vector 8 (#DF) at IDT_BASE + 8*8 = 0x0800 + 0x40 = 0x0840
    lea rdi, [IDT_BASE + 0x40]
    mov eax, df_handler
    mov ecx, eax
    and ecx, 0xFFFF
    or ecx, 0x00100000
    shr eax, 16
    shl rax, 48
    or rcx, rax
    mov rax, 0x00008E0000000000
    or rcx, rax
    mov [rdi], rcx
    xor eax, eax
    mov [rdi+8], rax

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
    ; RSDP signature OK — now validate checksum (sum bytes 0..19 == 0 mod 256)
    xor ecx, ecx
    xor eax, eax
.rsdp_csum:
    add al, [esi + ecx]
    inc ecx
    cmp ecx, 20
    jb .rsdp_csum
    test al, al
    jnz rsdp_fail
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
    ; RSDT signature OK — validate checksum
    mov ecx, [esi + 4]          ; Length field (dword) at offset 4
    cmp ecx, 36                 ; Minimum: header(36) + 0 entries
    jb rsdt_fail
    xor eax, eax
    xor edx, edx
.rsdt_csum:
    add al, [esi + edx]
    inc edx
    cmp edx, ecx
    jb .rsdt_csum
    test al, al
    jnz rsdt_fail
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
    ; MADT signature OK — validate checksum
    mov ecx, [esi + 4]          ; Length field (dword) at offset 4
    cmp ecx, 44                 ; Minimum MADT size: 44 bytes
    jb madt_fail
    xor eax, eax
    xor edx, edx
.madt_csum:
    add al, [esi + edx]
    inc edx
    cmp edx, ecx
    jb .madt_csum
    test al, al
    jnz madt_fail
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
    ; Entries start at offset 44 (36 header + 4 addr + 4 flags)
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

; Exception handlers (lowercase markers as per 5.0D-FIX3 spec)

pf_handler:
    mov dx, COM1
    mov al, 'f'
    out dx, al
    hlt

gp_handler:
    mov dx, COM1
    mov al, 'g'
    out dx, al
    hlt

df_handler:
    mov dx, COM1
    mov al, 'd'
    out dx, al
    hlt
