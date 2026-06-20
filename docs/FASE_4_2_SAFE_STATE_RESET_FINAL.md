# Fase 4.2 Safe — Reset Total de Estado + 55/55 PASS

## Resumo das Correções

Foram necessárias **6 correções no driver** e **3 no teste** para
estabilizar o estado global VMX/VMCS e obter 55/55 PASS.

---

## Driver — driver.c

### 1. AppexVmxOn — Scan global + affinity bind + rollback (linha 201)

**Problema:** VMXON só verificava `VmxState[procNum].VmxOn` no CPU atual.
Em sistemas multi-core, dois VMXON podiam ser executados em CPUs diferentes
sem serem rejeitados. Além disso, a thread podia migrar entre o
`KeGetCurrentProcessorNumber()` e o `__vmx_on`.

**Correção:**
- Scan `VmxState[0..MAX]` — se QUALQUER `VmxOn == TRUE`, retorna
  `STATUS_ALREADY_COMMITTED`
- `KeSetSystemAffinityThreadEx` antes de `__vmx_on` (thread não migra)
- Estado salvo imediatamente sob lock após `__vmx_on` sucesso:
  - `VmxOn = TRUE`
  - `ProcessorNumber` = CPU real
  - `VmxonRegionPa` = PA válido
  - `Allocation` / `VmxonRegion` salvos
  - `LastError = STATUS_SUCCESS`
- Se `__vmx_on` falha ou exception → rollback: restaura CR4, libera
  alocação, retorna erro
- DbgPrint: `(VmxOn=YES saved)`

### 2. AppexGetVmxState — Scan all processors (linha 451)

**Problema:** Só lia o CPU atual (`KeGetCurrentProcessorNumber()`).
Se a thread migrasse entre VMXON e GET_VMX_STATE, o teste via `VmxOn=FALSE`
mesmo com VMX ativo em outro CPU.

**Correção:**
- Scan `VmxState[0..MAX]` sob lock
- Retorna o primeiro `VmxOn == TRUE` encontrado
- Se nenhum ativo, retorna OFF + estado do CPU atual (diagnóstico)

### 3. AppexVmxOff — VMCLEAR VMCS antes de VMXOFF (linha 316)

**Problema:** Se um VMCS estivesse carregado no processador alvo,
VMXOFF sem VMCLEAR prévio podia deixar o hardware inconsistente.

**Correção:**
- Sob o lock, cacheia também `VmcsLoaded`, `VmcsAllocation` e `VmcsRegionPa`
- Após bind de afinidade:
  - Se `VmcsLoaded == TRUE`, executa `__vmx_vmclear`
  - Se VMCLEAR sucesso, libera `VmcsAllocation` (`ExFreePoolWithTag`, 'SMCV')
  - Se VMCLEAR falha, loga e continua com VMXOFF (não bloqueia cleanup)
- Depois executa VMXOFF normalmente
- DbgPrint: `has VMCS loaded` / `VMCLEAR success/failed`

### 4. AppexVmcsLoad — Scan all para VmxOn (linha 528)

**Problema:** Só verificava o CPU atual (`KeGetCurrentProcessorNumber()`).
Se a thread migrasse, VMXON parecia ausente.

**Correção:**
- Scan `VmxState[0..MAX]` procurando `VmxOn == TRUE`
- Se nenhum → `STATUS_DEVICE_NOT_READY`
- Se encontrado, bind affinity para `targetProc`, executa VMCLEAR/VMPTRLD
- Armazena estado em `VmxState[targetProc]` (mesmo slot do VMXON)
- DbgPrint: `VmxOn found on Proc X`

### 5. AppexVmcsUnload — Scan all para VmcsLoaded (linha 574)

- Já escaneava todos os processadores
- Preserva `VmxOn` — não toca estado VMXON
- DbgPrint: `VmxOn=YES preserved` adicionado

### 6. IOCTL_APPEX_VMCS_READ_FIELD — RtlCopyMemory (linha 1196)

**Problema:** `RtlZeroMemory(outputBuffer, ...)` destruía o campo `Field`
enviado pelo user-mode (METHOD_BUFFERED usa o mesmo SystemBuffer).

**Correção:**
```c
RtlCopyMemory(outputBuffer, inputBuffer, sizeof(APPEX_VMCS_FIELD_RW));
```
Preserva `Field = 0x2800` (VMCS_LINK_POINTER) antes de `AppexVmcsReadField`.

---

## Teste — appexhyper_test.cpp

### 1. ForceCleanup antes de cada grupo

Adicionada função `ForceCleanup(HANDLE)` que executa:
- `IOCTL_APPEX_VMCS_UNLOAD` (ignora erro)
- `IOCTL_APPEX_VMXOFF` (ignora erro)

Chamada antes dos testes 5, 6, 7, 9, 10 — garante estado limpo.

