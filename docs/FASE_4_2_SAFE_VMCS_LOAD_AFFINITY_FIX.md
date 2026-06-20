# Fase 4.2 Safe — VMCS_LOAD Affinity Fix

## Diagnóstico

Após as correções de VMCS_UNLOAD e READ_FIELD SystemBuffer, o teste
chegou a 54/55 PASS. A falha remanescente era:

```
[9] VMCS operations:
VMXON for VMCS test [PASS]
GET_VMCS_STATE before LOAD: VMCS: NO, Proc: 1
VMCS_LOAD result: 0xC00000A3           ← STATUS_DEVICE_NOT_READY
VMCS_LOAD STATUS_SUCCESS [FAIL]
```

Test 10 ainda conseguia VMCS_LOAD e WRITE_FIELD, mas READ_FIELD ainda
mostrava `Field=0x0` (porque o VMCS não estava carregado no CPU correto
quando o READ_FIELD rodava).

## Causa Raiz

`AppexVmcsLoad` verificava `VmxOn` apenas no **processador atual**:

```c
ULONG procNum = KeGetCurrentProcessorNumber();
// ...
if (!DevExt->VmxState[procNum].VmxOn) {
    return STATUS_DEVICE_NOT_READY;
}
```

Entre o `VMXON` (feito no Test 9.1) e o `VMCS_LOAD` (Test 9.3), a thread
podia migrar para outro processador lógico. Se o `VMXON` estava ativo no
Proc 2 mas a thread executava `VMCS_LOAD` no Proc 1, o driver via
`VmxOn == FALSE` e retornava `STATUS_DEVICE_NOT_READY`.

## Correção

**Arquivo:** `driver/appexhyper/driver.c` — `AppexVmcsLoad`

### Antes

1. `procNum = KeGetCurrentProcessorNumber()`
2. Verificava `VmxState[procNum].VmxOn` (só CPU atual)
3. Se falso → `STATUS_DEVICE_NOT_READY`
4. Bind affinity para `procNum`
5. VMCLEAR / VMPTRLD

### Depois

1. Scan **todos** os processadores: `for (i = 0; i < MAX; i++)`
2. Seleciona `targetProc = i` onde `VmxState[i].VmxOn == TRUE`
3. Se nenhum encontrado → `STATUS_DEVICE_NOT_READY`
4. Verifica `VmcsLoaded` em **todos** os processadores
5. Bind affinity para `targetProc`
6. VMCLEAR / VMPTRLD no `targetProc`
7. Armazena estado em `VmxState[targetProc]`

```c
for (ULONG i = 0; i < APPEX_MAX_PROCESSORS; i++) {
    if (DevExt->VmxState[i].VmxOn) {
        targetProc = i;
        break;
    }
}
if (targetProc >= APPEX_MAX_PROCESSORS) {
    // Nenhum VMXON ativo → STATUS_DEVICE_NOT_READY
}
prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
// VMCLEAR + VMPTRLD no targetProc
```

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `driver/appexhyper/driver.c` | `AppexVmcsLoad` — scan all procs for `VmxOn`, bind affinity |
| `tests/native-backend/appexhyper_test.cpp` | Test 10.3: init explícito, `VMCS_LINK_POINTER` define, per-field printf |

(Demais correções aplicadas em etapas anteriores:
`RtlZeroMemory` → `RtlCopyMemory` no handler `IOCTL_APPEX_VMCS_READ_FIELD`,
e `AppexVmcsUnload` com scan + bind affinity — já estavam corretos.)

## Testes

### Build
```powershell
msbuild appexhyper.vcxproj
```

### Recarregar driver
```powershell
sc stop APPEXHyper
sc start APPEXHyper
```

### Compilar e rodar teste
```powershell
cl /EHsc appexhyper_test.cpp
appexhyper_test.exe
```

### Critério de pronto
- [ ] `VMCS_LOAD result = STATUS_SUCCESS`
- [ ] `GET_VMCS_STATE after LOAD = ON`
- [ ] `VMCS_UNLOAD result = STATUS_SUCCESS`
- [ ] `GET_VMCS_STATE after UNLOAD = OFF`
- [ ] Second cycle `VMCS_LOAD/UNLOAD = PASS`
- [ ] `VMCS_READ_FIELD` imprime `Field=0x2800`
- [ ] `VMCS_READ_FIELD` imprime `Readback=0xFFFFFFFFFFFFFFFF`
- [ ] Total **55/55 PASS**
- [ ] Sem BSOD
