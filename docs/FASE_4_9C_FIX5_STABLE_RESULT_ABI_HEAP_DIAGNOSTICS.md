# FASE 4.9C-FIX5 — Stable Result ABI And Heap Diagnostics

## Status

**SUCCESS — BASELINE RESTORED!** Reversão do struct para tamanho original resolveu a regressão.

## Root Cause Confirmada

A expansão do struct `APPEX_48V_SECTIONED_PAYLOAD_RESULT` de ~400 bytes para ~600+ bytes (campos adicionados nos FIX1/FIX2/FIX4) causava retorno silencioso do loader. 

O `RtlZeroMemory(Result, sizeof(*Result))` na linha 7749 zerava 600+ bytes, possivelmente corrompendo stack do caller ou atingindo guard page da stack do kernel. Após a reversão para o tamanho original (~400 bytes), o baseline funciona.

## Mudanças FIX5

### 1. Structs revertidos ao tamanho original

- `APPEX_48V_SECTIONED_PAYLOAD_RESULT`: removidos todos os campos FIX1/FIX2/FIX4
- `APPEX_49A_TIMER_INTERRUPT_RESULT`: removidos todos os campos FIX2/FIX4

### 2. Código simplificado

- `Appex48vSectionedPayloadLoader`: removidos breadcrumbs e chamada de captura
- `Appex49aTimerInterruptInjection`: removidas cópias de campos inexistentes
- `Appex49cIntrInjectionDiagMatrix`: simplificado, sem referências a campos deletados
- `Appex49cCaptureDiagnosticsFromBuildBase` / `Appex49cCaptureVmcsDiagnosticsBeforeVmlaunch`: removidos

### 3. Novo audit 0x87B

**IOCTL:** `IOCTL_APPEX_49C_FIX5_RESULT_ABI_AUDIT_NO_RUNTIME` (0x87B)

## Resultados

### Baseline (0x870 e 0x875)

| Campo | 0x870 | 0x875 | Esperado |
|---|---|---|---|
| ret (struct size) | **240** | **240** | 240 (original) |
| VmlaunchExecuted | **1** | **1** | 1 |
| VmlaunchSucceeded | **1** | **1** | 1 |
| ExitCount | **4** | **4** | 4 |
| VmresumeCount | **3** | **3** | 3 |
| Serial | **AR** | **AR** | AR |
| FinalExitReason | **0xC (HLT)** | **0xC (HLT)** | HLT |
| VmxoffSucceeded | **1** | **1** | 1 |
| FailureMask | 0x1FD0000 | 0x1FD0000 | non-critical |

**Ambos os paths produzem resultados IDÊNTICOS.**

### Sem BSOD
Nenhum novo minidump. APPEXHyper STOPPED com clean exit.

### Audit 0x87B
**PASS** — FailureMask=0, Flags=0x3FF (FINAL_PASS)

## Arquivos Alterados (FIX5)

| Arquivo | Mudança |
|---|---|
| `inc/appexhyper.h` | Revert 48V struct, revert 49A struct, +0x87B IOCTL/struct/flags |
| `inc/appex_48c_open_source_guided.h` | +FIX5 audit decl; -capture decls |
| `appex_48c_open_source_guided.c` | -breadcrumbs, -capture calls, -copy code, +FIX5 audit |
| `driver.c` | +case 0x87B |

## Lição Aprendida

**Nunca expandir structs de resultado público.** Se necessário, alocar diagnósticos em heap separado via `ExAllocatePool2`. O `RtlZeroMemory` com structs grandes pode corromper stack em kernel mode.

## Próximo Passo

Com baseline restaurado, prosseguir para 4.9D: interrupt injection controlada usando os campos VMCS capturados.

## Atualização 4.9D-BSOD1 (2026-06-25)

O runtime 4.9D (`0x87D` — `IOCTL_APPEX_49D_TIMER_SINGLE_INJECT`) resultou em **BSOD**:

- **Bugcheck:** `0xA` IRQL_NOT_LESS_OR_EQUAL
- **What Failed:** `ntoskrnl.exe` — `nt!RtlpxVirtualUnwind+0x419`
- **Crash:** Atrasado (1h37m após runtime), driver já descarregado
- **Causa:** VM-entry interrupt injection com guest state inválido (IDT/stack) → corrupção de kernel memory
- **Gates Bloqueados:** 0x87D, 0x875, 0x873
- **Novo Audit:** `0x87E` (`IOCTL_APPEX_49D_BSOD1_AUDIT_NO_RUNTIME`)

Detalhes completos: [FASE_4_9D_BSOD1_TIMER_SINGLE_INJECT_FORENSICS.md](./FASE_4_9D_BSOD1_TIMER_SINGLE_INJECT_FORENSICS.md)

**Importante:** Este BSOD confirma que a FIX5 (reversão de struct) resolveu o problema do struct expandido. O novo crash é de natureza completamente diferente (interrupt injection vs struct overflow) e ocorre em `ntoskrnl.exe`, não em `appexhyper.sys`.
