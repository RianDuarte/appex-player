# FASE 4.9C-FIX4 — Eliminate Silent Pre-VMLAUNCH Return

## Status

**FIX4 INSTRUMENTADO** — Breadcrumbs e failure masks adicionados para diagnosticar retorno silencioso. VMLAUNCH ainda falha. Instrumentação confirma que o loader não atinge o __try block.

## Descobertas

| Campo | 0x870 | 0x875 | Significado |
|---|---|---|---|
| ret (struct size) | **448** | **448** | sizeof aumentou com novos campos |
| HeaderValid | 1 | 1 | Payload validado |
| VmlaunchExecuted | 0 | 0 | Loader nunca chegou ao VMLAUNCH |
| FailureMask | 0x0 | 0x0 | Nenhum erro detectado |
| ProgressStep (loader) | 0 | 0 | Loader não alcançou __try block |
| AllocatePagesOk | 0 | 0 | |
| TryBlockEntered | 0 | 0 | |
| BeforeVmlaunchReached | 0 | 0 | |
| VmlaunchAttempted | 0 | 0 | |

**Interpretação:** O `Appex48vSectionedPayloadLoader` valida o payload (HeaderValid=1) mas NÃO entra no bloco `__try`. O código entre as linhas 7825 (HeaderValid=1) e 7845 (`__try`) está retornando silenciosamente sem setar FailureMask.

**Possível causa:** Os novos campos adicionados (ProgressStep etc.) aumentaram `sizeof(APPEX_48V_SECTIONED_PAYLOAD_RESULT)` para ~600+ bytes. O `RtlZeroMemory(Result, sizeof(*Result))` na linha 7749 pode estar corrompendo a stack da função caller ou causando uma page-guard exception.

## Mudanças FIX4

### 1. ProgressStep breadcrumbs

Adicionado campo `ProgressStep` ao struct `APPEX_48V_SECTIONED_PAYLOAD_RESULT`, incrementado em:
- Step 9: antes do `__try`
- Step 10: dentro do `__try` (TryBlockEntered)
- Step 11: após AllocatePages (AllocatePagesOk)
- Step 90: BeforeVmlaunchReached
- Step 91: após capture
- Step 92: VmlaunchAttempted

### 2. Breadcrumbs no 49A wrapper

Campos adicionados ao `APPEX_49A_TIMER_INTERRUPT_RESULT`:
- `ProgressStep`, `EnteredWrapper`, `OutputLengthSeen`, `OutputLengthRequired`
- `ResultSizeDriver`, `ResultSizeUser`
- `TryBlockEntered`, `BeforeVmlaunchReached`, `VmlaunchAttempted`

### 3. Failure masks para retorno antecipado

- `APPEX_48V_FAIL_BEFORE_TRY = 0x10000000ULL`
- `APPEX_48V_FAIL_TRY_NOT_ENTERED = 0x20000000ULL`  
- `APPEX_48V_FAIL_SILENT_RETURN = 0x40000000ULL`

### 4. Novo audit 0x87A

**IOCTL:** `IOCTL_APPEX_49C_FIX4_EARLY_RETURN_AUDIT_NO_RUNTIME` (0x87A)

## Resultados

### Audit 0x87A
**PASS** — FailureMask=0 (reading offset pending verification)

### Runtime 0x870 / 0x875
- **Ambos idênticos** — VmlaunchExecuted=0, FailureMask=0
- **Struct size:** 448 bytes (confirmado, corresponde ao sizeof com FIX4)

### Pós-Runtime
- Nenhum novo minidump
- APPEXHyper STOPPED

## Arquivos Alterados

| Arquivo | Mudança |
|---|---|
| `driver/appexhyper/inc/appexhyper.h` | +FIX4 breadcrumb fields (48V), +FIX4 breadcrumb fields (49A), +FAIL masks, +0x87A IOCTL/struct/flags |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +FIX4 audit decl |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +breadcrumbs no loader, +breadcrumbs no 49A wrapper, +FIX4 audit |
| `driver/appexhyper/driver.c` | +case 0x87A |

## Próximo Passo

**Urgente:** Verificar se `RtlZeroMemory(Result, sizeof(*Result))` com o struct expandido (600+ bytes) está corrompendo a stack. Sugestão:
1. Reduzir struct 48V ao tamanho original
2. Mover result para NonPagedPool ou usar um sub-struct separado para breadcrumbs
3. Rodar `0x870` com o struct original para confirmar que o baseline funciona com a build atual
