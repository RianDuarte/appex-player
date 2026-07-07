# BOOTFAST-4-OSS-ENGINE-GRAFT-SPLIT1 — Prepare Clean Safe-Only Commit Scope

## Resumo

Separação do working tree em escopo seguro (OSS scaffold + adapter + docs) removendo todo runtime 3C 1HLT quebrado.

## Arquivos no escopo seguro

### Scaffold OSS
- `driver/appexhyper/appex_vmx_engine.c` — adapter engine scaffold (68 linhas, zero VMX)
- `driver/appexhyper/inc/appex_vmx_engine.h` — header do adapter engine (42 linhas)

### Teste offline do adapter
- `tests/native-backend/test_appex_vmx_engine_selection_offline.cpp` — teste offline (159 linhas)

### Third-party scaffold
- `third_party/hyperplatform/LICENSE`
- `third_party/hyperplatform/README_APPEX_IMPORT.md`
- `third_party/hyperplatform/SOURCE_INFO.md`

### Docs de decisão/roadmap/quarentena
- `docs/bootfast/BOOTFAST-3C-runtime2-freeze-containment.md`
- `docs/bootfast/BOOTFAST-4-legacy-vmx-core-freeze.md`
- `docs/bootfast/BOOTFAST-4-oss-engine-selection.md`
- `docs/bootfast/BOOTFAST-4-hyperplatform-pure-build-plan.md`
- `docs/bootfast/BOOTFAST-4-oss-graft-roadmap.md`
- `docs/bootfast/BOOTFAST-4-oss-engine-graft-close1.md`

### Arquivos misturados (limpos para safe commit)
- `driver/appexhyper/build_driver.bat` — adicionado `appex_vmx_engine.c`, removido `appex_bootfast_3c_runtime_1hlt.c`
- `driver/appexhyper/driver.c` — adicionado `#include "inc/appex_vmx_engine.h"` + `AppexVmxEngineInitializeOffline()`, removido include e dispatch do runtime 1HLT
- `driver/appexhyper/inc/appexhyper.h` — removido `IOCTL_APPEX_BOOTFAST_3C_RUNTIME_1HLT (0x8F5)`

## Arquivos excluídos do commit

### Runtime 3C 1HLT (movidos para docs/quarantine como .txt)
- `docs/quarantine/appex_bootfast_3c_runtime_1hlt.c.txt` (ex- `driver/appexhyper/appex_bootfast_3c_runtime_1hlt.c`)
- `docs/quarantine/appex_bootfast_3c_runtime_1hlt.h.txt` (ex- `driver/appexhyper/inc/appex_bootfast_3c_runtime_1hlt.h`)
- `docs/quarantine/appex_bootfast_3c_runtime_1hlt_result.h.txt` (ex- `driver/appexhyper/inc/appex_bootfast_3c_runtime_1hlt_result.h`)
- `docs/quarantine/test_bootfast3c_runtime_1hlt.cpp.txt` (ex- `tests/native-backend/test_bootfast3c_runtime_1hlt.cpp`)

## Diff build_driver.bat

Adicionado:
- Compilação de `appex_vmx_engine.c`
- Move de `appex_vmx_engine.obj`
- Link de `appex_vmx_engine.obj`

Removido:
- Compilação de `appex_bootfast_3c_runtime_1hlt.c`
- Move de `appex_bootfast_3c_runtime_1hlt.obj`
- Link de `appex_bootfast_3c_runtime_1hlt.obj`

## Diff driver.c

Adicionado:
- `#include "inc/appex_vmx_engine.h"`
- `AppexVmxEngineInitializeOffline()` em DriverEntry

Removido:
- `#include "inc/appex_bootfast_3c_runtime_1hlt.h"` (comentado)
- Case `IOCTL_APPEX_BOOTFAST_3C_RUNTIME_1HLT` inteiro

## Diff appexhyper.h

Removido:
- `#define IOCTL_APPEX_BOOTFAST_3C_RUNTIME_1HLT CTL_CODE(..., 0x8F5, ...)`

## Grep final

- `0x8F5|Runtime1Hlt|runtime_1hlt|g_Bootfast3cAllowRuntime1Hlt|g_Bootfast3cHardBlockRuntime1Hlt`: **zero** ocorrências ativas (apenas comentários REMOVED)
- `__vmx_vmlaunch|__vmx_vmresume|__vmx_vmread` em safe files: **zero**
- `0x8F3|VmcsReadback|AppexBootfast3b2RunVmcsWriteReadbackOnce`: apenas `VmcsReadbackSucceededCount` legacy (pre-existente, fora do escopo)

## Build offline

`build_driver.bat`: PASS (warnings apenas, sem erros)
`appexhyper.sys` gerado: 498.176 bytes

## Teste offline adapter

`test_appex_vmx_engine_selection_offline.exe --full`: **PASS**
- STATUS: selected=3 (HyperPlatform), blocked=1, present=1, runtime=0
- LEGACY_BLOCKED: api=1, status=1
- OSS_SELECTED: 3
- SOURCE_AUDIT: source=OK, header=OK

## Decisão de commit

**NÃO** fazer commit automático. Aguardar autorização.

## Relatório final

| Item | Status |
|------|--------|
| Status final | PASS |
| Branch | `safety/5.4-redesign-baseline` |
| HEAD | `51d5d70` |
| Working tree inicial | 3 modified + 12 untracked |
| Working tree final | 3 modified + 10 untracked (runtime removido) |
| Arquivos seguros para commit | 3 modified + 8 untracked (engine, test, docs, third_party) |
| Arquivos excluídos do commit | 4 runtime 1HLT (movidos para quarantine) |
| build_driver.bat seguro | sim |
| driver.c seguro | sim |
| appexhyper.h seguro | sim |
| 0x8F5 removido | sim |
| runtime_1hlt removido do escopo | sim |
| appex_vmx_engine sem VMX instruction | sim (zero) |
| 0x8F3/readback ativo voltou | não (legacy pre-existente) |
| Build offline OK | sim |
| Teste offline adapter PASS | sim |
| Driver carregado | não |
| Runtime executado | não |
| Novo freeze/BSOD/minidump | não |
| Doc split criado | sim |
| Decisão de commit | NÃO, aguardar autorização |
