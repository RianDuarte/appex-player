# BOOTFAST-5E-SAFE-RETRY2: INVALIDATED BY BINARY MISMATCH

**Resultado final**: FAIL-PROCESS / INVALID RUNTIME RESULT

## Histórico

- **BOOTFAST-5E-SAFE-RETRY1** (070826-7750-01.dmp): PAGE_FAULT_IN_NONPAGED_AREA,
  Arg3 = `nt!_chkstk+0x19b6`. Handler extraído para função separada (5E-CRASH1).
- **BOOTFAST-5E-SAFE-RETRY2** (070826-8984-01.dmp): PAGE_FAULT_IN_NONPAGED_AREA,
  Arg3 = `nt!_chkstk+0x19b6`. **BSOD INVALIDADO** por mismatch de binário.

## Dados do BSOD (070826-8984-01)

| Campo | Valor |
|---|---|
| Bugcheck | 0x00000050 (PAGE_FAULT_IN_NONPAGED_AREA) |
| Arg1 | 0xffff9509fc998000 |
| Arg2 | 0x0000000000000000 (read) |
| Arg3 | nt!_chkstk+0x19b6 |
| Arg4 | 0x0000000000000002 (kernel) |
| Minidump | C:\Windows\Minidump\070826-8984-01.dmp |
| Horário | 08/07/2026 01:54:45 |

## Binary Provenance

| Atributo | Buildado | Deployado |
|---|---|---|
| SHA256 | `AF0FE5B5...` | `40719B21...` |
| Tamanho | 456.192 bytes | 463.336 bytes |
| Timestamp | 01:52:50 | 01:54:01 |
| **MATCH** | | **0** |

## Por que INVÁLIDO

O binário que causou o crash NÃO é o mesmo que foi buildado a partir do fonte.
Sem MATCH=1, é impossível atribuir o crash ao código fonte atual.
Qualquer análise de dump é contaminada pelo binário incorreto.

## Lição Aprendida

O deploy guard NÃO estava implementado. O script `prepare_appex_driver_for_runtime.ps1`
não limpava o .sys antigo e não tinha verificação SHA256 pós-cópia que impedisse
o serviço de ser criado com binário corrompido.

**Correção**: BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1 implementa HARDSTOP pré-IOCTL
que verifica SHA256 do binário deployado contra o manifest antes de qualquer operação.
