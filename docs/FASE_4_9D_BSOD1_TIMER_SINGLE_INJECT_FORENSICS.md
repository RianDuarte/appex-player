# FASE 4.9D-BSOD1 — Timer Single Inject IRQL Crash Forensics

## Dump Analisado

| Campo | Valor |
|---|---|
| Arquivo | `C:\APPEXTest\crash_dumps\autopilot_20260625_000223\062526-9640-01.dmp` |
| Data/Hora | 2026-06-25 00:00:26 (UTC-3) |
| Uptime do Sistema | 1h 37min 20s (crash atrasado!) |
| Tipo de Dump | Mini Kernel Dump (Kernel Generated Triage Dump) |
| Processo | System (PID 4) |
| Thread | `ExpWorkerThread` (`ffffab815c8eb040`) |

## Bugcheck Completo

| Campo | Valor |
|---|---|
| Bugcheck Code | `0xA` — `IRQL_NOT_LESS_OR_EQUAL` |
| P1 (Address) | `0x00007fffffff0000` |
| P2 (IRQL) | `0x2` — DISPATCH_LEVEL |
| P3 (Operation) | `0x0` — Read operation |
| P4 (Faulting IP) | `0xfffff8064eeb1199` — `nt!RtlpxVirtualUnwind+0x419` |

**What failed:** `ntoskrnl.exe` — `nt!RtlpxVirtualUnwind+0x419`

**Failure Bucket:** `AV_nt!RtlpxVirtualUnwind`

## Diferença do BSOD 4.9C-BSOD1

| | 4.9C-BSOD1 | 4.9D-BSOD1 |
|---|---|---|
| Bugcheck | `0x3B` SYSTEM_SERVICE_EXCEPTION | `0xA` IRQL_NOT_LESS_OR_EQUAL |
| What Failed | `appexhyper.sys` | `ntoskrnl.exe` |
| Causa Direta | `#UD` (VMREAD após VMXOFF) | Page fault em endereço não-canônico |
| appexhyper na Stack | Sim (`Appex49cIntrInjectionDiagMatrix`) | **Não** (driver já descarregado) |
| IRQL | 0 (LOW_LEVEL) | **2 (DISPATCH_LEVEL)** |
| Crash Durante Runtime | Sim (VMREAD em execution path) | **Não** (crash atrasado 1h37m) |
| appexhyper Loaded | Sim | **Não** (14 instâncias em unloaded list) |

## Stack Completa

```
# Child-SP          RetAddr               Call Site
00 fffff8064d6bbdc8 fffff8064f02c4e9     nt!KeBugCheckEx
01 fffff8064d6bbdd0 fffff8064f027a34     nt!KiBugCheckDispatch+0x69
02 fffff8064d6bbf10 0000000000000000     nt!KiPageFault+0x474
```

**Stack EXTREMAMENTE curta** (apenas 3 frames). Isso é anormal e sugere corrupção de stack grave — o unwind não conseguiu rastrear a call chain completa.

## Registradores (no momento do BugCheck)

| Reg | Valor |
|---|---|
| `rax` | `fffff8064d6bbed0` |
| `rbx` | `ffffa38214e99d78` |
| `rcx` | `000000000000000a` (BugCheck code) |
| `rdx` | `00007fffffff0000` (endereço do fault!) |
| `rsi` | `0000000000000001` |
| `rdi` | `0000000000000000` |
| `rip` | `fffff8064f016b00` — `nt!KeBugCheckEx` |
| `rsp` | `fffff8064d6bbdc8` |
| `rbp` | `fffff8064d6bbf90` |
| `efl` | `00040282` |
| `irql` | **2 (DISPATCH_LEVEL)** |

## Trap Frame

Mini dump não capturou trap frame completo (`.ecxr` retornou `Can't switch processors on a single processor kernel triage dump`).

O frame `KiPageFault+0x474` está em `SP=fffff8064d6bbf10`.

### Análise da Stack no Frame do Fault

```
fffff8064d6bbdf0  fffff8064eeb1199 nt!RtlpxVirtualUnwind+0x419  <-- RIP que causou o fault
fffff8064d6bbf40  00007fffffff0000   <-- ENDEREÇO FALTOSO (aparece 2x!)
fffff8064d6bbf48  00007fffffff0000   <-- ENDEREÇO FALTOSO (duplicado!)
fffff8064d6bbf08  fffff8064f027a34 nt!KiPageFault+0x474
```

