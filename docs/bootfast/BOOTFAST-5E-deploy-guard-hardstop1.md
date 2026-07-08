# BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1

**Status**: ACTIVE

**Motivação**: BOOTFAST-5E-SAFE-RETRY2 crashou com PAGE_FAULT_IN_NONPAGED_AREA (0x50),
mas o resultado foi INVALIDADO porque o SHA256 do binário deployado não batia com o
SHA256 do binário buildado.

## Regra Absoluta

Nenhum IOCTL runtime (incluindo 0x904 e 0x903) pode ser chamado sem que o SHA256 do
binário deployado seja verificado contra o manifest gerado no deploy.

## Pipeline de Deploy Verificado

1. **prepare_appex_driver_for_runtime.ps1** (scripts/bootfast/):
   - Remove qualquer C:\APPEXTest\appexhyper.sys antigo antes de copiar.
   - Copia o .sys recém-buildado.
   - Calcula SHA256 do source e do target.
   - **HARDSTOP**: se mismatch, deleta o target e retorna exit code != 0.
   - Se match, escreve `appex_runtime_manifest.json` com todos os campos.

2. **verify_appex_runtime_binary.ps1** (scripts/bootfast/):
   - Lê o manifest.
   - Calcula SHA256 atual do .sys.
   - Compara com o manifest.
   - Verifica BINARY_PATH_NAME do serviço.
   - Se qualquer mismatch, retorna exit code != 0.

3. **test_appex_5e_vmcs_alloc_runtime.cpp** (tests/native-backend/):
   - Antes de qualquer IOCTL (0x904, 0x903), chama `VerifyBinaryHardstop()`.
   - `VerifyBinaryHardstop()` lê o manifest, calcula SHA256 do .sys, compara.
   - Se mismatch, aborta com `BINARY_MISMATCH_HARDSTOP` e exit code != 0.
   - Não confia apenas no IOCTL 0x904 para validar identidade.

## Manifest Schema (appex_runtime_manifest.json)

```json
{
  "SchemaVersion": 1,
  "BuildSysPath": "C:\\...\\appexhyper.sys",
  "BuildSize": 456192,
  "BuildSha256": "AF0FE5B55A...",
  "CopiedSysPath": "C:\\APPEXTest\\appexhyper.sys",
  "CopiedSize": 456192,
  "CopiedSha256": "AF0FE5B55A...",
  "Timestamp": "2026-07-08 01:53:05",
  "GitHead": "e5658fd",
  "ExpectedPhase": "BOOTFAST-5E-BUILD-ID-PROVENANCE1",
  "MATCH": 1
}
```

## Gatilhos de HARDSTOP

- Manifest ausente.
- SHA256 mismatch entre manifest e .sys real.
- Size mismatch.
- BINARY_PATH_NAME do serviço não aponta para C:\APPEXTest\appexhyper.sys.
- MATCH != 1 no manifest.

## Comportamento em HARDSTOP

- NÃO carregar driver.
- NÃO criar serviço.
- NÃO chamar IOCTL 0x904.
- NÃO chamar IOCTL 0x903.
- NÃO tentar retry.
- NÃO avançar para 5F.
- NÃO fazer commit automático.
