; 4.8U Buildable Guest Payload - Definitions
; nasm include file

; COM1 UART port
COM1_PORT       equ 0x3F8

; MSR indices
IA32_EFER       equ 0xC0000080
IA32_EFER_VALUE equ 0xD01

; Page fault test GLA
PF_TEST_GLA     equ 0x7000

; Expected magic loaded by #PF handler
EXPECTED_MAGIC  equ 0x1122AA55CC33DD44

; Handler GPA (inserted by driver at runtime)
HANDLER_GPA     equ 0x0100

; Serial characters
CHAR_U          equ 'U'
CHAR_C          equ 'C'
CHAR_M          equ 'M'
CHAR_H          equ 'H'
