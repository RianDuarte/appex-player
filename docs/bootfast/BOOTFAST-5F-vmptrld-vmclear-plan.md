# BOOTFAST-5F-VMPTRLD-VMCLEAR-PLAN

**Status**: PLANNED (not started)

## Pré-requisitos

Antes de iniciar 5F, os seguintes devem estar COMPLETOS:

- [ ] BOOTFAST-5E-SAFE-RETRY3 = PASS (VMXON/VMXOFF + VMCS allocation)
- [ ] BOOTFAST-5E-STACK-AND-LEGACY-GUARD1 = PASS
- [ ] BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1 = PASS

## Escopo do 5F

BOOTFAST-5F adiciona ao fluxo 5E o VMPTRLD e VMCLEAR:

Fluxo 5E atual:
  VMXON → Allocate VMCS → zero → revision → free → VMXOFF

Fluxo 5F:
  VMXON → Allocate VMCS → zero → revision → **VMPTRLD** → **VMCLEAR** → free → VMXOFF

Proibido:
- VMREAD (5.1Q)
- VMWRITE (5.1Q)
- VMLAUNCH (5.1V)
- VMRESUME (5.3)

## Riscos

- VMPTRLD pode causar erro de VM-instruction se o VMCS region não estiver
  corretamente inicializada (revision ID).
- VMCLEAR pode falhar se VMPTRLD não foi bem-sucedido.
- Ambos requerem VMXON ativo.

## Guards para 5F

- Deploy hardstop (SHA256 manifest) — herdado de 5E.
- Binary verifier offline — herdado.
- Stack guard — herdado.
- Legacy blockers (0x8F2/0x8F4) — herdado.
- Teste user-mode deve incluir `VerifyBinaryHardstop()`.

## Próximos Passos

1. Concluir SAFE-RETRY3 com PASS.
2. Criar nova fase 5F com IOCTL separado (0x906 ou reutilizar 0x903 com flag).
3. Atualizar struct result com campos Vmptrld/Vmclear.
4. Testar blocked-first, depois enabled-once.
5. Cleanup completo pós-teste.
