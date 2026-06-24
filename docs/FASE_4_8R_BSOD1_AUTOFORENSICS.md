# Fase 4.8R-BSOD1-AUTOFORENSICS - Autonomous Crash Analysis And Runtime Gate

## Objetivo

Adicionar um fluxo autonomo de crash forensics para o APPEX Hyper: depois de BSOD associado a runtime APPEX, a coleta de dump/eventos, analise WinDbg/cdb e bloqueio da fase passam a ser feitos sem depender de copia manual do usuario.

Regra desta fase: `IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS = 0x857` permanece bloqueado. Esta fase nao executa runtime, VMXON, VMLAUNCH ou VMRESUME.

## Autopilot

Script instalado:

```text
C:\APPEXTest\tools\appex_crash_autopilot.ps1
```

O script:

- para `APPEXHyper`;
- copia o minidump mais recente e `C:\Windows\MEMORY.DMP`, se existir;
- grava tudo em `C:\APPEXTest\crash_dumps\autopilot_<timestamp>`;
- coleta eventos System `41/1001/6008`;
- coleta `sc query APPEXHyper` e `sc qc APPEXHyper`;
- localiza PDB/MAP em `C:\APPEXTest\symbols`;
- executa `cdb.exe` quando instalado;
- grava resumo JSON e analise texto.

Comandos do debugger:

```text
.symfix
.sympath+ C:\APPEXTest\symbols
.reload /f
!analyze -v
lmvm appexhyper
kv
r
!irql
!thread
q
```

Ultima execucao desta fase:

```text
Run dir: C:\APPEXTest\crash_dumps\autopilot_20260624_143306
Dump:    C:\APPEXTest\crash_dumps\autopilot_20260624_143306\062426-10078-01.dmp
cdb:     C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\cdb.exe
PDB:     C:\APPEXTest\symbols\appexhyper.pdb
MAP:     C:\APPEXTest\symbols\appexhyper.map
```

## Dump Analysis

Resultado do dump analisado automaticamente:

```text
Bugcheck: IRQL_NOT_LESS_OR_EQUAL (0xA)
Arg1: 00007fffffff0000 - endereco referenciado
Arg2: 0000000000000002 - IRQL DISPATCH_LEVEL
Arg3: 0000000000000000 - leitura
Arg4: fffff8034d2b1199 - endereco que referenciou memoria
Process: System
Thread: ffff8607cd1e15c0
Symbol: nt!RtlpxVirtualUnwind+419
Image: ntkrnlmp.exe
Bucket: AV_nt!RtlpxVirtualUnwind
IRQL: 2 (DISPATCH_LEVEL)
```

Stack do minidump:

```text
nt!KeBugCheckEx
nt!KiBugCheckDispatch+0x69
nt!KiPageFault+0x474
```

`lmvm appexhyper` nao listou entrada de modulo no trecho capturado, e a stack nao contem frame `appexhyper!`. Portanto o dump nao permite apontar uma funcao APPEX exata. A causa provavel fica classificada como corrupcao de contexto/stack ou unwind apos runtime VMX, possivelmente originada no caminho de VMEXIT/VMRESUME/cleanup da fase anterior ao crash.

## Runtime Gate

Novos IOCTLs:

```text
IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME = 0x858
IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY      = 0x859
```

`0x857` agora possui gate de entrada:

- se `g_Appex48rAutoforensicsGateBlocked != 0`, retorna bloqueio controlado;
- nao executa `VMXON`;
- nao executa `VMLAUNCH`;
- nao executa `VMRESUME`;
- marca `APPEX_48R_FAIL_AUTOFORENSICS_BLOCKED`;
- marca `APPEX_48R_FLAG_AUTOFORENSICS_BLOCKED`;
- atualiza o flight recorder com `APPEX_RUNTIME_STEP_RUNTIME_BLOCKED`.

O audit no-runtime valida:

