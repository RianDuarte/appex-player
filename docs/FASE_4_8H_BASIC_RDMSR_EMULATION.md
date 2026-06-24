# Fase 4.8H - Basic RDMSR Emulation

## Objetivo

Adicionar o primeiro handler basico de `RDMSR` no APPEX Hyper.

Fluxo desejado:

```text
VMLAUNCH
guest: mov ecx, 0xC0000080
guest: rdmsr
VMEXIT RDMSR
emular IA32_EFER = 0xD01 em EDX:EAX
avancar RIP
VMRESUME
guest: hlt
VMEXIT HLT
cleanup seguro
```

## IOCTL

```text
IOCTL_APPEX_48H_BASIC_RDMSR_EMULATION = 0x84A
```

## Guest Code

```asm
mov ecx, 0xC0000080
rdmsr
hlt
```

Bytes:

```text
B9 80 00 00 C0 0F 32 F4
```

MSR alvo:

```text
IA32_EFER = 0xC0000080
Valor emulado = 0xD01
EAX = 0x00000D01
EDX = 0x00000000
```

## Implementacao

Arquivos alterados:

```text
driver/appexhyper/inc/appexhyper.h
driver/appexhyper/inc/appex_48c_open_source_guided.h
driver/appexhyper/appex_48c_open_source_guided.c
driver/appexhyper/driver.c
driver/appexhyper/vmx_helpers.asm
tests/native-backend/ioctl_buffer_audit_test.cpp
tests/native-backend/basic_rdmsr_emulation_test.cpp
docs/FASE_4_8G_CPUID_MULTI_LEAF_EMULATION.md
docs/FASE_4_8H_BASIC_RDMSR_EMULATION.md
```

O stub `Appex48hBasicRdmsrStub`:

- salva todos os GPRs guest imediatamente no VMEXIT;
- captura `VM_EXIT_REASON`, `VM_EXIT_INSTRUCTION_LEN`, `GUEST_RIP`;
- captura `RCX` como MSR index;
- nao executa `__readmsr` com valor vindo do guest;
- whitelista somente `IA32_EFER`;
- escreve resposta em `RAX/RDX`;
- avanca `GUEST_RIP`;
- executa no maximo um `VMRESUME`;
- para no HLT;
- faz cleanup com `VMCLEAR`, `VMXOFF`, CR4 restore, CR8 restore, RFLAGS restore e `cld`.

## Build / Sign / Deploy

Build inicial antes do runtime:

```text
Driver build: OK
Tests build: OK
Unsigned SHA256: B188EFC19B8D2FE5BFE23947D15BE6E66BB031205446866CD3C76F2186624EBF
Signed/deployed SHA256 antes do runtime: 548E7C66BFCB723374CE5B21B31C61DB4F260D609E302773408A13B3CEB8AF29
Certificate: CN=APPEX Test Driver 2
Signature verify: OK
```

## Audits Pre-Runtime

Sequencia:

```text
ioctl_buffer_audit_test.exe
vmexit_stub_context_audit_no_runtime_test.exe
open_source_guided_vmcs_audit_no_launch_test.exe
```

Resultados:

```text
ioctl_buffer_audit_test: PASS
  48H_RDMSR_SMALL_ONLY outLen=1 -> controlled failure, err=122
  48H_RDMSR_SMALL_ONLY outLen=0 -> controlled failure, err=122

vmexit_stub_context_audit_no_runtime_test: PASS
  Runtime=0
  VMXON=0
  VMLAUNCH=0
  VMRESUME=0
  FailureMask=0x0

open_source_guided_vmcs_audit_no_launch_test: PASS
  OpenSourceGuidedValidationPass=1
  FailureMask=0x0
  VMLAUNCH=0
  VMRESUME=0
```

## Runtime Result

Runtime `0x84A` executado uma unica vez em 2026-06-23.

Resultado:

