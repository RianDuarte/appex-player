; Copyright (c) 2015-2019, Satoshi Tanda. All rights reserved.
; Use of this source code is governed by a MIT-style license that can be
; found in the LICENSE file.
;
; HyperPlatform entry point for APPEX Player backend.
; Synced with HyperPlatform Arch\x64\x64.asm upstream.

EXTERN VmmVmExitHandler : PROC
EXTERN VmmVmxFailureHandler : PROC
EXTERN UtilDumpGpRegisters : PROC
EXTERN g_RunOnceReturnRsp : QWORD
EXTERN g_RunOnceExitReason : QWORD

.CONST

VMX_OK                      EQU     0
VMX_ERROR_WITH_STATUS       EQU     1
VMX_ERROR_WITHOUT_STATUS    EQU     2
KTRAP_FRAME_SIZE            EQU     190h
MACHINE_FRAME_SIZE          EQU     28h

PUSHAQ MACRO
    push    rax
    push    rcx
    push    rdx
    push    rbx
    push    -1      ; dummy for rsp
    push    rbp
    push    rsi
    push    rdi
    push    r8
    push    r9
    push    r10
    push    r11
    push    r12
    push    r13
    push    r14
    push    r15
ENDM

POPAQ MACRO
    pop     r15
    pop     r14
    pop     r13
    pop     r12
    pop     r11
    pop     r10
    pop     r9
    pop     r8
    pop     rdi
    pop     rsi
    pop     rbp
    add     rsp, 8    ; dummy for rsp
    pop     rbx
    pop     rdx
    pop     rcx
    pop     rax
ENDM

ASM_DUMP_REGISTERS MACRO
    pushfq
    PUSHAQ                      ; -8 * 16
    mov rcx, rsp                ; all_regs
    mov rdx, rsp
    add rdx, 8*17               ; stack_pointer

    sub rsp, 28h                ; 28h for alignment
    call UtilDumpGpRegisters    ; UtilDumpGpRegisters(all_regs, stack_pointer);
    add rsp, 28h

    POPAQ
    popfq
ENDM

.CODE

AsmInitializeVm PROC
    pushfq
    PUSHAQ              ; -8 * 16

    mov rax, rcx
    mov r8, rdx
    mov rdx, asmResumeVm
    mov rcx, rsp

    sub rsp, 20h
    call rax            ; vm_initialization_routine(rsp, asmResumeVm, context)
    add rsp, 20h

    POPAQ
    popfq
    xor rax, rax
    ret

asmResumeVm:
    nop
    POPAQ
    popfq

    sub rsp, 8
    ASM_DUMP_REGISTERS
    add rsp, 8

    xor rax, rax
    inc rax
    ret
AsmInitializeVm ENDP

AsmVmmEntryPoint PROC FRAME
    .PUSHFRAME
    sub rsp, KTRAP_FRAME_SIZE - MACHINE_FRAME_SIZE
    .ALLOCSTACK KTRAP_FRAME_SIZE - MACHINE_FRAME_SIZE + 108h

    PUSHAQ                  ; -8 * 16
    mov rcx, rsp            ; save the "stack" parameter for VmmVmExitHandler

    sub rsp, 68h
    movaps xmmword ptr [rsp +  0h], xmm0
    movaps xmmword ptr [rsp + 10h], xmm1
    movaps xmmword ptr [rsp + 20h], xmm2
    movaps xmmword ptr [rsp + 30h], xmm3
    movaps xmmword ptr [rsp + 40h], xmm4
    movaps xmmword ptr [rsp + 50h], xmm5

    sub rsp, 20h

    .ENDPROLOG

    call VmmVmExitHandler   ; bool vm_continue = VmmVmExitHandler(stack);
    add rsp, 20h

    movaps xmm0, xmmword ptr [rsp +  0h]
    movaps xmm1, xmmword ptr [rsp + 10h]
    movaps xmm2, xmmword ptr [rsp + 20h]
    movaps xmm3, xmmword ptr [rsp + 30h]
    movaps xmm4, xmmword ptr [rsp + 40h]
    movaps xmm5, xmmword ptr [rsp + 50h]
    add rsp, 68h

    test al, al
    jz exitVm               ; if (!vm_continue) jmp exitVm

    POPAQ
    vmresume
    jmp vmxError

exitVm:
    POPAQ
    vmxoff
    jz vmxError
    jc vmxError
    push rax
    popfq
    mov rsp, rdx
    push rcx
    ret

vmxError:
    pushfq
    PUSHAQ
    mov rcx, rsp

    sub rsp, 28h
    call VmmVmxFailureHandler
    add rsp, 28h
    int 3
AsmVmmEntryPoint ENDP

AsmVmxCall PROC
    vmcall
    jz errorWithCode
    jc errorWithoutCode
    xor rax, rax
    ret

errorWithoutCode:
    mov rax, VMX_ERROR_WITHOUT_STATUS
    ret

