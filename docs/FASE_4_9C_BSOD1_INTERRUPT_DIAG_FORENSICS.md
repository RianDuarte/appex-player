# FASE 4.9C-BSOD1 — Interrupt Injection Diagnostics Crash Forensics

## Dump Analisado

| Campo | Valor |
|---|---|
| Arquivo | `C:\APPEXTest\crash_dumps\autopilot_20260624_222824\062426-9875-01.dmp` |
| Data/Hora | 2026-06-24 22:22:40 (UTC-3) |
| Processo | `test_49c_diag.exe` |
| Driver | `appexhyper.sys` (build 6A3C82A3, 2026-06-24 22:21:39) |
| Imagem | `appexhyper.sys` |
| Módulo base | `fffff80652b50000` |
| Tamanho | `0x3B000` |

## Bugcheck Completo

| Campo | Valor |
|---|---|
| Bugcheck Code | `0x3b` — `SYSTEM_SERVICE_EXCEPTION` |
| P1 (NTSTATUS) | `c000001d` — `STATUS_ILLEGAL_INSTRUCTION` |
| P2 (RIP) | `fffff80652b796fe` (`appexhyper!Appex49cIntrInjectionDiagMatrix+0x17e`) |
| P3 (Context) | `ffff808fe5bacb40` |
| P4 | `0` |

**Failure Bucket:** `0x3B_C000001D_appexhyper!Appex49cIntrInjectionDiagMatrix`

## Offset / Função

| Campo | Valor |
|---|---|
| Module base | `fffff80652b50000` |
| RIP | `fffff80652b796fe` |
| Offset no módulo | `0x296fe` |
| Função | `Appex49cIntrInjectionDiagMatrix` |
| Offset na função | `+0x17e` |
| Função inicia em | `fffff80652b79580` (`0x296fe - 0x17e = 0x29580`) |

## Stack Completa

```
# Child-SP          RetAddr               Call Site
00 ffff808fe5bad560 fffff80652b54cb1     appexhyper!Appex49cIntrInjectionDiagMatrix+0x17e
01 ffff808fe5bad750 00000000             appexhyper!AppexDeviceControl+0x2a71

--- Exception path ---
    nt!KeBugCheckEx (0x3b, c000001d, fffff80652b796fe, ffff808fe5bacb40)
    nt!KiBugCheckDispatch+0x69
    nt!KiSystemServiceHandler+0x7c
    nt!RtlpExecuteHandlerForException+0xf
    nt!RtlDispatchException+0x2f3
    nt!KiDispatchException+0x1ae
    nt!KiExceptionDispatch+0x13c
    nt!KiInvalidOpcodeFault+0x32d  (TrapFrame @ ffff808fe5bad3d0)
--> appexhyper!Appex49cIntrInjectionDiagMatrix+0x17e
```

## Registradores (no contexto do crash)

| Reg | Valor |
|---|---|
| `rax` | `0000000000006820` — VMCS field encoding for `GUEST_RFLAGS` (full width, type=guest state) |
| `rbx` | `ffffdc06758cc2c0` |
| `rcx` | `ffffdc06758cc3b8` |
| `rdx` | `ffffa489702e1258` — destino do VMREAD (endereço de `val` no stack) |
| `rsi` | `ffffdc06857edda0` |
| `rdi` | `0` |
| `rip` | `fffff80652b796fe` — `vmread rdx,rax` |
| `rsp` | `ffff808fe5bad560` |
| `rbp` | `ffff808fe5bad850` |
| `cs` | `0010` (CPL=0, kernel) |
| `efl` | `00050246` |
| `irql` | `0 (LOW_LEVEL)` |

## Instrução em RIP

```asm
appexhyper!Appex49cIntrInjectionDiagMatrix+0x17e:
fffff80652b796f9  mov     eax,6820h         ; rax = VMCS field 0x6820 (GUEST_RFLAGS)
fffff80652b796fe  vmread  rdx,rax           ; #UD — not in VMX root mode!
fffff80652b79701  jbe     +0x187            ; CF/ZF from VMREAD (never reached)
fffff80652b79703  mov     [rbx+38h],rdx     ; Result->GuestRflagsBefore = val
```

Depois da primeira `vmread` que crasha, seguem mais 14 `vmread` com campos 0x6824, 0x0600, 0x4012, 0x400C, 0x4000, 0x4002, 0x401E, 0x6802, 0x6804, 0x6806, 0x6808, 0x0802, 0x1402.

## Causa Provável

**VMREAD após VMXOFF.**

A função `Appex49cIntrInjectionDiagMatrix` (`appex_48c_open_source_guided.c:8311`) faz:

1. Chama `Appex48vSectionedPayloadLoader` que executa a guest payload, faz VMRESUME, captura resultados e **executa VMXOFF** ao final.
2. Após o retorno, na linha 8346, executa `__vmx_vmread(0x6820, &val)` para ler campos do VMCS.

O comentário no código (linha 8343) diz:
> *"These are read-only after VMXOFF and should still be accessible"*

**Isso está INCORRETO.** Após `VMXOFF`, o processador não está mais em VMX root mode. A instrução `VMREAD` gera `#UD` (undefined instruction) quando executada fora de VMX root mode.

