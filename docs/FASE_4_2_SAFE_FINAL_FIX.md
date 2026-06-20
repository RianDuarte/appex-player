# Fase 4.2 Safe — Final Fix: Second VMCS_LOAD + READ_FIELD

## Diagnóstico

Após as correções anteriores (VMCS_UNLOAD affinity, READ_FIELD SystemBuffer,
VMCS_LOAD scan-all-processors), o teste em hardware real ainda reportava:

1. **Segundo VMCS_LOAD (9.7)**: `0xC00000A3 — STATUS_DEVICE_NOT_READY`
2. **READ_FIELD**: `Field=0x0, Readback=0x0`
3. **Segundo VMCS_UNLOAD**: falhou porque o LOAD falhou (`0xC0000225`)

## Causa Raiz

### Second VMCS_LOAD

O primeiro ciclo (LOAD → UNLOAD) funcionava, mas o segundo LOAD não
encontrava `VmxOn == TRUE` em nenhum processador.

`AppexVmcsUnload` **não** modificava `VmxOn` — apenas limpava os campos
`VmcsLoaded`, `VmcsAllocation`, `VmcsRegion`, `VmcsRegionPa`. A função
já preservava corretamente o estado VMXON.

Duas hipóteses para a falha persistente:

1. **Build incompleto**: o driver `.sys` carregado não continha a correção
   do scan-all-processors em `AppexVmcsLoad` (a correção foi aplicada após
   o último rebuild do usuário).

2. **Race condition latente**: em sistemas multi-core, a thread podia migrar
   entre o scan e o `KeSetSystemAffinityThreadEx`, embora ambos estejam sob
   o mesmo lock.

### READ_FIELD Field=0x0

O handler `IOCTL_APPEX_VMCS_READ_FIELD` usava `RtlZeroMemory` no SystemBuffer
antes de processar, apagando o campo `Field` enviado pelo user-mode.

## Correções aplicadas (driver)

### 1. `AppexVmcsLoad` — scan all processors for VmxOn

**Antes:** `procNum = KeGetCurrentProcessorNumber()` — só verificava o CPU
atual. Se a thread migrasse após VMXON, o CPU atual não teria VmxOn.

**Depois:** scan de `VmxState[0..MAX]` procurando `VmxOn == TRUE`. Se
encontrado, `targetProc` é o CPU com VMXON ativo. Bind affinity para
esse CPU, executa VMCLEAR/VMPTRLD lá.

```c
for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
    if (DevExt->VmxState[i].VmxOn) {
        targetProc = i;
        break;
    }
}
if (targetProc >= APPEX_MAX_PROCESSORS) {
    return STATUS_DEVICE_NOT_READY;  // NENHUM VMXON ativo
}
```

### 2. `IOCTL_APPEX_VMCS_READ_FIELD` handler — preservar Field

**Antes:**
```c
RtlZeroMemory(outputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
// Field = 0 → lê campo VMCS errado
```

**Depois:**
```c
RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
// Field = 0x2800 preservado → lê VMCS_LINK_PTR corretamente
```

### 3. DbgPrint adicionados

- `AppexVmcsLoad`: loga resultado do scan — qual CPU tem VmxOn, ou
  "scanned N CPUs" se nenhum encontrado
- `AppexVmcsUnload`: loga `VmxOn=YES/NO` após unload bem-sucedido
  (confirmando que VMXON foi preservado)

## Correções aplicadas (teste)

### Test 9.7 — Diagnostics antes do segundo VMCS_LOAD

Adicionado bloco de diagnóstico antes do segundo ciclo que imprime:

- `GET_VMX_STATE`: `VMX: YES/NO, Proc: N, PA: 0x..., Err: 0x...`
- `GET_VMCS_STATE`: `VMCS: YES/NO, Proc: N, PA: 0x..., Err: 0x...`

Se o segundo `VMCS_LOAD` retornar `STATUS_DEVICE_NOT_READY`, o teste
imprime `"no processor with VmxOn found"`.

### Test 10.3 — Init explícito do READ_FIELD

```c
readReq.Field = VMCS_LINK_POINTER;  // 0x2800
readReq.Value = 0;
readReq.Readback = 0;
readReq.Status = 0;
readReq.VmInstructionError = 0;
```

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `driver/appexhyper/driver.c` | `AppexVmcsLoad`: scan all procs for VmxOn; `IOCTL_APPEX_VMCS_READ_FIELD`: RtlZeroMemory → RtlCopyMemory; DbgPrint adicionados |
| `tests/native-backend/appexhyper_test.cpp` | Test 9.7: diagnostics antes do segundo LOAD; Test 10.3: init explícito + per-field printf |

## Instruções de build e teste

```powershell
# 1. Compilar driver
msbuild appexhyper.vcxproj

# 2. Parar driver antigo, copiar novo, iniciar
sc stop APPEXHyper
copy /Y appexhyper.sys C:\Windows\System32\drivers\appexhyper.sys
sc start APPEXHyper

# 3. Compilar teste
cl /EHsc appexhyper_test.cpp

# 4. Executar (Admin)
appexhyper_test.exe
```

## Critério de pronto

- [ ] `VMXON for VMCS test [PASS]`
- [ ] `GET_VMCS_STATE (before LOAD) = OFF [PASS]`
- [ ] `First VMCS_LOAD = STATUS_SUCCESS [PASS]`
- [ ] `GET_VMCS_STATE (after LOAD) = ON [PASS]`
- [ ] `First VMCS_UNLOAD = STATUS_SUCCESS [PASS]`
- [ ] `GET_VMCS_STATE (after UNLOAD) = OFF [PASS]`
- [ ] Diagnostics: `VMX_STATE: YES, Proc: N` antes do segundo LOAD
- [ ] Diagnostics: `VMCS_STATE: NO` antes do segundo LOAD
- [ ] `Second cycle VMCS_LOAD = STATUS_SUCCESS [PASS]`
- [ ] `Second cycle VMCS_UNLOAD = STATUS_SUCCESS [PASS]`
- [ ] `VMCS_WRITE_FIELD [PASS]`
- [ ] `VMCS_READ_FIELD Field=0x2800`
- [ ] `VMCS_READ_FIELD Readback=0xFFFFFFFFFFFFFFFF`
- [ ] `VMCS_LINK_PTR == 0xFFFFFFFFFFFFFFFF [PASS]`
- [ ] Total **55/55 PASS**
- [ ] Sem BSOD
