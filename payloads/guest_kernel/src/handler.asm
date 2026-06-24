; 4.8Z Guest Kernel - #PF handler (GPA 0x0300)
bits 64
org 0x0300

pf_handler:
    mov     dx, 0x3F8
    mov     al, 'H'
    out     dx, al
    mov     rax, 0x1122AA55CC33DD44
    hlt
