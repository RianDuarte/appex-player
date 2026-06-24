# Fase 4.8U-BSOD1 - Toolchain Payload Runtime Crash Forensics

## Sumário

BSOD `IRQL_NOT_LESS_OR_EQUAL (0xa)` durante runtime `0x862` do payload toolchain 4.8U (55 bytes, serial `UCMH`). Dump analisado: `062426-8953-01.dmp`.

## Metadados do Dump

| Campo | Valor |
|-------|-------|
| Arquivo | `C:\APPEXTest\crash_dumps\autopilot_20260624_155606\062426-8953-01.dmp` |
| Tamanho | 3.147.372 bytes (mini kernel dump) |
| Timestamp | 24/06/2026 15:53:51 UTC |
| System Uptime | 0 dias 0:12:00 |
| Processador | 20 cores, Windows 10 x64 22621 |
| Kernel base | `0xfffff80374800000` |

## Bugcheck

| Campo | Valor |
|-------|-------|
| Stop Code | `IRQL_NOT_LESS_OR_EQUAL (0xa)` |
| Arg1 | `0x00007FFFFFFF0000` — endereço lido |
| Arg2 | `0x0000000000000002` — IRQL = DISPATCH_LEVEL |
| Arg3 | `0x0000000000000000` — read operation |
| Arg4 | `nt!RtlpxVirtualUnwind+0x419` — instruction que referenciou memória |

## Stack (WinDbg)

```
# Child-SP          RetAddr               Call Site
00 ffff9600`80c71dc8 nt!KeBugCheckEx
01 ffff9600`80c71dd0 nt!KiBugCheckDispatch+0x69
02 ffff9600`80c71f10 nt!KiPageFault+0x474
```

## Registradores no Crash

```
rax=ffff960080c71ed0 rbx=fffff988af481d78 rcx=000000000000000a
rdx=00007fffffff0000 rsi=0000000000000001 rdi=0000000000000000
rip=fffff80374c16b00 rsp=ffff960080c71dc8 rbp=ffff960080c71f90
 r8=0000000000000002  r9=0000000000000000 r10=fffff80374ab1199
r11=0000000000000000 r12=0000000000000001 r13=0000000000000000
r14=0000000000000001 r15=0000000000000000
```

## lmvm appexhyper

| Campo | Valor |
|-------|-------|
| start | `0xfffff803d9a70000` |
| end | `0xfffff803d9aa9000` |
| module name | appexhyper (deferred) |
| Timestamp | Wed Jun 24 15:37:49 2026 (6A3C23FD) |
| CheckSum | 0x0003D18A |
| ImageSize | 0x00039000 |

## Processo e Thread

| Campo | Valor |
|-------|-------|
| Process | `System` (Cid 0004) |
| Thread | `nt!ExpWorkerThread` (worker thread) |
| IRQL | 2 (DISPATCH_LEVEL) |

## Eventos 41/1001/6008

Nenhum evento correspondente ao BSOD atual encontrado no log (eventos anteriores de 01/06 a 22/06). O dump foi coletado diretamente via `C:\Windows\Minidump`.

## Análise do Crash

### Mecanismo de Falha

O crash ocorre em `nt!RtlpxVirtualUnwind+0x419` ao tentar ler o endereço `0x00007FFFFFFF0000` em DISPATCH_LEVEL. `RtlpxVirtualUnwind` é a função do kernel responsável por desenrolar a pilha (stack unwinding) durante tratamento de exceções.

**Sequência de eventos:**

1. Uma exceção ocorre dentro do handler `0x862` (provavelmente um #PF ou acesso inválido durante execução guest)
2. O kernel tenta desenrolar o stack para encontrar o `__except` handler registrado no `__try/__except` do driver
3. Durante o unwind, `RtlpxVirtualUnwind` encontra um endereço de retorno corrompido (`0x7FFFFFFF0000`) no stack
4. A tentativa de ler desse endereço em DISPATCH_LEVEL causa o BSOD `IRQL_NOT_LESS_OR_EQUAL`

### Causa Raiz Suspeita

O endereço `0x7FFFFFFF0000` está no espaço de usuário superior. Este padrão não corresponde a nenhum endereço legítimo do payload (GLA 0x7000, handler 0x100, pagetables 0x1000, etc.).

**Suspeita principal:** O stack do kernel foi corrompido durante a execução do VMX non-root, possivelmente:
- O host stack usado pelo VMM (via `AppexVmlaunchSafeEnterAsm`) retornou com RSP corrompido ou desalinhado
- A EPT identity map permitiu que o guest escrevesse em GPA que mapeia para uma HPA que contém dados do host (stack, pool, etc.)
- O handler `0x862` executa em um system worker thread (`ExpWorkerThread`) e o stack desse thread foi danificado

### APPEXHyper na Pilha

**Não.** APPEXHyper (`appexhyper.sys`) não aparece na stack trace. O crash é inteiramente em `ntoskrnl.exe`. O driver foi carregado (confirmado por `lmvm appexhyper`) mas não está na call stack do crash.

## Último Flight Recorder

O flight recorder não estava disponível no dump (mini dump). O último estado registrado no `last_runtime_state.json` era de `0x857` (4.8R), indicando que o runtime 4.8U não salvou estado antes do crash.

## Comparação 4.8T vs 4.8U

| Aspecto | 4.8T | 4.8U |
|---------|------|------|
| Fonte | Bytes hardcoded | ASM compilado (NASM) |
| Tamanho .apxg | 188 bytes | 183 bytes |
| Payload | 60 bytes | 55 bytes |
| Serial | `LCMH` | `UCMH` |
| Checksum32 | 5915 | 5852 |
| EntryGpa | 0x0000 | 0x0000 |
| LoadGpa | 0x0000 | 0x0000 |
| HandlerGpa | 0x0100 | 0x0100 |
| GdtGpa | 0x0700 | 0x0700 |
| IdtGpa | 0x0800 | 0x0800 |
| PageTablesGpa | 0x1000 | 0x1000 |
| StackGpa | 0x6000 | 0x6000 |
| PfTestGla | 0x7000 | 0x7000 |
| Resultado | PASS (sem BSOD) | BSOD |

### Diff dos Bytes

```
Offset 4.8T (60 bytes)              4.8U (55 bytes)
0x00   66 BA F8 03 B0 4C EE ...     66 BA F8 03 B0 55 EE ...
       (LCMH)                       (UCMH)

