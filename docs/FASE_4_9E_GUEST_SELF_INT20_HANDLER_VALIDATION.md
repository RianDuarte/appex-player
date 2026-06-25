# FASE 4.9E — Guest Self INT20 Handler Validation

## Status

**PENDENTE** — Aguardando execução após aprovação dos audits.

## Objetivo

Validar o timer handler do guest, IDT gate descriptor, stack e `IRETQ` **sem usar VM-entry interrupt injection**. A fase 4.9D causou BSOD atrasado (`IRQL_NOT_LESS_OR_EQUAL`) após tentar `VM_ENTRY_INTR_INFO=0x80000020`. Antes de tentar injeção externa novamente, precisamos provar que o próprio guest consegue executar `int 0x20`, entrar no handler, fazer `IRETQ` e retornar ao main de forma limpa.

## Por Que 4.9E Não Usa VM-Entry Injection

| Aspecto | 4.9D (BSOD) | 4.9E (Seguro) |
|---|---|---|
| Interrupt Source | VM-entry injection (externo) | `int 0x20` (software, guest-driven) |
| `VM_ENTRY_INTR_INFO` | `0x80000020` | **NÃO USADO** |
| `GUEST_RFLAGS \|= 0x200` | Sim (força IF) | **NÃO USADO** |
| IDT Gate Setup | Via hypervisor (loader) | Auto-escrito pelo guest |
| Momento do Crash | 1h37m atrasado (corrupção) | N/A (sem injeção externa) |
| appexhyper no Dump | Descarregado (14x unloaded) | N/A |
| Stack Corrompida | Sim (3 frames apenas) | Não (interrupção puramente guest) |

## Por Que 4.9D Continua Bloqueada

- BSOD confirmado: `0xA` IRQL_NOT_LESS_OR_EQUAL em `nt!RtlpxVirtualUnwind+0x419`
- Crash atrasado (1h37m) indica corrupção persistente de kernel memory
- Causa provável: VM-entry interrupt injection com guest state inválido
- 14 instâncias de `appexhyper.sys` na unloaded module list
- Gates `0x87D`, `0x875`, `0x873` bloqueados permanentemente

## Fluxo do Guest (Payload 49E)

```
1. OUT 'A'                      <- guest alive
2. Write IDT gate vector 0x20   <- guest programa seu próprio IDT
3. int 0x20                     <- SOFTWARE interrupt (não VM-entry injection)
4. [CPU vectors to timer_handler @ 0x0400 via IDT]
5. timer_handler: OUT 'T'       <- handler reached
6. timer_handler: IRETQ         <- retorno limpo
7. OUT 'R'                      <- returned successfully
8. HLT                          <- VM-exit com razão 12 (HLT)
```

**Serial esperado:** `ATR`

## Layout de Memória do Guest

| Seção | GPA | Conteúdo |
|---|---|---|
| `.text` | `0x0000` | Main: OUT 'A', write IDT gate, INT 0x20, OUT 'R', HLT |
| `.pf_handler` | `0x0300` | #PF handler (não usado, presente para IDT gate 14) |
| `.timer_handler` | `0x0400` | Timer handler: OUT 'T', write status, IRETQ |
| `.data` | `0x0500` | Dados (byte 'T') |
| `.bss` | `0x0600` | BSS (64 bytes zerados) |
| `.status` | `0x0640` | Status magic (escrito pelo handler) |
| GDT | `0x0700` | GDT (escrito pelo loader) |
| IDT | `0x0800` | IDT (gate 14 escrito pelo loader, gate 0x20 pelo guest) |
| PT | `0x1000` | Page Tables (identity map) |
| Stack | `0x6000` | Guest stack (4KB) |

## IOCTLs

| IOCTL | Código | Tipo | Descrição |
|---|---|---|---|
| `IOCTL_APPEX_49E_SELF_INT20_AUDIT_NO_RUNTIME` | `0x87F` | Audit | Validação sem runtime |
| `IOCTL_APPEX_49E_SELF_INT20_HANDLER_VALIDATION` | `0x880` | Runtime | Execução única do guest |

## Audit 0x87F — Validações

| Campo | Esperado | Significado |
|---|---|---|
| Runtime | 0 | Nenhuma execução de guest |
| VMXON | 0 | Nenhuma operação VMX |
| VMLAUNCH | 0 | Nenhum VMLAUNCH |
| VMRESUME | 0 | Nenhum VMRESUME |
| Gates0x87D875873Blocked | 1 | Gates de risco bloqueados |
| StableResultAbi | 1 | Structs de resultado estáveis |
| NoPublicStructExpansion | 1 | Nenhuma expansão de structs públicas |
| NoVmEntryInterruptInjection | 1 | Nenhum VM_ENTRY_INTR_INFO usado |
| NoGuestRflagsForce | 1 | Nenhum GUEST_RFLAGS forçado |
| PayloadSelfInt20Available | 1 | Payload 49E compilado |
| TimerVector | 0x20 | Vetor 0x20 (timer) |
| TimerHandlerPresent | 1 | Handler timer existe |
| TimerHandlerUsesIretq | 1 | Handler usa IRETQ (não RET) |
| IdtVector20Present | 1 | Gate IDT 0x20 presente (self-written) |
| GdtSelector10Valid | 1 | Selector CS 0x10 válido |
| FailureMask | 0 | Nenhuma falha |

