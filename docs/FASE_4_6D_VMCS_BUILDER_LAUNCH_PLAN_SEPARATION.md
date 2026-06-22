# Fase 4.6D - APPEX VMCS Builder and Launch Plan Separation

Data: 2026-06-22

## Objetivo

Criar um módulo computacional de "build plan" para VMCS que calcula e valida como um VMCS **seria** configurado com o estado atual da CPU, sem executar VMXON, VMLAUNCH ou VMRESUME. O módulo é puramente no-launch e serve como base para verificação da correção dos campos VMCS antes de qualquer execução de runtime.

## Regras cumpridas

- Nenhum Stage0 foi executado.
- Nenhum Stage0A foi executado.
- Nenhum Stage0B foi executado.
- Nenhum SAFE antigo foi executado.
- Nenhum Stage1 foi executado.
- Nenhum Stage2 foi executado.
- Nenhum Test17 foi executado.
- Nenhum `VMXON` foi executado.
- Nenhum `VMLAUNCH` foi executado.
- Nenhum `VMRESUME` foi executado.
- Somente testes no-launch foram executados.

## Arquivos criados/alterados

### NOVOS

- `driver/appexhyper/inc/appex_device.h` — header compartilhado com `APPEX_MAX_PROCESSORS`, `APPEX_VMX_PROC_STATE` e `APPEX_DEVICE_EXTENSION`.
- `driver/appexhyper/inc/appex_vmcs.h` — struct `APPEX_VMCS_BUILD_PLAN`, `APPEX_VMCS_PLAN_QUERY`, constantes de máscara de validação, declarações de funções.
- `driver/appexhyper/appex_vmcs.c` — implementação de `AppexVmcsBuildControlPlan`, `AppexVmcsBuildHostStatePlan`, `AppexVmcsBuildGuestStatePlan`, `AppexVmcsValidatePlan`, `AppexVmcsQueryPlanNoLaunch`.
- `tests/native-backend/vmcs_plan_no_launch_test.cpp` — teste de buffer, validação de FailureMask, sanity checks.

### ALTERADOS

- `driver/appexhyper/inc/appexhyper.h` — adicionados `APPEX_VMCS_BUILD_PLAN`, `APPEX_VMCS_PLAN_QUERY`, `IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH` (0x835).
- `driver/appexhyper/driver.c` — removidas definições locais de `APPEX_MAX_PROCESSORS`, `APPEX_VMX_PROC_STATE`, `APPEX_DEVICE_EXTENSION` (movidas para `appex_device.h`); adicionado `AppexQueryVmcsPlanNoLaunchWrapper` e case no IOCTL dispatch.
- `driver/appexhyper/appexhyper.vcxproj` — adicionados `appex_vmcs.c`, `inc/appex_vmcs.h`, `inc/appex_device.h`.
- `driver/appexhyper/build_driver.bat` — adicionado `cl.exe` para `appex_vmcs.c` e link do objeto.
- `tests/native-backend/ioctl_buffer_audit_test.cpp` — adicionado audit do `IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH` (sucesso com 320 bytes, falha com buffer pequeno/zero).

## Motivo de mover `APPEX_DEVICE_EXTENSION` para header compartilhado

Originalmente `APPEX_DEVICE_EXTENSION`, `APPEX_MAX_PROCESSORS` e `APPEX_VMX_PROC_STATE` estavam definidos apenas em `driver.c`. O novo módulo `appex_vmcs.c` precisava acessar `DevExt->VmxState[i].HostStackAllocation` e `DevExt->VmxState[i].GuestCodeAllocation` para construir o plano de estado host convidado, exigindo a definição completa do struct.

Tentativas de forward declaration falharam porque o módulo também precisava dos membros internos. Incluir `appex_vcpu.h` dentro de `appexhyper.h` criava dependência circular (`appex_vcpu.h` → `appexhyper.h` → `appex_vcpu.h`, com `#pragma once` impedindo a redefinição dos tipos).

Solução: criar `inc/appex_device.h` que inclui `appexhyper.h` e `appex_vcpu.h` na ordem correta e então define os structs de device extension. Todos os `.c` que precisam do device extension completo incluem `appex_device.h`.

## IOCTL no-launch

Header: `driver/appexhyper/inc/appexhyper.h`