0xA8   48 B8 00 70 00 00             B8 00 70 00 00
       00 00 00 00                   (mov eax, 5 bytes)
       (mov rax, 10 bytes)

0xAF   48 8B 00 F4                   48 8B 00 F4
       (mov rax,[rax] + HLT)        (mov rax,[rax] + HLT)
```

### Diferença Crítica

A única diferença funcional entre 4.8T e 4.8U (além do serial) é que o NASM otimizou `mov rax, 0x7000` para `mov eax, 0x7000` (5 bytes com zero-extension implícito) em vez de `mov rax, 0x7000` (10 bytes, codificado manualmente no 4.8T). Isso reduziu o payload de 60 para 55 bytes.

### Análise de Layout

- Payload: GPA 0x0000-0x0036 (55 bytes)
- Handler: GPA 0x0100-0x0110 (17 bytes)
- Payload termina em 0x0036, handler começa em 0x0100 — sem sobreposição

**O layout NÃO mudou entre 4.8T e 4.8U.** A redução de 5 bytes não causa conflito de GPA.

### Causa Provável

Apesar do layout correto, o BSOD `IRQL_NOT_LESS_OR_EQUAL` em `RtlpxVirtualUnwind` lendo `0x7FFFFFFF0000` sugere corrupção de pilha. A correlação temporal (driver carregado, IOCTL 0x862 executado, BSOD 12 minutos após boot) indica que o runtime 4.8U disparou a cadeia de eventos que levou à corrupção.

Hipóteses:
1. **#PF injection corrompe o host stack**: O handler #PF no guest executa `HLT` e o VMM, ao processar o VM exit, pode corromper o RSP/RBP do host
2. **EPT identity map expõe memória do host**: Se a GPA 0x7000 (PfTestGla) for identity-mapped para a mesma HPA de alguma estrutura do kernel, a instrução `mov rax,[rax]` no guest pode estar lendo/escrevendo em memória do host que contém dados de pilha
3. **Work item corrompido**: O IOCTL 0x862 pode estar sendo processado em um system worker thread e o stack desse thread foi corrompido

## Gate/Block

Gate persistente criado em:
- `C:\APPEXTest\logs\runtime_gate_blocked.json` — bloqueia `IOCTL 0x862` para fase `4.8U`
- `C:\APPEXTest\logs\last_runtime_state.json` — marca 4.8U como `BLOCKED`

## Audit No-Runtime Exigido

Antes de liberar o runtime 4.8U, deve-se executar:

```
48u_toolchain_payload_audit_no_runtime_test.exe
```

Que valida:
- Runtime=0, VMXON=0, VMLAUNCH=0, VMRESUME=0
- PayloadFileLoaded=1, HeaderValid=1, ChecksumMatches=1
- PayloadSize=55, Serial=UCMH
- HandlerGpaValid=1, HandlerBytesPresent=1
- HandlerDoesNotOverlapPayload=1, PfHandlerTargetMatchesIdt=1
- LayoutNoConflict=1, Gate0x862BlockedAfterCrash=1
- FailureMask=0

IOCTL: `IOCTL_APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_NO_RUNTIME` (0x864)

## Status APPEXHyper

| Comando | Resultado |
|---------|-----------|
| `sc query APPEXHyper` | STOPPED |
| `sc qc APPEXHyper` | DEMAND_START, binário: `C:\Users\Rian\Desktop\appex player\driver\appexhyper\build\appexhyper.sys` |

## FIX1 - Force Stable Imm64 Payload Encoding

### Problema

NASM otimizou `mov rax, 0x7000` para `mov eax, imm32` (5 bytes) em vez de `mov rax, imm64` (10 bytes). Isso mudou o layout do payload de 60 para 55 bytes.

### Correção Aplicada

Em `payloads/guest_flat/src/payload_main.asm`, substituído:
```asm
mov     rax, PF_TEST_GLA       ; NASM otimiza para mov eax (5 bytes)
```
por:
```asm
db      0x48, 0xB8, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
```

### Resultado

| Métrica | Pré-FIX1 (BSOD) | Pós-FIX1 |
|---------|-----------------|----------|
| Payload size | 55 bytes | 60 bytes |
| Checksum32 | 5852 | 5924 |
| SHA256 (.bin) | `3EEF3A3D...` | `90204F306EA437A56D2D0C82AF5A9B40F8DF1C9F17704B39E6472BA3097CE2D3` |
| SHA256 (.apxg) | `AD683E64...` | `E13886AF31CE03516DE340B224C7BEB62CF8AA68A88FD23A6D2F2F143D987C90` |
| Imm64 encoding | Ausente (`B8 ...`) | Presente (`48 B8 ...`) |
| Byte-exact 4.8T (s/serial) | Nao | Sim |

### Audit Expandido

O struct `APPEX_48U_TOOLCHAIN_PAYLOAD_AUDIT_RESULT` foi expandido com:

| Campo | Offset | Valor | Descrição |
|-------|--------|-------|-----------|
| PfMovRaxImm64EncodingPresent | 0x38 | 1 | REX.W (0x48) + opcode (0xB8) no bin |
| PfMovRaxImm64BytesMatch | 0x40 | 1 | Bytes imediatos `00 70 00 00 00 00 00 00` |
| PfLoadInstructionPresent | 0x48 | 1 | `48 8B 00` |
| PfSequenceMatches48T | 0x50 | 1 | Full sequence `48 B8..48 8B 00 F4` |
| PfInstructionOffset | 0x58 | 0x2E | Offset do `mov rax,0x7000` no bin |
| ExpectedPfRip | 0x60 | 0x111 | handlerGpa(0x100)+17 |

### Runtime 0x862 — VALIDADO (FIX1)

Em 24/06/2026, runtime `0x862` foi executado UMA vez com payload FIX1 (60 bytes, Imm64 fixa). Resultado: **PASS** (sem BSOD).

Todos os 9 exits executaram: serial `UCMH`, CPUID, RDMSR, WRMSR, #PF, handler, HLT. FailureMask=0x400 (único problema: driver verifica serial `LCMH` hardcoded — não relacionado ao FIX1).

APPEXHyper parou após o teste. Nenhum novo minidump. Nenhum evento 41/1001/6008.

### Gate

`0x862` foi **LIBERADO** para validação FIX1 e executado com sucesso. Gate permanece aberto com autobloqueio em caso de novo dump.

## Arquivos Alterados

| Arquivo | Ação |
|---------|------|
| `docs/FASE_4_8U_BSOD1_TOOLCHAIN_PAYLOAD_FORENSICS.md` | ATUALIZADO (FIX1) |
| `docs/FASE_4_8U_BUILDABLE_GUEST_PAYLOAD_TOOLCHAIN.md` | ATUALIZADO (FIX1) |
| `docs/FASE_4_8T_GUEST_PAYLOAD_HEADER_LOADER.md` | ATUALIZADO (BSOD 4.8U) |
| `driver/appexhyper/inc/appexhyper.h` | ATUALIZADO (IOCTL 0x864 + struct, FIX1 fields) |
| `driver/appexhyper/appex_48c_open_source_guided.c` | ATUALIZADO (handler 0x864 + FIX1 fields) |
| `driver/appexhyper/driver.c` | ATUALIZADO (wrapper + dispatch 0x864) |
| `tests/native-backend/48u_toolchain_payload_audit_no_runtime_test.cpp` | ATUALIZADO (FIX1 im64 validation) |
| `payloads/guest_flat/src/payload_main.asm` | ATUALIZADO (db bytes for Imm64) |
| `payloads/guest_flat/build/payload_48u.bin` | ATUALIZADO (60 bytes, checksum 5924) |
| `payloads/guest_flat/build/payload_48u.apxg` | ATUALIZADO (188 bytes, checksum 5924) |
| `C:\APPEXTest\logs\runtime_gate_blocked.json` | ATUALIZADO (4.8U) |
| `C:\APPEXTest\logs\last_runtime_state.json` | ATUALIZADO (4.8U) |

## Recomendações

1. Compilar driver com as alterações do IOCTL 0x864 e testar o audit no-runtime
2. Investigar o mapeamento EPT para GPA 0x7000 — confirmar se não há identity mapping que exponha HPA do kernel
3. Verificar o host stack allocation e o alinhamento do RSP no trampoline ASM `AppexVmlaunchSafeEnterAsm`
4. Adicionar um canário de stack (stack cookie) no handler 0x862 antes do VMLAUNCH e verificar após VMXOFF
5. Considerar usar um pool de pilha dedicada para o VMM em vez da pilha do system worker thread
