# Fase 4.5C — Real Host/Guest State (sem VMLAUNCH)

## Objetivo

Configurar TODOS os campos de Host State e Guest State do VMCS
com valores reais lidos da CPU, validar round-trip via VMREAD,
mas **sem executar VMLAUNCH**.

## O que foi implementado

### 1. IOCTLs

| IOCTL | Código | Propósito |
|-------|--------|-----------|
| `IOCTL_APPEX_SETUP_REAL_STATE` | 0x823 | Escreve host+guest state no VMCS com valores reais |
| `IOCTL_APPEX_GET_REAL_STATE` | 0x824 | Lê campos principais do VMCS e retorna |

### 2. `AppexVmExitStub` (função real para HOST_RIP)

Função `__declspec(noinline)` cujo endereço é usado como `HOST_RIP`.
Sem `_ReturnAddress()`. Esta função receberá controle no futuro
VMEXIT. Na Fase 4.5C é apenas um placeholder.

### 3. `AppexVmcsSetupRealState`

**Host State** (escrito com valores reais da CPU):
| Campo | Origem |
|-------|--------|
| CR0/CR3/CR4 | `__readcr0/3/4()` |
| CS/SS/DS/ES/FS/GS selectors | Conhecidos do Windows x64 (0x10, 0x08, ...) |
| TR selector | `AppexAsmReadTr()` via ASM helper |
| FS_BASE/GS_BASE | `__readmsr(MSR_FS_BASE)`, `__readmsr(MSR_GS_BASE)` |
| TR_BASE | Lido da GDT (índice TR x 16 bytes) via GDTR base |
| GDTR_BASE/LIMIT | `AppexAsmReadGdtr()` via ASM helper |
| IDTR_BASE/LIMIT | `AppexAsmReadIdtr()` via ASM helper |
| SYSENTER_CS/ESP/EIP | `__readmsr(IA32_SYSENTER_*)` |
| RSP | `StackTop` da Fase 4.5B (pool não paginável) |
| RIP | Endereço de `AppexVmExitStub()` |

**Guest State** (guest 64-bit ring 0):
| Campo | Valor |
|-------|-------|
| CR0/CR3/CR4 | Idêntico ao host (mesmas page tables) |
| CS | 0x10 (64-bit ring 0 code) |
| SS/DS | 0x08 (ring 0 data) |
| ES | 0 (null) |
| FS/GS | Base dos MSRs, access rights 0x10093 |
| GDTR/IDTR | Idêntico ao host (copiado) |
| RIP | 0x1000 (placeholder — sem guest code ainda) |
| RSP | 0x2000 (placeholder) |
| RFLAGS | 0x2 (IF=0) |

### 4. `AppexGetRealState`

Lê de volta do VMCS: CR0/CR3/CR4 (host e guest), RIP, RSP, RFLAGS,
GDTR_BASE, IDTR_BASE, TR_SELECTOR usando `__vmx_vmread()`.

### 5. Teste 15

```
ForceCleanup
VMXON
VMCS_LOAD
SETUP_CONTROLS
ALLOC_HOST_STACK
SETUP_REAL_STATE  → valida campos escritos
GET_REAL_STATE     → valida round-trip
VMCS_UNLOAD
VMXOFF
FREE_HOST_STACK
```

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `inc/appexhyper.h` | IOCTLs 0x823/0x824, struct `APPEX_REAL_STATE_INFO` |
| `driver/appexhyper/driver.c` | `AppexVmExitStub()`, `AppexVmcsSetupRealState()`, `AppexGetRealState()`, dispatch |
| `tests/native-backend/appexhyper_test.cpp` | Test 15 |
| `docs/FASE_4_5C_REAL_STATE.md` | Esta documentação |

## Segurança

- **Sem VMLAUNCH** — nunca executa VM entry
- **Valores reais da CPU** — GDTR/IDTR/TR lidos via ASM helpers
- **Host stack dedicada** — pool não paginável da Fase 4.5B
- **Função stub real** — sem `_ReturnAddress()` para HOST_RIP
- **Cleanup completo** — stack liberada no unload