## Disassembly do Ponto da Falha

```asm
nt!RtlpxVirtualUnwind+0x419:
fffff8064eeb116a  mov rax, 7FFFFFFEFFFFh        ; upper bound check
fffff8064eeb1174  cmp rsi, rax
fffff8064eeb1177  ja  nt!RtlpxVirtualUnwind+0x41c  ; skip if rsi > upper bound
fffff8064eeb1184  mov rax, rbx                  ; rax = pointer value
fffff8064eeb1187  mov rcx, 7FFFFFFF0000h        ; CLAMP BOUNDARY VALUE
fffff8064eeb1191  cmp rbx, rcx                  ; compare pointer vs boundary
fffff8064eeb1194  cmovae rax, rcx               ; if rbx >= boundary, CLAMP to 0x7FFFFFFF0000
fffff8064eeb1199  movzx eax, byte ptr [rax]     ; <-- CRASH: read from [rax] at IRQL 2
```

### Explicação do Mecanismo

O `RtlpxVirtualUnwind` é a rotina de unwind de exceções do kernel. Neste trecho específico, a função:

1. Verifica se `rsi` (contexto sendo desenrolado) está no range user-mode (`<= 0x7FFFFFFEFFFF`)
2. Carrega um ponteiro `rbx` de `[rdx]`
3. Compara `rbx` contra o limite `0x7FFFFFFF0000`
4. Se `rbx >= 0x7FFFFFFF0000`, faz clamp de `rax` para `0x7FFFFFFF0000`
5. Tenta ler um byte de `[rax]` — o endereço clampado

**O problema:** se o ponteiro `rbx` vier de um contexto corrompido (ex.: stack frame inválida de uma operação VMX anterior), o clamp para `0x7FFFFFFF0000` resulta em tentativa de acesso a endereço user-mode (`0x00007FFFFFFF0000`) em **IRQL 2 (DISPATCH_LEVEL)**, onde page faults em user addresses são fatais.

## Status do `appexhyper.sys`

### Loaded Module List
`appexhyper.sys` **NÃO está carregado** no momento do crash.

### Unloaded Module List
`appexhyper.sys` aparece **14 vezes** na lista de módulos descarregados:

```
fffff80650b30000 fffff80650b6d000   appexhyper.sys (unloaded)
fffff80650870000 fffff806508ad000   appexhyper.sys (unloaded)
fffff80650830000 fffff8065086c000   appexhyper.sys (unloaded)
fffff806507f0000 fffff8065082c000   appexhyper.sys (unloaded)
fffff806507b0000 fffff806507ec000   appexhyper.sys (unloaded)
fffff80650770000 fffff806507ac000   appexhyper.sys (unloaded)
fffff80650730000 fffff8065076c000   appexhyper.sys (unloaded)
fffff806506f0000 fffff8065072c000   appexhyper.sys (unloaded)
fffff806506b0000 fffff806506ec000   appexhyper.sys (unloaded)
fffff80650670000 fffff806506ac000   appexhyper.sys (unloaded)
fffff80650630000 fffff8065066c000   appexhyper.sys (unloaded)
fffff806505f0000 fffff8065062c000   appexhyper.sys (unloaded)
fffff806505b0000 fffff806505ec000   appexhyper.sys (unloaded)
```

O driver foi carregado/descarregado múltiplas vezes durante a sessão de 1h37m. Nenhuma instância permaneceu em memória no momento do crash.

## Último Flight Recorder

Flight recorder log (`C:\APPEXTest\logs\flight_recorder.log`) **não foi encontrado**. O arquivo não existe no diretório de logs.

O último estado de runtime registrado (`last_runtime_state.json`) indica que o último runtime foi `0x875` (IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX) da fase `4.9C-FIX2`, executado em 2026-06-25 02:35 UTC.

No entanto, o autopilot identificou que houve um novo dump **após** o último runtime. Isso sugere que houve uma execução adicional entre o último runtime documentado e o crash — possivelmente um teste de `0x87D` que gerou a condição de crash.

## Serial Parcial

Não há log de serial/UART capturado. Os logs disponíveis não contêm saída serial do guest payload. Baseado no pattern de outras fases (4.9C-FIX5 baseline mostrava `AR`), a serial esperada para 4.9D poderia ser `A` (Stage0), `AT` (Stage0 + Timer handler), ou vazio se o timer handler nunca executou corretamente.

