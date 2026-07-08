# BOOTFAST-appexhyper-official-clean-runtime-results

## Integration 1 (2026-07-08 19:08-19:10)

**Driver:** `appexhyper.sys` (12.800 B build, 19.920 B deploy)
**SHA256 (build):** `feb1970e05f63c3a7711d5f312337f91f1029fd586741558747c20eca0a06449`

| Ciclo | Create | Start | BUILD_IDENTITY | PING 1-3 | Stop | Delete | Dumps |
|-------|--------|-------|---------------|----------|------|--------|-------|
| 1 | OK | OK | PASS | 3/3 | OK | OK | 0 |
| 2 | OK | OK | PASS | 3/3 | OK | OK | 0 |
| 3 | OK | OK | PASS | 3/3 | OK | OK | 0 |

## Integration Extended 1 (2026-07-08 19:11-19:20)

**Driver:** `appexhyper.sys` (14.336 B build, 21.456 B deploy)
**SHA256 (pre-sign):** `e7d0179afa0def204c32f60d32aec2e78bcaed45c7e8789af40cc72dc31272a0`
**SHA256 (deploy):** `662FFBDF3154BF0C6DF5A2689416C347C0418B8952EB86D16A5C5EDC6AC3934E`

### Ciclos

| Ciclo | Create | Start | IOCTL | Stop | Delete | Dumps |
|-------|--------|-------|-------|------|--------|-------|
| 1 | OK | OK | 71/71 | OK | OK | 0 |
| 2 | OK | OK | 71/71 | OK | OK | 0 |
| 3 | OK | OK | 71/71 | OK | OK | 0 |

### IOCTL Results (per cycle)

| IOCTL | Code | Tests | Result |
|-------|------|-------|--------|
| BUILD_IDENTITY | 0x900 | 9 | PASS |
| PING (x3) | 0x901 | 15 | PASS |
| GET_VERSION | 0x902 | 10 | PASS |
| GET_STATUS | 0x906 | 11 | PASS |
| GET_SAFETY_FLAGS | 0x907 | 14 | PASS |
| GET_BUILD_INFO | 0x908 | 12 | PASS |

### Estado Final

| Item | Resultado |
|------|-----------|
| Serviço APPEXHyper | 1060 (removido) |
| C:\APPEXTest\appexhyper.sys | .LAST-PASS-EXTENDED1-CYCLE3 |
| Minidumps | 5 (inalterado) |
| MEMORY.DMP | Não |
| Driver legado | Intocado |
| VMX executado | Não |
| Runtime executado | Não |