O crash não é uma falha de VMREAD (ZF=1 por campo inválido) — é uma exceção `#UD` porque o processador não suporta `VMREAD` sem estar em VMX root mode.

### Detalhamento

| Item | Descrição |
|---|---|
| Bug | `__vmx_vmread` intrinsec compila para `vmread` que requer VMX root mode |
| Onde | `appex_48c_open_source_guided.c:8346-8359` |
| Bloco | `{ UINT64 val; if (__vmx_vmread(0x6820, &val) == 0) ... }` |
| Root cause | 14 chamadas `__vmx_vmread` executadas **após** VMXOFF |
| Efeito | `vmread` → `#UD` → `KiInvalidOpcodeFault` → `KiExceptionDispatch` → `KeBugCheckEx(0x3b, c000001d)` |

### Checklist das 10 causas potenciais

| # | Causa | Verificado |
|---|---|---|
| 1 | Ponteiro nulo em struct de resultado | NÃO — rbx (Result) é válido |
| 2 | Escrita fora do buffer de saída | NÃO — crash antes de escrever |
| 3 | Tabela de casos maior que buffer | N/A — sem casos no runtime |
| 4 | Ponteiro usermode no kernel | NÃO — tudo kernel |
| 5 | RtlCopyMemory com tamanho errado | NÃO — crash em vmread |
| 6 | Flight recorder fora da struct | NÃO — crash antes do flight recorder |
| 7 | **VMREAD/VMWRITE com campo/endereço inválido** | **SIM — VMREAD executado fora de VMX root** |
| 8 | Cleanup após VMRESUME fail | NÃO — 48v retornou, VMXOFF já feito |
| 9 | Stub ASM corrompendo RSP/RBP | NÃO — crash no driver, não no stub |
| 10 | Result struct com tamanho diferente | NÃO — crash em vmread interno |

## Gate / Block

Persistent gates ativados:

| IOCTL | Nome | Status |
|---|---|---|
| `0x875` | `IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX` | BLOQUEADO |
| `0x873` | `IOCTL_APPEX_49B_TIMER_INTERRUPT_INJECTION` | BLOQUEADO |

Arquivos atualizados:
- `C:\APPEXTest\logs\runtime_gate_blocked.json`
- `C:\APPEXTest\logs\last_runtime_state.json`

## Audit No-Runtime Criado

| Campo | Valor |
|---|---|
| IOCTL | `0x876` — `IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME` |
| Struct | `APPEX_49C_BSOD1_AUDIT_RESULT` |
| Flags | `NO_RUNTIME \| GATES_BLOCKED \| NO_USER_PTR \| BOUNDS_OK \| FINAL_PASS` |
| FailureMask | `0x0` |

## APPEXHyper Status

| Campo | Valor |
|---|---|
| Estado | `STOPPED` |
| Tipo | `KERNEL_DRIVER` |
| Início | `DEMAND_START` |
| Binário | `\??\C:\Users\Rian\Desktop\appex player\driver\appexhyper\build\appexhyper.sys` |

## Arquivos Alterados

| Arquivo | Mudança |
|---|---|
| `driver/appexhyper/inc/appexhyper.h` | Add `IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME` (0x876), struct `APPEX_49C_BSOD1_AUDIT_RESULT`, flags |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | Add `Appex49cBsod1AuditNoRuntime` declaration |
| `driver/appexhyper/appex_48c_open_source_guided.c` | Add `Appex49cBsod1AuditNoRuntime` implementation |
| `driver/appexhyper/driver.c` | Add case `IOCTL_APPEX_49C_BSOD1_AUDIT_NO_RUNTIME` |
| `C:\APPEXTest\logs\runtime_gate_blocked.json` | Block 0x875 and 0x873 |
| `C:\APPEXTest\logs\last_runtime_state.json` | Update to 4.9C-BSOD1 |

## Por que runtime não deve ser repetido

Repetir `IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX` (0x875) causará o mesmo BSOD `SYSTEM_SERVICE_EXCEPTION` porque:

1. `Appex48vSectionedPayloadLoader` sempre termina com VMXOFF
2. `__vmx_vmread` sempre será executado após VMXOFF
3. A instrução `vmread` sempre gerará `#UD` fora de VMX root mode
4. O bugcheck `0x3B` é inevitável sem correção no código

**Próximo passo:** Remover ou proteger as 14 chamadas `__vmx_vmread` para que sejam executadas **antes** de VMXOFF (dentro de `Appex48vSectionedPayloadLoader` ou movendo o bloco de leitura VMCS para antes da limpeza).

## FIX1 — Resolução (4.9C-FIX1)

**Status:** BSOD resolvido. Ver `FASE_4_9C_FIX1_PRE_VMXOFF_DIAGNOSTICS.md`.

**Resumo FIX1:**
- Removido bloco de 14 `__vmx_vmread` pós-VMXOFF de `Appex49cIntrInjectionDiagMatrix`
- Criado `Appex49cCaptureVmcsDiagnosticsBeforeVmlaunch` que captura campos VMCS enquanto VMX está ativo (após VMPTRLD, antes de VMLAUNCH)
- Testado: IOCTL 0x875 completa sem BSOD (DeviceIoControl ok=True)
- Audit 0x877 criado: `IOCTL_APPEX_49C_FIX1_PRE_VMXOFF_DIAG_AUDIT_NO_RUNTIME`
