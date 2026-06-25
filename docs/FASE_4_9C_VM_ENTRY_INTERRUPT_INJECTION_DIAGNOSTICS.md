# FASE 4.9C — VM-Entry Interrupt Injection Diagnostics Matrix

## Status

**BLOQUEADO** — Crash BSOD `SYSTEM_SERVICE_EXCEPTION (0x3b)` em `appexhyper!Appex49cIntrInjectionDiagMatrix+0x17e`.

Ver `FASE_4_9C_BSOD1_INTERRUPT_DIAG_FORENSICS.md` para análise forense completa.

## IOCTLs

| IOCTL | Code | Status |
|---|---|---|
| `IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX` | `0x875` | BLOQUEADO (BSOD1) |
| `IOCTL_APPEX_49C_INTR_INJECTION_DIAG_AUDIT` | `0x874` | OK (no-runtime) |
| `IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME` | `0x876` | OK (no-runtime, BSOD1 forensics) |

## BSOD1 — Resumo

- **Bugcheck:** `0x3b (SYSTEM_SERVICE_EXCEPTION)` com `c000001d (STATUS_ILLEGAL_INSTRUCTION)`
- **Instrução:** `vmread rdx,rax` em `Appex49cIntrInjectionDiagMatrix+0x17e`
- **Causa raiz:** `__vmx_vmread` executado após VMXOFF — VMCS fields não são acessíveis fora de VMX root mode
- **Arquivo:** `appex_48c_open_source_guided.c:8346`
- **Fix necessário:** Mover as 14 chamadas `__vmx_vmread` para antes de VMXOFF (dentro de `Appex48vSectionedPayloadLoader`)

## Audit No-Runtime

`IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME` (0x876) valida sem VMX:

- Runtime=0, VMXON=0, VMLAUNCH=0, VMRESUME=0
- OutputStructSizeExpected, OutputStructSizeUser
- MatrixCaseCount=0, MatrixCaseMax=0
- CaseArrayBoundsOk=1, ResultBufferBoundsOk=1
- FlightRecorderBoundsOk=1, NoUserPointerDereference=1
- Gate0x875Blocked=1, Gate0x873Blocked=1
- FailureMask=0
