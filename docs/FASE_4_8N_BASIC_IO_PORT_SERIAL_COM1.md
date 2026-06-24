# Fase 4.8N - Basic I/O Port Serial COM1 Handler

## Objetivo

Adicionar o primeiro handler de VMEXIT por I/O instruction para saída serial COM1. O guest executa `out dx, al` para porta `0x3F8`, o hypervisor intercepta, decodifica, captura o byte, avança RIP, executa VMRESUME e para no HLT.

## Guest Code

```asm
mov dx, 0x3F8
mov al, 'A'
out dx, al
hlt
```

Bytes: `66 BA F8 03 B0 41 EE F4`

## IOCTL

```text
IOCTL_APPEX_48N_BASIC_IO_PORT_SERIAL_COM1 = 0x851
```

## Estrutura

`APPEX_48N_BASIC_IO_PORT_SERIAL_RESULT` - 288 bytes

Campos: VmlaunchExecuted, ExitCount, FirstExitReason, IoPort, IoSize, IoDirection, IoStringInstruction, IoRepPrefixed, SerialByte, SerialBufferLength, GuestRipBeforeAdvance, FirstExitInstructionLength, GuestRipTarget, GuestRipReadback, GuestRipReadbackMatchesTarget, SecondExitReason, FinalGuestRip, FailureMask, Flags.

## I/O Exiting (Corrigido em 4.8N-IOEXIT-CAPS-FIX1)

### Bits corrigidos

| Bit | Nome | Codigo antigo (errado) | Codigo correto | Suportado nesta CPU |
|-----|------|----------------------|----------------|---------------------|
| 24 | Unconditional I/O exiting | `(1 << 25)` | `(1 << 24)` | SIM |
| 25 | Use I/O bitmaps | `(1 << 24)` | `(1 << 25)` | SIM |

A fase anterior 4.8N invertou os bits, fazendo parecer que I/O exiting nao era suportado.

### Exiting Audit (IOCTL 0x852)

```text
TrueProcBasedCtlsRaw=0xFFFBFFFE04006172
Allowed0=0x04006172  Allowed1=0xFFFBFFFE
UncondIoRequested=1  IoBitmapRequested=1
UncondIoAllowed=1    IoBitmapAllowed=1
UncondIoEnabled=1    IoBitmapEnabled=1
HltExitingEnabled=1
```

Ambos bits 24 e 25 sao suportados.

### Runtime 0x851 com Decode Corrigido (4.8N-IOQUAL-FIX1)

```text
VmlaunchExecuted=1 VmlaunchSucceeded=1
ExitCount=2 VmresumeCount=1
FirstExitReason=0x1E (I/O instruction) ✓
Qual=0x3F80000
IO port=0x3F8 ✓
IO direction=0 (0=OUT) ✓
IO size=1 ✓
IO string=0 ✓
IO rep=0 ✓
IO operand encoding=0 (DX) ✓
SerialByte=0x41 ('A') ✓
GuestRipBefore=0x6 instLen=1 target=0x7 readback=0x7 ✓
VMRESUME succeeded=1 ✓
SecondExit=HLT (0xC) ✓
FailureMask=0x0  Flags=0x3F7
FULL PASS ✓
```

### EXIT_QUALIFICATION Decode Correto

Para I/O instruction, o decode arquitetural (Intel SDM) e:

| Campo | Bits | Valor para `out dx, al` |
|-------|------|--------------------------|
| Porta | 31:16 | 0x3F8 |
| Operand encoding | 6 | 0 (DX) |
| REP prefix | 5 | 0 |
| String | 4 | 0 |
| Direction | 3 | 0 (OUT) |
| Size encoding | 2:0 | 0 (1 byte) |

Direction: 0=OUT, 1=IN (confirmado nesta CPU, apesar de algumas fontes inverterem).

## Status

```text
I/O exiting: FUNCIONAL
Runtime 4.8N: COMPLETO (PASS)
APPEXHyper: RUNNING
```

## Arquivos

```text
driver/appexhyper/inc/appexhyper.h     - IOCTL 0x851, struct, flags
driver/appexhyper/inc/...h             - declaracao
driver/appexhyper/appex_48c_open_source_guided.c - implementacao
driver/appexhyper/vmx_helpers.asm      - ASM stub
driver/appexhyper/driver.c             - IOCTL case
tests/native-backend/...cpp             - teste
```
