# BOOTFAST-5E-Safe-Retry3-Plan

## Pré-requisitos Obrigatórios

Antes de qualquer retry do IOCTL 0x903 (VMCS_ALLOC), TODOS os seguintes
devem estar VERIFICADOS:

### 1. Deploy Hardstop — BOOTFAST-5E-DEPLOY-GUARD-HARDSTOP1
- [ ] `prepare_appex_driver_for_runtime.ps1` executado com sucesso
- [ ] `appex_runtime_manifest.json` gerado com MATCH=1
- [ ] SHA256 do .sys buildado == SHA256 do .sys deployado
- [ ] Tamanho do .sys buildado == tamanho do .sys deployado

### 2. Stack Guard — BOOTFAST-5E-STACK-AND-LEGACY-GUARD1
- [ ] AppexDeviceControl confirmado como thin dispatch
- [ ] handlers pesados extraídos para funções separadas
- [ ] Nenhuma struct > 512 bytes no stack inline do dispatch
- [ ] Nenhum alloca/_alloca

### 3. Legacy Guard — BOOTFAST-5E-STACK-AND-LEGACY-GUARD1
- [ ] 0x8F2 bloqueado no dispatch (sem entrada em handler pesado)
- [ ] 0x8F4 bloqueado no dispatch
- [ ] 0x8F3 não existe (removido)
- [ ] 0x8F5 não existe (removido)
- [ ] 5.4 runtime loop continua hardblocked
- [ ] `test_appex_legacy_runtime_guard_offline.exe` PASS

### 4. Verificação de Serviço
- [ ] `sc.exe qc APPEXHyper` retorna 1060 (serviço não existe)
- [ ] Serviço será criado com `sc.exe create APPEXHyper binPath=C:\APPEXTest\appexhyper.sys`
- [ ] BINARY_PATH_NAME verificado após criação

### 5. IOCTL 0x904 (Build Identity)
- [ ] IOCTL 0x904 responde com o PhaseName esperado
- [ ] `RuntimeAllowed == 0` (não habilitado antes do enable explícito)
- [ ] `FinalHardBlock == 1`

### 6. Teste 5E Atualizado
- [ ] `test_appex_5e_vmcs_alloc_runtime.exe` executa `VerifyBinaryHardstop()`
- [ ] Guard testa manifest SHA256 contra arquivo real
- [ ] Guard testa BINARY_PATH_NAME do serviço

## Sequência de Retry

```
1. Build driver
2. prepare_appex_driver_for_runtime.ps1  (gera manifest)
3. verify_appex_runtime_binary.ps1       (verifica)
4. sc.exe create APPEXHyper ...
5. sc.exe start APPEXHyper
6. test_appex_5e_vmcs_alloc_runtime.exe --blocked-first
7. test_appex_5e_vmcs_alloc_runtime.exe --enabled-once
```

## Se Falhar

Se qualquer pré-requisito falhar:
- NÃO chamar IOCTL 0x904
- NÃO chamar IOCTL 0x903
- NÃO carregar driver
- NÃO criar serviço
- Analisar causa específica
- Subir nova fase de guard se necessário
