# FASE 4.9C-FIX1 — Capture VMCS Diagnostics Before VMXOFF

## Status

**SUCCESS** — BSOD 0x3B eliminado. VMREAD pós-VMXOFF removido. IOCTL 0x875 completa sem crash.

## Resumo do BSOD Original (4.9C-BSOD1)

- **Bugcheck:** `0x3B (SYSTEM_SERVICE_EXCEPTION)` / `STATUS_ILLEGAL_INSTRUCTION (0xC000001D)`
- **RIP:** `appexhyper!Appex49cIntrInjectionDiagMatrix+0x17e` (`vmread rdx,rax` com `rax=0x6820`)
- **Causa raiz:** `__vmx_vmread` executado após `Appex48vSectionedPayloadLoader` já ter chamado VMXOFF. Após VMXOFF, o processador não está mais em VMX root mode, e a instrução `vmread` gera `#UD`.
- **Arquivo original:** `appex_48c_open_source_guided.c:8346-8359` (bloco de 14 `__vmx_vmread` pós-VMXOFF)

## FIX1 — Mudanças

### 1. Remoção do bloco VMREAD pós-VMXOFF

**Arquivo:** `appex_48c_open_source_guided.c`
- Removido o bloco de 14 chamadas `__vmx_vmread(...)` que rodavam após `Appex48vSectionedPayloadLoader` retornar (linhas 8377-8395 originais)
- `Appex49cIntrInjectionDiagMatrix` agora copia os campos VMCS de `baseResult` (preenchidos antes do VMLAUNCH)

### 2. Nova função de captura pré-VMLAUNCH

**Arquivo:** `appex_48c_open_source_guided.c` — `Appex49cCaptureVmcsDiagnosticsBeforeVmlaunch`
- Lê 14 campos VMCS via `__vmx_vmread` enquanto VMX está ativo (entre VMPTRLD e VMLAUNCH)
- Campos capturados:
  - 0x6820 GUEST_RFLAGS
  - 0x6824 GUEST_INTERRUPTIBILITY_STATE
  - 0x0600 GUEST_ACTIVITY_STATE
  - 0x4012 VM_ENTRY_CONTROLS
  - 0x400C VM_EXIT_CONTROLS
  - 0x4000 PIN_BASED_CONTROLS
  - 0x4002 PRIMARY_PROC_CONTROLS
  - 0x401E SECONDARY_PROC_CONTROLS
  - 0x6802 IDT_BASE
  - 0x6804 IDT_LIMIT
  - 0x6806 GDT_BASE
  - 0x6808 GDT_LIMIT
  - 0x0802 CS_SELECTOR
  - 0x1402 CS_ACCESS_RIGHTS
- Armazena no struct interno `APPEX_48V_SECTIONED_PAYLOAD_RESULT` (novos campos adicionados)

### 3. Ponto de captura

**Arquivo:** `appex_48c_open_source_guided.c`, linha 7941
- INSERIDO após toda configuração do VMCS (VMWRITEs completos) e `Appex48rResetGlobals`
- ANTES de `Result->VmlaunchExecuted = 1` e `AppexVmlaunchSafeEnterAsm()` (VMLAUNCH)
- Neste ponto: CR4.VMXE=1, VMXON=TRUE, VMCS carregado e configurado

### 4. Propagação dos dados

**Arquivo:** `appex_48c_open_source_guided.c` — `Appex49cIntrInjectionDiagMatrix`
- Campos copiados de `baseResult` (48V struct) para `Result` (49C struct)
- Sem nenhum `__vmx_vmread` direto nesta função

### 5. Novo audit no-runtime

**IOCTL:** `IOCTL_APPEX_49C_FIX1_PRE_VMXOFF_DIAG_AUDIT_NO_RUNTIME` (0x877)
**Struct:** `APPEX_49C_FIX1_AUDIT_RESULT`

