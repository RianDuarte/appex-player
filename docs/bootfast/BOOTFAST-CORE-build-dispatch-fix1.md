# BOOTFAST-CORE-BUILD-DISPATCH-FIX1

**Estado:** PASS  
**Branch:** `safety/5.4-redesign-baseline`  
**HEAD:** `5366750 BOOTFAST-CORE-DISPATCH-SPLIT1`  
**Data:** 08/07/2026  

---

## Problema

O commit `BOOTFAST-CORE-DISPATCH-SPLIT1` dividiu o `AppexDeviceControl` em um dispatch layer thin (`appex_ioctl_dispatch.c`), mas o **build estava quebrado**:

1. `build_driver.bat` não compilava `appex_ioctl_dispatch.c`
2. `appex_ioctl_dispatch.obj` não estava no link
3. `appex_bootfast_3c_minimal_vmcs.obj` duplicado no link (LNK4042)
4. `appex_5e2_vmcs_alloc.obj` stale referenciando `AppexCompleteDeviceControl` (agora `static`) causando LNK2019
5. O `.sys` testado era **STALE** — de build anterior que funcionava, não continha o dispatch split

## Descoberta crítica

`appex_ioctl_dispatch.c` **não é compilado separadamente**. Ele é `#include`d no final de `driver.c` (linha 12050):

```c
// driver.c:12050
#include "appex_ioctl_dispatch.c"
```

Isso significa que todo o código do dispatch split é compilado como PARTE de `driver.c`, tendo acesso a todas as funções `static` definidas anteriormente no arquivo. Tentar compilar `appex_ioctl_dispatch.c` separadamente causa LNK2019 porque as funções que ele referencia são `static` em `driver.c`.

## O que foi corrigido

### `build_driver.bat`

1. **Step [0/4]** adicionado: limpeza de objetos stale antes do build
   - Remove `build\*.obj`, `build\appexhyper.sys/pdb/map`
   - Remove `x64\Release\*.obj`, `x64\Release\appexhyper.sys/pdb/map`

2. **Compilação**: `appex_ioctl_dispatch.c` **NÃO** é compilado separadamente (é `#include`d em `driver.c`)

3. **Link**: 
   - Duplicata de `appex_bootfast_3c_minimal_vmcs.obj` removida
   - `appex_ioctl_dispatch.obj` removido (não existe como .obj separado)
   - Sem LNK4042, sem LNK2019, sem LNK1120

4. **Título**: atualizado para `BOOTFAST-CORE-BUILD-DISPATCH-FIX1`

### `driver.c`

- Comentário no forward declaration atualizado para documentar que o dispatch é `#include`d

## Resultado do build

| Item | Valor |
|------|-------|
| Path | `build\appexhyper.sys` |
| Tamanho | 560.640 bytes |
| SHA256 | `D5E1538C1FCAEE749E44A526961DD2726EC75E0B7721012D611D8CD7EF0B7E37` |
| Timestamp | 08/07/2026 14:14:44 |
| Erros | 0 |
| LNK4042 | 0 |
| LNK2019/LNK1120 | 0 |

## Estado atual

- `AppexDeviceControl` → **thin wrapper** (~20 linhas)
- `AppexDispatchIoctl` → **switch** em `appex_ioctl_dispatch.c` (`#include`d)
- 0x903 → **STATUS_NOT_SUPPORTED** (default do switch)
- 0x905 → **STATUS_NOT_SUPPORTED** (default do switch)
- 0x8F2 → **STATUS_NOT_SUPPORTED** (default do switch)
- 0x8F4 → **STATUS_NOT_SUPPORTED** (default do switch)
- 0x8F3/0x8F5 → **removidos** (não existem defines)
- Nenhum runtime executado
- Nenhum driver carregado
- Nenhum serviço criado

## Arquivos modificados

- `driver/appexhyper/build_driver.bat` — cleanup, removido compile/link do dispatch separado, removida duplicata
- `driver/appexhyper/driver.c` — comentário atualizado

## Testes offline

| Teste | Resultado |
|-------|-----------|
| `test_appex_core_dispatch_split_offline` | 12/12 PASS |
| `test_appex_build_link_sanity_offline` | 9/9 PASS |
| `test_appex_ioctl_inventory_offline` | 13/13 PASS |
| `test_appex_5e2_vmcs_alloc_offline` | PASS |
| `test_appex_5e_current_runtime_blocked_offline` | PASS |
| `test_appex_stack_guard_offline` | 18/18 PASS |
| `test_appex_legacy_runtime_guard_offline` | 30/30 PASS |

## Próxima recomendação

1. Verificar o .sys com `dumpbin` para confirmar símbolos (opcional)
2. Load test offline (sc create + start + IOCTL PING + stop + delete) — APENAS SE AUTORIZADO
3. Reativar IOCTLs seguros incrementalmente
