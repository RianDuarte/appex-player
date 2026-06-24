# Fase 4.8O-BSOD1 - COM1 IN OUT Crash Forensics

Data: 2026-06-24

## Regra de seguranca

Runtime 4.8O (`0x853`) bloqueado. Nesta fase foram executados apenas:

- coleta de dump/eventos;
- WinDbg/CDB em dump;
- build/sign/deploy;
- audit no-runtime `0x854`;
- context audit no-runtime `0x849`.

Nao foram executados `0x853`, 4.8N/4.8M/4.8L/4.8K runtimes, Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17 nem rota antiga `0x841`.

## Dumps e eventos

Diretorio: `C:\APPEXTest\crash_dumps`

Dump analisado:

```text
062426-9015-01.dmp
Length: 4683596
LastWriteTime: 2026-06-24 02:33:35
```

Eventos coletados:

```text
C:\APPEXTest\crash_dumps\system_events_after_48o_bsod.txt
```

Analises WinDbg/CDB salvas:

```text
C:\APPEXTest\crash_dumps\cdb_48o_bsod1_analysis.txt
C:\APPEXTest\crash_dumps\cdb_48o_bsod1_deep.txt
```

## WinDbg

Comandos executados:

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
```

Resultado principal:

```text
BugCheck: IRQL_NOT_LESS_OR_EQUAL (0xA)
Arg1: 00007fffffff0000  memory referenced
Arg2: 0000000000000002  IRQL
Arg3: 0000000000000000  read
Arg4: fffff80706cb1199  address which referenced memory
READ_ADDRESS: 00007fffffff0000
IRQL: 2 (DISPATCH_LEVEL)
Process: System
Thread: ffffe38c41c885c0
Symbol: nt!RtlpxVirtualUnwind+0x419
Module: nt / ntkrnlmp.exe
```

Stack simbolico recuperado do minidump:

```text
nt!KeBugCheckEx
nt!KiBugCheckDispatch+0x69
nt!KiPageFault+0x474
```

`appexhyper.sys` estava carregado:

```text
start fffff807`9c490000
end   fffff807`9c4c0000
timestamp 2026-06-24 02:31:59
```

Mas `appexhyper.sys` nao apareceu como frame recuperavel no `kv` nem no stack bruto pesquisado. Isso e consistente com stack/contexto host corrompido antes do unwind, nao com uma chamada C normal ainda preservada no stack.

Registradores no bugcheck:

```text
RAX=ffffa080a4909ed0
RBX=ffff8c888ccf6d78
RCX=000000000000000a
RDX=00007fffffff0000
RSP=ffffa080a4909dc8
RBP=ffffa080a4909f90
R12=0000000000000001
R13=0000000000000000
R14=0000000000000001
R15=0000000000000000
RIP=fffff80706e16b00 (nt!KeBugCheckEx no contexto salvo)
R10=fffff80706cb1199 (nt!RtlpxVirtualUnwind+0x419)
```

Instrucao faulting em `Arg4`:

```asm
nt!RtlpxVirtualUnwind+0x419:
movzx eax, byte ptr [rax]
```

Endereco acessado: `0x00007fffffff0000`.

## Causa provavel

A causa provavel e corrupcao de contexto/stack host apos o caminho 4.8O IN/OUT, observada pelo fault em `RtlpxVirtualUnwind` enquanto o kernel tentava desenrolar contexto em IRQL 2. A stack recuperavel nao preservou frame APPEX, mas o dump ocorreu imediatamente apos a build/execucao 4.8O e o stub 4.8O tinha superficie de risco no segundo/terceiro VMEXIT.

Pontos auditados:

- O caminho IN deve alterar somente `GuestRax` do contexto guest: `(GuestRax & ~0xFF) | 0x60`.
- O caminho OUT deve ler somente `GuestRax & 0xFF`.
- O cleanup deve retornar pelo trampoline `AppexVmlaunchSafeEnterAsm`, que restaura RBX/RBP/RSI/RDI/R12-R15.
- O host RAX nao deve receber estado guest no retorno ao host; o trampoline zera `EAX` no retorno normal.
- Nao ha chamada C no stub 4.8O.

Como medida de contencao, o runtime 4.8O foi explicitamente bloqueado por gate `g_48oRuntimeBlocked`.

## Audit 4.8O no-runtime

Novo IOCTL:

```text
IOCTL_APPEX_48O_UART_IN_OUT_STUB_AUDIT_NO_RUNTIME = 0x854
```

Resultado executado:

```text
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
SavesAllGuestGprs=1
SeparateGuestContext=1
InPathWritesGuestAlOnly=1
DoesNotTouchHostRaxOnIn=1
NonvolatilePreserved=1
CleanupSafe=1
ResultStructSizeOk=1
RuntimeBlocked=1
FailureMask=0x0
Flags=0x7
PASS
```

Context audit no-runtime (`0x849`) tambem executado:

```text
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
FailureMask=0x0
Flags=0x7
PASS
```

## Build / sign / deploy

```text
build_driver.bat: success
signtool /sm /sha1 58936F9FB35A1D605B8E108628DEC0D22FC13761 /fd SHA256: success
signtool verify /pa /v: success
Deploy: C:\APPEXTest\appexhyper.sys
```

Observacao: o primeiro start apos copiar o binario falhou com `577` porque o arquivo ainda nao estava assinado. Apos assinatura, o service iniciou e os audits no-runtime passaram.

## Status

```text
Runtime 4.8O: BLOQUEADO
Audit 4.8O no-runtime: PASS
Context audit no-runtime: PASS
APPEXHyper: STOPPED
```

Runtime 4.8O so pode ser liberado depois de uma nova revisao explicita do stub e de uma decisao separada para remover o gate `g_48oRuntimeBlocked`.

## 4.8O-FIX1 - Rebuild From Known-Good 4.8N

Data: 2026-06-24

Objetivo: reconstruir a 4.8O a partir do stub 4.8N que ja tinha FULL PASS, removendo a rota generica/indexada introduzida na primeira tentativa 4.8O.

### Diff 4.8N vs 4.8O antigo

Resumo manual:

| Area | 4.8N known-good | 4.8O antigo | 4.8O-FIX1 |
|------|-----------------|--------------|-----------|
| Exit dispatch | Labels fixos por `ExitCount` | Arrays com indice em `r15` | Labels fixos `First/Second/ThirdExit` |
| OUT COM1 | Captura `GuestRax & 0xFF` | Captura `GuestRax & 0xFF` | Igual 4.8N |
| IN LSR | N/A | Escrevia `0x60` em `g_48fGuestContext.Rax` | Unico delta: `(GuestRax & ~0xFF) | 0x60` |
| VMRESUME | Restore guest GPRs e `vmresume` | Restore guest GPRs e `vmresume` | Restore igual 4.8N |
| Cleanup | VMCLEAR/VMXOFF/CR4/CR8/RFLAGS/RSP/trampoline | Mesmo padrao final, mas com caminho mais complexo antes | Mesmo padrao final da 4.8N |
| Calls C | Nao | Nao | Nao |
| Shadow space | Nao necessario | Nao necessario | Nao necessario |
| Host return | `g_VmlaunchOrigRsp` + `g_VmlaunchContRip` | Mesmo retorno | Mesmo retorno |

Conclusao: a diferenca perigosa nao era uma chamada C ou shadow space, mas a complexidade do caminho 4.8O antigo antes do cleanup. A FIX1 elimina essa diferenca estrutural e deixa apenas a emulacao do `IN al, dx`.

### Runtime liberado para uma execucao

Depois da reconstruucao, `g_48oRuntimeBlocked` foi removido como bloqueio efetivo (`RuntimeBlocked=0` no audit), e o runtime `0x853` foi executado exatamente uma vez apos todos os audits passarem.

### Audits pre-runtime

```text
ioctl_buffer_audit_test.exe: PASS
vmexit_stub_context_audit_no_runtime_test.exe: PASS
open_source_guided_vmcs_audit_no_launch_test.exe: PASS
uart_in_out_stub_audit_no_runtime_test.exe / IOCTL 0x854: PASS
```

Audit 4.8O `0x854`:

```text
Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0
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
```

### Runtime 0x853

Resultado:

```text
DeviceIoControl: TRUE
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=3
IoExitCount=2
VmresumeCount=2
OutSerialByte=0x41
InReturnedValue=0x60
GuestAlAfterIn=0x60
GuestRaxBeforeIn=0xB0000041
GuestRaxAfterInWrite=0xB0000060
HostContextRestoredMarker=0x480F1A0
CleanupPathId=0x3
VmresumeFailPathUsed=0
FinalExitReason=0xC
VmxoffSucceeded=1
Cr4Original=0xB50FF8
Cr4Restored=0xB50FF8
FailureMask=0x0
Flags=0xFFF
PASS
```

Tabela dos exits:

| Exit | Reason | Qualification | Port | Dir | Size | RIP before | Len | RIP target | Readback |
|------|--------|---------------|------|-----|------|------------|-----|------------|----------|
| 0 | `0x1E` I/O | `0x3F80000` | `0x3F8` | OUT `0` | 1 | `0x6` | 1 | `0x7` | `0x7` |
| 1 | `0x1E` I/O | `0x3FD0008` | `0x3FD` | IN `1` | 1 | `0xB` | 1 | `0xC` | `0xC` |
| 2 | `0xC` HLT | `0x0` | `0x0` | 0 | 0 | `0x0` | 0 | `0x0` | `0x0` |

### Hashes

```text
Unsigned build sys SHA256:
9CC8D9FBA17717B542CD9B93A6828FEBD04E65AC2ED3976D06729D0CA52C0608

Signed/deployed C:\APPEXTest\appexhyper.sys SHA256:
60C87262B03AC7AB00245C7D3BEA7F4FFC49CCF82EB46309A3EF3FA50C47BCF4

Signer: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
```

### Status final

```text
4.8O-FIX1 runtime: PASS
BSOD/freeze: nao ocorreu
APPEXHyper: STOPPED
Commit automatico: nao feito
```
