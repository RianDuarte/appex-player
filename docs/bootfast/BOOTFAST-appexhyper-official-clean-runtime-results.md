# BOOTFAST-appexhyper-official-clean-runtime-results

**Data:** 2026-07-08 19:08-19:10 UTC-3
**Driver:** `appexhyper.sys` (oficial clean, 12.800 bytes build, 19.920 deploy)
**SHA256 (build):** `feb1970e05f63c3a7711d5f312337f91f1029fd586741558747c20eca0a06449`
**SHA256 (deploy):** `1EB08789ABDCD3A7FDD5A22789019E8B02383C6861EF5484B6FDDF69C7D0B6EC`
**Selo:** TestSigning ON, Secure Boot OFF, HVCI 0

## Ciclos

| Ciclo | Create | Start | BUILD_IDENTITY | PING 1 | PING 2 | PING 3 | Stop | Delete | Dumps |
|-------|--------|-------|---------------|--------|--------|--------|------|--------|-------|
| 1 | OK | OK | PASS | C=1 | C=2 | C=3 | OK | OK | 0 |
| 2 | OK | OK | PASS | C=1 | C=2 | C=3 | OK | OK | 0 |
| 3 | OK | OK | PASS | C=1 | C=2 | C=3 | OK | OK | 0 |

## BUILD_IDENTITY (0x900)

| Campo | Valor |
|-------|-------|
| Size | 308 |
| Version | 1 |
| Magic | 0x48435041 ('HCPA') |
| RuntimeAllowed | 0 |
| FinalHardBlock | 1 |
| DriverName | `APPEXHyper` |
| PhaseName | `BOOTFAST-CORE-CLEAN-INTEGRATION1` |

## PING (0x901)

| Call | Counter | PingOk | RuntimeAllowed | FinalHardBlock |
|------|---------|--------|----------------|----------------|
| 1 | 1 | 1 | 0 | 1 |
| 2 | 2 | 1 | 0 | 1 |
| 3 | 3 | 1 | 0 | 1 |

## Estado Final

| Item | Resultado |
|------|-----------|
| Serviço APPEXHyper | 1060 (removido) |
| C:\APPEXTest\appexhyper.sys | .LAST-PASS-OFFICIAL-CLEAN-CYCLE3 |
| Minidumps | 5 (inalterado) |
| MEMORY.DMP | Não |
| Driver legado | Intocado |
