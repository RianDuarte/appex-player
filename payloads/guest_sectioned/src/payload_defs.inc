; 4.8V Sectioned Guest Payload - Shared Definitions
COM1_PORT       equ 0x3F8
IA32_EFER       equ 0xC0000080
IA32_EFER_VALUE equ 0xD01
PF_TEST_GLA     equ 0x7000
EXPECTED_MAGIC  equ 0x1122AA55CC33DD44
HANDLER_GPA     equ 0x0100
DATA_GPA        equ 0x0200