```text
DeviceIoControl: TRUE
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=1
VmresumeCount=0
FirstExitReason=0x1F
FirstExitReasonBasic=0x1F
FirstExitInstructionLength=2
MsrIndex=0xC0000080
MsrValue=0x0
MsrOutputEax=0x0
MsrOutputEdx=0x0
GuestRipBeforeAdvance=0x5
GuestRipTarget=0x0
GuestRipReadback=0x0
GuestRipReadbackMatchesTarget=0
VmresumeExecuted=0
VmresumeSucceeded=0
SecondExitReason=0x0
FinalGuestRip=0x0
VmInstructionErrorAfterLaunch=0
VmInstructionErrorAfterResume=0
VmxoffSucceeded=1
Cr4Original=0xB50EF8
Cr4Restored=0xB50EF8
FailureMask=0x6E2
Flags=0x3
```

Interpretacao:

```text
RDMSR VMEXIT funcionou.
MSR index IA32_EFER foi capturado corretamente.
Nao houve BSOD/freeze.
Nao houve novo minidump.
O stub abortou antes de emular EAX/EDX e antes do VMRESUME.
```

Causa identificada:

```text
cmp rax, 0C0000080h
```

No MASM, essa comparacao usa imediato 32-bit sign-extended em contexto 64-bit. Assim, `RAX=0x00000000C0000080` nao bateu com o imediato sign-extended equivalente a `0xFFFFFFFFC0000080`, e o stub pulou para cleanup antes de emular o valor.

## Fix Aplicado Depois Do Runtime

Correção aplicada:

```asm
mov r10, 0C0000080h
cmp rax, r10
```

Build/sign/deploy pos-fix, sem novo runtime:

```text
Driver build: OK
Unsigned SHA256 pos-fix: 565D13A738007797D862FAE7A14EC52537B3A6BB12BAFF688C9A79D098EE84CE
Signed/deployed SHA256 pos-fix: 31C8156BDE2E3C539AFEFAFF8243A1F93C3EB2A2471E1F0A522B87ACA3C49165
Signature: Valid
Certificate: CN=APPEX Test Driver 2
```

Importante:

```text
O runtime 0x84A nao foi reexecutado apos o fix.
Proximo passo seguro: autorizar 4.8H-RERUN1 para executar o build corrigido uma unica vez.
```

## Pos-Runtime

```text
Novo BSOD/freeze: nao observado
Novo minidump: nao observado
EventID 41/1001/6008 nas ultimas 6 horas: nenhum
APPEXHyper final: STOPPED
StartType: DEMAND_START
```

Logs:

```text
C:\APPEXTest\logs\48h_sequence_20260623_212341.log
C:\APPEXTest\logs\48h_basic_rdmsr_runtime_20260623_212341.log
C:\APPEXTest\logs\48h_ioctl_buffer_audit_20260623_212341.log
C:\APPEXTest\logs\48h_vmexit_context_audit_0x849_20260623_212341.log
C:\APPEXTest\logs\48h_48c_audit_0x843_20260623_212341.log
C:\APPEXTest\logs\48h_post_events_20260623_212341.txt
C:\APPEXTest\logs\48h_post_events_recent_20260623_212341.txt
```

## Status

4.8H Runtime: CONTROLLED FAIL.

RDMSR exit foi confirmado, mas a emulacao foi bloqueada por bug de comparacao de imediato 64-bit no ASM. Fix aplicado e implantado. Runtime corrigido ainda nao executado.

Confirmado: houve no maximo 0 `VMRESUME` na tentativa executada, abaixo do limite de 1.

## 4.8H-RERUN1 - Validate Fixed RDMSR Emulation

Runtime corrigido autorizado e executado uma unica vez em 2026-06-23.

Driver:

```text
Signed/deployed SHA256: 31C8156BDE2E3C539AFEFAFF8243A1F93C3EB2A2471E1F0A522B87ACA3C49165
Signature: Valid
Certificate: CN=APPEX Test Driver 2
APPEXHyper inicial: STOPPED / DEMAND_START
```

Audits pre-runtime:

