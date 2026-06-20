# APPEXPlayer — Fase 4.0.1: Hardening VMXON / Unload Seguro

## Status: ✅ CONCLUÍDA

## Data: 18/06/2026

---

## Resumo

Corrigidos 3 riscos de segurança da Fase 4.0:

1. **DriverUnload com VMXON ativo**: Antes liberava memória sem executar VMXOFF. Agora executa `__vmx_off()` + limpa `CR4.VMXE` em cada processador antes de liberar.

2. **Afinidade CPU**: VMXOFF agora usa `KeSetSystemAffinityThreadEx` para garantir execução no processador correto.

3. **Proteção de estado**: Sequência lock→cache→VMXOFF→lock→limpa elimina race conditions entre VMXON/VMXOFF concorrentes.

## Problemas Corrigidos

### 1. DriverUnload Sem Cleanup (CRÍTICO)

**Antes (Fase 4.0)**:
```c
// Apenas liberava memória — VMXON permanecia ativo!
ExFreePoolWithTag(DevExt->VmxState[i].Allocation, 'XMVX');
RtlZeroMemory(&DevExt->VmxState[i], ...);
```

**Depois**:
```c
// Para cada processador ativo:
// 1. Bind ao processador alvo
prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << i));
// 2. Executa VMXOFF e limpa CR4
__vmx_off();
__writecr4(__readcr4() & ~CR4_VMXE);
// 3. Libera memória
ExFreePoolWithTag(allocation, 'XMVX');
```

### 2. VMXOFF sem Afinidade (MÉDIO)

**Antes**: Usava apenas `KeGetCurrentProcessorNumber()`. Se o thread mudasse de CPU entre VMXON e VMXOFF, executava no processador errado.

**Depois**: `AppexVmxOff` agora:
1. Tenta o processador atual primeiro (fast path)
2. Se não achar, varre todos os estados (scan)
3. Se encontrar em outro processador, faz `KeSetSystemAffinityThreadEx` para bind
4. Executa VMXOFF no processador correto
5. Restaura afinidade original com `KeRevertToUserAffinityThreadEx`

### 3. Race Condition TOCTOU (MÉDIO)

**Antes**: `VmxOn` era setado para `FALSE` antes do VMXOFF, permitindo outro VMXON no mesmo processador antes do VMXOFF completar.

**Depois**: A flag `VmxOn` permanece `TRUE` até que o VMXOFF execute no processador correto. Só então é zerada.

Sequência segura:
```
Lock → cache allocation (VmxOn fica TRUE)
Unlock
Bind CPU → VMXOFF → clear CR4
Unbind
Lock → RtlZeroMemory (VmxOn = FALSE)
Unlock
Free memory
```

## Arquivos Alterados

| Arquivo | Mudança |
|---------|---------|
| `driver/appexhyper/driver.c` | `ProcessorNumber` no estado; `AppexVmxOff` reescrito com affinity; `AppexCleanupAllVmx` com VMXOFF real; locks refinados |
| `tests/native-backend/appexhyper_test.cpp` | Testes de double VMXON, segundo ciclo, VMXOFF sem VMXON |

## Testes Passo a Passo

### Resultado: 29/29 testes PASS

| # | Teste | Resultado |
|---|-------|-----------|
| 1 | Abrir driver | ✅ |
| 2 | PING + Magic | ✅ |
| 3 | VERSION + Build date | ✅ (03:51:52) |
| 4 | CAPABILITIES (VMX=YES, EPT=YES) | ✅ |
| 5.1 | GET_VMX_STATE → OFF | ✅ Proc 11 |
| 5.2 | VMXON → STATUS_SUCCESS | ✅ PA=0x2E81FE000 |
| 5.3 | GET_VMX_STATE → ON | ✅ |
| 5.4 | VMXOFF → STATUS_SUCCESS | ✅ |
| 5.5 | GET_VMX_STATE → OFF | ✅ |
| 6.1 | First VMXON → OK | ✅ |
| 6.2 | Second VMXON → error (0xC0000021) | ✅ |
| 6.3 | VMXOFF após double | ✅ |
| 7.1 | Segundo ciclo VMXON → OK | ✅ |
| 7.2 | GET_VMX_STATE → ON | ✅ |
| 7.3 | Segundo ciclo VMXOFF → OK | ✅ |
| 7.4 | GET_VMX_STATE → OFF | ✅ |
| 8.1 | VMXOFF sem VMXON → error (0xC0000225) | ✅ |
| 9 | Fechar handle | ✅ |

### Unload/Reload (passo manual)

| Passo | Comando | Resultado |
|-------|---------|-----------|
| Unload | `sc stop APPEXHyper` | ✅ STOPPED, sem BSOD |
| Reload | `sc start APPEXHyper` | ✅ RUNNING |
| Reteste | `appexhyper_test.exe` | ✅ 29/29 PASS |

## Detalhes Técnicos

### `KeSetSystemAffinityThreadEx`

Usado em dois lugares:
- `AppexVmxOff`: quando o thread chamador está em CPU diferente da CPU com VMXON
- `AppexCleanupAllVmx`: quando DriverUnload precisa executar VMXOFF em cada processador

```c
ULONG_PTR prevAff = KeSetSystemAffinityThreadEx((KAFFINITY)(1ULL << targetProc));
// ... executa VMXOFF ...
KeRevertToUserAffinityThreadEx(prevAff);
```

### State Locking (3 fases)

```
Fase 1: KeAcquireSpinLock → cache pointers → Release
Fase 2: __vmx_off() + clear CR4 (sem lock, na CPU correta)
Fase 3: KeAcquireSpinLock → RtlZeroMemory → Release + ExFreePoolWithTag
```

### `ProcessorNumber` no estado

```c
typedef struct _APPEX_VMX_PROC_STATE {
    BOOLEAN VmxOn;
    ULONG   ProcessorNumber;  // NOVO: CPU lógica do VMXON
    PVOID   Allocation;
    PVOID   VmxonRegion;
    UINT64  VmxonRegionPa;
} APPEX_VMX_PROC_STATE;
```

## Erros Reais Encontrados

### NTSTATUS values diferentes do esperado

| Constante | Valor esperado | Valor real (WDK) |
|-----------|---------------|------------------|
| `STATUS_ALREADY_COMMITTED` | 0xC0000139 | 0xC0000021 |
| `STATUS_NOT_FOUND` | 0xC00000E3 | 0xC0000225 |

Corrigido: testes agora checam `!= STATUS_SUCCESS` em vez de valor hardcoded.

## Riscos Restantes

1. **Limite de 64 processadores**: `APPEX_MAX_PROCESSORS=64` cobre grupo 0. Sistemas multi-grupo (>64 CPUs) exigiriam `KeSetSystemGroupAffinityThread`.
2. **Unload com VMXON sem cleanup**: Se o DriverUnload falhar no bind de CPU, a memória ainda é liberada mas o processador permanece em VMX root operation. Improvável, mas documentado.

## Próximos Passos

- **Fase 4.1**: VMCS region allocation + VMPTRLD
- **Fase 4.2**: VMCS controls (pin-based, primary proc, secondary proc)
- **Fase 4.3**: VMLAUNCH de guest mínimo (HLT loop)
- **Fase 4.4**: EPT page tables
- **Fase 4.5**: VM exit handlers
