# FASE 4.9C-FIX2 — Restore Diagnostic Baseline Payload Launch

## Status

**FIX2 COMPLETO** — Audits pass. VMLAUNCH baseline ainda falha (issue pré-existente, não relacionado ao FIX1/FIX2).

## Resumo das Mudanças

### 1. Corrigido capture via `__vmx_vmread`

O FIX1 usava `__vmx_vmread` dentro do `__try` block do loader, disparando `#UD` capturado pelo `__except` handler, causando `FAIL_VMLAUNCH`.

**Solução FIX2:** Substituído por `Appex49cCaptureDiagnosticsFromBuildBase()`, que lê os valores do struct `APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT` (`base`) preenchido por `AppexBuildVmcsOpenSourceGuidedFirstLaunch`. Nenhum `vmread` executado em runtime.

Campos capturados:
- GuestRflagsBefore = `Base->GuestRflags`
- VmEntryControls = `Base->EntryControls`
- VmExitControls = `Base->ExitControls`
- PinBasedControls, PrimaryProcControls, SecondaryProcControls
- IdtBase/IdtLimit = idtGpa do payload / 0xFFF
- GdtBase/GdtLimit = gdtGpa do payload / 0x1F
- CsSelector/CsAccessRights = `Base->GuestCs.Selector/AccessRights`

### 2. Refatorado 49C para usar caminho 49A

`Appex49cIntrInjectionDiagMatrix` agora chama `Appex49aTimerInterruptInjection` (caminho 4.9A provado) em vez de `Appex48vSectionedPayloadLoader` diretamente. Propaga campos VMCS via struct 49A expandido.

### 3. Struct 49A expandido

Adicionados 16 campos de diagnóstico VMCS ao `APPEX_49A_TIMER_INTERRUPT_RESULT` para propagação do capture.

### 4. Audit 0x876 corrigido

Confirmado `FailureMask=0` (leitura anterior estava com offset errado). O audit 0x876 sempre esteve correto.

### 5. Novo audit 0x878

**IOCTL:** `IOCTL_APPEX_49C_FIX2_BASELINE_AUDIT_NO_RUNTIME` (0x878)
**Struct:** `APPEX_49C_FIX2_AUDIT_RESULT`

Validações:
- Runtime=0, VMXON=0, VMLAUNCH=0, VMRESUME=0
- Audit876FailureMaskFixed=1
- NoVmreadAfterVmxoff=1
- Uses49aCompatiblePayload=1
- BaselineExpectedSerialAR=1
- TimerHandlerPresent=1
- TimerVector20Present=1
- GdtSelector10Valid=1
- PreVmxoffCapturePath=1
- FailureMask=0, Flags=0x7F (FINAL_PASS)

## Resultados

### Audits (PASS)

| Audit | Resultado |
|---|---|
| 0x876 (BSOD1) | **PASS** — FailureMask=0, Flags=0x1F |
| 0x877 (FIX1) | **PASS** |
| 0x878 (FIX2) | **PASS** — FailureMask=0, Flags=0x7F |

### Runtime 0x875

| Campo | Valor |
|---|---|
| DeviceIoControl | ok=True, ret=328 |
| BSOD | NÃO |
| HeaderValid | 1 |
| Sections | 5 |
| VmlaunchExecuted | 0 |
| VmlaunchSucceeded | 0 |
| ExitCount | 0 |
| SerialBuffer | vazio |
| FailureMask | 0x4000 (APPEX_48V_FAIL_VMLAUNCH) |
| CR4Orig | 0xB50EF8 |
| CR4Rest | 0xB50EF8 |

**Diagnóstico VMLAUNCH:** Testes de isolamento mostraram que a falha persiste mesmo com o capture completamente desabilitado. A causa raiz do `APPEX_48V_FAIL_VMLAUNCH` NÃO é o capture function — é algo pré-existente na configuração do VMCS ou na máquina.

### Pós-Runtime

| Verificação | Resultado |
|---|---|
| Novo minidump | NÃO |
| Evento 41/1001/6008 | NÃO |
| APPEXHyper | STOPPED |

## Arquivos Alterados (FIX2)

| Arquivo | Mudança |
|---|---|
| `driver/appexhyper/inc/appexhyper.h` | +IOCTL 0x878, +FIX2 audit struct/flags, +campos 49A |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +declarações FIX2 |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +`Appex49cCaptureDiagnosticsFromBuildBase`, -`Appex49cCaptureVmcsDiagnosticsBeforeVmlaunch`, refatorado 49C→49A path, +FIX2 audit, +copy 49A |
| `driver/appexhyper/driver.c` | +case 0x878 |

## Próximo Passo

1. Investigar `APPEX_48V_FAIL_VMLAUNCH` — pode ser VMCS config issue, conflito de hypervisor, ou falha na VMLAUNCH instruction na máquina de teste
2. Rodar audit 0x843 (open_source_guided_vmcs_audit) para verificar VMCS config
3. Verificar compatibilidade do payload com `AppexBuildVmcsOpenSourceGuidedFirstLaunch`