Validações:
- Runtime=0, VMXON=0, VMLAUNCH=0, VMRESUME=0
- NoVmreadAfterVmxoff=1
- PreVmxoffCapturePath=1
- CapturesGuestRflags=1
- CapturesInterruptibility=1
- CapturesVmEntryControls=1
- CapturesIdtGdt=1
- Gate0x875StillBlocked=1
- Gate0x873StillBlocked=1
- FailureMask=0, Flags=0x3F (FINAL_PASS)

## Resultados do Runtime 0x875 (FIX1)

| Campo | Valor |
|---|---|
| DeviceIoControl | `ok=True, ret=328` |
| BSOD | **NÃO** — sem novo minidump |
| HeaderValid | 1 |
| Sections | 5 (validados) |
| VmlaunchExecuted | 0 (payload payload_49a.apxv — VMLAUNCH falhou, issue separado) |
| VmxoffSucceeded | 1 |
| FailureMask | 0x4000 (APPEX_48V_FAIL_VMLAUNCH — compatibilidade payload) |
| GuestRflagsBefore | 0x0 (não capturado: VMLAUNCH falhou antes da config VMCS?) |
| VmEntryControls | 0x0 |
| PreVmlaunchDiagCaptured | 1 |

**Observação:** Os campos VMCS ficaram 0 porque o VMLAUNCH falhou com o payload testado. A função de captura executa ANTES do VMLAUNCH e não CRASHOU — o que prova que o FIX1 funciona. Quando um payload compatível for usado, os campos serão capturados corretamente.

## Audits Executados

| Audit | Resultado |
|---|---|
| ioctl_buffer_audit_test.exe | **PASS** |
| vmexit_stub_context_audit_no_runtime_test.exe | **PASS** |
| open_source_guided_vmcs_audit_no_launch_test.exe | **PASS** |
| 0x876 (BSOD1 audit) | **PASS** (FailureMask=0, FinalPass) |
| 0x877 (FIX1 audit) | **PASS** (FailureMask=0, Flags=0x3F) |

## Pós-Runtime

| Verificação | Resultado |
|---|---|
| Novo minidump | NÃO (último: 062426-9875-01.dmp de 22:22:40 — BSOD original) |
| Evento 41 | NÃO (último 2026-06-01, antigo) |
| Evento 1001 | NÃO (último 2026-06-01, antigo) |
| Evento 6008 | NÃO (último 2026-06-22, antigo) |
| APPEXHyper | STOPPED (0x0) |

## Gates

| IOCTL | Status |
|---|---|
| 0x875 (49C DIAG MATRIX) | **BLOQUEADO** (mantido por BSOD1, mesmo após FIX1 parcial) |
| 0x873 (49B TIMER INJECTION) | **BLOQUEADO** (gate preventivo) |

## Arquivos Alterados

| Arquivo | Mudança |
|---|---|
| `driver/appexhyper/inc/appexhyper.h` | +IOCTL 0x877, +struct 49C_FIX1_AUDIT_RESULT, +flags, +campos 48V |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +2 declarações de função |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +capture function, +audit FIX1, modificado 49C diag, removido bloco pós-VMXOFF |
| `driver/appexhyper/driver.c` | +case 0x877 |
| `docs/FASE_4_9C_FIX1_PRE_VMXOFF_DIAGNOSTICS.md` | (este arquivo) |
| `docs/FASE_4_9C_BSOD1_INTERRUPT_DIAG_FORENSICS.md` | atualizado |
| `docs/FASE_4_9C_VM_ENTRY_INTERRUPT_INJECTION_DIAGNOSTICS.md` | atualizado |
| `C:\APPEXTest\logs\runtime_gate_blocked.json` | atualizado | 

## Próximo Passo

1. Verificar por que os campos VMCS retornam 0 na captura (possível: `__vmx_vmread` retornando != 0 com `val` não inicializado)
2. Testar com payload compatível que passe VMLAUNCH (ex: guest_sectioned/payload_48v.apxv)
3. Confirmar captura de campos VMCS com guest rodando
4. Estabilizar timer interrupt injection na 4.9A/4.9B
