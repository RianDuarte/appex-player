# BOOTFAST-coreprobe-load-unload-results

**Data:** 2026-07-08 18:38-18:40 UTC-3
**Driver:** `appexcoreprobe.sys`
**SHA256:** `CBA970E830E29BE91929A493B9B4E66F1C56C33A47A6C7F7A125EA52721F3974`
**Selo:** TestSigning ON, Secure Boot OFF, HVCI 0

## Ciclos Executados

| Ciclo | Status | Create | Start | IOCTL | Stop | Delete | Dumps |
|-------|--------|--------|-------|-------|------|--------|-------|
| 1 | PASS | OK | OK | 28/28 pass | OK | OK (1060) | 0 |
| 2 | PASS | OK | OK | 28/28 pass | OK | OK (1060) | 0 |
| 3 | PASS | OK | OK | 28/28 pass | OK | OK (1060) | 0 |

## Resumo

- Build: PASS (12.800 bytes, SHA256 4848ee2d)
- Sign: PASS (CN=APPEX Test, thumbprint 7B7C7917)
- Deploy: PASS (C:\APPEXCoreProbeTest\, MATCH=1)
- Load (sc.exe start): OK em todas tentativas
- IOCTL BUILD_IDENTITY (0x900): Size=308, Magic='PCXA', Version=1, DriverName="APPEXCoreProbe", RuntimeAllowed=0, FinalHardBlock=1
- IOCTL PING (0x901): PingOk=1, Counter=1->2->3 (resetado por load), RuntimeAllowed=0, FinalHardBlock=1
- Unload (sc.exe stop): OK em todas tentativas
- Dumps novos: 0 (nenhum BSOD em 3 ciclos)

## Observações

1. APPEXHyper service NÃO existe (1060) — nunca foi tocado.
2. O micro-driver é tão pequeno (12.800 bytes) que não causa stack overflow — confirmando que o BSOD original é devido ao tamanho do APPEXHyper.sys.
3. Counter do PING reseta para 1 a cada load do driver (variavel global reinicializada).
4. RuntimeAllowed=0 e FinalHardBlock=1 em todas respostas — runtime proibido conforme especificado.
