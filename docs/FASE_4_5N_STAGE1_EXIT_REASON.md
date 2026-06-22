# Fase 4.5N - Stage1 Exit Reason

Data: 2026-06-22

## Contexto

O Stage0C executou uma unica vez e passou:

- Sem freeze.
- Sem BSOD.
- `DeviceIoControl` retornou TRUE.
- `VmlaunchStatus = 0`.
- `SafeExitSeen = 1`.
- `StageMarker = 0xE1000001`.
- `VmxoffStatus = 0`.
- `SavedCr8 = 0`.
- `Cr8BeforeReturn = 0`.
- `Cr8AfterRestore = 0`.
- `CurrentCr8InC = 0`.
- `Cr8GuardFixed = 0`.
- RFLAGS restaurado.
- Direction Flag limpo antes do retorno ao C.
- `APPEXHyper` parou normalmente.

Conclusao: o caminho seguro `VMEXIT -> VMXOFF no stub -> limpar CR4.VMXE -> restaurar CR8/RFLAGS -> CLD -> trampoline -> C` esta validado como base para o primeiro `VMREAD` minimo.

## Objetivo

Implementar Stage1 minimo para capturar somente o motivo do primeiro VMEXIT e confirmar que o guest saiu por `CPUID`.

O Stage1 ainda nao implementa:

- `VMRESUME`.
- Handler completo de VMEXIT.
- Dispatch por exit reason.
- Stage1 funcional alem da captura diagnostica.

## IOCTL novo

