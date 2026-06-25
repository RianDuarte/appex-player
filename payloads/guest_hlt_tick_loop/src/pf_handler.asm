; 4.9J #PF Handler (GPA 0x0300)
bits 64
org 0x0300

pf_handler:
    mov     dx, 0x3F8
    mov     al, 'P'
    out     dx, al
    hlt
