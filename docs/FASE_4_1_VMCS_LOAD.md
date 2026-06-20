# APPEXPlayer — Fase 4.1: VMCS Region + VMPTRLD

## Status: ✅ CONCLUÍDA

## Data: 18/06/2026

---

## Resumo

Implementado suporte completo para VMCS Region allocation, VMCLEAR e VMPTRLD no driver `appexhyper.sys`. Nenhum guest é executado. Nenhum VMLAUNCH ou EPT é implementado.

## Resultado Final

**44/44 testes PASS** — ciclo completo verificado em hardware real (Intel i7-13650HX).

```
VMXON           → STATUS_SUCCESS
GET_VMCS_STATE  → OFF (PA=0x0)
VMCS_LOAD       → STATUS_SUCCESS (VMCLEAR + VMPTRLD)
GET_VMCS_STATE  → ON  (PA=0x45EADD000)
VMCS_UNLOAD     → STATUS_SUCCESS (VMCLEAR + free)
GET_VMCS_STATE  → OFF (PA=0x0)
Second cycle    → LOAD/UNLOAD both PASS
VMXOFF          → STATUS_SUCCESS
Unload/Reload   → OK, sem BSOD
```

## Novos IOCTLs

| IOCTL | Código | Input | Output | Descrição |
|-------|--------|-------|--------|-----------|
| `IOCTL_APPEX_VMCS_LOAD` | `0x813` | — | `NTSTATUS` | Aloca VMCS region, VMCLEAR, VMPTRLD |
| `IOCTL_APPEX_VMCS_UNLOAD` | `0x814` | — | `NTSTATUS` | VMCLEAR, libera VMCS region |
| `IOCTL_APPEX_GET_VMCS_STATE` | `0x815` | — | `APPEX_VMCS_STATUS` | Retorna estado VMCS atual |

## Estrutura `APPEX_VMCS_STATUS`

```c
typedef struct _APPEX_VMCS_STATUS {
    BOOLEAN VmcsLoaded;
    UINT32  ProcessorNumber;
    UINT64  VmcsRegionPa;
    NTSTATUS LastError;
} APPEX_VMCS_STATUS;
```

## `APPEX_VMX_PROC_STATE` (estendido)

```c
typedef struct _APPEX_VMX_PROC_STATE {
    BOOLEAN VmxOn;
    ULONG   ProcessorNumber;
    NTSTATUS LastError;
    PVOID   Allocation;       // VMXON original ptr
    PVOID   VmxonRegion;      // VMXON aligned VA
    UINT64  VmxonRegionPa;
    ULONG   CleanupFailed;
    // NOVO — VMCS state
    BOOLEAN VmcsLoaded;
    PVOID   VmcsAllocation;   // VMCS original ptr
    PVOID   VmcsRegion;       // VMCS aligned VA
    UINT64  VmcsRegionPa;
} APPEX_VMX_PROC_STATE;
```

## Fluxo de VMCS Load

```
VALIDAR VMXON ativo no processador atual
  ↓
ALOCAR VMCS region (ExAllocatePool2, 2 páginas)
  → alinhamento 4KB
  → revision ID de IA32_VMX_BASIC (MSR 0x480)
  → MmGetPhysicalAddress()
  ↓
VMCLEAR (&physAddr)
  → se falhar: free memory, retorna STATUS_UNSUCCESSFUL
  ↓
VMPTRLD (&physAddr)
  → se falhar: VMCLEAR tentativa de rollback, free memory
  → retorna STATUS_UNSUCCESSFUL
  ↓
SUCESSO: marca VmcsLoaded=TRUE, salva ponteiros + PA
```

## Fluxo de VMCS Unload

```
Lock → cache allocation + PA
     → VmcsLoaded=FALSE, VmcsAllocation=NULL (atômico)
Unlock
  ↓
VMCLEAR (&physAddr)
  ↓
ExFreePoolWithTag(allocation, 'SMCV')
  ↓
SUCESSO
```

## Fluxo de DriverUnload (estendido)

```
Para cada processador ativo:
  Bind ao processador
  VMCLEAR (se VMCS carregado)    ← NOVO
  Free VMCS memory               ← NOVO
  VMXOFF + clear CR4.VMXE
  Free VMXON memory (só se VMXOFF OK)
  Unbind
```

## Arquivos Modificados

| Arquivo | Mudança |
|---------|---------|
| `driver/appexhyper/inc/appexhyper.h` | IOCTLs 0x813-0x815, `APPEX_VMCS_STATUS` |
| `driver/appexhyper/driver.c` | `AppexAllocateVmcsRegion()`, `AppexVmcsLoad()`, `AppexVmcsUnload()`, `AppexGetVmcsState()`, `AppexCleanupAllVmx` estendido, dispatch atualizado |
| `tests/native-backend/appexhyper_test.cpp` | IOCTLs + struct + Test 9 (VMCS cycle) |

## Próximos Passos

- **~~Fase 4.2: Configurar VMCS controls (pin-based, primary proc, secondary proc)~~** CANCELADO — causa raiz do BSOD identificada: KPCR offsets fixos (ver FASE_4_2_BSOD_INCIDENT.md).
- **Fase 4.2 Safe**: VMWRITE/VMREAD incremental de 1 campo não crítico por vez (VMCS_LINK_PTR). NENHUM host state ou guest state. NENHUM VMLAUNCH. Ver FASE_4_2_SAFE_VMWRITE_VMREAD.md.
- **Fase 4.3**: VMWRITE de pin-based controls (campo seguro, encoding 0x4000).
- **Fase 4.4**: VMWRITE de primary proc-based controls.
- **Fase 4.5**: VM exit controls + entry controls.
