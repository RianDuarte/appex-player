# Fase 4.8K - Basic CR0/CR4 Access Emulation

## Objetivo

Adicionar handler de CR access para interceptar e emular acessos basicos a CR4 (e CR0), sem alterar CR4 real do host.

Guest minimo:

```text
mov rax, <guest_cr4_value>
mov cr4, rax
hlt
```

Guest code bytes (mov rax = 48 B8, mov cr4,rax = 0F 22 E0, hlt = F4):

```text
48 B8 [GuestCR4 ^ 1 em 8 bytes] 0F 22 E0 F4
```

Fluxo esperado:

1. `VMLAUNCH` 1x
2. Guest executa `mov rax, GuestCR4 ^ 1` (RAX = 0xB52EF9)
3. Guest executa `mov cr4, rax` -> VMEXIT com `VM_EXIT_REASON = 0x1C` (CR access)
4. Hypervisor decodifica `EXIT_QUALIFICATION`, captura RAX, salva como `EmulatedGuestCr4`
5. Nem `__writecr4` real, nem `GUEST_CR4` do VMCS sao alterados
6. Avanca `GUEST_RIP`, `VMRESUME` 1x
7. Guest executa `HLT` -> segundo VMEXIT com `VM_EXIT_REASON = 0xC`
8. Cleanup: VMCLEAR, VMXOFF, restaura CR4 real do host

## Implementacao

### IOCTL novo

```text
IOCTL_APPEX_48K_BASIC_CR0_CR4_ACCESS_EMULATION = 0x84D
```

### Struct nova

```text
APPEX_48K_BASIC_CR0_CR4_ACCESS_RESULT
```

Campos principais:

```text
Size, Version, TargetCpu
VmlaunchExecuted, VmlaunchSucceeded
ExitCount, VmresumeCount
FirstExitReason, FirstExitReasonBasic
FirstExitQualification
CrNumber, CrAccessType, CrAccessGpr
CrInputValue
EmulatedGuestCr0, EmulatedGuestCr4
FirstExitInstructionLength
GuestRipBeforeAdvance, GuestRipTarget, GuestRipReadback, GuestRipReadbackMatchesTarget
VmresumeExecuted, VmresumeSucceeded
SecondExitReason, SecondExitReasonBasic
FinalGuestRip
VmInstructionErrorAfterLaunch, VmInstructionErrorAfterResume
VmxoffExecuted, VmxoffSucceeded
Cr4Original, Cr4Restored
FailureMask, Flags
```

### VMCS Controls

Para garantir VMEXIT em `MOV CR4,RAX`, a rota 4.8K seta o CR4 guest/host mask (VMCS field `0x6002`) com bit 0 = 1:

```text
CR4 guest/host mask = 0x6002, bit 0 (VME)
```

Isso faz com que qualquer guest write a CR4 que altere bit 0 gere VMEXIT.

O CR4 shadow (`0x6006`) permanece com `hostCr4` (inalterado).

Nao foi usado `CPU_BASED_CR3_LOAD_EXITING` (bit 15) pois CR0/CR4 access exiting nao usa primary processor-based controls; usa CR0/CR4 guest/host mask fields.

### EXIT_QUALIFICATION Decode

Campo VMCS usado:

```text
EXIT_QUALIFICATION = 0x6400
```

Decode para CR access:

```text
bits 3:0  = CR number
bits 5:4  = access type (0 = MOV to CR)
bits 11:8 = GPR
```

Resultado esperado para `mov cr4, rax`:

```text
FirstExitReasonBasic = 0x1C
FirstExitQualification = 0x4
CrNumber = 4
CrAccessType = 0
CrAccessGpr = 0
```

### Seguranca CR4

Nesta fase:

```text
Host CR4 real write: disabled
__writecr4: nao usado
VMCS GUEST_CR4 writeback: nao usado
EmulatedGuestCr4: telemetria interna somente
Nem CR0 nem CR4 reais sao alterados
```

O guest avanca direto para `HLT` apos VMRESUME, portanto nao depende do novo CR4.

### Guest code

O valor do guest CR4 e computado como `GuestCR4 ^ 1` para garantir que o bit 0 (VME) seja alterado, causando VMEXIT. O `GuestCR4` usado e o mesmo que o builder 4.8C ja coloca no VMCS (`hostCr4 | CR4_VMXE | cr4Fixed0 | CR4_PAE`).

O handler aceita CR number = 4 (CR4) ou CR number = 0 (CR0), ambos com access type = 0 e GPR = 0.

## Arquivos Alterados

```text
driver/appexhyper/inc/appexhyper.h
driver/appexhyper/inc/appex_48c_open_source_guided.h
driver/appexhyper/appex_48c_open_source_guided.c
driver/appexhyper/vmx_helpers.asm
driver/appexhyper/driver.c
tests/native-backend/ioctl_buffer_audit_test.cpp
tests/native-backend/basic_cr0_cr4_access_emulation_test.cpp
docs/FASE_4_8J_BASIC_CR3_ACCESS_EMULATION.md
docs/FASE_4_8K_BASIC_CR0_CR4_ACCESS_EMULATION.md
```

## Build / Sign / Deploy

```text
Driver build: OK, 0 errors, 0 warnings
Tests build: OK
Unsigned SHA256: 5322A6C221F85C2542E4DB4FB46B2F006703D46509161C8870D8735AD3AAF335
Signed/deployed SHA256: 23735CB5CD94E644751DDD8C6501096E9088366E039D8AED800CE3C025FD92CF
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

## Runtime 4.8K

Teste executado uma unica vez:

```text
C:\APPEXTest\basic_cr0_cr4_access_emulation_test.exe
Using IOCTL: 0x84D / IOCTL_APPEX_48K_BASIC_CR0_CR4_ACCESS_EMULATION
DeviceIoControl = TRUE
```

Resultado:

```text
VmlaunchExecuted=1
VmlaunchSucceeded=1
ExitCount=2
VmresumeCount=1
FirstExitReason=0x1C
FirstExitReasonBasic=0x1C
FirstExitQualification=0x4
CrNumber=4
CrAccessType=0
CrAccessGpr=0
CrInputValue=0xB52EF9
EmulatedGuestCr0=0x0
EmulatedGuestCr4=0xB52EF9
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
EXIT_QUALIFICATION decodes MOV CR4,RAX: PASS
CR value captured/emulated: PASS
Guest RIP advanced 10 -> 13: PASS
VMRESUME x1 succeeded: PASS
Final exit HLT: PASS
VmInstructionError=0: PASS
VMXOFF succeeded and CR4 restored: PASS
FailureMask=0: PASS
```

Flags = 0x7F = todos os 7 flags setados: VMLAUNCH_OK | CR_ACCESS_EXIT | QUAL_DECODED | RIP_ADVANCED | VMRESUME_OK | HLT_EXIT | FINAL_PASS.

## Confirmacoes

```text
VMLAUNCH count: 1 (maximo 1, conforme regra)
VMRESUME count: 1 (maximo 1, conforme regra)
Host CR4 real write: nao executado
__writecr0/__writecr3/__writecr4: nao usados nesta fase
VMCS GUEST_CR4: nao atualizado (guest foi direto para HLT)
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

4.8K PASS.
