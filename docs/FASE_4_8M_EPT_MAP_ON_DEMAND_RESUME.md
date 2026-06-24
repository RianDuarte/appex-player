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

### INVEPT Caps Fix (4.8M-INVEPT-CAPS-FIX2)

Decodificacao de bits do MSR `IA32_VMX_EPT_VPID_CAP` corrigida:

| Bit | Antigo (errado) | Correto (Intel SDM) | Valor Real |
|-----|-----------------|---------------------|------------|
| INVEPT | bit 0 | **bit 20** | 1 |
| SingleCtx | bit 1 | **bit 25** | 1 |
| AllCtx | bit 2 | **bit 26** | 1 |

Raw MSR: `0xF0106F34141`. **AMBOS** os tipos sao suportados.

### VMRESUME Fail Debug (4.8M-VMRESUME-FAIL1)

INVEPT single-context (type 0) falhava com VMfailValid porque o EPTP lido do VMCS diferia do valor guardado (provavelmente bit 6 A/D tracking ou page walk length field). Mesmo com EPTP readback, single-context falhava.

Solucao: usar INVEPT **all-context** (type 1), que invalida todas as mappings EPT independente do EPTP. Como esta CPU suporta ambos os tipos, all-context e a escolha correta.

Prefere-se all-context sobre single-context no codigo.

### Resultado Final Runtime 0x84F

```text
VmlaunchExecuted=1 VmlaunchSucceeded=1
ExitCount=2 VmresumeCount=1
EPT violation: exit 0x30, GPA 0x5000
EPT mapped: entry=0x39C3FD027 (low bits 0x27)
INVEPT: type=1 (ALL_CONTEXT), succeeded=0 (success)
VMRESUME: succeeded=1
Second exit: HLT (0xC), FinalGuestRip=0xD
RAX after resume: 0x1122334455667788 (match!)
FailureMask=0x0  Flags=0xFF (ALL FLAGS)
FINAL PASS
```

## Historico de Bugs

### BSOD1 - 23/06/2026

Bugcheck: `0xD1 (DRIVER_IRQL_NOT_LESS_OR_EQUAL)`

Causa: `Appex48mResetGlobals()` zerou globais apos seta-los, mas antes do VMLAUNCH. Stub crashou ao escrever em g_48mEptPtVa = NULL.

Correcao: globais movidos apos ResetGlobals.

Detalhes em: `FASE_4_8M_BSOD1_EPT_MAP_ON_DEMAND_FORENSICS.md`

## Runtime: OPERACIONAL (4.8M-RERUN1 LIBERADO)

Runtime 4.8M (IOCTL 0x84F) **FULL PASS**.

Com INVEPT all-context e as correcoes de decode, o runtime funciona completamente:

```text
VMLaunch: PASS
EPT violation: PASS
EPT map-on-demand: PASS
INVEPT all-context: PASS
VMRESUME: PASS
HLT exit: PASS
RAX verification: PASS
FailureMask=0x0
```

### 4.8M-RERUN1: LIBERADO

## Arquivos

```text
driver/appexhyper/appex_48c_open_source_guided.c  - Implementacao
driver/appexhyper/vmx_helpers.asm                  - ASM stub
driver/appexhyper/inc/appexhyper.h                 - IOCTL e structs
driver/appexhyper/driver.c                          - IOCTL dispatch
tests/native-backend/ept_map_on_demand_resume_test.cpp - Teste
```
