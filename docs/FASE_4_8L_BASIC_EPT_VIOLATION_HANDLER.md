# Fase 4.8L - Basic EPT Violation Handler

## Objetivo

Adicionar o primeiro handler basico de `EPT violation`. O guest acessa uma GPA propositalmente nao mapeada no EPT, gerando VMEXIT de EPT violation. O hypervisor captura `EXIT_QUALIFICATION`, `GUEST_PHYSICAL_ADDRESS`, `GUEST_LINEAR_ADDRESS`, registra a violacao de forma controlada, nao faz loop infinito, e finaliza com cleanup seguro.

## Guest Code

```asm
mov rax, 0x5000
mov rax, [rax]
hlt
```

Guest code bytes:

```text
48 B8 00 50 00 00 00 00 00 00 48 8B 00 F4
```

GLA 0x5000 e mapeada pelas guest page tables existentes (PT[5] aponta para GPA 0x5000, a pagina de stack). O EPT PT[5] e zerado (not present) para forcar EPT violation.

## Implementacao

### IOCTL novo

```text
IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER = 0x84E
```

### Struct nova

```text
APPEX_48L_BASIC_EPT_VIOLATION_RESULT
```

Campos principais:

```text
Size, Version, TargetCpu
VmlaunchExecuted, VmlaunchSucceeded
ExitCount, VmresumeCount
FirstExitReason, FirstExitReasonBasic
FirstExitQualification
EptViolationRead, EptViolationWrite, EptViolationExecute
EptReadable, EptWritable, EptExecutable
GuestPhysicalAddress, GuestLinearAddress, GuestLinearAddressValid
GuestRip, FirstExitInstructionLength
ExpectedViolation, ControlledStop
VmInstructionErrorAfterLaunch, VmInstructionErrorAfterResume
VmxoffExecuted, VmxoffSucceeded
Cr4Original, Cr4Restored
FailureMask, Flags
```

### EPT Setup

O EPT PT[5] (que mapeia GPA 0x5000, a pagina de stack do guest) e zerado para `0` (not present). O guest PT[5] tem o bit Accessed (A) pre-setado para evitar que a CPU tente escrever na PTE durante o page walk.

O EPTP tem bit 6 (A/D tracking) desabilitado para evitar misconfiguration durante acesso as paginas de table walk.

### Fluxo

1. `VMLAUNCH` 1x
2. Guest executa `mov rax, 0x5000` (RAX = 0x5000)
3. Guest executa `mov rax, [rax]` - le GLA 0x5000
4. CPU faz page walk: GLA 0x5000 -> GPA 0x5000 (via guest PT[5] com A=1)
5. CPU acessa GPA 0x5000 via EPT: EPT PT[5] = 0 -> EPT violation (exit reason 0x30)
6. Hypervisor captura: Qual=0x581, GPA=0x5000, GLA=0x5000
7. Nao executa VMRESUME - controlled stop
8. Cleanup: VMCLEAR, VMXOFF, restaura CR4 real do host

### EXIT_QUALIFICATION Decode

EPT violation EXIT_QUALIFICATION decode:

```text
Qual=0x581:
bit 0 = 1 (data read)
bit 7 = 1 (EPT misconfiguration - entrada nao presente na tabela EPT)
GPA = 0x5000
GLA = 0x5000
```

### Seguranca

```text
Host CR4 real write: disabled
Nenhum VMRESUME executado nesta fase
Nenhum loop infinito: controlled stop apos primeira violacao
```

## Arquivos Alterados

```text
driver/appexhyper/inc/appexhyper.h
driver/appexhyper/inc/appex_48c_open_source_guided.h
driver/appexhyper/appex_48c_open_source_guided.c
driver/appexhyper/vmx_helpers.asm
driver/appexhyper/driver.c
tests/native-backend/ioctl_buffer_audit_test.cpp
tests/native-backend/basic_ept_violation_handler_test.cpp
docs/FASE_4_8K_BASIC_CR0_CR4_ACCESS_EMULATION.md
docs/FASE_4_8L_BASIC_EPT_VIOLATION_HANDLER.md
```

## Build / Sign / Deploy

```text
Driver build: OK, 0 errors, 0 warnings
Tests build: OK
Unsigned SHA256: CD56B4FE0059283CF3B4C9FB8622006B52A148832B4C8FFBBACBEEAA803F01CE
Signed/deployed SHA256: CD56B4FE0059283CF3B4C9FB8622006B52A148832B4C8FFBBACBEEAA803F01CE
Signer: CN=AppexHyperTest
Authenticode status: Valid
Deployed path: C:\APPEXTest\appexhyper.sys
Symbols: C:\APPEXTest\symbols\appexhyper.pdb, C:\APPEXTest\symbols\appexhyper.map
```

## Auditorias Pre-Runtime

Resultados:

```text
ioctl_buffer_audit_test.exe: PASS
vmexit_stub_context_audit_no_runtime_test.exe: PASS
open_source_guided_vmcs_audit_no_launch_test.exe: PASS
```

## Runtime 4.8L

Teste executado uma unica vez:

```text
C:\APPEXTest\basic_ept_violation_handler_test.exe
Using IOCTL: 0x84E / IOCTL_APPEX_48L_BASIC_EPT_VIOLATION_HANDLER
DeviceIoControl = TRUE
```

Resultado:

```text
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=1
VmresumeCount=0
FirstExitReason=0x30
FirstExitReasonBasic=48
FirstExitQualification=0x581
EptViolationRead=1
EptViolationWrite=0
EptViolationExecute=0
EptReadable=0
EptWritable=0
EptExecutable=0
GuestPhysicalAddress=0x5000
GuestLinearAddress=0x5000
GuestLinearAddressValid=0
GuestRip=0xA
FirstExitInstructionLength=3
ExpectedViolation=1
ControlledStop=1
VmInstructionErrorAfterLaunch=0
VmInstructionErrorAfterResume=0
VmxoffExecuted=1
VmxoffSucceeded=1
Cr4Original=0xB50EF8
Cr4Restored=0xB50EF8
FailureMask=0x0
Flags=0x6B
```

Validacoes:

```text
VMLAUNCH succeeded: PASS
First exit EPT violation: PASS
Access type read (not write/exec): PASS
GPA=0x5000: PASS
GLA=0x5000 matched GPA: PASS
Expected violation + controlled stop: PASS
VMRESUME=0 (no loop): PASS
VmInstructionError=0: PASS
VMXOFF succeeded and CR4 restored: PASS
FailureMask=0: PASS
```

## Confirmacoes

```text
VMLAUNCH count: 1 (maximo 1, conforme regra)
VMRESUME count: 0 (zero, controlled stop)
Loop infinito: nao (VMRESUME = 0)
Host CR4 real write: nao executado
BSOD/freeze: nao observado
Stage0/Stage1/Stage2: nao executado
Rota antiga 0x841: nao utilizada
```

## Pos-Runtime

```text
Novo BSOD/freeze: nao observado
APPEXHyper final: STOPPED
StartType: DEMAND_START
```

## Status

4.8L PASS.

## Nota: BSOD da Fase 4.8M

A fase seguinte (4.8M) crashou com BSOD 0xD1 em appexhyper.sys devido a bug de ordem de inicializacao de globais (g_48mEptPtVa zerado apos ResetGlobals). Nao relacionado a 4.8L. Ver `FASE_4_8M_BSOD1_EPT_MAP_ON_DEMAND_FORENSICS.md`.
