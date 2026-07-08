# BOOTFAST-CORE-microdriver-probe1

| Field | Value |
|-------|-------|
| Fase | BOOTFAST-CORE-MICRODRIVER-PROBE1 |
| Objetivo | Criar e validar driver mínimo isolado APPEXCoreProbe |
| Driver | `appexcoreprobe.sys` |
| Serviço | `APPEXCoreProbe` |
| IOCTLs | 0x900 (BUILD_IDENTITY), 0x901 (PING) |
| Runtime | Proibido |
| VMX | Proibido |
| HyperPlatform | Proibido |

## Motivo

O driver APPEXHyper principal causa BSOD `PAGE_FAULT_IN_NONPAGED_AREA` (0x50) em `_chkstk` chamado de `appexhyper+0x5f3b`. A hipótese é que o driver principal é grande demais, mesmo com `AppexDeviceControl` thin wrapper.

Para isolar o problema, este micro-driver contém APENAS:
- DriverEntry
- DriverUnload
- IRP_MJ_CREATE / IRP_MJ_CLOSE
- IRP_MJ_DEVICE_CONTROL com IOCTL_BUILD_IDENTITY e IOCTL_PING
- Zero runtime, zero VMX, zero HyperPlatform, zero APPEXHyper legacy

## Isolamento

- Driver separado em `driver/appexcoreprobe/`
- Não inclui nenhum arquivo do APPEXHyper principal
- Nomes próprios de device (`\Device\APPEXCoreProbe`) e symlink (`\DosDevices\APPEXCoreProbe`)
- Serviço próprio (`APPEXCoreProbe`)
- Build/sign/deploy/load/unload independentes

## Proibições

- Não modificar APPEXHyper principal
- Não carregar appexhyper.sys
- Não chamar IOCTLs proibidos (0x903, 0x905, 0x8F2-0x8F5)
- Não executar VMX

## Resultados

### Fase 1 — Build
| Item | Valor |
|------|-------|
| Arquivo | `x64\Release\appexcoreprobe.sys` |
| Tamanho | 12.800 bytes |
| SHA256 | `4848ee2d0fe31a83e75ba60dddbf2d9455095ff64b1de48db9fd0107d06736d7` |
| Erros compilação | 0 (2 fixados: pointer typedefs, IoStatusBlock removido) |
| Erros link | 0 (1 fixado: RtlStringCbPrintfA → RtlStringCbCopyA) |

### Fase 2 — Signing
| Item | Valor |
|------|-------|
| Certificado | `CN=APPEX Test` |
| Thumbprint | `7B7C79171D245A27B2BB69E2AFE1E5C890B3BDF1` |
| Algoritmo | SHA256 |
| Timestamp | DigiCert SHA256 RSA4096 Timestamp Responder |
| /kp verify | OK (exit code 0) |
| /pa verify | FAIL (esperado — certificado auto-assinado) |

### Fase 3 — Deploy
| Item | Valor |
|------|-------|
| Destino | `C:\APPEXCoreProbeTest\` |
| SHA256 MATCH | 1 (build ↔ deploy) |
| Tamanho copiado | 19.920 bytes |

### Fase 4 — Verify
| Item | Valor |
|------|-------|
| SHA256 MATCH | 1 |
| Signature | VALID |
| APPEXHyper | Ausente (1060) — não tocado |

### Fase 5 — Teste User-Mode Compilado
| Item | Valor |
|------|-------|
| test_appex_coreprobe_ping.exe | 150.528 bytes |
| test_appex_coreprobe_offline_safety.exe | 147.456 bytes |

### Fase 6/7 — Runtime Probe (3 ciclos)
| Ciclo | Create | Start | IOCTL (84/84) | Stop | Delete | Dumps |
|-------|--------|-------|---------------|------|--------|-------|
| 1 | OK | OK | 28/28 passed | OK | OK (1060) | 0 |
| 2 | OK | OK | 28/28 passed | OK | OK (1060) | 0 |
| 3 | OK | OK | 28/28 passed | OK | OK (1060) | 0 |

**IOCTL BUILD_IDENTITY:**
- Size: 308 bytes
- Version: 1
- Magic: 0x50435841 ('PCXA')
- DriverName: `APPEXCoreProbe`
- PhaseName: `BOOTFAST-CORE-MICRODRIVER-PROBE1`
- BuildId: `Jul  8 2026 18:35:59`
- RuntimeAllowed: 0
- FinalHardBlock: 1

**IOCTL PING:**
- PingOk: 1 em todas chamadas
- Counter: incrementa 1→2→3 a cada ciclo (resetado em cada load)
- Magic: 0x50435841 ('PCXA')
- RuntimeAllowed: 0, FinalHardBlock: 1

### Observações

1. O micridriver `appexcoreprobe.sys` (12.800 bytes) carrega, opera e descarrega sem BSOD — prova que o ambiente de teste (TestSigning, certificados, sc.exe, DeviceIoControl) funciona corretamente.
2. O BSOD do driver principal (`PAGE_FAULT_IN_NONPAGED_AREA` em `_chkstk`) é isolado ao APPEXHyper e não ao ambiente.
3. Nenhum dump novo foi gerado durante os 3 ciclos.
4. APPEXHyper nunca foi tocado — serviço ausente (1060) antes e depois.

## Status Final

**PASS** — Micro-driver APPEXCoreProbe validado com sucesso em todas as fases:
build, sign, deploy, verify, load, IOCTL (2 comandos), unload, x3 ciclos, 0 BSODs.
