.CODE

; APPEXPlayer - VMX Transition Stub Skeleton
; 5.4-FRANKENPORT2: HVPP-style frame contract for save/restore
;
; These stubs are NOT called by any runtime path.
; They exist as skeleton/draft for future ASM integration.
; No VMXON, VMLAUNCH, VMRESUME, or VMWRITE instructions.
;
; GPR_FRAME offsets (must match APPEX_VMX_GPR_FRAME):
; RAX=0, RBX=8, RCX=16, RDX=24, RSI=32, RDI=40
; RBP=48, RSP=56, R8=64, R9=72, R10=80, R11=88
; R12=96, R13=104, R14=112, R15=120, RFLAGS=128

;==============================================================================
; AppexVmxSaveGprsToFrameAsm
;
; Saves all GP registers and RFLAGS to the GPR frame pointed by RCX.
; Input: RCX = pointer to APPEX_VMX_GPR_FRAME
; Output: none (registers preserved, frame populated)
; No VMX instructions, no VMCS access.
;==============================================================================
AppexVmxSaveGprsToFrameAsm PROC
    test    rcx, rcx
    jz      @save_ret                  ; NULL pointer guard

    mov     qword ptr [rcx + 0],   rax ; Rax
    mov     qword ptr [rcx + 8],   rbx ; Rbx
    mov     qword ptr [rcx + 16],  rcx ; Rcx (saved before overwrite)
    mov     qword ptr [rcx + 24],  rdx ; Rdx
    mov     qword ptr [rcx + 32],  rsi ; Rsi
    mov     qword ptr [rcx + 40],  rdi ; Rdi
    mov     qword ptr [rcx + 48],  rbp ; Rbp
    mov     qword ptr [rcx + 56],  rsp ; Rsp
    mov     qword ptr [rcx + 64],  r8  ; R8
    mov     qword ptr [rcx + 72],  r9  ; R9
    mov     qword ptr [rcx + 80],  r10 ; R10
    mov     qword ptr [rcx + 88],  r11 ; R11
    mov     qword ptr [rcx + 96],  r12 ; R12
    mov     qword ptr [rcx + 104], r13 ; R13
    mov     qword ptr [rcx + 112], r14 ; R14
    mov     qword ptr [rcx + 120], r15 ; R15

    pushfq
    pop     qword ptr [rcx + 128]       ; Rflags

@save_ret:
    ret
AppexVmxSaveGprsToFrameAsm ENDP

;==============================================================================
; AppexVmxRestoreGprsFromFrameAsm
;
; Restores all GP registers and RFLAGS from the GPR frame pointed by RCX.
; Input: RCX = pointer to APPEX_VMX_GPR_FRAME
; Output: registers restored
; Warning: RCX is restored last via a temporary register.
; No VMRESUME, no IRETQ, no VMX instructions.
;==============================================================================
AppexVmxRestoreGprsFromFrameAsm PROC
    test    rcx, rcx
    jz      @rest_ret                  ; NULL pointer guard

    push    qword ptr [rcx + 128]      ; Rflags
    popfq

    mov     rax, qword ptr [rcx + 0]   ; Rax
    mov     rbx, qword ptr [rcx + 8]   ; Rbx
    mov     rdx, qword ptr [rcx + 24]  ; Rdx
    mov     rsi, qword ptr [rcx + 32]  ; Rsi
    mov     rdi, qword ptr [rcx + 40]  ; Rdi
    mov     rbp, qword ptr [rcx + 48]  ; Rbp
    mov     r8,  qword ptr [rcx + 64]  ; R8
    mov     r9,  qword ptr [rcx + 72]  ; R9
    mov     r10, qword ptr [rcx + 80]  ; R10
    mov     r11, qword ptr [rcx + 88]  ; R11
    mov     r12, qword ptr [rcx + 96]  ; R12
    mov     r13, qword ptr [rcx + 104] ; R13
    mov     r14, qword ptr [rcx + 112] ; R14
    mov     r15, qword ptr [rcx + 120] ; R15

    mov     rcx, qword ptr [rcx + 16]  ; Rcx (restored last)

@rest_ret:
    ret
AppexVmxRestoreGprsFromFrameAsm ENDP

;==============================================================================
; AppexVmxExitFrameStubDraftAsm
;
; DRAFT/SKELETON only. Future VM-exit entry point.
; In the future, HOST_RIP will point here.
; Current implementation: validate pointer, return.
; No VMXON, no VMLAUNCH, no VMRESUME.
;==============================================================================
AppexVmxExitFrameStubDraftAsm PROC
    ; Draft stub — placeholder for future VM-exit handler.
    ; Expected future contract:
    ; 1. Enter with HOST_RSP = dedicated stack top
    ; 2. Save GP registers via AppexVmxSaveGprsToFrameAsm
    ; 3. Populate exit frame (reason, guest state)
    ; 4. Call C handler
    ; 5. Verify frame canaries
    ; 6. Restore GP registers
    ; 7. VMRESUME or VMXOFF based on handler decision
    ret
AppexVmxExitFrameStubDraftAsm ENDP

;==============================================================================
; AppexVmxEntryFrameStubDraftAsm
;
; DRAFT/SKELETON only. Future VM-entry continuation point.
; In the future, GUEST_RIP will point here after VMLAUNCH.
; Current implementation: return immediately (never called).
; No VMXON, no VMLAUNCH, no VMRESUME.
;==============================================================================
AppexVmxEntryFrameStubDraftAsm PROC
    ; Draft stub — placeholder for future VM-entry continuation.
    ; Expected future contract:
    ; 1. Enter after VMLAUNCH succeeds (guest context)
    ; 2. Locate vCPU context from dedicated stack layout
    ; 3. Call entry C handler
    ; 4. Return or wait for VM-exit
    ret
AppexVmxEntryFrameStubDraftAsm ENDP

END