errorWithCode:
    mov rax, VMX_ERROR_WITH_STATUS
    ret
AsmVmxCall ENDP

AsmWriteGDT PROC
    lgdt fword ptr [rcx]
    ret
AsmWriteGDT ENDP

AsmWriteLDTR PROC
    lldt cx
    ret
AsmWriteLDTR ENDP

AsmReadLDTR PROC
    sldt ax
    ret
AsmReadLDTR ENDP

AsmWriteTR PROC
    ltr cx
    ret
AsmWriteTR ENDP

AsmReadTR PROC
    str ax
    ret
AsmReadTR ENDP

AsmWriteES PROC
    mov es, cx
    ret
AsmWriteES ENDP

AsmReadES PROC
    mov ax, es
    ret
AsmReadES ENDP

AsmWriteCS PROC
    mov cs, cx
    ret
AsmWriteCS ENDP

AsmReadCS PROC
    mov ax, cs
    ret
AsmReadCS ENDP

AsmWriteSS PROC
    mov ss, cx
    ret
AsmWriteSS ENDP

AsmReadSS PROC
    mov ax, ss
    ret
AsmReadSS ENDP

AsmWriteDS PROC
    mov ds, cx
    ret
AsmWriteDS ENDP

AsmReadDS PROC
    mov ax, ds
    ret
AsmReadDS ENDP

AsmWriteFS PROC
    mov fs, cx
    ret
AsmWriteFS ENDP

AsmReadFS PROC
    mov ax, fs
    ret
AsmReadFS ENDP

AsmWriteGS PROC
    mov gs, cx
    ret
AsmWriteGS ENDP

AsmReadGS PROC
    mov ax, gs
    ret
AsmReadGS ENDP

AsmLoadAccessRightsByte PROC
    lar rax, rcx
    ret
AsmLoadAccessRightsByte ENDP

AsmInvalidateInternalCaches PROC
    invd
    ret
AsmInvalidateInternalCaches ENDP

AsmWriteCR2 PROC
    mov cr2, rcx
    ret
AsmWriteCR2 ENDP

AsmInvept PROC
    invept rcx, oword ptr [rdx]
    jz errorWithCode
    jc errorWithoutCode
    xor rax, rax
    ret

errorWithoutCode:
    mov rax, VMX_ERROR_WITHOUT_STATUS
    ret

errorWithCode:
    mov rax, VMX_ERROR_WITH_STATUS
    ret
AsmInvept ENDP

AsmInvvpid PROC
    invvpid rcx, oword ptr [rdx]
    jz errorWithCode
    jc errorWithoutCode
    xor rax, rax
    ret

errorWithoutCode:
    mov rax, VMX_ERROR_WITHOUT_STATUS
    ret

errorWithCode:
    mov rax, VMX_ERROR_WITH_STATUS
    ret
AsmInvvpid ENDP

AsmReadGdtr PROC
    sgdt [rcx]
    ret
AsmReadGdtr ENDP

AsmReadIdtr PROC
    sidt [rcx]
    ret
AsmReadIdtr ENDP

;==============================================================================
; Run VM Once — synchronous VMLAUNCH + VMEXIT cycle
; HOST_RIP must be set to AsmRunVmOnceTrampoline before calling.
; Returns exit reason in RAX, status in RDX (0=success, 1=VMLAUNCH failed)
;==============================================================================
AsmRunVmOnce PROC
    mov     [g_RunOnceReturnRsp], rsp

    xor     eax, eax
    xor     ebx, ebx
    xor     ecx, ecx
    xor     edx, edx
    xor     esi, esi
    xor     edi, edi
    xor     r8d, r8d
    xor     r9d, r9d
    xor     r10d, r10d
    xor     r11d, r11d
    xor     r12d, r12d
    xor     r13d, r13d
    xor     r14d, r14d
    xor     r15d, r15d

    xorps   xmm0, xmm0
    xorps   xmm1, xmm1
    xorps   xmm2, xmm2
    xorps   xmm3, xmm3
    xorps   xmm4, xmm4
    xorps   xmm5, xmm5

    vmlaunch
    jc      vmlaunch_failed
    jz      vmlaunch_failed

    xor     eax, eax
    xor     edx, edx
    ret

vmlaunch_failed:
    vmread  rax, 4400h
    mov     rdx, 1
    ret
AsmRunVmOnce ENDP

AsmRunVmOnceTrampoline PROC
    vmread  rax, 4402h
    mov     [g_RunOnceExitReason], rax

    vmxoff
    jc      vmxoff_failed
    jz      vmxoff_failed

    mov     rsp, [g_RunOnceReturnRsp]
    xor     edx, edx
    ret

vmxoff_failed:
    mov     rax, -1
    mov     rsp, [g_RunOnceReturnRsp]
    mov     rdx, 2
    ret
AsmRunVmOnceTrampoline ENDP

PURGE PUSHAQ
PURGE POPAQ
PURGE ASM_DUMP_REGISTERS
END
