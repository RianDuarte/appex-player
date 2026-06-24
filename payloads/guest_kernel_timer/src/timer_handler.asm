; 4.9A Timer Handler - .timer_handler section (GPA 0x0400)
; Outputs 'T', writes status, IRET back to main
bits 64
org 0x0400

timer_handler:
    mov     dx, 0x3F8
    mov     al, 'T'
    out     dx, al

    mov     qword [0x0600], 0x54494D45524F4B21  ; write 'TIMEROK!' to .status

    iretq
