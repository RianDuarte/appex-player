# Fase 4.8Q - Basic Page Fault Injection To Guest Handler

## Objetivo

Evoluir a 4.8P: em vez de parar depois de capturar o `#PF`, a 4.8Q reinjeta o Page Fault no guest usando VM-entry interruption information, executa exatamente um `VMRESUME` e deixa o guest entrar em um handler controlado de vector 14.

O handler guest grava um valor magico em `RAX` e executa `HLT`. O segundo VMEXIT esperado e HLT.

## IOCTL

```text
IOCTL_APPEX_48Q_BASIC_PF_INJECTION = 0x856
```

## Guest Main

```asm
mov rax, 0x7000
mov rax, [rax]
hlt
```

Bytes:

```text
48 B8 00 70 00 00 00 00 00 00 48 8B 00 F4
```

O acesso a `0x7000` causa `#PF` porque `GuestPt[7] = 0`. As paginas usadas pelo page walk continuam mapeadas no EPT, entao o resultado esperado e exception/NMI, nao EPT violation.

## Guest IDT

A fase monta uma GDT/IDT guest minima dentro da propria pagina de codigo:

```text
Guest code page GPA/GLA: 0x0000
Handler #PF GLA:        0x0100
GDT base GLA:           0x0700
GDT limit:              0x001F
IDT base GLA:           0x0800
IDT limit:              0x0FFF
Vector:                 14
Gate type:              64-bit interrupt gate, present, DPL0
Selector:               0x10
```

O descriptor do vector 14 aponta para `0x100`, usando o mesmo code segment valido do guest.

A GDT local contem:

```text
0x00: null
0x08: unused
0x10: 64-bit code descriptor
0x18: data/stack descriptor
```

Isto e necessario porque a entrega de interrupt gate valida o selector do handler usando o GDTR guest. A base 4.8C herda uma GDT host/high VA, suficiente para VM-entry com segmentos ja carregados, mas nao suficiente para entrega de exception via IDT guest.

## Handler #PF

```asm
mov rax, 0x1122AA55CC33DD44
hlt
```

Bytes:

```text
48 B8 44 DD 33 CC 55 AA 22 11 F4
```

Magic esperado:

```text
0x1122AA55CC33DD44
```

## VM-entry Injection

No primeiro VMEXIT:

```text
FirstExitReasonBasic = 0
VM_EXIT_INTR_INFO = 0x80000B0E
vector = 14
type = 3
deliver error code = 1
VM_EXIT_INTR_ERROR_CODE = 0
EXIT_QUALIFICATION = 0x7000
GuestRipAtPf = 0xA
```

Para o `VMRESUME`, o stub escreve:

```text
VM_ENTRY_INTR_INFO_FIELD = 0x80000B0E
VM_ENTRY_EXCEPTION_ERROR_CODE = 0
```

O RIP do fault (`0xA`) nao e avancado antes da injeção. A entrega da exception via VM-entry deve transferir o fluxo para o handler descrito na IDT guest.

Antes do `VMRESUME`, o stub limpa o bit 14 do exception bitmap. Sem isso, a entrega do #PF injetado pode ser interceptada novamente como exception/NMI antes de chegar ao handler guest.

## Controlled Limits

```text
Max VMLAUNCH = 1
Max VMRESUME = 1
Segundo exit esperado = HLT
Sem loop
Sem reinjecao adicional
Sem Android
Sem Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17
Sem rota antiga 0x841
```

Se o segundo exit for exception/NMI novamente, EPT violation ou qualquer coisa diferente de HLT, a fase para com failure controlado.

## FailureMask

```text
APPEX_48Q_FAIL_VMLAUNCH
APPEX_48Q_FAIL_FIRST_EXIT
APPEX_48Q_FAIL_NOT_EXCEPTION
APPEX_48Q_FAIL_VECTOR
APPEX_48Q_FAIL_ERROR_CODE
APPEX_48Q_FAIL_LINEAR_ADDRESS
APPEX_48Q_FAIL_RIP
APPEX_48Q_FAIL_INJECTION
APPEX_48Q_FAIL_VMRESUME
APPEX_48Q_FAIL_TOO_MANY_RESUMES
APPEX_48Q_FAIL_SECOND_EXIT
APPEX_48Q_FAIL_SECOND_NOT_HLT
APPEX_48Q_FAIL_HANDLER
APPEX_48Q_FAIL_MAGIC
APPEX_48Q_FAIL_UNEXPECTED_EPT
APPEX_48Q_FAIL_VMXOFF
APPEX_48Q_FAIL_CR4
APPEX_48Q_FAIL_EXCEPTION
```

PASS requer:

```text
VMLAUNCH succeeded=1
FirstExitReasonBasic=0
FirstVector=14
FirstType=3
FirstErrorCode=0
PfLinearAddress=0x7000
GuestRipAtPf=0xA
InjectionPrepared=1
VmEntryIntrInfo=0x80000B0E
VmEntryExceptionErrorCode=0
VmresumeCount=1
VmresumeSucceeded=1
SecondExitReasonBasic=12
HandlerReached=1
HandlerMagicRax=0x1122AA55CC33DD44
MagicMatches=1
VmxoffSucceeded=1
Cr4Restored == Cr4Original
FailureMask=0
```

## Audits e Runtime

Ordem obrigatoria:

```text
1. ioctl_buffer_audit_test.exe
2. vmexit_stub_context_audit_no_runtime_test.exe
3. open_source_guided_vmcs_audit_no_launch_test.exe
4. basic_pf_injection_test.exe   ; runtime 0x856 uma unica vez
```