```text
Runtime=0
Vmxon=0
Vmlaunch=0
Vmresume=0
TargetIoctl=0x857
RuntimeGateBlocked=1
ControlledBlockBeforeVmx=1
FlightRecorderPresent=1
FlightRecorderSizeOk=1
AutopilotScriptExpected=1
LastRuntimeJsonExpected=1
RequiredAuditBeforeUnblock=1
FailureMask=0
```

Resultado validado:

```text
IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME: PASS
IOCTL_APPEX_RUNTIME_FLIGHT_RECORDER_QUERY: PASS
Runtime executado nesta fase: nao
TargetIoctl: 0x857
RuntimeGateBlocked: 1
ControlledBlockBeforeVmx: 1
Flags: 0xF
```

## Flight Recorder

Estrutura global:

```text
APPEX_RUNTIME_FLIGHT_RECORDER
```

Campos gravados:

```text
LastIoctl
LastPhase
LastRuntimeName
LastStep
LastExitCount
LastExitReason
LastGuestRip
LastVmresumeCount
LastVmresumeAttempted
LastVmresumeSucceeded
LastFailurePoint
LastFailureMask
LastVmInstructionError
LastCleanupPath
LastVmxoffAttempted
LastVmxoffSucceeded
```

Passos instrumentados:

```text
BEFORE_VMLAUNCH
AFTER_VMLAUNCH
BEFORE_VMRESUME
AFTER_VMRESUME
BEFORE_INJECTION
AFTER_INJECTION
BEFORE_CLEANUP
AFTER_CLEANUP
BEFORE_VMXOFF
AFTER_VMXOFF
RUNTIME_BLOCKED
```

## Persistent State

O teste runtime 4.8R foi preparado para gravar, em execucoes futuras autorizadas:

```text
C:\APPEXTest\logs\last_runtime_state.json
```

Campos:

```text
IOCTL
phase
runtimeName
driverHashFnv64
exits
vmresumeCount
failureMask
flags
statusFinal
timestamp
runtimePassed
runtimeBlocked
nextRuntimeBlocked
```

Nesta fase, o runtime nao foi executado novamente.

Estado persistente criado para o gate atual:

```text
C:\APPEXTest\logs\last_runtime_state.json
C:\APPEXTest\logs\runtime_gate_blocked.json
driverHashSha256: AAF605D54536EF5BAB656357E6A22B6EEC9D0E4AA943A2B4D0CAE41A63F838C3
statusFinal: BLOCKED
runtimeBlocked: true
nextRuntimeBlocked: true
```

## Status

```text
Dump analisado: sim
appexhyper na stack: nao
Funcao APPEX exata: nao resolvida pelo minidump
Causa provavel: corrupcao de contexto/stack/unwind apos runtime VMX; handler exato indeterminado
Runtime 4.8R: BLOCKED
Audit necessario antes de liberar: IOCTL_APPEX_48R_AUTOFORENSICS_AUDIT_NO_RUNTIME
APPEXHyper: STOPPED, DEMAND_START
Commit automatico: nao realizado
```

## Proxima Fase: 4.8R-TRACE1

A fase `FASE_4_8R_TRACE1_FLIGHT_RECORDER_SPLIT.md` divide o harness 4.8R em subfases parciais e expande o flight recorder com campos de subphase/handler para diagnosticar exatamente qual handler corrompe contexto/stack. O runtime `0x857` continua bloqueado.

Novos IOCTLs introduzidos:

```text
IOCTL_APPEX_48R_PART1_SERIAL_CPUID           = 0x85A
IOCTL_APPEX_48R_PART2_SERIAL_MSR             = 0x85B
IOCTL_APPEX_48R_PART3_SERIAL_PF_INJECTION    = 0x85C
IOCTL_APPEX_48R_SPLIT_AUDIT_NO_RUNTIME       = 0x85D
```

O flight recorder foi expandido para versao 2 (408 bytes) com 22 novos campos de rastreamento de handler e marcadores de subphase (valores 12-29) gravados diretamente no ASM stub.<｜｜DSML｜｜parameter>