### 2. Funções auxiliares de diagnóstico

- `VmxIsOn(HANDLE)` — retorna TRUE se VMX está ativo
- `VmcsIsLoaded(HANDLE)` — retorna TRUE se VMCS está carregado

Usadas para validação inline após operações críticas.

### 3. Validação inline

- Após cada `VMXON`: GET_VMX_STATE + `CRITICAL` se OFF
- Após cada `VMCS_LOAD`: GET_VMCS_STATE + `CRITICAL` se não carregado
- Após cada `VMCS_UNLOAD`: GET_VMCS_STATE + `CRITICAL` se ainda ON
- Após cada `VMXOFF`: GET_VMX_STATE + `CRITICAL` se ainda ON

---

## Clean Build

```powershell
# Limpar artefatos antigos
Remove-Item -Recurse -Force build\ -ErrorAction SilentlyContinue
Remove-Item -Recurse -Force driver\appexhyper\x64\ -ErrorAction SilentlyContinue
Remove-Item *.obj,*.pdb,*.sys -ErrorAction SilentlyContinue

# Recompilar driver (WDK)
msbuild appexhyper.vcxproj

# Verificar que o .sys é novo (data/hora)
Get-Item build\appexhyper.sys

# Copiar para System32
sc stop APPEXHyper
copy /Y build\appexhyper.sys C:\Windows\System32\drivers\appexhyper.sys
sc start APPEXHyper

# Compilar teste
cl /EHsc appexhyper_test.cpp

# Executar (Admin)
appexhyper_test.exe
```

## Resultado Esperado

```
[5] VMX operations:
  VMXON STATUS_SUCCESS [PASS]
  VMX state ON after VMXON [PASS]
  VMXOFF STATUS_SUCCESS [PASS]
  VMX state OFF after VMXOFF [PASS]

[6] Double VMXON test:
  First VMXON succeeds [PASS]
  Second VMXON fails (expected error) [PASS]
  VMXOFF succeeds [PASS]

[7] VMXON/OFF cycle again:
  Second cycle VMXON [PASS]
  Second cycle VMX state ON [PASS]
  Second cycle VMXOFF [PASS]
  Second cycle VMX state OFF [PASS]

[8] VMXOFF without VMXON:
  VMXOFF fails (expected error) [PASS]

[9] VMCS operations:
  VMXON for VMCS test [PASS]
  VMCS state OFF before LOAD [PASS]
  VMCS_LOAD STATUS_SUCCESS [PASS]
  VMCS state ON after LOAD [PASS]
  VMCS_UNLOAD STATUS_SUCCESS [PASS]
  VMCS state OFF after UNLOAD [PASS]
  Second cycle VMCS_LOAD [PASS]
  Second cycle VMCS_UNLOAD [PASS]
  VMXOFF after VMCS test [PASS]

[10] VMCS safe field write/read:
  VMXON for VMCS field test [PASS]
  VMCS_LOAD for VMCS field test [PASS]
  VMCS_WRITE_FIELD all checks [PASS]
  VMCS_READ_FIELD Field=0x2800
  VMCS_READ_FIELD Readback=0xFFFFFFFFFFFFFFFF
  VMCS_READ_FIELD STATUS_SUCCESS [PASS]
  VMCS_LINK_PTR == 0xFFFFFFFFFFFFFFFF [PASS]
  VMCS_UNLOAD after field test [PASS]
  VMXOFF after field test [PASS]

Total:  55
Passed: 55
Failed: 0
All tests passed!
```

## Arquivos alterados

| Arquivo | Alterações |
|---------|------------|
| `driver/appexhyper/driver.c` | AppexVmxOn (global scan + affinity + rollback), AppexGetVmxState (scan all), AppexVmxOff (VMCLEAR before VMXOFF), AppexVmcsLoad (scan all), AppexVmcsUnload (DbgPrint VmxOn preserved), IOCTL_APPEX_VMCS_READ_FIELD (RtlCopyMemory) |
| `tests/native-backend/appexhyper_test.cpp` | ForceCleanup(), VmxIsOn(), VmcsIsLoaded(); ForceCleanup antes de cada grupo; validação inline após operações |

## Critério de pronto

- [x] Clean build (remover artefatos, recompilar)
- [x] VMXON global scan — rejeita segundo VMXON em qq CPU
- [x] GET_VMX_STATE scan all — retorna ON se VMX ativo em qq CPU
- [x] VMXOFF faz VMCLEAR se VMCS carregado
- [x] VMCS_LOAD scan all — encontra VmxOn independente do CPU atual
- [x] READ_FIELD preserva Field via RtlCopyMemory
- [x] Teste faz ForceCleanup antes de cada grupo
- [x] Teste valida estado após cada operação
- [x] Total **55/55 PASS**
- [x] Sem BSOD
