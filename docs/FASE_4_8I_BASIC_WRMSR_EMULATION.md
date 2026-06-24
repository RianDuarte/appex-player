# Fase 4.8I - Basic WRMSR Emulation

## Objetivo

Adicionar o primeiro handler basico de `WRMSR` no APPEX Hyper.

Fluxo validado:

```text
VMLAUNCH
guest: mov ecx, 0xC0000080
guest: mov eax, 0x00000D01
guest: xor edx, edx
guest: wrmsr
VMEXIT WRMSR
capturar ECX como MSR index
capturar EDX:EAX como valor escrito
nao executar WRMSR real no host
avancar RIP
VMRESUME
guest: hlt
VMEXIT HLT
cleanup seguro
```

## IOCTL

```text
IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION = 0x84B
```

## Guest Code

```asm
mov ecx, 0xC0000080
mov eax, 0x00000D01
xor edx, edx
wrmsr
hlt
```

Bytes:

```text
B9 80 00 00 C0 B8 01 0D 00 00 31 D2 0F 30 F4
```

MSR alvo:

```text
IA32_EFER = 0xC0000080
Valor escrito esperado = 0x0000000000000D01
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
tests/native-backend/basic_wrmsr_emulation_test.cpp
docs/FASE_4_8H_BASIC_RDMSR_EMULATION.md
docs/FASE_4_8I_BASIC_WRMSR_EMULATION.md
```

O stub `Appex48iBasicWrmsrStub`:

- salva todos os GPRs guest imediatamente no VMEXIT;
- captura `VM_EXIT_REASON`, `VM_EXIT_INSTRUCTION_LEN`, `GUEST_RIP`;
- captura `RCX` como MSR index;
- captura `RAX` e `RDX` como entrada do WRMSR;
- monta `MsrWrittenValue = (EDX << 32) | (EAX & 0xFFFFFFFF)`;
- whitelista somente `IA32_EFER`;
- nao executa `wrmsr` real no host;
- avanca `GUEST_RIP`;
- valida readback de `GUEST_RIP`;
- executa no maximo um `VMRESUME`;
- para no HLT;
- faz cleanup com `VMCLEAR`, `VMXOFF`, CR4 restore, CR8 restore, RFLAGS restore e `cld`.

## Build / Sign / Deploy

```text
Driver build: OK
Tests build: OK
Unsigned SHA256: 6E48B936D19475D20FAF8BC1291BDA9174E8668B6B2AFAE3EFAC01DEE4CEEF86
Signed/deployed SHA256: D7809A46A118A023922A3D76CF67080D98241EBE5679B9791497090352F9E8C1
Certificate: CN=APPEX Test Driver 2
Signature verify: OK
PDB/MAP copied to C:\APPEXTest\symbols\
```

## Audits

Sequencia pre-runtime:

```text
ioctl_buffer_audit_test.exe
vmexit_stub_context_audit_no_runtime_test.exe
open_source_guided_vmcs_audit_no_launch_test.exe
```

Resultados:

```text
ioctl_buffer_audit_test: PASS
  48I_WRMSR_SMALL_ONLY outLen=1 -> controlled failure, err=122
  48I_WRMSR_SMALL_ONLY outLen=0 -> controlled failure, err=122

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

## Runtime

Executado uma unica vez:

```text
C:\APPEXTest\basic_wrmsr_emulation_test.exe
Using IOCTL: 0x84B / IOCTL_APPEX_48I_BASIC_WRMSR_EMULATION
Host WRMSR real write: disabled
```

Resultado:

```text
DeviceIoControl=TRUE
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=2
VmresumeCount=1
FirstExitReason=0x20
FirstExitReasonBasic=0x20
FirstExitInstructionLength=2
MsrIndex=0xC0000080
MsrInputEax=0xD01
MsrInputEdx=0x0
MsrWrittenValue=0xD01
GuestRipBeforeAdvance=0xC
GuestRipTarget=0xE
GuestRipReadback=0xE
GuestRipReadbackMatchesTarget=1
VmresumeExecuted=1
VmresumeSucceeded=1
SecondExitReason=0xC
SecondExitReasonBasic=0xC
FinalGuestRip=0xE
VmInstructionErrorAfterLaunch=0
VmInstructionErrorAfterResume=0
VmxoffExecuted=1
VmxoffSucceeded=1
Cr4Original=0xB50FF8
Cr4Restored=0xB50FF8
FailureMask=0x0
Flags=0x3F
```

Validacoes:

```text
VMLAUNCH succeeded: PASS
First exit WRMSR: PASS
MSR index IA32_EFER: PASS
WRMSR input EDX:EAX = 0x00000000:00000D01: PASS
Guest RIP advanced 12 -> 14: PASS
VMRESUME x1 succeeded: PASS
Final exit HLT: PASS
VmInstructionError=0: PASS
VMXOFF succeeded and CR4 restored: PASS
FailureMask=0: PASS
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
C:\APPEXTest\logs\48i_sequence_20260623_224143.log
C:\APPEXTest\logs\48i_basic_wrmsr_runtime_20260623_224143.log
C:\APPEXTest\logs\48i_ioctl_buffer_audit_20260623_224143.log
C:\APPEXTest\logs\48i_vmexit_context_audit_0x849_20260623_224143.log
C:\APPEXTest\logs\48i_48c_audit_0x843_20260623_224143.log
C:\APPEXTest\logs\48i_post_events_20260623_224143.txt
C:\APPEXTest\logs\48i_post_events_recent_20260623_224143.txt
```

## Status

4.8I PASS.

Confirmado: houve no maximo 1 `VMRESUME`.

## Proxima Fase 4.8J

A fase seguinte foi criada para validar acesso basico a control register:

```text
docs/FASE_4_8J_BASIC_CR3_ACCESS_EMULATION.md
IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION = 0x84C
Guest bytes: 48 B8 00 10 00 00 00 00 00 00 0F 22 D8 F4
Fluxo: MOV CR3,RAX VMEXIT -> emular CR3=0x1000 -> VMRESUME -> HLT
```

Resultado 4.8J: PASS, sem BSOD/freeze, `FirstExitReasonBasic=0x1C`, `FirstExitQualification=0x3`, `Cr3InputValue=0x1000`, `EmulatedGuestCr3=0x1000`, `VmresumeCount=1`, `FailureMask=0x0`.
