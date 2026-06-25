# Fase 5.0B - Restore LAPIC EOI and Exception-Safe Kernel

## Contexto

A fase `5.0A - First Real x86_64 Kernel Boot` passou com o kernel real carregando,
executando entry, configurando IDT, recebendo 5 interrupções do timer via vLAPIC,
e parando em HLT final limpo com serial `KTTTTTDR`.

Root causes corrigidas na 5.0A:
1. NASM usa `;` como comentário, não separador de instrução.
2. Gate 14 era instalado tarde demais.
3. No-injection mode matava a VM no primeiro HLT.
4. Handler EOI causava #PF porque LAPIC MMIO não estava mapeado na page table 64-bit.
5. Exit trace permitiu achar o loop falso do handler.

## Objetivo da 5.0B

Restaurar o LAPIC EOI real no handler INT20 e deixar o kernel seguro contra
exceções, sem voltar para workaround.

## Mudanças

### kernel/firstboot/src/handler.asm

Adicionado `mov dword [0xFEE000B0], 0` no timer_handler para escrever o EOI
real no LAPIC via MMIO.

### kernel/firstboot/src/kernel_main.asm

Adicionados handlers separados para exceções:
- #PF vector 14 → output 'P' e HLT
- #GP vector 13 → output 'G' e HLT
- #UD vector 6 → output 'U' e HLT
- #DF vector 8 → output 'F' e HLT

Cada handler tem seu próprio IDT gate. Nenhum deles emite 'T', incrementa
tick_count, ou faz IRETQ.

### driver/appexhyper/inc/appexhyper.h

Novos IOCTLs:
- `IOCTL_APPEX_50B_EOI_EXCEPTION_AUDIT_NO_RUNTIME` (0x8B0)
- `IOCTL_APPEX_50B_EOI_EXCEPTION_RUNTIME` (0x8B1)

Nova struct `APPEX_50B_EOI_EXCEPTION_RESULT` com todos os campos do critério
de PASS.

### driver/appexhyper/appex_48c_open_source_guided.c

- Novas globais 5.0B para rastrear exceções, EOI writes, fase ativa
- No sectioned payload loader (`Appex48vSectionedPayloadLoader`): quando
  `g_50bPhaseActive` está setado, mapeia o range LAPIC MMIO 0xFEE00000 nas
  page tables do guest (PDPT[3] + PD[503] com 2MB page)

### driver/appexhyper/vmx_helpers.asm

- No handler de exceção (`Appex48rHandleException`): quando `g_50bPhaseActive`
  está ativo, captura vector, RIP, error code para todas as exceções
- No handler de EPT violation (`lapic_wr_eoi`): captura RIP e valor do EOI write
- EXTERNs adicionados para as novas globais 5.0B

### driver/appexhyper/driver.c

- Handler para 0x8B0: audit retorna sucesso
- Handler para 0x8B1: configura ambiente vLAPIC-only, seta `g_50bPhaseActive=1`,
  carrega kernel via sectioned payload loader, preenche resultado 5.0B

## Fluxo

1. Guest kernel entry: output 'K', configura IDT (gates 0x20, 14, 13, 6, 8)
2. STI, inicia tick counter
3. vLAPIC timer gera 5 interrupções (decrementa count via check_49m no VM exit handler)
4. Cada interrupção é injetada como VM-entry interrupt (vector 0x20)
5. Guest INT20 handler:
   - Output 'T' via COM1 (I/O exit → emulado)
   - Incrementa tick_count em [0x0500]
   - Escreve EOI em 0xFEE000B0 (EPT violation → contado como LAPIC EOI write)
   - IRETQ
6. Após 5 ticks: output 'D', 'R', HLT
7. VM exit final: HLT (exit reason 0x0C)
8. VMCLEAR, VMXOFF
9. Resultado preenchido com todos os campos

## Critério de PASS

```
Audit 0x8B0 PASS
Runtime 0x8B1 PASS

KernelLoaded=1
KernelEntryReached=1
KernelDoneReached=1

FirstCom1OutputByte='K'

LapicMmioMappedInGuestPt=1
GuestUsedLapicEoi=1
LapicEoiWriteCount=5

ExceptionExitCount=0
LastExceptionVector=0

CountSet=1
CountDec=5
LapicTimerGeneratedCount=5
VirtualIrqInjectedCount=5
TickCounterFinal=5
HitM=5

CleanSerial='KTTTTTDR'

FinalExitReason=0x0C
VmlaunchSucceeded=1
VmxoffSucceeded=1
Sem BSOD
APPEXHyper STOPPED
```
