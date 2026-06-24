; 4.8X Guest Payload - #PF handler
bits 64
org 0x0100

pf_handler:
    mov     dx, 0x3F8
    mov     al, 'H'
    out     dx, al
    mov     rax, 0x1122AA55CC33DD44
    hlt
