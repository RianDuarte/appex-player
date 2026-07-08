# BOOTFAST-5E-Safe-Retry3

**Status**: BLOCKED — Build failure (SDK/WDK environment issue)

## Resumo

SAFE-RETRY3 tentou executar o runtime 5E (IOCTL 0x903) com todas as proteções:
deploy hardstop, stack guard, legacy guard. Porém o build do driver falhou
devido a problema de ambiente (SDK/WDK).

## Pré-requisitos Verificados

| # | Verificação | Status |
|---|---|---|
| 1 | Deploy hardstop implementado | PASS |
| 2 | Manifest SHA256 schema | PASS |
| 3 | Hash .sys buildado == hash .sys copiado | **N/A** (build falhou) |
| 4 | Service BINARY_PATH_NAME aponta para C:\APPEXTest | N/A |
| 5 | verify_appex_runtime_binary.ps1 | N/A |
| 6 | Test user-mode com hardstop | Compilado (OK) |
| 7 | IOCTL 0x904 BUILD_IDENTITY | N/A |
| 8 | Stack guard/legacy guard preservados | PASS (código fonte) |
| 9 | 0x8F2/0x8F4 hard-blocked | PASS (código fonte) |
| 10 | 0x8F3/0x8F5 sem handler | PASS |

## Causa do Bloqueio

- O driver `appexhyper.sys` foi deletado durante a contenção inicial.
- MSBuild não consegue relink devido a problema de tracking (tlog).
- Tentativa de link manual revelou 81 símbolos externos não resolvidos —
  múltiplos arquivos fonte adicionais não compilados.
- SDK `10.0.26100.0` não possui bibliotecas kernel mode `km` instaladas.
- SDK `10.0.28000.0` tem as libs, mas MSBuild não aceita como target.

## Solução Recomendada

1. Abrir o projeto `appexhyper.vcxproj` no Visual Studio IDE.
2. Alterar `WindowsTargetPlatformVersion` para `10.0.22621.0` (que é a versão
   estável mais recente com suporte WDK) OU instalar o WDK correto para 10.0.26100.0.
3. Fazer build limpo (Rebuild) no IDE.
4. Executar `prepare_appex_driver_for_runtime.ps1`.
5. Executar `verify_appex_runtime_binary.ps1`.
6. Prosseguir com SAFE-RETRY3 manualmente.

## Observações

- O teste `test_appex_5e_vmcs_alloc_runtime.exe` foi compilado com sucesso
  (167.424 bytes, inclui `VerifyBinaryHardstop()`).
- Todos os guards (deploy, stack, legacy) estão no código fonte.
- A única pendência é produzir um .sys com hash verificável.
