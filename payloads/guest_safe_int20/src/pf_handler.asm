; 4.9F #PF Handler (GPA 0x0300) - not used in int20 injection test
bits 64
org 0x0300

pf_handler:
    mov     dx, 0x3F8
    mov     al, 'P'
    out     dx, al
    hlt