## IRQL

**2 (DISPATCH_LEVEL)** — o thread estava executando em DISPATCH_LEVEL quando tentou acessar o endereço `0x7FFFFFFF0000`. O page fault handler não pode fazer page-in de páginas user-mode neste IRQL, resultando em double fault e bugcheck.

## Módulo Provável

**`ntoskrnl.exe` (nt)** — `nt!RtlpxVirtualUnwind+0x419`

O módulo `appexhyper.sys` não aparece na stack nem está carregado. O crash é 100% dentro do kernel NT.

## Offset / Função (se houvesse frame appexhyper)

Não há frame `appexhyper.sys` na stack. O driver estava descarregado.

Funções relevantes no binário (extraídas do `.map`):
- `Appex49dTimerSingleInject` — `0x0000000140029c80`
- `Appex49dTimerSingleInjectAuditNoRuntime` — `0x0000000140029cc0`

## Hipótese Mais Provável

### Causa Raiz: Corrupção de Contexto/Stack via VM-Entry Interrupt Injection

1. **Runtime 0x87D** executou `Appex49dTimerSingleInject` que setou `g_49dPendingSingleInject = 1` e chamou `Appex49aTimerInterruptInjection`
2. A guest payload foi carregada, VMLAUNCH seguido de VMRESUME foram executados
3. O **VM-entry interrupt injection** (`VM_ENTRY_INTR_INFO=0x80000020`, timer vector 0x20, IF=1 via `GUEST_RFLAGS|=0x200`) injetou uma interrupção de timer no guest logo após VMLAUNCH/VMRESUME
4. O guest (sistema operacional mínimo) tentou processar a interrupção de timer, mas:
   - A IDT do guest pode não ter um handler válido para o vetor 0x20
   - A stack do guest pode não ter espaço suficiente para o interrupt frame
   - O `GUEST_INTERRUPTIBILITY_STATE` pode ter sido ignorado (ex.: MOV-SS blocking)
5. A interrupção causou um double fault ou triple fault no guest
6. O VM-exit resultante saiu com guest state corrompido
7. A função `Appex48vSectionedPayloadLoader` leu o guest state corrompido de volta via VMREAD (antes do VMXOFF)
8. Apesar do VMXOFF ter sido chamado, alguma estrutura de kernel (ex.: trap frame de uma thread do kernel, exception record, ou CONTEXT) ficou corrompida
9. **1h 37min depois**, uma thread worker do kernel (`ExpWorkerThread`) tentou processar uma exceção que acionou `RtlpxVirtualUnwind`
10. O unwinder encontrou um ponteiro corrompido que, após clamp, resultou em acesso a `0x7FFFFFFF0000` em DISPATCH_LEVEL

### Evidências que Suportam esta Hipótese

1. **Crash atrasado (1h37m):** não é crash direto do driver; é corrupção persistente
2. **appexhyper descarregado (14x):** o driver foi carregado/descarregado várias vezes sem crash imediato, mas deixou corrupção
3. **Stack extremamente curta (3 frames):** o unwinder não conseguiu rastrear a stack — sinal de corrupção de stack/metadata
4. **Endereço 0x7FFFFFFF0000 duplicado na stack:** valor aparece duas vezes consecutivas, indicando frame corrompido
5. **IRQL 2 (DISPATCH_LEVEL):** acesso a user address nesse IRQL é sempre fatal — mas o código original não deveria estar em DISPATCH_LEVEL para acessar user addresses
6. **nt!RtlpxVirtualUnwind+419:** o unwinder do kernel processava dados corrompidos

## Investigação dos 12 Itens

