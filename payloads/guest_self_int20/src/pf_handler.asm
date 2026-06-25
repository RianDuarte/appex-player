; 4.9E #PF Handler (GPA 0x0300) - not used in INT20 test
; Present for IDT gate 14 completeness (written by hypervisor loader)
bits 64
org 0x0300

pf_handler:
    mov     dx, 0x3F8
    mov     al, 'P'
    out     dx, al
    hlt
