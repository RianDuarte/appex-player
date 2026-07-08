# BOOTFAST-clean-core-next-runtime-plan

## Próxima fase proposta: BOOTFAST-CORE-CLEAN-RUNTIME1

### Objetivo

Carregar o `appexhyper_clean.sys` em runtime para validar que o core limpo
funciona no ambiente Windows com TestSigning.

### Restrições

- Sem VMX.
- Sem runtime real.
- Sem HyperPlatform.
- Sem IOCTLs proibidos.
- Máximo 3 ciclos de load/IOCTL/unload.
- Apenas IOCTLs 0x900 e 0x901.
- APPEXHyper legado NÃO é carregado nem tocado.

### Pré-requisitos

- BOOTFAST-CORE-CLEAN-SCAFFOLD1 passou (build/sign/deploy/verify/offline tests OK).
- Autorização explícita para iniciar runtime.

### Plano

1. Criar serviço `APPEXHyperClean`.
2. Iniciar serviço.
3. Executar teste user-mode IOCTL (BUILD_IDENTITY + PING x3).
4. Parar serviço.
5. Deletar serviço.
6. Repetir até 3 ciclos.
7. Verificar dumps.
8. Gerar relatório.

### Riscos

- BSOD possível se o driver tiver problemas de pilha mesmo no core limpo.
- Mas o tamanho esperado (12-30 KB) sugere que não haverá stack overflow.
