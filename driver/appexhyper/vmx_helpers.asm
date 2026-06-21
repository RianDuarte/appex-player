.CODE

;==============================================================================
; AppexAsmReadGdtr — Read GDTR via SGDT
; RCX = pointer to APPEX_DTR (USHORT Limit + UINT64 Base)
; Stores: 2-byte limit at [rcx], 8-byte base at [rcx+2]
;==============================================================================
AppexAsmReadGdtr PROC
    sgdt [rcx]
    ret
AppexAsmReadGdtr ENDP

;==============================================================================
; AppexAsmReadIdtr — Read IDTR via SIDT
; RCX = pointer to APPEX_DTR (USHORT Limit + UINT64 Base)
; Stores: 2-byte limit at [rcx], 8-byte base at [rcx+2]
;==============================================================================
AppexAsmReadIdtr PROC
    sidt [rcx]
    ret
AppexAsmReadIdtr ENDP

;==============================================================================
; AppexAsmReadTr — Read TR selector via STR
; RCX = pointer to USHORT
; Stores: 16-bit TR selector at [rcx]
;==============================================================================
AppexAsmReadTr PROC
    str word ptr [rcx]
    ret
AppexAsmReadTr ENDP

END