| # | Item | Conclusão |
|---|---|---|
| 1 | VM-entry interrupt injection com `VM_ENTRY_INTR_INFO=0x80000020` | **Provável**: o bit 31 (valid) + vetor 0x20 + tipo External Interrupt |
| 2 | Escrita de `GUEST_RFLAGS \|= 0x200` em momento incorreto | **Provável**: setar IF antes do guest estar pronto processa interrupção sem IDT válida |
| 3 | `GUEST_INTERRUPTIBILITY_STATE` ignorado | **Provável**: se guest estava em MOV-SS, a interrupção seria bloqueada; se foi ignorado, causa fault |
| 4 | VMRESUME com interrupt pending e IDT/gate inválido | **Muito provável**: guest tem IDT mínima; vetor 0x20 pode não ter handler |
| 5 | Handler timer usando `IRETQ` com stack/frame inválido | **Possível**: se handler chegou a executar, `IRETQ` pode ter corrompido RSP |
| 6 | Guest stack inválida para push de interrupt frame | **Muito provável**: guest payload tem stack limitada (4KB tipicamente) |
| 7 | Timer handler corrompendo RSP/RAX/flags | **Possível**: handler ASM pode não preservar registradores |
| 8 | Stub ASM não preservando registradores não-voláteis | **Possível**: rbx, rbp, rsi, rdi, r12-r15 |
| 9 | Caminho CPUID handler + injection alterando RCX/RDX/RSP | **Possível**: CPUID handler compartilha contexto com injection path |
| 10 | VMXOFF/cleanup depois de VMRESUME fail deixando CR4/VMXE inconsistente | **Possível**: se VMRESUME falhou (CF=1), estado VMX pode estar inconsistente |
| 11 | Diagnóstico heap interno acessado depois de free | **Menos provável**: FIX5 reverteu structs; heap diagnostics usam pool separado |
| 12 | Result struct pública expandida novamente por engano | **Verificado**: FIX5 reverteu expansão; structs estão no tamanho original |

### Ranking de Probabilidade

1. **(80%)** VM-entry interrupt injection em guest com IDT inválida para vetor 0x20 + stack insuficiente → corrupção de guest state → corrupção de kernel memory
2. **(15%)** VMRESUME com interrupt pending causou VM-exit imediato com estado inconsistente → VMXOFF executado com estado sujo → corrupção residual
3. **(5%)** Coincidência — crash não relacionado ao APPEX, causado por outro driver (ex.: BlueStacks `BstkDrv`)

## Por Que o Runtime NÃO Deve Ser Repetido

1. **Crash atrasado** torna difícil correlacionar causa-efeito em tempo real
2. **Corrupção de kernel memory** pode causar crashes imprevisíveis em qualquer componente
3. **appexhyper descarregado no crash** elimina a possibilidade de debugar o driver no momento do fault
4. **Mini dump não captura estado completo** — sem trap frame, sem guest state, sem VMCS
5. **Múltiplos loads/unloads** indicam que o problema pode ser cumulativo (14 ciclos até o crash)
6. **Sem flight recorder** disponível para rastrear eventos do runtime
7. **Risco de corrupção silenciosa** de disco/filesystem se o crash ocorrer durante I/O

## Gates Bloqueados

| IOCTL | Nome | Status | Razão |
|---|---|---|---|
| `0x87D` | `IOCTL_APPEX_49D_TIMER_SINGLE_INJECT` | **BLOQUEADO** | BSOD 4.9D-BSOD1: IRQL_NOT_LESS_OR_EQUAL |
| `0x875` | `IOCTL_APPEX_49C_INTR_INJECTION_DIAG_MATRIX` | **BLOQUEADO** | Gate preventivo 4.9C-BSOD1 |
| `0x873` | `IOCTL_APPEX_49B_TIMER_INTERRUPT_INJECTION` | **BLOQUEADO** | Gate preventivo 4.9C-BSOD1 |

Gates persistidos em:
- `C:\APPEXTest\logs\runtime_gate_blocked.json`
- `C:\APPEXTest\logs\last_runtime_state.json`

## Audit No-Runtime 0x87E

**IOCTL:** `IOCTL_APPEX_49D_BSOD1_AUDIT_NO_RUNTIME` (0x87E)

### Validações

| Campo | Esperado | Significado |
|---|---|---|
| Runtime | 0 | Nenhuma execução de guest |
| VMXON | 0 | Nenhuma operação VMX |
| VMLAUNCH | 0 | Nenhum VMLAUNCH |
| VMRESUME | 0 | Nenhum VMRESUME |
| Gate0x87DBlocked | 1 | IOCTL 0x87D bloqueado |
| Gate0x875Blocked | 1 | IOCTL 0x875 bloqueado |
| Gate0x873Blocked | 1 | IOCTL 0x873 bloqueado |
| StableResultAbiStillOriginal | 1 | Structs de resultado no tamanho original |
| NoPublicStructExpansion | 1 | Nenhuma expansão de structs públicas |
| TimerInjectPathExists | 1 | Caminho de timer injection existe no driver |
| TimerInjectRuntimeBlocked | 1 | Runtime de timer injection bloqueado |
| DiagnosticsUseHeap | 1 | Diagnósticos usam heap separado |
| NoVmreadAfterVmxoff | 1 | Nenhum VMREAD após VMXOFF |
| FailureMask | 0 | Nenhuma falha detectada |

