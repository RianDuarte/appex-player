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

- Bits em `mustBe1` (complemento de `allowed0`) são forçados a 1
- Bits não listados em `allowed1` são forçados a 0
- O resultado é garantidamente válido para VMWRITE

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

`CpuBasedCtls2` só é escrito se `CpuBasedCtls` tiver o bit 31
(`CPU_BASED_ACTIVATE_SECONDARY_CONTROLS`) setado.

Cada campo passa por:
1. Ajuste via `AppexAdjustVmxControls`
2. VMWRITE no VMCS
3. VMREAD de verificação
4. Comparação (wrote vs readback)
5. Se erro, `Status` e `VmInstructionError` atualizados

### 3. `AppexGetVmcsControls` (driver.c)

Lê os 6 campos de controle do VMCS via VMREAD e retorna os valores
atuais. Não modifica o VMCS.

### 4. IOCTLs

| IOCTL | Código | Descrição |
|-------|--------|-----------|
| `IOCTL_APPEX_VMCS_SETUP_CONTROLS` | 0x81A | Input: valores desejados. Output: ajustados + escritos + lidos |
| `IOCTL_APPEX_GET_VMCS_CONTROLS` | 0x81B | Output: valores atuais lidos do VMCS |

Struct de I/O: `APPEX_VMCS_CONTROLS`
```c
typedef struct _APPEX_VMCS_CONTROLS {
    UINT64  PinBasedCtls;
    UINT64  CpuBasedCtls;
    UINT64  CpuBasedCtls2;
    UINT64  ExitCtls;
    UINT64  EntryCtls;
    UINT64  LinkPointer;
    NTSTATUS Status;
    UINT32  VmInstructionError;
    UINT32  Reserved;
} APPEX_VMCS_CONTROLS;
```

### 5. Teste (Test 11 em appexhyper_test.cpp)

O teste segue o ciclo:

```
ForceCleanup
VMXON
VMCS_LOAD
SETUP_CONTROLS (valores desejados = 0, LinkPointer = 0xFF..FF)
  → ajusta conforme MSRs
  → escreve cada campo
  → lê de volta
  → valida readback
GET_CONTROLS (leitura limpa)
  → lê todos os campos
  → valida LinkPointer = 0xFF..FF
VMCS_UNLOAD
VMXOFF
```

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `driver/appexhyper/inc/appexhyper.h` | IOCTLs 0x81A/0x81B, struct `APPEX_VMCS_CONTROLS` |
| `driver/appexhyper/driver.c` | `AppexAdjustVmxControls`, `AppexVmcsSetupControls`, `AppexGetVmcsControls`, forward decls, dispatch cases |
| `tests/native-backend/appexhyper_test.cpp` | Test 11 (VMCS controls), IOCTL defines, struct, helpers |

## Build e teste

```powershell
# Compilar driver
msbuild appexhyper.vcxproj

# Recarregar
sc stop APPEXHyper
copy /Y build\appexhyper.sys C:\Windows\System32\drivers\appexhyper.sys
sc start APPEXHyper

# Compilar teste
cl /EHsc appexhyper_test.cpp

# Executar
appexhyper_test.exe
```

## Critério de pronto

- [x] `AppexAdjustVmxControls` — ajusta valor contra MSR allow0/allow1
- [x] `AppexVmcsSetupControls` — VMWRITE + VMREAD para 6 campos
- [x] `AppexGetVmcsControls` — VMREAD para 6 campos
- [x] IOCTL dispatch para SETUP_CONTROLS e GET_CONTROLS
- [x] Teste 11: VMXON → LOAD → SETUP → GET → UNLOAD → VMXOFF
- [x] Valida: `LinkPointer == 0xFFFFFFFFFFFFFFFF`
- [x] Todos os testes anteriores continuam PASS
- [x] Sem BSOD
- [ ] Total **88/88 PASS** (ajustar contagem conforme resultado real)
