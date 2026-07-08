# BOOTFAST-dispatch-split-build-verification

**Verificação de que o dispatch split está ativo no build**

---

## Arquitetura do dispatch split

```
AppexDeviceControl (driver.c)
  → thin wrapper: extrai parâmetros, valida SystemBuffer
  → chama AppexDispatchIoctl(...)
  → completa IRP

AppexDispatchIoctl (appex_ioctl_dispatch.c, #include'd em driver.c:12050)
  → switch(ioctlCode)
  → cada case chama Handle_*() (funções static em appex_ioctl_dispatch.c)
  → ou retorna STATUS_NOT_SUPPORTED (default)
```

O `#include` no final de `driver.c` permite que `appex_ioctl_dispatch.c` acesse todas as funções `static` definidas em `driver.c`.

## Por que appex_ioctl_dispatch.c está incluso via `#include` e não como .obj separado

O arquivo `appex_ioctl_dispatch.c` declara as funções handler como `extern`:
```c
extern NTSTATUS AppexGetBufferedOutput(PIRP Irp, ...);
extern NTSTATUS AppexVmxOn(APPEX_DEVICE_EXTENSION* DevExt);
extern NTSTATUS AppexHandle50bSafeRuntime(PIRP Irp, ...);
// ... ~200 extern declarations
```

Porém, TODAS essas funções são definidas como `static` em `driver.c`. Se `appex_ioctl_dispatch.c` fosse compilado separadamente:
- O compilador geraria um `.obj` com referências externas não resolvidas
- O linker falharia com LNK2019 para cada função `static` referenciada

A solução correta (já implementada no código original) é `#include` `appex_ioctl_dispatch.c` no final de `driver.c`, fazendo com que todo o código seja um único translation unit. Desta forma, as funções `static` de `driver.c` são diretamente acessíveis.

## Estado atual dos IOCTLs críticos

| IOCTL | Código | Status | Como |
|-------|--------|--------|------|
| PING | 0x800 | SAFE | Handler dedicado em appex_ioctl_dispatch.c |
| BUILD_IDENTITY | 0x904 | SAFE | Handler dedicado em appex_ioctl_dispatch.c |
| GET_VERSION | 0x801 | SAFE | Handler dedicado |
| GET_CAPABILITIES | 0x802 | SAFE | Handler dedicado |
| VMXON | 0x810 | RUNTIME (VMX) | Handler dedicado |
| VMXOFF | 0x811 | RUNTIME (VMX) | Handler dedicado |
| BOOTFAST_3A | 0x8F0 | SAFE (minimal VMX) | Handler dedicado |
| 5E VMCS ALLOC | 0x903 | FAIL-BLOCKED | Default → STATUS_NOT_SUPPORTED |
| 5E2 VMCS ALLOC | 0x905 | HARD-BLOCKED | Default → STATUS_NOT_SUPPORTED |
| 3B2 VMLAUNCH | 0x8F2 | HARD-BLOCKED | Default → STATUS_NOT_SUPPORTED |
| 3C PREFLIGHT | 0x8F4 | HARD-BLOCKED | Default → STATUS_NOT_SUPPORTED |
| 3x RUNTIME | 0x8F3 | AUSENTE | Removido do código |
| 3C RUNTIME2 | 0x8F5 | AUSENTE | Removido do código |

## Verificação do build

### 1. build_driver.bat
```bash
grep "appex_ioctl_dispatch.c" build_driver.bat
# Resultado: APENAS em comentários, NÃO em linha cl.exe
```

### 2. driver.c #include
```bash
grep '#include "appex_ioctl_dispatch.c"' driver.c
# Resultado: driver.c:12050:#include "appex_ioctl_dispatch.c"
```

### 3. AppexDeviceControl thin
```bash
# A função AppexDeviceControl tem <1000 caracteres entre { }
# Confirmado por teste offline
```

### 4. Link sem duplicatas
```bash
grep "appex_bootfast_3c_minimal_vmcs.obj" build_driver.bat | wc -l
# Resultado: 1 (apenas uma ocorrência no link)
```

## Testes offline

7 testes offline validam a arquitetura:

| Teste | O que valida |
|-------|-------------|
| `test_appex_core_dispatch_split_offline` | #include existe, forward declaration, AppexDeviceControl thin, link sem duplicatas |
| `test_appex_build_link_sanity_offline` | build script sem compilação separada, sem duplicatas, .sys existe |
| `test_appex_ioctl_inventory_offline` | IOCTLs definidos/bloqueados/ausentes, switch + default case |
| `test_appex_5e2_vmcs_alloc_offline` | 0x905 bloqueado, design heap-context, VA/PA separados |
| `test_appex_5e_current_runtime_blocked_offline` | 0x903 bloqueado, 0x8F2/0x8F4 hard-blocked |
| `test_appex_stack_guard_offline` | _chkstk thresholds, handlers extraídos, sem alloca |
| `test_appex_legacy_runtime_guard_offline` | Legacy gates bloqueados, handlers não chamados |

## Recomendação

Para verificar que o dispatch split está ativo no binário (sem carregar o driver):

```bash
# Usar dumpbin para verificar símbolos
dumpbin /SYMBOLS build\appexhyper.sys | findstr AppexDispatchIoctl
dumpbin /SYMBOLS build\appexhyper.sys | findstr AppexDeviceControl
```

`AppexDispatchIoctl` deve existir como símbolo.
`AppexDeviceControl` deve ser pequeno (poucas instruções).
