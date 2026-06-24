; 4.8W Sectioned Payload - .text (GPA 0x0000)
; Serial: WDCMH - reads byte from .data section at GPA 0x0200
bits 64
org 0x0000

%include "payload_defs.inc"

_start:
    mov     dx, COM1_PORT
    mov     al, 'W'
    out     dx, al

    mov     al, [DATA_GPA]
    mov     dx, COM1_PORT
    out     dx, al

    xor     eax, eax
    cpuid

    mov     dx, COM1_PORT
    mov     al, 'C'
    out     dx, al

    mov     ecx, IA32_EFER
    rdmsr

    mov     ecx, IA32_EFER
    mov     eax, IA32_EFER_VALUE
    xor     edx, edx
    wrmsr

    mov     dx, COM1_PORT
    mov     al, 'M'
    out     dx, al

    mov     rax, PF_TEST_GLA
    mov     rax, [rax]

    hlt
