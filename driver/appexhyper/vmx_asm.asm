; APPEXPlayer - VMX assembly helpers for x64
; Provides segment register reads and GDTR read that MSVC intrinsics
; do not expose in WDK kernel-mode builds.
;
; All functions follow Microsoft x64 calling convention:
;   RCX = first parameter (if any)
;   RAX = return value

.code

; ============================================================
; USHORT AppexReadCs(void)
; Returns the current CS segment selector (16-bit, zero-extended)
; ============================================================
AppexReadCs PROC
    mov ax, cs
    ret
AppexReadCs ENDP

; ============================================================
; USHORT AppexReadSs(void)
; Returns the current SS segment selector
; ============================================================
AppexReadSs PROC
    mov ax, ss
    ret
AppexReadSs ENDP

; ============================================================
; USHORT AppexReadDs(void)
; Returns the current DS segment selector
; ============================================================
AppexReadDs PROC
    mov ax, ds
    ret
AppexReadDs ENDP

; ============================================================
; USHORT AppexReadEs(void)
; Returns the current ES segment selector
; ============================================================
AppexReadEs PROC
    mov ax, es
    ret
AppexReadEs ENDP

; ============================================================
; USHORT AppexReadFs(void)
; Returns the current FS segment selector
; ============================================================
AppexReadFs PROC
    mov ax, fs
    ret
AppexReadFs ENDP

; ============================================================
; USHORT AppexReadGs(void)
; Returns the current GS segment selector
; ============================================================
AppexReadGs PROC
    mov ax, gs
    ret
AppexReadGs ENDP

; ============================================================
; USHORT AppexReadTr(void)
; Returns the current TR (task register) selector via STR
; ============================================================
AppexReadTr PROC
    str ax
    ret
AppexReadTr ENDP

; ============================================================
; VOID AppexSgdt(void* Gdtr)
; Reads the GDTR into the 10-byte buffer pointed to by RCX.
; Buffer layout on x64: [2 bytes limit] [8 bytes base]
; ============================================================
AppexSgdt PROC
    sgdt tbyte ptr [rcx]
    ret
AppexSgdt ENDP

END
