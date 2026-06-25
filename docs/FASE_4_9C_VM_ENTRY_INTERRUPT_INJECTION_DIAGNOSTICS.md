# FASE 4.9C — VM-Entry Interrupt Injection Diagnostics Matrix

## Status

**FIX2 EM PROGRESSO** — BSOD resolvido. Capture seguro implementado (via build base struct). VMLAUNCH baseline falha persistente (issue pré-existente).

Ver `FASE_4_9C_BSOD1_INTERRUPT_DIAG_FORENSICS.md` para análise forense.
Ver `FASE_4_9C_FIX1_PRE_VMXOFF_DIAGNOSTICS.md` para FIX1.
Ver `FASE_4_9C_FIX2_BASELINE_PAYLOAD_DIAGNOSTICS.md` para FIX2.

## IOCTLs

| IOCTL | Code | Status |
|---|---|---|
| `IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX` | `0x875` | BLOQUEADO (gates) |
| `IOCTL_APPEX_49C_INTR_INJECTION_DIAG_AUDIT` | `0x874` | OK |
| `IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME` | `0x876` | OK (FailureMask=0) |
| `IOCTL_APPEX_49C_FIX1_PRE_VMXOFF_DIAG_AUDIT_NO_RUNTIME` | `0x877` | OK |
| `IOCTL_APPEX_49C_FIX2_BASELINE_AUDIT_NO_RUNTIME` | `0x878` | OK |

## Timeline

| Evento | Status |
|---|---|
| BSOD1 (0x3B) — VMREAD após VMXOFF | Corrigido FIX1 |
| FIX1 — captura com `__vmx_vmread` causa exceção | Corrigido FIX2 |
| FIX2 — captura via build base struct (sem vmread) | OK |
| VMLAUNCH baseline falha | Pendente (pré-existente) |