```c
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x832, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

Teste user-mode novo:

```text
build\native-backend\vmx_stage1_exit_reason_test.exe
```

## Base segura reutilizada

O Stage1 reutiliza a base do Stage0C:

- Guest code em `.text`: `AppexGuestCpuidCodeAsm`.
- Primeira instrucao guest: `CPUID`.
- `VMXOFF` executado dentro do stub ASM.
- `CR4.VMXE` limpo dentro do stub ASM.
- `CR8` restaurado dentro do stub ASM.
- `RFLAGS` restaurado dentro do stub ASM.
- `cld` executado antes de retornar ao C.
- C nao executa `VMXOFF` novamente.
- C valida `CR8` antes de completar o IOCTL.

Stage0A e Stage0B continuam bloqueados com `STATUS_NOT_SUPPORTED`.

## Stub Stage1

Stub novo:

```asm
AppexVmexitStage1ExitReasonStubAsm PROC
```

Sequencia:

1. Marca `BC_STAGE0_AFTER_VMEXIT_STUB`.
2. Marca `g_SafeStageMarker = 0xE1000001`.
3. Executa `VMREAD VM_EXIT_REASON`.
4. Salva valor bruto em `g_Stage1ExitReason`.
5. Executa `VMREAD VM_EXIT_INSTRUCTION_LEN`.
6. Salva valor bruto em `g_Stage1InstructionLen`.
7. Le campos opcionais de diagnostico:
   - `EXIT_QUALIFICATION`.
   - `GUEST_RIP`.
   - `GUEST_RSP`.
8. Se algum `VMREAD` falhar, salva o status em global e continua o caminho seguro.
9. Executa `VMXOFF`.
10. Salva status de `VMXOFF`.
11. Limpa `CR4.VMXE`.
12. Restaura `CR8`.
13. Restaura `RFLAGS`.
14. Executa `cld`.
15. Restaura `RSP`.
16. Salta para o trampoline salvo.

Nao ha chamada C, `DbgPrint`, `VMRESUME` ou handler completo dentro do stub.

## Encodings VMCS usados

Obrigatorios:

- `VM_EXIT_REASON = 0x00004402`.
- `VM_EXIT_INSTRUCTION_LEN = 0x0000440C`.

Opcionais de diagnostico:

- `VMX_INSTRUCTION_INFO = 0x0000440E`.
- `EXIT_QUALIFICATION = 0x00006400`.
- `GUEST_RIP = 0x0000681E`.
- `GUEST_RSP = 0x0000681C`.

## Resultado exposto

Campos Stage1 adicionados em `APPEX_VMLAUNCH_RESULT`:

```c
UINT64 Stage1ExitReason;
UINT64 Stage1ExitQualification;
UINT64 Stage1InstructionLen;
UINT64 Stage1GuestRip;
UINT64 Stage1GuestRsp;
UINT64 VmreadStatusExitReason;
UINT64 VmreadStatusInstructionLen;
UINT64 VmreadStatusExitQualification;
UINT64 VmreadStatusGuestRip;
UINT64 VmreadStatusGuestRsp;
```

Campos de seguranca Stage0C continuam expostos:

- `SavedCr8`.
- `Cr8BeforeReturn`.
- `Cr8AfterRestore`.
- `CurrentCr8InC`.
- `Cr8GuardFixed`.
- `SavedRflags`.
- `RflagsBeforeRestore`.
- `RflagsAfterRestore`.
- `VmxoffStatus`.
- `Breadcrumb`.

## Criterio esperado para runtime futuro

Quando autorizado a executar uma unica vez:

- Sistema nao congela.
- Sem BSOD.
- IOCTL retorna sucesso.
- `VM_EXIT_REASON & 0xFFFF == 0xA`.
- `VM_EXIT_INSTRUCTION_LEN == 2`.
- `VMXOFF` retorna sucesso.
- `CR8/RFLAGS` restaurados.
- Direction Flag limpo antes do retorno ao C.
- Servico para normalmente.

## Arquivos alterados

- `driver/appexhyper/inc/appexhyper.h`
- `driver/appexhyper/driver.c`
- `driver/appexhyper/vmx_helpers.asm`
- `tests/native-backend/vmx_stage1_exit_reason_test.cpp`
- `docs/FASE_4_5N_STAGE1_EXIT_REASON.md`

## Build/sign/deploy

- Driver build: OK, 0 errors, 0 warnings observados.
- Tests build: OK, incluindo `vmx_stage1_exit_reason_test.exe`.
- Assinatura: OK.
- Certificado: `CN=APPEX Test Driver 2`.
- Signtool verify: 0 warnings, 0 errors.
- Driver implantado: `C:\APPEXTest\appexhyper.sys`.
- SHA256 final implantado apos correcao `0x440C`: `1276E1D8F1ADB7DE05267B691EEFD0F661242C15400769A42602BA5618D188FC`.
- `APPEXHyper`: `STOPPED`.
- StartType: `DEMAND_START`.
- Service binary path: `\??\C:\APPEXTest\appexhyper.sys`.

## Runtime

Runtime Stage1 executado uma unica vez em 2026-06-22, conforme autorizacao.

Log salvo em:

```text
C:\APPEXTest\logs\stage1_exit_reason_20260622_133942.log
```

Resultado geral:

- Sem freeze.
- Sem BSOD.
- `DeviceIoControl` retornou TRUE.
- `APPEXHyper` parou normalmente ao final.
- Status final do servico: `STOPPED`.
- `VM_EXIT_REASON` confirmou CPUID: `0xA`.
- `VM_EXIT_INSTRUCTION_LEN` retornou `0x0`, embora o criterio esperado fosse `0x2`.

Classificacao desta execucao: PARTIAL PASS. O runtime retornou seguro e confirmou CPUID, mas nao e PASS completo porque `Stage1InstructionLen != 2`.

## Valores observados no runtime

```text
DeviceIoControl returned       = TRUE
Bytes returned                 = 352
DriverStatus                   = 0x00000000
VmlaunchStatus                 = 0x0
SafeExitSeen                   = 1
StageMarker                    = 0xE1000001
VmxoffStatus                   = 0x0
Stage1ExitReason               = 0xA
Stage1ExitReasonBasic          = 0xA
Stage1InstructionLen           = 0x0
Stage1ExitQualification        = 0x0
Stage1GuestRip                 = 0xFFFFF800BC17AAC0
Stage1GuestRsp                 = 0xFFFF9F8A9DAFE000
VmreadStatusExitReason         = 0x0
VmreadStatusInstructionLen     = 0x0
VmreadStatusExitQualification  = 0x0
VmreadStatusGuestRip           = 0x0
VmreadStatusGuestRsp           = 0x0
SavedCr8                       = 0x0
Cr8BeforeReturn                = 0x0
Cr8AfterRestore                = 0x0
CurrentCr8InC                  = 0x0
Cr8GuardFixed                  = 0x0
SavedRflags                    = 0x40282
RflagsBeforeRestore            = 0x2
RflagsAfterRestore             = 0x40282
Breadcrumb                     = 0xB000000E (BC_STAGE0_SAFE_TO_COMPLETE_IRP)
LastCpu                        = 0xA
LaunchStatus                   = 0x0
Stage0BreadcrumbVmxoffStatus   = 0x0
HostRip                        = 0xFFFFF800BC17AE57
HostRsp                        = 0xFFFF9F8A97BC9000
GuestRip                       = 0xFFFFF800BC17AAC0
GuestRsp                       = 0xFFFF9F8A9DAFE000
TestExitCode                   = 0
```

## Analise imediata

O primeiro objetivo do Stage1 foi atingido: o VMEXIT aconteceu e `VM_EXIT_REASON & 0xFFFF == 0xA`, confirmando saida por `CPUID`.

O unico criterio esperado que nao bateu foi:

```text
Stage1InstructionLen == 2
```

Como `VmreadStatusInstructionLen = 0`, o `VMREAD` nao falhou. O valor bruto lido foi `0`.

Raiz identificada: o encoding usado para `VM_EXIT_INSTRUCTION_LEN` estava errado:

```text
Antes:  VM_EXIT_INSTRUCTION_LEN = 0x440E
Depois: VM_EXIT_INSTRUCTION_LEN = 0x440C
```

`0x440E` e `VMX_INSTRUCTION_INFO`, nao `VM_EXIT_INSTRUCTION_LEN`.

## Correcao pos-runtime

Correcao aplicada sem executar novo runtime:

- `driver.c`: `VMCS_VM_EXIT_INSTRUCTION_LEN` alterado para `0x0000440C`.
- `driver.c`: `VMCS_VMX_INSTRUCTION_INFO = 0x0000440E` documentado como campo separado.
- `vmx_helpers.asm`: `AppexVmexitStage1ExitReasonStubAsm` agora usa `mov rcx, 0440Ch` antes do `VMREAD` de `g_Stage1InstructionLen`.
- Stage0C seguro nao foi alterado.
- Stage2 nao foi implementado.
- `VMRESUME` nao foi implementado.

Nenhum runtime foi executado apos esta correcao.

## Runtime corrigido

Runtime Stage1 corrigido executado uma unica vez em 2026-06-22, apos a correcao de `VM_EXIT_INSTRUCTION_LEN = 0x440C`.

Log salvo em:

```text
C:\APPEXTest\logs\stage1_exit_reason_fixed_20260622_135516.log
```

Resultado: PASS.

- Sem freeze.
- Sem BSOD.
- `DeviceIoControl` retornou TRUE.
- `VmlaunchStatus = 0`.
- `VmxoffStatus = 0`.
- `VmreadStatusExitReason = 0`.
- `VmreadStatusInstructionLen = 0`.
- `Stage1ExitReasonBasic = 0xA`.
- `Stage1InstructionLen = 0x2`.
- `Cr8AfterRestore == SavedCr8`.
- `CurrentCr8InC == SavedCr8`.
- `APPEXHyper` terminou `STOPPED`.

Valores principais:

```text
DeviceIoControl returned       = TRUE
Bytes returned                 = 352
DriverStatus                   = 0x00000000
VmlaunchStatus                 = 0x0
SafeExitSeen                   = 1
StageMarker                    = 0xE1000001
VmxoffStatus                   = 0x0
Stage1ExitReason               = 0xA
Stage1ExitReasonBasic          = 0xA
Stage1InstructionLen           = 0x2
Stage1ExitQualification        = 0x0
Stage1GuestRip                 = 0xFFFFF800BC19AAC0
Stage1GuestRsp                 = 0xFFFF9F8A9DAFE000
VmreadStatusExitReason         = 0x0
VmreadStatusInstructionLen     = 0x0
VmreadStatusExitQualification  = 0x0
VmreadStatusGuestRip           = 0x0
VmreadStatusGuestRsp           = 0x0
SavedCr8                       = 0x0
Cr8BeforeReturn                = 0x0
Cr8AfterRestore                = 0x0
CurrentCr8InC                  = 0x0
Cr8GuardFixed                  = 0x0
SavedRflags                    = 0x40282
RflagsBeforeRestore            = 0x2
RflagsAfterRestore             = 0x40282
Breadcrumb                     = 0xB000000E (BC_STAGE0_SAFE_TO_COMPLETE_IRP)
LastCpu                        = 0x8
LaunchStatus                   = 0x0
Stage0BreadcrumbVmxoffStatus   = 0x0
HostRip                        = 0xFFFFF800BC19AE57
HostRsp                        = 0xFFFF9F8A97BC9000
GuestRip                       = 0xFFFFF800BC19AAC0
GuestRsp                       = 0xFFFF9F8A9DAFE000
TestExitCode                   = 0
Final service status           = STOPPED
```

Conclusao: CPUID foi confirmado por `VM_EXIT_REASON = 0xA`, e o tamanho da instrucao CPUID foi confirmado por `VM_EXIT_INSTRUCTION_LEN = 0x2`.

Stage2 ainda nao foi implementado.

Nao foi executado nesta fase:

- Stage0 antigo.
- Stage0A.
- Stage0B.
- Stage0C.
- SAFE antigo.
- Test17 antigo.
- `VMRESUME`.
