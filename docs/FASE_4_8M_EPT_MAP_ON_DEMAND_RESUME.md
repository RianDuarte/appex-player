# Fase 4.8M - EPT Map-On-Demand Resume

## Objetivo

Apos EPT violation em GPA 0x5000, mapear EPT PT[5] on-demand, executar 1 VMRESUME, deixar guest repetir `mov rax, [rax]`, chegar no HLT e validar RAX carregado.

## Dependencias

Esta fase depende de:
- 4.8L: EPT violation handler basico (exit reason decode)
- Auditoria EPT no-runtime (IOCTL 0x850) deve passar antes de executar runtime

## Guest Code

```asm
mov rax, 0x5000
mov rax, [rax]
hlt
```

## Fluxo Correto

1. VMLAUNCH
2. Guest: `mov rax, 0x5000` (RAX = 0x5000)
3. Guest: `mov rax, [rax]` -> GLA 0x5000 guest-walk -> GPA 0x5000 -> EPT violation (exit 0x30)
4. Stub: Le exit reason, qualification, GPA, GLA, RIP
5. Stub: Escreve EPT PT[5] com HPA da backing page | 0x27 (R+W+X+WB)
6. Stub: INVEPT single-context
7. Stub: Restaura GPRs do guest + guest RSP/RFLAGS
8. Stub: VMRESUME (nao avanca RIP - instrucao faulting repetida)
9. Guest: `mov rax, [rax]` -> AGORA GPA 0x5000 mapeada -> RAX = valor da backing page
10. Guest: `hlt` -> VMEXIT (exit 0xC)
11. Stub: Captura RAX final, compara com expectedValue (0x1122334455667788)
12. Cleanup: VMCLEAR, VMXOFF, restaura CR4

## Implementacao

### IOCTL

```text
IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_RESUME = 0x84F
```

### EPT PT[5] Entry

```c
newEptEntry = (backingHpa & ~0xFFFULL) | 0x27ULL;
```

0x27 = bits 0 (R), 1 (W), 2 (X), 5 (MT2 = WB) - EPT memory type WB.

Importante: NAO usar 0x37 (MT=110b = reserved).

### INVEPT

INVEPT single-context e executado apos mapear PT[5]. Se INVEPT nao for suportado, o runtime deve falhar com `APPEX_48M_FAIL_INVEPT`.

## Auditoria 4.8M-BSOD1-AUDIT1

Realizada em 2026-06-24.

### Resultados

| Auditoria | Resultado |
|-----------|-----------|
| ioctl_buffer_audit_test | PASS |
| vmexit_stub_context_audit_no_runtime_test | PASS (Runtime=0, VMXON=0, VMLAUNCH=0, VMRESUME=0) |
| open_source_guided_vmcs_audit_no_launch_test | PASS (Runtime=0, VMLAUNCH=0, VMRESUME=0) |
| IOCTL 0x850 (EPT map-on-demand audit no-runtime) | PASS (FailureMask=0x0) |

### Validacoes EPT

```text
LowBits=0x27 (R+W+X+WB)
NoReservedBits=1
EptMemoryTypeValid(WB)=1
BackingVaNonNull=1
DoesNotUseGpaAsHpa=1
DoesNotUseVaAsHpa=1
BackingPageIsNonPaged=1
```

### Fix Ordering Verified

`Appex48mResetGlobals()` -> setup globais -> VMLAUNCH (sem reset entre).

### INVEPT Fix (4.8M-INVEPT-FIX1)

* `g_48mInveptType` global para tipo de INVEPT (setado pela C code)
* Stub le `g_48mInveptType` em vez de hardcodar type 0
* Se INVEPT falha, stub vai para cleanup sem VMRESUME

### Resultado Final INVEPT

```text
InveptSupported=1
SingleCtx=0
AllCtx=0
```

Nesta CPU, nenhum tipo de INVEPT e suportado (nem single nem all-context). Runtime bloqueado permanentemente nesta maquina.

## Historico de Bugs

### BSOD1 - 23/06/2026

Bugcheck: `0xD1 (DRIVER_IRQL_NOT_LESS_OR_EQUAL)`

Causa: `Appex48mResetGlobals()` zerou globais apos seta-los, mas antes do VMLAUNCH. Stub crashou ao escrever em g_48mEptPtVa = NULL.

Correcao: globais movidos apos ResetGlobals.

Detalhes em: `FASE_4_8M_BSOD1_EPT_MAP_ON_DEMAND_FORENSICS.md`

## Runtime: BLOQUEADO (permanente nesta CPU)

Runtime 4.8M (IOCTL 0x84F) **BLOQUEADO PERMANENTEMENTE NESTA CPU**.

Auditorias no-runtime passaram, mas:

1. INVEPT single-context nao suportado (bit 1 = 0)
2. INVEPT all-context nao suportado (bit 2 = 0)
3. Nao ha tipo de INVEPT viavel para invalidar EPT TLB apos map-on-demand
4. Sem INVEPT, VMRESUME apos modificar EPT entries nao e seguro

4.8M-RERUN1: **NAO LIBERADO**

Alternativa: usar VMXOFF/VMXON cycle entre EPT map e re-entrada do guest, ou executar em CPU com suporte a INVEPT.

## Arquivos

```text
driver/appexhyper/appex_48c_open_source_guided.c  - Implementacao
driver/appexhyper/vmx_helpers.asm                  - ASM stub
driver/appexhyper/inc/appexhyper.h                 - IOCTL e structs
driver/appexhyper/driver.c                          - IOCTL dispatch
tests/native-backend/ept_map_on_demand_resume_test.cpp - Teste
```
