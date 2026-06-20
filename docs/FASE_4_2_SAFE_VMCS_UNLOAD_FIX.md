# Fase 4.2 Safe — VMCS_UNLOAD Fix

## Diagnóstico Original

O teste de VMCS_UNLOAD retornava `STATUS_NOT_FOUND (0xC0000225)` mesmo com
`VmcsLoaded == TRUE` visível via `GET_VMCS_STATE`, deixando o estado do VMCS
"preso" (nunca limpava `VmcsLoaded`). Isso contaminava todo o segundo ciclo de
testes e o Test 10 (VMCS_WRITE_FIELD/VMCS_READ_FIELD).

### Causa Raiz

Race condition de **migração de thread** entre processadores lógicos:

1. `AppexVmcsLoad` lia `procNum` (ex: Proc 3) antes do lock
2. Verificava condições e liberava o lock
3. Entre o lock release e o VMCLEAR/VMPTRLD, a thread podia migrar para
   **outro** processador (ex: Proc 4)
4. VMPTRLD executava no Proc errado sem que o estado refletisse isso
5. `AppexVmcsUnload` escaneava sob lock, encontrava o VMCS, mas fazia
   VMCLEAR no processador **errado** (quando havia migração)
6. Em alguns cenários, a verificação de `currentProc` pré-lock no
   `AppexVmcsUnload` causava divergência entre a CPU real e a CPU escaneada

## Correções aplicadas

### 1. AppexVmcsUnload (`driver.c:577-679`)

**Antes:** lia `currentProc` antes do lock, fazia bind condicional depois
do lock release. Scan não usava lock adequadamente.

**Depois:**

```
Lock → scan todos processadores → acha VmcsLoaded →
SetAffinityThreadEx (bind) → Unlock →
VMCLEAR (sempre no CPU correto, pinado) →
Lock → sucesso? limpa estado   : preserva estado →
Unlock → RevertAffinity → free mem (se sucesso)
```

- Procura VmcsLoaded em **todos** os processadores sob o lock
- Cacheia allocation + PA antes de qualquer operação
- **KeSetSystemAffinityThreadEx** dentro do lock (thread não migra entre
  scan e bind)
- Só marca `VmcsLoaded = FALSE` e libera memória se VMCLEAR retornar 0
- Se VMCLEAR falha: preserva `VmcsLoaded = TRUE`, `LastError` atualizado,
  memória NÃO liberada

### 2. AppexVmcsLoad (`driver.c:455-569`)

**Antes:** lock → checa → unlock → VMCLEAR/VMPTRLD → lock → store

**Depois:**

```
Allocate VMCS (fora do lock) →
Lock → KeGetCurrentProcessorNumber() → checa VmxOn →
checa nenhum VmcsLoaded em qq processador →
SetAffinityThreadEx (bind) → Unlock →
VMCLEAR → VMPTRLD (sempre no mesmo CPU) →
Lock → store VmcsLoaded = TRUE → Unlock →
RevertAffinity
```

- `KeGetCurrentProcessorNumber()` lido **dentro do lock**
- Alocação do VMCS feita antes do lock (PASSIVE_LEVEL)
- **SetAffinityThreadEx** sob o lock previne migração
- Rejeita com `STATUS_ALREADY_COMMITTED` se VmcsLoaded já TRUE em qq CPU
- Se VMPTRLD falha: faz VMCLEAR de cleanup, restaura afinidade, libera memória

### 3. AppexGetVmcsState (`driver.c:663-699`)

**Antes:** varredura de VmcsLoaded **sem lock** → cache incoerente

**Depois:** toda leitura do array `VmxState[]` feita sob `VmxLock` garantindo
atomicidade e visibilidade entre processadores.

### 4. AppexGetVmxState (`driver.c:395-421`)

**Antes:** leitura de `VmxOn` e `LastError` sem lock

**Depois:** zero `Output`, adquire lock, lê estado, libera lock.

### 5. AppexCleanupAllVmx (`driver.c:813-927`)

**Antes:** VMCLEAR executado, VMCS sempre liberado (mesmo se VMCLEAR falhasse)

**Depois:**
- Só libera VMCS se VMCLEAR retornou sucesso
- Só limpa `VmcsLoaded` no estado se VMCLEAR OK
- Se VMCLEAR falhou durante unload: preserva estado, loga aviso, não libera memória

### 6. Teste (`appexhyper_test.cpp`)

- Adicionado `0xC0000225 → STATUS_NOT_FOUND` no switch `NtStatusStr`
- Corrigido `0xC00000E3 → STATUS_OBJECT_NAME_NOT_FOUND` (era incorrectamente
  mapeado como `STATUS_NOT_FOUND`)

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `driver/appexhyper/driver.c` | AppexVmcsLoad, AppexVmcsUnload, AppexGetVmcsState, AppexGetVmxState, AppexCleanupAllVmx |
| `tests/native-backend/appexhyper_test.cpp` | NtStatusStr table |

## Build

- Compilador: MSVC 14.51 + WDK 10.0.28000.0
- 0 warnings, 0 errors
- Assinado com certificado de teste auto-assinado

## Instruções de teste

```powershell
# Ativar test signing (requer reboot)
bcdedit /set testsigning on
# Reiniciar

# Instalar driver
sc create APPEXHyper type= kernel binPath= C:\caminho\completo\para\build\appexhyper.sys
sc start APPEXHyper

# Rodar testes
appexhyper_test.exe

# Desinstalar
sc stop APPEXHyper
sc delete APPEXHyper
bcdedit /set testsigning off
# Reiniciar
```

## Critério de pronto

- [ ] VMCS_UNLOAD retorna STATUS_SUCCESS
- [ ] GET_VMCS_STATE after UNLOAD retorna OFF
- [ ] Second cycle VMCS_LOAD retorna STATUS_SUCCESS
- [ ] VMCS_WRITE_FIELD passa
- [ ] VMCS_READ_FIELD passa
- [ ] Todos os testes passam
- [ ] Driver descarrega e recarrega sem BSOD
- [ ] Compilação com 0 warnings/errors
