# Fase 4.3 — VMCS Controls Mínimos (sem VMLAUNCH)

## Objetivo

Configurar e validar os VMCS control fields mínimos exigidos pelo
hardware Intel VMX, sem executar VMLAUNCH, sem configurar host/guest
state completo, e sem implementar EPT.

## O que foi implementado

### 1. `AppexAdjustVmxControls` (driver.c)

Helper que ajusta um valor de controle desejado de acordo com as
máscaras allow0/allow1 do MSR correspondente:

```c
allowed1 = MsrValue & 0xFFFFFFFF;           // bits que podem ser 1
allowed0 = (MsrValue >> 32) & 0xFFFFFFFF;   // bits que podem ser 0
mustBe1 = (~allowed0) & 0xFFFFFFFF;          // bits que DEVEM ser 1
adjusted = (desired | mustBe1) & allowed1;
```

### 2. `AppexVmcsSetupControls` (driver.c)

Escreve todos os 6 campos de controle no VMCS e lê de volta:

| Campo | VMCS Encoding | MSR de ajuste |
|-------|---------------|---------------|
| `PinBasedCtls` | `0x00004000` | `IA32_VMX_PINBASED_CTLS` (0x481) |
| `CpuBasedCtls` | `0x00004002` | `IA32_VMX_PROCBASED_CTLS` (0x482) |
| `CpuBasedCtls2` | `0x00004004` | `IA32_VMX_PROCBASED_CTLS2` (0x48B) |
| `ExitCtls` | `0x0000400C` | `IA32_VMX_EXIT_CTLS` (0x483) |
| `EntryCtls` | `0x00004012` | `IA32_VMX_ENTRY_CTLS` (0x484) |
| `LinkPointer` | `0x00002800` | (fixo: 0xFFFFFFFFFFFFFFFF) |

### 3. `AppexGetVmcsControls` (driver.c)

Lê os 6 campos de controle do VMCS via VMREAD e retorna os valores
atuais. Não modifica o VMCS.

### 4. IOCTLs

| IOCTL | Código | Descrição |
|-------|--------|-----------|
| `IOCTL_APPEX_VMCS_SETUP_CONTROLS` | 0x81A | Input: valores desejados. Output: ajustados + escritos + lidos |
| `IOCTL_APPEX_GET_VMCS_CONTROLS` | 0x81B | Output: valores atuais lidos do VMCS |

### 5. Teste (Test 11 em appexhyper_test.cpp)

```
ForceCleanup → VMXON → VMCS_LOAD → SETUP_CONTROLS → GET_CONTROLS → VMCS_UNLOAD → VMXOFF
```

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `driver/appexhyper/inc/appexhyper.h` | IOCTLs 0x81A/0x81B, struct `APPEX_VMCS_CONTROLS` |
| `driver/appexhyper/driver.c` | `AppexAdjustVmxControls`, `AppexVmcsSetupControls`, `AppexGetVmcsControls`, forward decls, dispatch cases |
| `tests/native-backend/appexhyper_test.cpp` | Test 11 (VMCS controls), IOCTL defines, struct, helpers |
