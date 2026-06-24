; 4.8U Buildable Guest Payload
; Toolchain: NASM -> flat binary -> APXP packer -> .apxg
; Serial output: UCMH
;
; This file is the MAIN payload (loaded at GPA 0x0000).
; The #PF handler at 0x0100 is injected by the driver at runtime.
;
; Build:
;   nasm -f bin src/payload_main.asm -o build/payload_48u.bin

bits 64
org 0x0000

%include "payload_defs.inc"

_start:
    ; Step 1: COM1 OUT 'U'
    mov     dx, COM1_PORT
    mov     al, CHAR_U
    out     dx, al

    ; Step 2: CPUID leaf 0
    xor     eax, eax
    cpuid

    ; Step 3: COM1 OUT 'C'
    mov     dx, COM1_PORT
    mov     al, CHAR_C
    out     dx, al

    ; Step 4: RDMSR IA32_EFER
    mov     ecx, IA32_EFER
    rdmsr

    ; Step 5: WRMSR IA32_EFER (preserve value, write 0xD01)
    mov     ecx, IA32_EFER
    mov     eax, IA32_EFER_VALUE
    xor     edx, edx
    wrmsr

    ; Step 6: COM1 OUT 'M'
    mov     dx, COM1_PORT
    mov     al, CHAR_M
    out     dx, al

    ; Step 7: Trigger #PF at unmapped GLA 0x7000
    ; Force imm64 encoding (48 B8 ... 10 bytes) to match 4.8T layout
    ; NASM would optimize mov rax,0x7000 to mov eax,0x7000 (5 bytes) but
    ; we need byte-exact match with the proven 4.8T payload.
    ; See docs/FASE_4_8U_BSOD1_TOOLCHAIN_PAYLOAD_FORENSICS.md
    db      0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    mov     rax, [rax]
    ; #PF is delivered via IDT entry -> handler at 0x0100 (injected by driver)
    ; Handler will: OUT 'H', load magic, HLT

    ; (not reached if handler runs correctly)
    hlt

; ------------------------------------------------------------------
; #PF handler code (for reference only)
; The driver injects this at GPA 0x0100 at runtime.
; If compiled with this section, it would be at org 0x0100, but
; the payload is only the _start section above.
;
; pf_handler:
;     mov     dx, COM1_PORT
;     mov     al, CHAR_H
;     out     dx, al
;     mov     rax, EXPECTED_MAGIC
;     hlt
; ------------------------------------------------------------------
