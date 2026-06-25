# FASE 4.9F — Safe VM Entry INT20 Injection With Proven Handler

## Status

**PENDENTE** — Código implementado, aguardando build do driver e teste.

## Objetivo

Reintroduzir VM-entry interrupt injection de forma segura, usando o handler validado na fase 4.9E. Diferente da 4.9D (que causou BSOD atrasado), a 4.9F adiciona **verificações de segurança** no estado do guest ANTES de injetar a interrupção.

## Por Que Seguro

| Aspecto | 4.9D (BSOD) | 4.9F (Seguro) |
|---|---|---|
| Injection | Incondicional | Após safety checks |
| `GUEST_RFLAGS.IF` | Forçado (`\|= 0x200`) | **Verificado, NÃO forçado** |
| `GUEST_INTERRUPTIBILITY` | Ignorado | **Verificado (deve ser 0)** |
| `GUEST_ACTIVITY_STATE` | Ignorado | **Verificado (deve ser Active)** |
| Handler | Desconhecido (não testado) | **Validado na 4.9E** |
| Falha | BSOD atrasado | **Controlled fail, sem crash** |

## Safety Checks (no stub ASM)

```asm
; 1. Read GUEST_RFLAGS and check IF (bit 9 = 0x200)
vmread rax, [0x6820]
test rax, 0x200              ; if IF=0, skip injection
jz inject_49f_skip_if_zero

; 2. Read GUEST_INTERRUPTIBILITY_STATE
vmread rax, [0x4824]
test rax, 3                  ; if MOV-SS or STI blocking, skip
jnz inject_49f_skip_blocked

; 3. Read GUEST_ACTIVITY_STATE
vmread rax, [0x4826]
test rax, rax                ; if not Active (0), skip
jnz inject_49f_skip_not_active

; ALL CHECKS PASSED → inject
vmwrite [0x4016], 0x80000020
vmresume
```

## Fluxo do Guest (Payload 4.9F)

```
1. OUT 'A'
2. Write IDT gate vector 0x20 (igual 4.9E)
3. CPUID → VM-exit (exit reason 10)
4. Hypervisor emula CPUID
5. Safety checks: IF=1? Interruptibility=0? Activity=0?
6. Se OK: VMWRITE(VM_ENTRY_INTR_INFO, 0x80000020), VMRESUME
7. Guest entra no timer_handler @ 0x0400
8. OUT 'T', write status, IRETQ
9. Main continua, OUT 'R', HLT
```

**Serial esperado (se injection OK):** `ATR`
**Serial se IF=0 (bloqueado):** `AR`

## IOCTLs

| IOCTL | Código | Tipo |
|---|---|---|
| `IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_AUDIT_NO_RUNTIME` | `0x881` | Audit |
| `IOCTL_APPEX_49F_SAFE_VM_ENTRY_INT20_INJECT` | `0x882` | Runtime |

## Audit 0x881 — Validações

| Campo | Esperado |
|---|---|
| Runtime/Vmxon/Vmlaunch/Vmresume | 0 |
| Gates0x87D875873Blocked | 1 |
| SelfInt20PassRecorded | 1 |
| StableResultAbi | 1 |
| NoPublicStructExpansion | 1 |
| NoGuestRflagsForce | 1 |
| SingleInjectionOnly | 1 |
| SafetyChecksBeforeInjection | 1 |
| NoErrorCodeForTimer | 1 |
| DiagnosticsUseHeap | 1 |
| FailureMask | 0 |

## Runtime 0x882 — Resultados

### Cenário A: Injeção bem-sucedida

| Campo | Esperado |
|---|---|
| SafetyChecksPassed | 1 |
| GuestIF | 1 |
| GuestInterruptibilityAtCpuid | 0 |
| GuestActivityStateAtCpuid | 0 |
| InjectionPrepared | 1 |
| VmEntryIntrInfo | 0x80000020 |
| SerialBuffer | `ATR` |
| TimerHandlerReached | 1 |
| ReturnedAfterInterrupt | 1 |
| FinalExitReason | HLT (12) |
| VmxoffSucceeded | 1 |
| Sem BSOD | Sim |

### Cenário B: Bloqueado por segurança (IF=0)

| Campo | Esperado |
|---|---|
| SafetyChecksPassed | 0 |
| GuestIF | 0 |
| InjectSkipReason | 1 |
| InjectionPrepared | 0 |
| VmEntryIntrInfo | 0 |
| SerialBuffer | `AR` |
| Sem BSOD | Sim |
| Controlled fail | Sim |

## Arquivos

| Arquivo | Ação |
|---|---|
| `payloads/guest_safe_int20/src/main.asm` | Novo — CPUID no lugar de `int 0x20` |
| `payloads/guest_safe_int20/src/timer_handler.asm` | Novo — mesmo handler 4.9E |
| `payloads/guest_safe_int20/src/pf_handler.asm` | Novo |
| `payloads/guest_safe_int20/tools/build_payload.ps1` | Novo |
| `driver/appexhyper/vmx_helpers.asm` | +check_49f: safety checks + EXTERN globals |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +globals 49F, +audit, +runtime |
| `driver/appexhyper/inc/appexhyper.h` | +IOCTLs 0x881/0x882, +structs, +flags |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +declarations |
| `driver/appexhyper/driver.c` | +dispatch cases |
| `tests/native-backend/test_49f_safe_vm_entry_int20_inject.cpp` | Novo |

## Build

```powershell
cd payloads\guest_safe_int20\tools
powershell -File build_payload.ps1
```

SHA256: `030516DC867D515C8549A31443AB1D71CD82F0EBE72C19A4CA14013129F2533A`

## Próximos Passos

1. Build do driver com as modificações
2. Assinar `appexhyper.sys`
3. Iniciar serviço APPEXHyper
4. Rodar teste uma única vez
5. Se IF=0 (bloqueado): próxima fase ajusta STI no payload
6. Se injection OK (ATR): prosseguir com testes multi-injection

## Resultado da Execução (2026-06-25)

**Controlled fail seguro — IF=0 bloqueou injeção:**
- GuestRflagsAtCpuid: `0x46` (IF=0)
- InjectSkipReason: 1 (IF=0)
- SafetyChecksPassed: 0
- SerialBuffer: `AR`
- FinalExitReason: HLT
- Sem BSOD

## Atualização 4.9G (2026-06-25)

Criada Fase 4.9G (`STI-Enabled Safe INT20 Injection`) para resolver IF=0:
- **IOCTLs:** `0x883` (audit), `0x884` (runtime)
- **Payload:** `STI` + `NOP` antes de `CPUID` para ativar IF
- **Docs:** [FASE_4_9G_STI_SAFE_VM_ENTRY_INT20_INJECTION.md](./FASE_4_9G_STI_SAFE_VM_ENTRY_INT20_INJECTION.md)
- SHA256 payload: `0A8C0C1F239E01EE1A898DCECADE6E2B2CD9485DAD67A43B87CD39F021C6D0C1`