```text
ioctl_buffer_audit_test.exe: PASS
vmexit_stub_context_audit_no_runtime_test.exe: PASS
  Runtime=0
  VMXON=0
  VMLAUNCH=0
  VMRESUME=0
  FailureMask=0x0
open_source_guided_vmcs_audit_no_launch_test.exe: PASS
  VMLAUNCH=0
  VMRESUME=0
  FailureMask=0x0
```

Runtime:

```text
Using IOCTL: 0x84A / IOCTL_APPEX_48H_BASIC_RDMSR_EMULATION
GuestCodeBytes: B9 80 00 00 C0 0F 32 F4
Target MSR: IA32_EFER / 0xC0000080
```

Resultado:

```text
DeviceIoControl=TRUE
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=2
VmresumeCount=1
FirstExitReason=0x1F
FirstExitReasonBasic=0x1F
FirstExitInstructionLength=2
MsrIndex=0xC0000080
MsrValue=0xD01
MsrOutputEax=0xD01
MsrOutputEdx=0x0
GuestRipBeforeAdvance=0x5
GuestRipTarget=0x7
GuestRipReadback=0x7
GuestRipReadbackMatchesTarget=1
VmresumeExecuted=1
VmresumeSucceeded=1
SecondExitReason=0xC
SecondExitReasonBasic=0xC
FinalGuestRip=0x7
VmInstructionErrorAfterLaunch=0
VmInstructionErrorAfterResume=0
VmxoffExecuted=1
VmxoffSucceeded=1
Cr4Original=0xB50EF8
Cr4Restored=0xB50EF8
FailureMask=0x0
Flags=0x3F
```

Validacoes:

```text
VMLAUNCH succeeded: PASS
First exit RDMSR: PASS
MSR index IA32_EFER: PASS
RDMSR output EDX:EAX = 0x00000000:00000D01: PASS
Guest RIP advanced 5 -> 7: PASS
VMRESUME x1 succeeded: PASS
Final exit HLT: PASS
VmInstructionError=0: PASS
VMXOFF succeeded and CR4 restored: PASS
FailureMask=0: PASS
```

Pos-runtime:

```text
Novo BSOD/freeze: nao observado
Novo minidump: nao observado
EventID 41/1001/6008 nas ultimas 6 horas: nenhum
APPEXHyper final: STOPPED
StartType: DEMAND_START
```

Logs:

```text
C:\APPEXTest\logs\48h_rerun1_sequence_20260623_213524.log
C:\APPEXTest\logs\48h_rerun1_basic_rdmsr_runtime_20260623_213524.log
C:\APPEXTest\logs\48h_rerun1_ioctl_buffer_audit_20260623_213524.log
C:\APPEXTest\logs\48h_rerun1_vmexit_context_audit_0x849_20260623_213524.log
C:\APPEXTest\logs\48h_rerun1_48c_audit_0x843_20260623_213524.log
C:\APPEXTest\logs\48h_rerun1_post_events_20260623_213524.txt
C:\APPEXTest\logs\48h_rerun1_post_events_recent_20260623_213524.txt
```

Status final:

```text
4.8H-RERUN1: PASS
Confirmado: houve no maximo 1 VMRESUME.
```

## Continuidade - 4.8I

A fase 4.8I adicionou o primeiro handler basico de `WRMSR`.

Guest code:

```text
B9 80 00 00 C0 B8 01 0D 00 00 31 D2 0F 30 F4
mov ecx, 0xC0000080
mov eax, 0x00000D01
xor edx, edx
wrmsr
hlt
```

Resultado:

```text
IOCTL 0x84B: PASS
FirstExitReason = WRMSR 0x20
MsrIndex = 0xC0000080
MsrInputEax = 0xD01
MsrInputEdx = 0x0
MsrWrittenValue = 0xD01
GuestRIP = 0xC -> 0xE
VMRESUME count = 1
Final exit = HLT 0xC
FailureMask = 0x0
Novo BSOD/freeze: nao observado
```

Importante:

```text
WRMSR real no host nao foi executado nesta fase.
O valor foi apenas capturado/emulado em telemetria.
```

Detalhes:

```text
docs/FASE_4_8I_BASIC_WRMSR_EMULATION.md
```
