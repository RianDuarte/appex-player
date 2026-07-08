# BOOTFAST-appexhyper-clean-load-unload-results

**Data:** 2026-07-08 19:01-19:03 UTC-3
**Driver:** `appexhyper_clean.sys`
**SHA256 (build):** `453824f234537a62e9298a241e1556275be39f800c588af5966aeb1ca7ff7b04`
**SHA256 (deploy):** `4ADA12B191EAB741BCEFBC159D251F3745EDABD598C10C641766626C82E0139D`
**Selo:** TestSigning ON, Secure Boot OFF, HVCI 0

## Ciclos Executados

| Ciclo | Create | Start | BUILD_IDENTITY | PING 1 | PING 2 | PING 3 | Stop | Delete | Dumps |
|-------|--------|-------|---------------|--------|--------|--------|------|--------|-------|
| 1 | OK | OK | PASS (28/28) | Counter=1 | Counter=2 | Counter=3 | OK | OK (1060) | 0 |
| 2 | OK | OK | PASS (28/28) | Counter=1 | Counter=2 | Counter=3 | OK | OK (1060) | 0 |
| 3 | OK | OK | PASS (28/28) | Counter=1 | Counter=2 | Counter=3 | OK | OK (1060) | 0 |

## BUILD_IDENTITY (0x900)

| Campo | Valor |
|-------|-------|
| Size | 308 |
| Version | 1 |
| Magic | 0x48435041 ('HCPA') |
| RuntimeAllowed | 0 |
| FinalHardBlock | 1 |
| DriverName | `APPEXHyperClean` |
| PhaseName | `BOOTFAST-CORE-CLEAN-SCAFFOLD1` |
| BuildId | `Jul  8 2026 19:01:31` |

## PING (0x901)

| Campo | Valor |
|-------|-------|
| Size | 32 |
| Version | 1 |
| Magic | 0x48435041 ('HCPA') |
| PingOk | 1 |
| RuntimeAllowed | 0 |
| FinalHardBlock | 1 |
| Counter | 1, 2, 3 (reseta por load) |

## Estado Final

| Item | Resultado |
|------|-----------|
| Serviço APPEXHyperClean | 1060 (removido) |
| C:\APPEXHyperCleanTest\.sys | Renomeado para .LAST-PASS-CYCLE3 |
| Minidumps | 5 (inalterado) |
| MEMORY.DMP | Não |
| APPEXHyper principal | 1060 (não tocado) |
