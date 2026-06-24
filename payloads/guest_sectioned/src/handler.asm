; 4.8V Sectioned Guest Payload - .handler section (GPA 0x0100)
bits 64
org 0x0100

%include "payload_defs.inc"

pf_handler:
    mov     dx, COM1_PORT
    mov     al, 'H'
    out     dx, al
    mov     rax, EXPECTED_MAGIC
    hlt
