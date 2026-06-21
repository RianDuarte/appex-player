EXTERN g_VmlaunchResultPtr:QWORD
EXTERN g_VmlaunchOrigRsp:QWORD
EXTERN g_VmlaunchContRip:QWORD
EXTERN AppexVmExitHandler:PROC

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

;==============================================================================
; AppexVmexitStubAsm — HOST_RIP target after VMEXIT
;
; On entry: RSP = HOST_RSP (dedicated host stack from Fase 4.5B)
;
; 1. Calls AppexVmExitHandler(ResultPtr) to read exit info + VMXOFF
; 2. Restores original RSP from g_VmlaunchOrigRsp
; 3. Jumps to continuation at g_VmlaunchContRip
;
; No reliance on _AddressOfReturnAddress as HOST_RSP.
;==============================================================================
AppexVmexitStubAsm PROC
    ; Load result pointer from global into RCX (first arg)
    mov rcx, QWORD PTR [g_VmlaunchResultPtr]
    
    ; Allocate shadow space + align stack on host stack
    sub rsp, 28h
    
    ; Call C handler (reads exit info, stores results, does VMXOFF)
    call AppexVmExitHandler
    
    ; Cleanup shadow space
    add rsp, 28h
    
    ; Restore original RSP (IOCTL handler's stack)
    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    
    ; Jump to continuation (AppexVmlaunchContinuation)
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStubAsm ENDP

END
