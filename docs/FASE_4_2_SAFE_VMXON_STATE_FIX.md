# Fase 4.2 Safe — VMXON State Fix

## Diagnóstico

Após as correções anteriores, o teste real ainda falhava:

```
[7] VMXON/OFF cycle again:
Second cycle VMXON [PASS]
VMXON result: 0x00000000 (STATUS_SUCCESS)
GET_VMX_STATE:
VMX: NO, Proc: 2, PA: 0x0, Err: 0x00000000
Second cycle VMX state ON [FAIL]

Depois disso, VMCS_LOAD falha com STATUS_DEVICE_NOT_READY
```

`AppexVmxOn` retornava `STATUS_SUCCESS` mas `GET_VMX_STATE` mostrava
`VmxOn = FALSE`. O scan do `AppexVmcsLoad` não encontrava nenhum
processador com `VmxOn == TRUE`, causando `STATUS_DEVICE_NOT_READY`.

## Causa Raiz

### 1. `AppexGetVmxState` só verificava o processador atual

`AppexGetVmxState` (linha 394) usava `KeGetCurrentProcessorNumber()` e
lia apenas `VmxState[procNum].VmxOn`. Se a thread migrasse entre o
`VMXON` (executado no Proc X) e o `GET_VMX_STATE` (executado no Proc Y),
o estado `VmxState[Y].VmxOn` era `FALSE` mesmo com `VmxState[X].VmxOn`
sendo `TRUE`.

Compare com `AppexGetVmcsState` que já escaneava todos os processadores,
e `AppexVmxOff` que também escaneava todos. `AppexGetVmxState` era a
única função que usava apenas o CPU atual.

### 2. `AppexVmxOn` sem bind de afinidade

`AppexVmxOn` não fixava afinidade antes de executar `__vmx_on`.
A thread podia migrar entre o `KeGetCurrentProcessorNumber()` e o
`__vmx_on`, salvando o estado no CPU errado.

### 3. `AppexVmxOn` sem rollback

Se `__vmx_on` retornasse sucesso mas algo depois falhasse (ex:
armazenamento de estado), não havia rollback (`__vmx_off` + limpeza).

## Correções

### driver.c — `AppexGetVmxState` (linha 416)

**Antes:** lia apenas o processador atual.

**Depois:** scan `VmxState[0..MAX]` à procura de `VmxOn == TRUE`.
Retorna o primeiro encontrado. Se nenhum, retorna o estado do CPU
atual (para diagnóstico).

### driver.c — `AppexVmxOn` (linha 201)

**Antes:**
- `procNum = KeGetCurrentProcessorNumber()` sem bind de afinidade
- `__vmx_on` dentro de `__try` sem `KeSetSystemAffinityThreadEx`
- Estado salvo sob lock mas sem garantia de pinning

**Depois:**
- `procNum` capturado via `KeGetCurrentProcessorNumber()`
- `prevAff = KeSetSystemAffinityThreadEx(...)` antes de `__vmx_on`
- `__vmx_on` executado com afinidade fixada
- Estado salvo imediatamente sob lock após `__vmx_on` sucesso
- `KeRevertToUserAffinityThreadEx(prevAff)` antes de unlock
- DbgPrint com `(VmxOn=YES saved)`

### driver.c — `AppexVmxOff` — DbgPrint (linha 352)

Adicionado: `APPEX: VMXOFF found VmxOn on Proc X (scanned from Proc Y)`

### appexhyper_test.cpp — Validação pós-VMXON

Adicionada verificação `GET_VMX_STATE` + `VmxOn == TRUE` após cada
`VMXON` que deve ter sucesso (testes 6.1, 9.1, 10.1). Imprime
diagnóstico se `VmxOn` for `FALSE` após `STATUS_SUCCESS`.

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `driver/appexhyper/driver.c` | `AppexGetVmxState`: scan all procs; `AppexVmxOn`: affinity bind + rollback safety + DbgPrint; `AppexVmxOff`: DbgPrint scan result |
| `tests/native-backend/appexhyper_test.cpp` | Validação GET_VMX_STATE após VMXON nos testes 6.1, 9.1, 10.1 |

## Instruções de build e teste

```powershell
# 1. Compilar driver
msbuild appexhyper.vcxproj

# 2. Recarregar
sc stop APPEXHyper
copy /Y appexhyper.sys C:\Windows\System32\drivers\appexhyper.sys
sc start APPEXHyper

# 3. Compilar teste
cl /EHsc appexhyper_test.cpp

# 4. Executar (Admin)
appexhyper_test.exe
```

## Critério de pronto

- [ ] `VMXON` retorna `STATUS_SUCCESS`
- [ ] `GET_VMX_STATE` após VMXON = `ON` (em TODOS os testes)
- [ ] `Second cycle VMX state ON [PASS]`
- [ ] `VMCS_LOAD` encontra `VmxOn` e retorna `STATUS_SUCCESS`
- [ ] `VMCS_WRITE_FIELD [PASS]`
- [ ] `VMCS_READ_FIELD Field=0x2800`
- [ ] `VMCS_READ_FIELD Readback=0xFFFFFFFFFFFFFFFF`
- [ ] `VMCS_LINK_PTR == 0xFFFFFFFFFFFFFFFF [PASS]`
- [ ] Total **55/55 PASS**
- [ ] Sem BSOD
