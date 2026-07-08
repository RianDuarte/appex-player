# BOOTFAST-CORE-MINIMAL-STABLE1

**Estado:** BLOCKED (reboot pendente) → PRONTO PARA RETOMADA  
**Branch:** `safety/5.4-redesign-baseline`  
**HEAD:** `a1cb733 BOOTFAST-CORE-BUILD-DISPATCH-FIX1`  
**Data:** 08/07/2026  

---

## Objetivo

Provar que o core mínimo do driver APPEXHyper consegue:
1. Buildar
2. Deploy com hardstop (hash verification)
3. Criar serviço
4. Carregar
5. Responder IOCTLs seguros (0x904 + PING)
6. Unload
7. Cleanup
8. Não gerar BSOD

## Estado atual

| Etapa | Status |
|-------|--------|
| Build reproduzível | **PASS** — 560.640 bytes, SHA256 verificado |
| Deploy MATCH=1 | **PASS** |
| Verify VERIFIED=1 | **PASS** |
| Service BINARY_PATH_NAME | **PASS** — `\??\C:\APPEXTest\appexhyper.sys` |
| sc.exe start APPEXHyper | **BLOCKED** — erro 577 (test signing precisa reboot) |
| IOCTL 0x904 | Não executado (service não iniciou) |
| IOCTL PING (0x800) | Não executado (service não iniciou) |
| Unload + cleanup | **PASS** (pré-reboot cleanup) |

## O que foi feito

1. **Build** — `build_driver.bat` executado com sucesso, 0 erros
2. **Deploy** — `prepare_appex_driver_for_runtime.ps1` + `verify_appex_runtime_binary.ps1` ambos PASS
3. **Service** — `sc.exe create` com `BINARY_PATH_NAME = \??\C:\APPEXTest\appexhyper.sys` OK
4. **Start** — `sc.exe start` falhou com erro 577 (driver não assinado, test signing não ativo)
5. **Test signing** — `bcdedit /set testsigning on` executado com sucesso, mas reboot necessário
6. **Cleanup** — serviço deletado, C:\APPEXTest limpo

## Retomada pós-reboot

Após reboot:
1. `bcdedit /enum` para confirmar `testsigning Yes`
2. Executar `build_driver.bat`
3. Executar `prepare_appex_driver_for_runtime.ps1`
4. Executar `verify_appex_runtime_binary.ps1`
5. `sc.exe create APPEXHyper binPath= "\??\C:\APPEXTest\appexhyper.sys" type= kernel`
6. `sc.exe start APPEXHyper`
7. Executar `test_appex_core_minimal_stable_runtime.exe` (IOCTL 0x904 + PING)
8. `sc.exe stop APPEXHyper` + `sc.exe delete APPEXHyper`
9. Limpar C:\APPEXTest
10. Repetir no máximo 3 ciclos

## Script de retomada automática

`C:\APPEXTest\_resume_core_minimal_stable1.ps1` executa todos os passos automaticamente após reboot.

## Bloqueios confirmados

- 0x903 → `STATUS_NOT_SUPPORTED`
- 0x905 → `STATUS_NOT_SUPPORTED`
- 0x8F2 → `STATUS_NOT_SUPPORTED`
- 0x8F4 → `STATUS_NOT_SUPPORTED`
- 0x8F3 → ausente
- 0x8F5 → ausente
- Runtime → congelado (`g_51iEnableLinuxRuntime=0`, etc.)
