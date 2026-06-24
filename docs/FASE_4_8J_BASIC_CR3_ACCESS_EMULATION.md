# Fase 4.8J - Basic CR3 Access Emulation

## Objetivo

Adicionar o primeiro handler basico de VMEXIT por acesso a control register, com guest minimo:

```text
48 B8 00 10 00 00 00 00 00 00 0F 22 D8 F4
```

Fluxo esperado:

```asm
mov rax, 0x1000
mov cr3, rax
hlt
```

O hypervisor deve interceptar `MOV CR3,RAX`, decodificar `EXIT_QUALIFICATION`, capturar o valor de `RAX`, emular internamente `GuestCR3=0x1000`, avancar `GUEST_RIP`, executar exatamente 1 `VMRESUME` e parar no `HLT`.

## Implementacao

IOCTL novo:

```text
IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION = 0x84C
```

Struct nova:

```text
APPEX_48J_BASIC_CR3_ACCESS_RESULT
```

Campos principais:

```text
VmlaunchExecuted
VmlaunchSucceeded
ExitCount
VmresumeCount
FirstExitReason
FirstExitReasonBasic
FirstExitQualification
CrNumber
CrAccessType
CrAccessGpr
Cr3InputValue
EmulatedGuestCr3
FirstExitInstructionLength
GuestRipBeforeAdvance
GuestRipTarget
GuestRipReadback
GuestRipReadbackMatchesTarget
VmresumeExecuted
VmresumeSucceeded
SecondExitReason
FinalGuestRip
VmInstructionErrorAfterLaunch
VmInstructionErrorAfterResume
VmxoffSucceeded
Cr4Original
Cr4Restored
FailureMask
Flags
```

## VMCS Controls

Para garantir VMEXIT em `MOV CR3,RAX`, a rota 4.8J solicita `CR3-load exiting` somente nesta fase:

```text
CPU_BASED_CR3_LOAD_EXITING = bit 15
```

O bit e ajustado via `IA32_VMX_TRUE_PROCBASED_CTLS`; se o hardware nao permitir, a fase aborta antes de `VMLAUNCH` com falha controlada.

## EXIT_QUALIFICATION Decode

Campo VMCS usado:

```text
EXIT_QUALIFICATION = 0x6400
```

Decode para CR access:

```text
bits 3:0  = CR number
bits 5:4  = access type
bits 11:8 = GPR
```

Resultado esperado para `mov cr3, rax`:

```text
FirstExitReasonBasic = 0x1C
FirstExitQualification = 0x3
CrNumber = 3
CrAccessType = 0
CrAccessGpr = 0
```

## Seguranca CR3

Nesta fase:

```text
Host CR3 real write: disabled
__writecr3: nao usado
VMCS GUEST_CR3 writeback: nao usado
EmulatedGuestCr3: telemetria interna somente
```

Como o guest avanca direto para `HLT`, ele nao depende de usar o novo CR3 antes do segundo exit. A decisao segura foi capturar e registrar o valor sem trocar CR3 real do host e sem alterar `GUEST_CR3` no VMCS.

## Arquivos Alterados

```text
driver/appexhyper/inc/appexhyper.h
driver/appexhyper/inc/appex_48c_open_source_guided.h
driver/appexhyper/appex_48c_open_source_guided.c
driver/appexhyper/vmx_helpers.asm
driver/appexhyper/driver.c
tests/native-backend/ioctl_buffer_audit_test.cpp
tests/native-backend/basic_cr3_access_emulation_test.cpp
docs/FASE_4_8I_BASIC_WRMSR_EMULATION.md
docs/FASE_4_8J_BASIC_CR3_ACCESS_EMULATION.md
```

## Build / Sign / Deploy

```text
Driver build: OK, 0 errors, 0 warnings
Tests build: OK
Unsigned SHA256: E73161CB631BD205441D6615DABB8538B07C033D34F782D7EB4FDE4D3CB089E6
Signed/deployed SHA256: 1D0E2F1FB62B6C607EC2B41037A18B9AC59A2F878207156FDF34F03311A9EE90
Signer: CN=APPEX Test Driver 2
Authenticode status: Valid
Deployed path: C:\APPEXTest\appexhyper.sys
Symbols: C:\APPEXTest\symbols\appexhyper.pdb, C:\APPEXTest\symbols\appexhyper.map
```

`signtool /kp` avisou que o certificado de teste nao encadeia para Microsoft Root, mas `Get-AuthenticodeSignature` retornou `Valid` para o certificado `CN=APPEX Test Driver 2`.

## Auditorias Pre-Runtime

Timestamp:

```text
20260623_225609
```

Resultados:

```text
ioctl_buffer_audit_test.exe: PASS
vmexit_stub_context_audit_no_runtime_test.exe: PASS
open_source_guided_vmcs_audit_no_launch_test.exe: PASS
```

Audit 4.8C no-launch:

```text
OpenSourceGuidedValidationPass=1
FailureMask=0x0
VMLAUNCH=0
VMRESUME=0
EptPointerEncoding=0x201A
CpuBasedControls=0x842061F2
SecondaryControls=0x2
EntryControls=0x93FB
GuestCR3=0x1000
```

## Runtime 4.8J

Teste executado uma unica vez:

```text
C:\APPEXTest\basic_cr3_access_emulation_test.exe
Using IOCTL: 0x84C / IOCTL_APPEX_48J_BASIC_CR3_ACCESS_EMULATION
```

Resultado:

```text
DeviceIoControl=TRUE
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=2
VmresumeCount=1
FirstExitReason=0x1C
FirstExitReasonBasic=0x1C
FirstExitQualification=0x3
CrNumber=3
CrAccessType=0
CrAccessGpr=0
Cr3InputValue=0x1000
EmulatedGuestCr3=0x1000
FirstExitInstructionLength=3
GuestRipBeforeAdvance=0xA
GuestRipTarget=0xD
GuestRipReadback=0xD
GuestRipReadbackMatchesTarget=1
VmresumeExecuted=1
VmresumeSucceeded=1
SecondExitReason=0xC
SecondExitReasonBasic=0xC
FinalGuestRip=0xD
VmInstructionErrorAfterLaunch=0
VmInstructionErrorAfterResume=0
VmxoffExecuted=1
VmxoffSucceeded=1
Cr4Original=0xB50EF8
Cr4Restored=0xB50EF8
FailureMask=0x0
Flags=0x7F
```

Validacoes:

```text
VMLAUNCH succeeded: PASS
First exit CR access: PASS
EXIT_QUALIFICATION decodes MOV CR3,RAX: PASS
CR3 value captured/emulated as 0x1000: PASS
Guest RIP advanced 10 -> 13: PASS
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
C:\APPEXTest\logs\48j_ioctl_buffer_audit_20260623_225609.log
C:\APPEXTest\logs\48j_vmexit_stub_context_audit_20260623_225609.log
C:\APPEXTest\logs\48j_open_source_guided_audit_20260623_225609.log
C:\APPEXTest\logs\48j_basic_cr3_access_runtime_20260623_225609.log
C:\APPEXTest\logs\48j_service_sequence_20260623_225609.log
C:\APPEXTest\logs\48j_post_events_20260623_225609.txt
```

## Status

4.8J PASS.

Confirmado: houve no maximo 1 `VMLAUNCH` e no maximo 1 `VMRESUME`.
