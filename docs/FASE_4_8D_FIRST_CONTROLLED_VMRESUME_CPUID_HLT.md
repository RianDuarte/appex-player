# Fase 4.8D - First Controlled VMRESUME CPUID-to-HLT

Data: 2026-06-22

## Objetivo

Executar o primeiro fluxo controlado:

```text
VMLAUNCH -> VMEXIT CPUID -> advance RIP -> VMRESUME -> VMEXIT HLT -> cleanup
```

Regras desta fase:

- No maximo 1 `VMLAUNCH`.
- No maximo 1 `VMRESUME`.
- Sem loop de VMEXIT.
- Sem Android.
- Sem Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17.
- Sem rota antiga `0x841`.

## Base

A fase 4.8C passou antes desta fase:

```text
Audit no-launch 0x843: PASS
Launch 0x844: PASS
ExitReason = 0xA CPUID
InstructionLength = 2
FailureMask = 0
VMRESUME = 0
```

## Implementacao

Novo IOCTL:

```c
IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT = CTL_CODE(FILE_DEVICE_UNKNOWN, 0x845, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

Nova struct:

```c
APPEX_48D_FIRST_VMRESUME_CPUID_HLT_RESULT
```

Arquivos alterados:

- `driver/appexhyper/inc/appexhyper.h`
- `driver/appexhyper/inc/appex_48c_open_source_guided.h`
- `driver/appexhyper/appex_48c_open_source_guided.c`
- `driver/appexhyper/vmx_helpers.asm`
- `driver/appexhyper/driver.c`
- `tests/native-backend/ioctl_buffer_audit_test.cpp`
- `tests/native-backend/first_vmresume_cpuid_hlt_test.cpp`
- `docs/FASE_4_8D_FIRST_CONTROLLED_VMRESUME_CPUID_HLT.md`
- `docs/FASE_4_8C_OPEN_SOURCE_GUIDED_VMLAUNCH_FIX.md`

Novo stub ASM:

```text
Appex48dFirstVmresumeCpuidHltStub
```

Fluxo pretendido do stub:

1. Primeiro VMEXIT:
   - ler `VM_EXIT_REASON`
   - ler `VM_EXIT_INSTRUCTION_LEN`
   - ler `GUEST_RIP`
   - calcular `GUEST_RIP + instruction length`
   - `VMWRITE GUEST_RIP`
   - executar exatamente um `VMRESUME`
2. Segundo VMEXIT:
   - ler `VM_EXIT_REASON`
   - ler `VM_EXIT_INSTRUCTION_LEN`
   - ler `GUEST_RIP/RSP/RFLAGS`
   - `VMCLEAR`
   - `VMXOFF`
   - limpar `CR4.VMXE`
   - restaurar `CR8/RFLAGS`
   - `CLD`
   - retornar ao C

## Build / Sign / Deploy

- Driver build: 0 errors, 0 warnings.
- Tests build: OK.
- Certificado: `CN=APPEX Test Driver 2`.
- Assinatura verificada por `signtool verify /pa /v`: OK.
- PDB/MAP copiados para `C:\APPEXTest\symbols\`.
- Unsigned SHA256: `671776746F988F015BAFFCD738BD77ED49128A4DE9FA58F0390882C4C449E950`.
- Signed/deployed SHA256: `0D81FADF28C82669C9A740429A1C4F0B8410C951661A096FB166EB5CCCD40319`.
- Service path: `\??\C:\APPEXTest\appexhyper.sys`.
- Final service status: `STOPPED`.
- StartType: `DEMAND_START`.

## Regressao No-Launch

Log: `C:\APPEXTest\logs\48d_ioctl_buffer_audit_20260622_211752.log`

Resultado: PASS.

O IOCTL `0x845` foi testado apenas com buffer pequeno/zero na regressao geral para garantir que essa regressao nao executa `VMLAUNCH` nem `VMRESUME`.

## Audit 4.8C Antes do 4.8D

Log: `C:\APPEXTest\logs\48d_48c_audit_0x843_20260622_211752.log`

Resultado: PASS.

Valores principais:

```text
OpenSourceGuidedValidationPass = 1
FailureMask = 0x0
VMLAUNCH = 0
VMRESUME = 0
PinBasedControls = 0x1F
CpuBasedControls = 0x842061F2
SecondaryControls = 0x2
ExitControls = 0x236FFB
EntryControls = 0x93FB
EptPointerEncoding = 0x201A
GuestCR3 = 0x1000
```

## Runtime 4.8D

Log: `C:\APPEXTest\logs\48d_first_vmresume_0x845_20260622_211752.log`

Resultado: FAIL controlado, sem BSOD/freeze.

Valores:

```text
Using IOCTL: 0x845 / IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT
DeviceIoControl = TRUE
VmxonExecuted = 1
VmxonSucceeded = 1
VmclearExecuted = 1
VmclearSucceeded = 1
VmptrldExecuted = 1
VmptrldSucceeded = 1
VmcsBuilt = 1
VmcsValidated = 1
PinBasedControls = 0x1F
CpuBasedControls = 0x842061F2
SecondaryControls = 0x2
ExitControls = 0x236FFB
EntryControls = 0x93FB
EPTP = 0x4388C705E
EPTP readback = 0x4388C705E
GuestCR0 = 0x80050033
GuestCR3 = 0x1000
GuestCR4 = 0xB52EF8
GuestEFER = 0xD01
VmlaunchExecuted = 1
VmlaunchSucceeded = 1
FirstVmexitReached = 1
FirstExitReason = 0xA
FirstExitReasonBasic = 0xA
FirstExitInstructionLength = 2
GuestRipBeforeAdvance = 0x0
GuestRipAfterAdvance = 0x2
VmwriteGuestRipStatus = 0
VmresumeExecuted = 1
VmresumeSucceeded = 1
VmresumeCount = 1
SecondVmexitReached = 1
SecondExitReason = 0xA
SecondExitReasonBasic = 0xA
SecondExitInstructionLength = 2
FinalGuestRip = 0x0
FinalGuestRsp = 0x6000
FinalGuestRflags = 0x2
VmInstructionErrorAfterLaunch = 0
VmInstructionErrorAfterResume = 0
FinalVmclearExecuted = 1
FinalVmclearSucceeded = 1
FinalVmclearStatus = 0
VmxoffExecuted = 1
VmxoffSucceeded = 1
VmxoffStatus = 0
Cr4Orig = 0xB50EF8
Cr4Rest = 0xB50EF8
FailureMask = 0x800
Flags = 0xF
```

## Interpretacao

O sistema ficou estavel:

- Sem BSOD.
- Sem freeze.
- `DeviceIoControl` retornou.
- `VMCLEAR` final: OK.
- `VMXOFF`: OK.
- `CR4` restaurado.
- Servico parou normalmente.
- `VMRESUME` foi executado exatamente uma vez.

O objetivo completo nao passou porque o segundo VMEXIT foi novamente CPUID (`0xA`), nao HLT (`0xC`). Isso significa que o guest reexecutou o CPUID em vez de avancar para o HLT.

Suspeita tecnica principal:

- A rotina ASM fez `VMWRITE GUEST_RIP` com status 0, mas o `FinalGuestRip` e o segundo exit mostram que o `GUEST_RIP` efetivo permaneceu em `0`.
- Provavel causa: ordem dos operandos do `VMWRITE` no MASM para `GUEST_RIP` no stub 4.8D.
- Proxima correcao deve trocar para a ordem usada/esperada pelo MASM e adicionar `VMREAD GUEST_RIP` imediatamente apos o `VMWRITE` para validar o readback antes do `VMRESUME`.

Nao foi feita nova tentativa nesta fase.

## Status

FAIL diagnostico controlado:

- Primeiro VMEXIT CPUID: PASS.
- Instruction length CPUID = 2: PASS.
- Calculo esperado de RIP `0 -> 2`: PASS como valor calculado.
- `VMRESUME` count = 1: PASS.
- Segundo VMEXIT HLT: FAIL, veio CPUID novamente.
- `FailureMask = 0x800` (`APPEX_48D_FAIL_SECOND_NOT_HLT`).
- `VMRESUME` nao passou de 1.
- Nao houve loop de VMEXIT.

Proximo passo seguro:

Criar fase de fix sem runtime inicialmente:

```text
4.8D-FIX1 - Validate VMWRITE GUEST_RIP Operand Order and Readback
```

Ela deve:

- Corrigir a ordem dos operandos do `VMWRITE GUEST_RIP`.
- Adicionar readback de `GUEST_RIP` apos o `VMWRITE`.
- Expor `GuestRipAfterVmwriteReadback`.
- Rodar primeiro audit/no-launch se possivel.
- Executar novo runtime apenas uma vez apos autorizacao.

## Runtime Result: 4.8D-FIX1 PASS

Fase: `4.8D-FIX1 - Correct Guest RIP Advance Before VMRESUME`

Objetivo: corrigir o avanco de `GUEST_RIP` antes do unico `VMRESUME`.

Correcao aplicada:

- Causa confirmada: operand order do `VMWRITE GUEST_RIP` no stub ASM 4.8D.
- Antes: o stub usava `vmwrite r9, rcx`, com `r9 = GuestRipTarget` e `rcx = 0x681E`.
- Depois: o stub usa `vmwrite rcx, r9`, seguindo a convencao ja usada pelos stubs APPEX existentes: `RCX = VMCS field encoding`, `R9 = value`.
- Encoding confirmado: `VMCS_GUEST_RIP = 0x681E`.
- Adicionado `VMREAD GUEST_RIP` imediatamente depois do `VMWRITE`.
- Se o readback nao bate com o alvo, o stub nao executa `VMRESUME` e retorna por cleanup seguro.

Arquivos alterados:

- `driver/appexhyper/inc/appexhyper.h`
- `driver/appexhyper/appex_48c_open_source_guided.c`
- `driver/appexhyper/vmx_helpers.asm`
- `tests/native-backend/first_vmresume_cpuid_hlt_test.cpp`
- `docs/FASE_4_8D_FIRST_CONTROLLED_VMRESUME_CPUID_HLT.md`

Build/sign/deploy:

```text
Driver build: OK
Tests build: OK
Unsigned SHA256: E4FD0D9F03652787327B5937FA0EA487532D36D82B42BB2E9F9A028B53D35EB7
Signed/deployed SHA256: FFD98108F25B0C5C5F92F6E569034D948ECC83F1C90382B97AE1D1411781606B
Certificate: CN=APPEX Test Driver 2
Signature verify: OK
Service final: APPEXHyper STOPPED
StartType: DEMAND_START
Path: \??\C:\APPEXTest\appexhyper.sys
```

Regressoes executadas antes do runtime:

```text
C:\APPEXTest\logs\48d_fix1_ioctl_buffer_audit_20260622_212534.log
Result: PASS
VMLAUNCH/VMRESUME: none

