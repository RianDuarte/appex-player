        option  casemap:none
        .code

; void AppexHyperAsmSgdt(void* gdtr)
AppexHyperAsmSgdt PROC
        sgdt    [rcx]
        ret
AppexHyperAsmSgdt ENDP

; void AppexHyperAsmSidt(void* idtr)
AppexHyperAsmSidt PROC
        sidt    [rcx]
        ret
AppexHyperAsmSidt ENDP

; void AppexHyperAsmStr(unsigned short* trSelector)
AppexHyperAsmStr PROC
        str     word ptr [rcx]
        ret
AppexHyperAsmStr ENDP

        END