; 4.9E Self INT20 Handler Validation - .text section (GPA 0x0000)
; Serial: A + T + R = ATR
; Flow:
;   1. main outputs 'A'
;   2. main writes IDT gate for vector 0x20 -> timer_handler at 0x0400
;   3. main executes int 0x20 (SOFTWARE interrupt, NOT VM-entry injection)
;   4. CPU vectors through IDT to timer_handler at 0x0400
;   5. timer_handler outputs 'T', optionally writes status, IRETQ
;   6. main continues, outputs 'R', HLT
;
; Key safety: NO VM_ENTRY_INTR_INFO, NO GUEST_RFLAGS|=0x200, NO VM-entry
; interrupt injection. The interrupt is entirely guest-driven via IDT gate.
bits 64
org 0x0000

_start:
    ; Output 'A' - guest OS alive
    mov     dx, 0x3F8
    mov     al, 'A'
    out     dx, al

    ; Write IDT gate descriptor for vector 0x20
    ; IDT base = 0x0800 (set by hypervisor via IDTR)
    ; Vector 0x20 entry offset = 0x0800 + (0x20 * 16) = 0x0800 + 0x200 = 0x0A00
    ;
    ; Gate descriptor layout (16 bytes, long mode interrupt gate):
    ;   Bytes 0-1:   Offset[15:0]       = 0x0400 (timer_handler GPA)
    ;   Bytes 2-3:   Segment Selector    = 0x0010 (CS, ring 0, GDT index 2)
    ;   Bytes 4:     IST (0-2)           = 0x00
    ;   Bytes 5:     Type & Attributes   = 0x8E (P=1, DPL=0, GateType=1110=InterruptGate64)
    ;   Bytes 6-7:   Offset[31:16]       = 0x0000
    ;   Bytes 8-11:  Offset[63:32]       = 0x00000000
    ;   Bytes 12-15: Reserved            = 0x00000000
    ;
    ; Low qword:  0x0000_8E00_0010_0400
    ; High qword: 0x0000_0000_0000_0000
    lea     rdi, [0x0A00]                        ; IDT entry for vector 0x20
    mov     rax, 0x00008E0000100400             ; low qword: gate descriptor
    mov     qword [rdi], rax
    xor     rax, rax
    mov     qword [rdi + 8], rax                ; high qword: offset[63:32] + reserved

    ; Execute software interrupt 0x20
    ; CPU will:
    ;   1. Read IDT[0x20] from IDTR+0x200
    ;   2. Validate gate (present=1, type=interrupt gate)
    ;   3. Push SS:RSP (from current TSS/stack)
    ;   4. Push RFLAGS
    ;   5. Push CS:RIP (return address = next instruction)
    ;   6. Clear IF (interrupt gate, not trap gate)
    ;   7. Load CS:RIP from gate descriptor
    ; After handler's IRETQ:
    ;   1. Pop RIP:CS:RFLAGS:RSP:SS
    ;   2. Resume execution at next instruction
    int     0x20

    ; Output 'R' - returned successfully from interrupt handler
    mov     dx, 0x3F8
    mov     al, 'R'
    out     dx, al

    ; Halt - triggers VM-exit with reason 12 (HLT)
    hlt
    jmp     $           ; safety loop