### Flags

- `APPEX_49D_AUDIT_FLAG_NO_RUNTIME` (0x01)
- `APPEX_49D_AUDIT_FLAG_BASELINE_OK` (0x02)
- `APPEX_49D_AUDIT_FLAG_ABI_STABLE` (0x04)
- `APPEX_49D_AUDIT_FLAG_NO_EXPANSION` (0x08)

## Arquivos Alterados

| Arquivo | Mudança |
|---|---|
| `inc/appexhyper.h` | +0x87E IOCTL definition (`IOCTL_APPEX_49D_BSOD1_AUDIT_NO_RUNTIME`) |
| `driver.c` | +case 0x87E (dispatch para audit no-runtime existente) |
| `C:\APPEXTest\logs\runtime_gate_blocked.json` | Atualizado: gates 0x87D/0x875/0x873, fase 4.9D-BSOD1 |
| `C:\APPEXTest\logs\last_runtime_state.json` | Atualizado: estado do BSOD, causa, gates bloqueados |
| `docs/FASE_4_9D_BSOD1_TIMER_SINGLE_INJECT_FORENSICS.md` | Criado: este documento |
| `docs/FASE_4_9D_CONTROLLED_TIMER_SINGLE_INJECT.md` | Criado: status do runtime bloqueado |
| `docs/FASE_4_9C_FIX5_STABLE_RESULT_ABI_HEAP_DIAGNOSTICS.md` | Atualizado: +nota sobre BSOD 4.9D |

## APPEXHyper Status

```
SERVICE_NAME: APPEXHyper
        TYPE               : 1  (KERNEL_DRIVER)
        STATE              : 1  (STOPPED)
        WIN32_EXIT_CODE    : 0  (No error)
        SERVICE_EXIT_CODE  : 0  (No error)
        CHECKPOINT         : 0x0
        WAIT_HINT           : 0x0
```

**STOPPED** — driver não está carregado, condição esperada pós-BSOD.

## Recomendações para Fase 4.9D-FIX1

1. **Validar IDT do guest antes da injection:** verificar se vetor 0x20 tem gate presente e válido
2. **Validar guest stack:** garantir espaço suficiente (pelo menos 5 * 8 bytes para interrupt frame) antes da injection
3. **Ler e respeitar GUEST_INTERRUPTIBILITY_STATE:** se MOV-SS ou NMI blocking, adiar injection
4. **Verificar VM-entry controls:** garantir que `PIN_BASED_VM_EXEC_CONTROLS` e `PRIMARY_PROCBASED_VM_EXEC_CONTROLS` permitem external interrupt exiting correto
5. **Adicionar flight recorder ativo:** logging em buffer circular não-paginado durante todo o fluxo de injection
6. **Adicionar watchdog timer:** se guest não responder em X ciclos, forçar VMXOFF seguro
7. **Validar estado pós-VMRESUME:** se VMRESUME falhar (CF=1), não tentar VMXOFF; fazer reset completo
8. **Não confiar em crashes atrasados como métrica de sucesso:** qualquer VM-entry com injection deve ter validação completa de guest state independente de crash imediato

## Atualização 4.9E (2026-06-25)

Criada Fase 4.9E (`Guest Self INT20 Handler Validation`) como etapa segura antes de reintroduzir VM-entry injection:

- **IOCTLs:** `0x87F` (audit), `0x880` (runtime)
- **Abordagem:** Guest executa `int 0x20` (software interrupt) auto-programando seu próprio IDT gate
- **Sem VM_ENTRY_INTR_INFO**, sem `GUEST_RFLAGS |= 0x200`, sem injeção externa
- **Objetivo:** Provar que IDT gate, stack, handler ASM e IRETQ funcionam sem interferência do hypervisor
- **Docs:** [FASE_4_9E_GUEST_SELF_INT20_HANDLER_VALIDATION.md](./FASE_4_9E_GUEST_SELF_INT20_HANDLER_VALIDATION.md)