O audit geral testa `0x856` somente com buffer pequeno/zero, garantindo falha no dispatcher antes de runtime.

## Arquivos

```text
driver/appexhyper/inc/appexhyper.h
driver/appexhyper/inc/appex_48c_open_source_guided.h
driver/appexhyper/appex_48c_open_source_guided.c
driver/appexhyper/driver.c
driver/appexhyper/vmx_helpers.asm
tests/native-backend/ioctl_buffer_audit_test.cpp
tests/native-backend/basic_pf_injection_test.cpp
docs/FASE_4_8Q_BASIC_PF_INJECTION.md
docs/FASE_4_8P_BASIC_EXCEPTION_PF_DECODE.md
```

Resultados de build, assinatura, hashes, logs de runtime e status final do servico devem ser registrados apos a execucao controlada.

## Resultado em 2026-06-24

Build:

```text
build_driver.bat: PASS
Output: driver/appexhyper/build/appexhyper.sys
Size unsigned: 187904 bytes
Warning conhecido: appex_48c_open_source_guided.c(3790) C4090, equivalente ao aviso ja existente em fases anteriores
```

Assinatura/deploy final:

```text
Deploy: C:\APPEXTest\appexhyper.sys
Symbols: C:\APPEXTest\symbols\appexhyper.pdb
Map: C:\APPEXTest\symbols\appexhyper.map
signtool sign: PASS
signtool verify /pa /v: PASS
Unsigned SHA256:
8D860099121F7F17F4E30DB30E626DF45F2C9C8DD28426F484A4ADB244B04786
Signed/deployed SHA256:
1A8CCBC237A7ABE14C4763BDF62C2F42912ED55639DE5ACA1C4B229DBD27A2C9
```

Audits pre-runtime finais:

```text
ioctl_buffer_audit_test.exe: PASS
  0x856 testado somente com buffer pequeno/zero: err=122, bytes=0
vmexit_stub_context_audit_no_runtime_test.exe: PASS
  Runtime=0 VMXON=0 VMLAUNCH=0 VMRESUME=0 FailureMask=0
open_source_guided_vmcs_audit_no_launch_test.exe: PASS
  NoLaunch=1 Runtime=0 VMLAUNCH=0 VMRESUME=0 FailureMask=0
```

Runtime `0x856` final:

```text
DeviceIoControl: TRUE
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=2
VmresumeCount=1
FirstExitReason=0x0
FirstExitReasonBasic=0
FirstVmExitIntrInfo=0x80000B0E
FirstVector=14
FirstType=3
FirstErrorCode=0x0
FirstExitQualification=0x7000
PfLinearAddress=0x7000
GuestRipAtPf=0xA
PfExpected=1
InjectionPrepared=1
VmEntryIntrInfo=0x80000B0E
VmEntryExceptionErrorCode=0x0
VmEntryControlsValid=1
VmresumeExecuted=1
VmresumeSucceeded=1
VmInstructionErrorAfterResume=0
SecondExitReason=0xC
SecondExitReasonBasic=12
SecondVmExitIntrInfo=0x0
SecondVector=0
SecondType=0
SecondErrorCode=0x0
SecondExitQualification=0x0
FinalGuestRip=0x10A
HandlerReached=1
HandlerMagicRax=0x1122AA55CC33DD44
ExpectedMagicRax=0x1122AA55CC33DD44
MagicMatches=1
VmxoffSucceeded=1
Cr4Original=0xB50EF8
Cr4Restored=0xB50EF8
FailureMask=0x0
Flags=0xFF
PASS
```

Calibracao durante a fase:

```text
Primeira tentativa runtime: failure controlado, sem BSOD/freeze.
Sintoma: segundo exit exception/NMI no mesmo RIP, handler nao alcançado.
Ajuste 1: limpar bit 14 do exception bitmap antes do VMRESUME.
Segunda tentativa: failure controlado, segundo vector=8 (#DF).
Causa provavel: IDT guest local apontava selector 0x10, mas GDTR guest ainda apontava para GDT host/high VA herdada da 4.8C.
Ajuste 2: criar GDT guest local em 0x700 e escrever GUEST_GDTR_BASE/LIMIT.
Terceira tentativa: PASS.
```

Status final:

```text
APPEXHyper: STOPPED
StartType: DEMAND_START
BinaryPath: \??\C:\APPEXTest\appexhyper.sys
Minidump novo apos runtime 4.8Q: nenhum observado
Loop infinito: nao houve
BSOD/freeze: nao houve
VMLAUNCH: 1
VMRESUME: 1
```

## Proxima fase integrada: 4.8R

A fase 4.8R adicionou `IOCTL_APPEX_48R_MINIMAL_GUEST_KERNEL_HARNESS = 0x857` e reutilizou a injecao de `#PF` validada aqui dentro de um guest maior:

```text
OUT 'B' -> CPUID leaf 0 -> RDMSR IA32_EFER -> WRMSR IA32_EFER
-> OUT 'P' -> #PF GLA 0x7000 -> inject #PF -> handler OUT 'H'
-> magic RAX -> HLT
```

Resultado final 4.8R:

```text
SerialBuffer="BPH"
ExitCount=8
VmresumeCount=7
RDMSR/WRMSR IA32_EFER=0xD01
PageFaultSeen=1
PageFaultInjected=1
HandlerMagicRax=0x1122AA55CC33DD44
FailureMask=0
BSOD/freeze: nao houve
```

Detalhes completos em:

```text
docs/FASE_4_8R_MINIMAL_GUEST_KERNEL_HARNESS.md
```