C:\APPEXTest\logs\48d_fix1_48c_audit_0x843_20260622_212534.log
Result: PASS
OpenSourceGuidedValidationPass = 1
FailureMask = 0x0
VMLAUNCH = 0
VMRESUME = 0
EptPointerEncoding = 0x201A
CpuBasedControls = 0x842061F2
SecondaryControls = 0x2
EntryControls = 0x93FB
GuestCR3 = 0x1000
```

Runtime 4.8D-FIX1:

Log: `C:\APPEXTest\logs\48d_fix1_first_vmresume_0x845_20260622_212534.log`

Resultado: PASS.

```text
Using IOCTL: 0x845 / IOCTL_APPEX_48D_FIRST_VMRESUME_CPUID_HLT
DeviceIoControl = TRUE
VmlaunchExecuted = 1
VmlaunchSucceeded = 1
FirstVmexitReached = 1
FirstExitReason = 0xA
FirstExitReasonBasic = 0xA
FirstExitInstructionLength = 2
GuestRipBeforeAdvance = 0x0
GuestRipAfterAdvance = 0x2
GuestRipTarget = 0x2
VmwriteGuestRipStatus = 0
VmreadGuestRipAfterWriteStatus = 0
GuestRipReadbackAfterWrite = 0x2
GuestRipReadbackMatchesTarget = 1
VmresumeExecuted = 1
VmresumeSucceeded = 1
VmresumeCount = 1
SecondVmexitReached = 1
SecondExitReason = 0xC
SecondExitReasonBasic = 0xC
SecondExitInstructionLength = 1
FinalGuestRip = 0x2
FinalGuestRsp = 0x6000
FinalGuestRflags = 0x2
VmInstructionErrorAfterLaunch = 0
VmInstructionErrorAfterResume = 0
FinalVmclearStatus = 0
VmxoffStatus = 0
Cr4Orig = 0xB50EF8
Cr4Rest = 0xB50EF8
FailureMask = 0x0
Flags = 0x3F
```

Conclusao:

- `GUEST_RIP` foi avancado de `0x0` para `0x2`.
- O readback antes do VMRESUME confirmou `GUEST_RIP = 0x2`.
- O unico `VMRESUME` foi executado e teve sucesso.
- O segundo VMEXIT foi HLT (`0xC`), como esperado.
- `VMRESUME count = 1`.
- Nao houve loop de VMEXIT.
- Nao houve BSOD/freeze.
- `VMRESUME` nao passou de 1 nesta fase.

## Continuidade

A fase seguinte `4.8E - Limited VMEXIT Loop CPUID CPUID HLT` foi criada para validar dois `VMRESUME` limitados e tres VMEXITs sequenciais com guest code `CPUID; CPUID; HLT`.

Resultado resumido da 4.8E:

```text
IOCTL = 0x846
Guest bytes = 0F A2 0F A2 F4
ExitCount = 3
VmresumeCount = 2
Exit[0] = CPUID, RIP 0 -> 2
Exit[1] = CPUID, RIP 2 -> 4
Exit[2] = HLT, RIP 4
FailureMask = 0x0
Final status = PASS
```