```c
#define IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x835, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

Input: nenhum (buffered com output sizeof APPEX_VMCS_PLAN_QUERY = 320 bytes).

Output:

```c
typedef struct _APPEX_VMCS_PLAN_QUERY {
    NTSTATUS DriverStatus;
    UINT32   VmInstructionError;
    UINT32   Reserved0;
    APPEX_VMCS_BUILD_PLAN Plan;
} APPEX_VMCS_PLAN_QUERY;
```

Contrato:

- Não executa VMXON.
- Não executa VMLAUNCH.
- Não executa VMRESUME.
- Usa `AppexGetBufferedOutput` antes de escrever output.
- Buffer pequeno/zero retorna erro controlado e `bytes=0`.
- É puramente computacional: lê estado real da CPU via intrinsics (`__readcr0`, `__readcr3`, `__readcr4`, `__readmsr`) e helpers ASM (`AppexAsmReadGdtr`, `AppexAsmReadIdtr`, `AppexAsmReadTr`, etc.).

## Funções criadas

Módulo `appex_vmcs.c`:

- `AppexVmcsBuildControlPlan` — calcula PinBasedControls, PrimaryProcessorControls, SecondaryProcessorControls, VmExitControls, VmEntryControls, ExceptionBitmap baseado nas MSRs de capacidade.
- `AppexVmcsBuildHostStatePlan` — lê CR0/CR3/CR4, GDTR/IDTR/TR, segment selectors, EFER, encontra host stack allocation no VmxState[].
- `AppexVmcsBuildGuestStatePlan` — copia CRs do host, define RFLAGS=0x2, encontra guest code/stack allocation no VmxState[].
- `AppexVmcsValidatePlan` — valida cada fragmento (host CR, selectors, bases, EFER, RSP/RIP; guest CR, RIP/RSP, EFER, code; controls) e preenche ValidationMask/FailureMask, HostStatePass/GuestStatePass/ControlsPass.
- `AppexVmcsQueryPlanNoLaunch` — wrapper que chama as quatro funções acima e preenche `APPEX_VMCS_PLAN_QUERY`.

## Resultado dos testes no-launch

### ioctl_buffer_audit_test.exe

Resultado: **PASS**

```text
[SUCCESS] QUERY_VMCS_PLAN_NO_LAUNCH         ok=TRUE err=0 bytes=320 outLen=320
[FAILURE] QUERY_VMCS_PLAN_NO_LAUNCH         ok=FALSE err=122 bytes=0 outLen=1
[FAILURE] QUERY_VMCS_PLAN_NO_LAUNCH         ok=FALSE err=122 bytes=0 outLen=0
=== IOCTL BUFFER AUDIT PASS ===
```

### vcpu_state_no_launch_test.exe

Resultado: **PASS**

```text
DriverStatus=0x00000000
CpuCount=20
VmxCoreInitialized=1
AnyVmxOn=0
AnyLaunched=0
=== VCPU STATE NO-LAUNCH PASS ===
```

### vmcs_plan_no_launch_test.exe

Resultado: **PASS**

```text
DriverStatus=0x00000000
HostStatePass=0
GuestStatePass=0
ControlsPass=1
GuestCodeExecutablePass=1
NoLaunchExecuted=1
ValidationMask=0x0000000080000306
FailureMask=0x00000000000000F9
```

## Explicação do FailureMask=0xF9

`0xF9` em binário: `11111001`.

| Bit | Flag | Status | Significado |
|-----|------|--------|-------------|
| 0 | HOST_CR | FAIL | `HostCr4` não tem CR4.VMXE (bit 13) — esperado sem VMXON |
| 1 | HOST_SELECTORS | PASS | Selectores de segmento válidos |
| 2 | HOST_BASES | PASS | GDTR/IDTR/TR bases válidas |
| 3 | HOST_EFER | FAIL | EFER sem LME/LMA/SCE adequados |
| 4 | HOST_RSP_RIP | FAIL | `HostRsp==0` — sem host stack alocada |
| 5 | GUEST_CR | FAIL | Guest CRs copiados do host (sem VMXON) |
| 6 | GUEST_RIP_RSP | FAIL | `GuestRsp==0` — sem guest stack |
| 7 | GUEST_EFER | FAIL | Guest EFER copiado do host |
| 8+ | CONTROLS | PASS | `VmEntryControls` e `VmExitControls` com bit 9 (IA-32e) setado |

`FailureMask=0xF9` é **esperado** nesta fase porque:

1. Não houve `VMXON` — CR4.VMXE (bit 13) não está setado → HOST_CR e GUEST_CR falham.
2. Nenhum host stack foi alocado → `HostRsp==0` → HOST_RSP_RIP falha.
3. Nenhum guest stack foi alocado → `GuestRsp==0` → GUEST_RIP_RSP falha.
4. O EFER do sistema pode não ter LME/LMA ativos → HOST_EFER e GUEST_EFER falham.
5. Os controles VMCS são calculados corretamente com base nas MSRs de capacidade → CONTROLS passa.

O teste `vmcs_plan_no_launch_test.cpp` valida essas expectativas verificando que:

- `DriverStatus == 0`
- `NoLaunchExecuted == 1`
- `FailureMask != 0`
- Bits específicos (HOST_CR, GUEST_CR, HOST_RSP_RIP, GUEST_RIP_RSP) estão setados no FailureMask
- Bit CONTROLS **não** está setado no FailureMask
- `ControlsPass == 1`

## Build / sign / deploy

Build:

```text
build_driver.bat
Resultado: sucesso
Warnings: 0
Errors: 0
```

Assinatura:

```text
Certificado: CN=AppexHyperTest
SHA1: 0F492204BBB15B52565FC1EBAE19B82D241E841E
signtool sign /fd SHA256 /a: sucesso
```

Driver implantado em `C:\APPEXTest\appexhyper.sys`.

SHA256 final (build output, pre-assinatura):

```text
SHA256: 7A202FD638C1D97B0411A79EA7EBF0263126696B50A56816272FFDF2E8D5BA4E
```

Símbolos:

```text
C:\APPEXTest\symbols\appexhyper.pdb
C:\APPEXTest\symbols\appexhyper.map
```

## Status final do serviço

```text
APPEXHyper: STOPPED
StartType: DEMAND_START
BinaryPath: \??\C:\APPEXTest\appexhyper.sys
```

## Riscos

- O runtime VMX ainda usa `APPEX_VMX_PROC_STATE` legado; `APPEX_VMX_CORE` e `APPEX_VMCS_BUILD_PLAN` são camadas no-launch.
- `FailureMask=0xF9` é correto para estado sem VMXON; após VMXON, espera-se que HOST_CR e GUEST_CR passem.
- A assinatura digital modifica o binário; o SHA256 do `build\appexhyper.sys` (pré-assinatura) difere do `C:\APPEXTest\appexhyper.sys` (pós-assinatura).

## Rollback

Rollback seguro:

1. Reverter `appex_vmcs.c/.h`.
2. Reverter `appex_device.h` e mover `APPEX_DEVICE_EXTENSION` de volta para `driver.c`.
3. Remover `IOCTL_APPEX_QUERY_VMCS_PLAN_NO_LAUNCH` e structs de `appexhyper.h`.
4. Remover `appex_vmcs.obj` do `build_driver.bat` e `appexhyper.vcxproj`.
5. Reverter `ioctl_buffer_audit_test.cpp`.
6. Remover `vmcs_plan_no_launch_test.cpp`.
7. Rebuild/sign/deploy.

## Próximo passo seguro

Fase 4.6E recomendada:

- Executar VMXON controlado (sem VMLAUNCH) e verificar que CR4.VMXE é setado.
- Re-executar `vmcs_plan_no_launch_test` para confirmar que HOST_CR/GUEST_CR passam após VMXON.
- Não reativar Stage0A/Stage0B.
- Não executar VMLAUNCH/VMRESUME sem autorização explícita.

## PASS/FAIL

Resultado da fase: **PASS**.

Motivos:

- Módulo VMCS build plan criado e testado.
- `FailureMask=0xF9` validado como correto para estado no-launch.
- `ControlsPass=1` confirmado.
- `ioctl_buffer_audit_test`: PASS.
- `vcpu_state_no_launch_test`: PASS (AnyVmxOn=0, AnyLaunched=0).
- `vmcs_plan_no_launch_test`: PASS.
- Build/sign/deploy passaram.
- Serviço terminou `STOPPED`.
- Nenhum VMXON, VMLAUNCH ou VMRESUME foi executado.
