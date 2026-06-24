# Fase 4.8O - Basic COM1 UART IN OUT

## Objetivo

Validar um fluxo COM1 com dois VMEXITs de I/O:

```asm
mov dx, 0x3F8
mov al, 'A'
out dx, al
mov dx, 0x3FD
in al, dx
hlt
```

Bytes planejados:

```text
66 BA F8 03 B0 41 EE 66 BA FD 03 EC F4
```

## IOCTLs

```text
IOCTL_APPEX_48O_BASIC_COM1_UART_IN_OUT = 0x853
IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME = 0x854
```

## Quarentena BSOD1

Historico: o runtime `0x853` foi bloqueado apos BSOD `IRQL_NOT_LESS_OR_EQUAL` ocorrido na tentativa inicial da fase 4.8O.

Status durante a quarentena:

```text
Runtime 0x853: BLOQUEADO
Audit 0x854: PASS
FailureMask audit: 0
APPEXHyper: STOPPED apos os audits
```

Esse bloqueio foi removido apenas depois da reconstrucao FIX1 baseada no stub 4.8N known-good e depois dos audits pre-runtime passarem.

## 4.8O-FIX1 - Rebuild From Known-Good 4.8N

Status atualizado em 2026-06-24: a quarentena inicial foi substituida por uma reconstrucao do stub 4.8O a partir do stub 4.8N known-good. O runtime `0x853` foi liberado para uma unica execucao depois de todos os audits passarem, e passou.

Diff manual essencial:

- 4.8N: fluxo fixo `FirstExit` I/O OUT -> VMRESUME -> `SecondExit` HLT -> cleanup seguro.
- 4.8O antigo: fluxo generico com arrays indexados por exit e maior superficie antes do cleanup.
- 4.8O-FIX1: fluxo fixo baseado em 4.8N: `FirstExit` OUT, `SecondExit` IN, `ThirdExit` HLT.
- Unico delta funcional em relacao a 4.8N: no segundo I/O exit, `GuestRax = (GuestRax & ~0xFF) | 0x60`.

Audit `0x854`:

```text
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
StubBasedOnKnownGood48N=1
OnlyDeltaFrom48NIsInAlWriteback=1
NoGuestRestoreOnHostCleanup=1
AllCleanupPathsRestoreHostNonvolatile=1
FailureMask=0x0
PASS
```

Runtime `0x853`:

```text
DeviceIoControl=TRUE
VMLAUNCH succeeded=1
ExitCount=3
IoExitCount=2
Exit[0]=I/O OUT port 0x3F8 size 1
OutSerialByte=0x41
Exit[1]=I/O IN port 0x3FD size 1
InReturnedValue=0x60
GuestAlAfterIn=0x60
GuestRaxBeforeIn=0xB0000041
GuestRaxAfterInWrite=0xB0000060
VmresumeCount=2
FinalExitReason=HLT (0xC)
VmxoffSucceeded=1
CR4 restored=1
FailureMask=0x0
Flags=0xFFF
PASS
```

Signed/deployed SHA256:

```text
60C87262B03AC7AB00245C7D3BEA7F4FFC49CCF82EB46309A3EF3FA50C47BCF4
```

## Regras antes de liberar novamente

O runtime 4.8O foi liberado e executado uma vez na FIX1. Para qualquer nova alteracao futura no stub, repetir esta disciplina:

- dump analisado e documentado;
- causa provavel documentada;
- audit 4.8O no-runtime PASS;
- context audit no-runtime PASS;
- nova revisao do stub antes de qualquer chamada a `0x853`.

## Contrato do stub

Para OUT `0x3F8`:

```text
SerialByte = GuestRax & 0xFF
```

Para IN `0x3FD`:

```text
GuestRax = (GuestRax & ~0xFF) | 0x60
```

O caminho IN deve alterar apenas o contexto guest. O retorno ao host deve seguir pelo trampoline `AppexVmlaunchSafeEnterAsm`, que restaura os nonvolatiles host e retorna com `EAX=0` no caminho normal.

## Audit 0x854

Resultado observado apos FIX1:

```text
Runtime=0
VMXON=0
VMLAUNCH=0
VMRESUME=0
SavesAllGuestGprs=1
SeparateGuestContext=1
InPathWritesGuestAlOnly=1
DoesNotTouchHostRaxOnIn=1
NonvolatilePreserved=1
CleanupSafe=1
ResultStructSizeOk=1
RuntimeBlocked=0
StubBasedOnKnownGood48N=1
OnlyDeltaFrom48NIsInAlWriteback=1
NoGuestRestoreOnHostCleanup=1
AllCleanupPathsRestoreHostNonvolatile=1
FailureMask=0x0
Flags=0xB
PASS
```

## Arquivos

```text
driver/appexhyper/inc/appexhyper.h
driver/appexhyper/inc/appex_48c_open_source_guided.h
driver/appexhyper/appex_48c_open_source_guided.c
driver/appexhyper/driver.c
driver/appexhyper/vmx_helpers.asm
tests/native-backend/uart_in_out_stub_audit_no_runtime_test.cpp
tests/native-backend/basic_com1_uart_in_out_test.cpp
docs/FASE_4_8O_BSOD1_COM1_IN_OUT_FORENSICS.md
```

## Proxima fase: 4.8P

A fase seguinte adiciona `IOCTL_APPEX_48P_BASIC_EXCEPTION_PF_DECODE = 0x855` para decodificar o primeiro VMEXIT por exception (`#PF`, vector 14).

Disciplina mantida:

- audits antes de runtime;
- uma unica execucao runtime autorizada;
- zero VMRESUME apos exception na 4.8P;
- controlled stop em vez de reinjecao de exception;
- nao usar rota antiga `0x841` nem Stage0/SAFE/Stage1/Stage2/Test17.

Status em 2026-06-24: 4.8P passou com `ExitCount=1`, `VmresumeCount=0`, `FirstExitReasonBasic=0`, `IntrInfoVector=14`, `ExitQualification=0x7000`, `GuestRip=0xA`, `FailureMask=0`.
