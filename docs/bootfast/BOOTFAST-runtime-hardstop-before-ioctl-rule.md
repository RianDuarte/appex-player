# BOOTFAST Runtime Hardstop Before IOCTL Rule

## Regra Absoluta

**TODO** teste user-mode que chama IOCTLs de runtime (VMXON, VMCS, VMLAUNCH, etc.)
DEVE verificar a integridade do binário do driver ANTES de chamar QUALQUER IOCTL.

## Sequência Obrigatória

```
[HARDSTOP GUARD] -> [IOCTL 0x904 BUILD_IDENTITY] -> [IOCTL runtime]
```

O HARDSTOP GUARD verifica:
1. Manifest `C:\APPEXTest\appex_runtime_manifest.json` existe.
2. SHA256 do `C:\APPEXTest\appexhyper.sys` real bate com o CopiedSha256 do manifest.
3. Tamanho do .sys real bate com CopiedSize do manifest.
4. Se o serviço APPEXHyper existir, BINARY_PATH_NAME aponta para `C:\APPEXTest\appexhyper.sys`.

## O que o HARDSTOP impede

- IOCTL 0x904 (BUILD_IDENTITY) se hash/path mismatch.
- IOCTL 0x903 (VMCS_ALLOC) se hash/path mismatch.
- Qualquer IOCTL runtime com binário não verificado.
- Carregamento de driver com SHA256 desconhecido.

## O HARDSTOP NÃO substitui

- O IOCTL 0x904 BUILD_IDENTITY (que valida fase de build e gates internos).
- As verificações de gate/kill-switch dentro do driver.

## Implementação

- `test_appex_5e_vmcs_alloc_runtime.cpp`: `VerifyBinaryHardstop()` na linha 1 de `Run()`.
- `verify_appex_runtime_binary.ps1`: script autônomo para verificação pré-teste.
- `prepare_appex_driver_for_runtime.ps1`: gera manifest no deploy.

## Comportamento em Falha

- Imprime `BINARY_MISMATCH_HARDSTOP`.
- Retorna exit code != 0.
- Não chama IOCTL algum.
- Não carrega driver.