## Runtime 0x880 — Resultados Esperados

| Campo | Esperado |
|---|---|
| DeviceIoControl | TRUE |
| HeaderValid | 1 |
| VmlaunchSucceeded | 1 |
| SerialBuffer | `ATR` |
| TimerHandlerReached | 1 |
| ReturnedAfterInterrupt | 1 |
| SelfInt20Executed | 1 |
| FinalExitReason | 12 (HLT) |
| VmxoffSucceeded | 1 |
| FailureMask | 0 |
| Sem BSOD/Freeze | Sim |
| APPEXHyper | STOPPED |

## Falhas Possíveis

| Código | Significado |
|---|---|
| `FAIL_IDT_VECTOR20_INVALID` (0x8000) | Gate IDT 0x20 inválido ou não presente |
| `FAIL_TIMER_HANDLER_NOT_REACHED` (0x400) | 'T' não encontrado na serial |
| `FAIL_IRET_RETURN_FAILED` (0x10000) | 'R' não encontrado após 'T' |
| `FAIL_UNEXPECTED_EXCEPTION` (0x80000) | Exceção inesperada no guest |
| `FAIL_FINAL_HLT_NOT_REACHED` (0x20000) | Exit reason não foi HLT (12) |
| `FAIL_SERIAL_MISMATCH` (0x40000) | Serial não correspondeu a ATR |

## Regras de Segurança

- NÃO usar `VM_ENTRY_INTR_INFO`
- NÃO escrever `GUEST_RFLAGS |= 0x200`
- NÃO executar `0x87D`, `0x875`, `0x873`
- NÃO testar NMI ou external interrupt
- Executar runtime `0x880` no máximo UMA vez após audits
- Se BSOD/freeze ocorrer, não repetir; rodar autopilot e bloquear

## Teste

```bash
# Build do payload
cd payloads/guest_self_int20/tools
powershell -File build_payload.ps1

# Copiar para APPEXTest
copy build\payload_49e.apxv C:\APPEXTest\

# Compilar e executar teste
cd tests/native-backend
cl /EHsc test_49e_self_int20_handler.cpp /Fe:test_49e_self_int20_handler.exe
copy test_49e_self_int20_handler.exe C:\APPEXTest\
C:\APPEXTest\test_49e_self_int20_handler.exe
```

## Arquivos

| Arquivo | Descrição |
|---|---|
| `payloads/guest_self_int20/src/main.asm` | Guest main: OUT 'A', write IDT gate, INT 0x20, OUT 'R', HLT |
| `payloads/guest_self_int20/src/timer_handler.asm` | Timer handler @ 0x0400: OUT 'T', write status, IRETQ |
| `payloads/guest_self_int20/src/pf_handler.asm` | #PF handler @ 0x0300 (IDT gate 14) |
| `payloads/guest_self_int20/tools/build_payload.ps1` | Build script |
| `driver/appexhyper/inc/appexhyper.h` | +IOCTLs, +structs, +flags 49E |
| `driver/appexhyper/inc/appex_48c_open_source_guided.h` | +function declarations |
| `driver/appexhyper/appex_48c_open_source_guided.c` | +audit & runtime implementations |
| `driver/appexhyper/driver.c` | +dispatch cases 0x87F, 0x880 |
| `tests/native-backend/test_49e_self_int20_handler.cpp` | Teste |

## Próximos Passos

Se 4.9E passar (serial ATR, FailureMask=0):
1. Confirmar que o guest consegue executar `int 0x20` e retornar via `IRETQ`
2. Confirmar que IDT gate 0x20 está corretamente programado
3. Confirmar que stack do guest é suficiente para interrupt frame
4. Prosseguir para 4.9F: Safe VM Entry INT20 Injection com handler validado

## Resultado da Execução (2026-06-25)

**PASS** — Executado com sucesso:
- Serial: `ATR`
- TimerHandlerReached: 1
- ReturnedAfterInterrupt: 1
- SelfInt20Executed: 1
- FinalExitReason: HLT (12)
- VmxoffSucceeded: 1
- Sem BSOD, sem minidump novo

## Atualização 4.9F (2026-06-25)

Criada Fase 4.9F (`Safe VM Entry INT20 Injection`) estendendo o handler validado:
- **IOCTLs:** `0x881` (audit), `0x882` (runtime)
- **Safety checks:** IF, Interruptibility, Activity State ANTES da injection
- **Sem forçar RFLAGS.IF** — se IF=0, retorna controlled fail
- **Docs:** [FASE_4_9F_SAFE_VM_ENTRY_INT20_INJECTION.md](./FASE_4_9F_SAFE_VM_ENTRY_INT20_INJECTION.md)
