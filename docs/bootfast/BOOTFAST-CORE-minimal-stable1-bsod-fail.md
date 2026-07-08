# BOOTFAST-CORE-minimal-stable1-bsod-fail

| Field | Value |
|-------|-------|
| Fase | BOOTFAST-CORE-MINIMAL-STABLE1 / BOOTFAST-CORE-DRIVER-SIGNING-FIX1 |
| Status | **FAIL-BSOD** |
| Stop Code | `PAGE_FAULT_IN_NONPAGED_AREA` (0x50) |
| Data do Crash | 2026-07-08 (timestamp aproximado pós-build 14:39) |
| Branch | `safety/5.4-redesign-baseline` |
| HEAD | `a1cb733 BOOTFAST-CORE-BUILD-DISPATCH-FIX1: fix stale build and verify dispatch split linkage` |

## Contexto

O Windows crashou com BSOD durante/logo após:
- TestSigning ON
- Build do driver passou com sucesso (commit a1cb733)
- Deploy MATCH=1 (SHA256 confirmado)
- Verify VERIFIED=1
- Serviço APPEXHyper criado
- Test signing tratado (avançou além do erro 577)
- Tentativa de load/start do driver → BSOD

## Último Passo Conhecido Antes do Crash

O dump mais recente (070826-8921-01.dmp, 18:02:09) mostra:
- **Processo**: `appex_ioctl_te` (teste IOCTL user-mode)
- **Crash**: `_chkstk+0x36` chamado de `appexhyper+0x5f3b`
- **Causa**: Stack overflow durante probe de pilha no kernel

## Contenção Realizada

- [x] Serviço APPEXHyper verificado — já não existia (1060)
- [x] C:\APPEXTest\appexhyper.sys ativo — já não existia
- [x] Script de resume desativado → renomeado para `.DISABLED-AFTER-BSOD`
- [x] Nenhuma nova tentativa de load foi feita

## Dumps Preservados

| Dump | Timestamp | Tamanho |
|------|-----------|---------|
| 070826-8921-01.dmp | 18:02:09 | 2.8 MB (mais recente) |
| 070826-9171-01.dmp | 13:56:52 | 4.5 MB |
| 070826-8890-01.dmp | 03:36:38 | 3.6 MB |

## Decisão

**NÃO repetir.** Forense concluída. Aguardar autorização para correção.
