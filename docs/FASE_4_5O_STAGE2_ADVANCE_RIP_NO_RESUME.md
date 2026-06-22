# Fase 4.5O - Stage2 Advance RIP No Resume

Data: 2026-06-22

## Contexto

O Stage1 corrigido foi executado uma unica vez e passou:

- Sem freeze.
- Sem BSOD.
- `DeviceIoControl` retornou TRUE.
- `DriverStatus = 0`.
- `VmlaunchStatus = 0`.
- `SafeExitSeen = 1`.
- `VmxoffStatus = 0`.
- `Stage1ExitReason = 0xA`.
- `Stage1ExitReasonBasic = 0xA`.
- `Stage1InstructionLen = 0x2`.
- `Stage1GuestRip` capturado.
- `Stage1GuestRsp` capturado.
- Todos os status de `VMREAD` retornaram 0.
- `CR8` restaurado.
- `RFLAGS` restaurado.
- Servico final `STOPPED`.

Conclusao: CPUID foi confirmado por `VM_EXIT_REASON = 0xA`, e o tamanho da instrucao foi confirmado como `0x2`.

## Objetivo

Implementar Stage2 minimo para calcular e gravar:

```text
GUEST_RIP = GUEST_RIP + VM_EXIT_INSTRUCTION_LEN
```

Ainda nao ha:

- `VMRESUME`.
- Loop de VM.
- Handler completo.
- Dispatch por exit reason.
- Mudancas em Android, EPT, input ou Free Fire.

## IOCTL novo

```c
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x833, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

Teste user-mode novo:

```text
build\native-backend\vmx_stage2_advance_rip_test.exe
```

## Encodings VMCS usados

- `VM_EXIT_REASON = 0x00004402`.
- `VM_EXIT_INSTRUCTION_LEN = 0x0000440C`.
- `GUEST_RIP = 0x0000681E`.

## Stub Stage2

Stub novo:

```asm
AppexVmexitStage2AdvanceRipStubAsm PROC
```

Sequencia:

1. Marca `BC_STAGE0_AFTER_VMEXIT_STUB`.
2. Marca `g_SafeStageMarker = 0xE1000001`.
3. Le `VM_EXIT_REASON`.
4. Le `VM_EXIT_INSTRUCTION_LEN`.
5. Le `GUEST_RIP` antes do avanco.
6. Calcula `GuestRipExpected = GuestRipBefore + InstructionLen`.
7. Executa `VMWRITE GUEST_RIP, GuestRipExpected`.
8. Le novamente `GUEST_RIP` para confirmar o writeback.
9. Salva todos os status de `VMREAD`/`VMWRITE`.
10. Executa `VMXOFF`.
11. Limpa `CR4.VMXE`.
12. Restaura `CR8`.
13. Restaura `RFLAGS`.
14. Executa `cld`.
15. Restaura `RSP`.
16. Retorna ao trampoline salvo.

Nao ha chamada C, `DbgPrint`, `VMRESUME` ou handler completo dentro do stub.

Se `VMWRITE GUEST_RIP` falhar, o status e salvo em `g_Stage2VmwriteStatusGuestRip` e o stub continua pelo caminho seguro de `VMXOFF` e restauracao.

## Campos adicionados

Globals Stage2:

```c
g_Stage2ExitReason
g_Stage2InstructionLen
g_Stage2GuestRipBefore
g_Stage2GuestRipExpected
g_Stage2GuestRipAfterVmwrite
g_Stage2VmreadStatusExitReason
g_Stage2VmreadStatusInstructionLen
g_Stage2VmreadStatusGuestRipBefore
g_Stage2VmwriteStatusGuestRip
g_Stage2VmreadStatusGuestRipAfter
```

Campos em `APPEX_VMLAUNCH_RESULT`:

```c
UINT64 Stage2ExitReason;
UINT64 Stage2ExitReasonBasic;
UINT64 Stage2InstructionLen;
UINT64 Stage2GuestRipBefore;
UINT64 Stage2GuestRipExpected;
UINT64 Stage2GuestRipAfterVmwrite;
UINT64 VmreadStatusGuestRipBefore;
UINT64 VmwriteStatusGuestRip;
UINT64 VmreadStatusGuestRipAfter;
```

Os campos de seguranca herdados do Stage0C continuam expostos:

- `VmxoffStatus`.
- `SavedCr8`.
- `Cr8BeforeReturn`.
- `Cr8AfterRestore`.
- `CurrentCr8InC`.
- `Cr8GuardFixed`.
- `SavedRflags`.
- `RflagsBeforeRestore`.
- `RflagsAfterRestore`.
- `Breadcrumb`.

## Criterio esperado para runtime futuro

Quando autorizado a executar uma unica vez:

- Sem freeze.
- Sem BSOD.
- IOCTL retorna sucesso.
- `Stage2ExitReasonBasic == 0xA`.
- `Stage2InstructionLen == 0x2`.
- `Stage2GuestRipExpected == Stage2GuestRipBefore + 0x2`.
- `VmwriteStatusGuestRip == 0`.
- `Stage2GuestRipAfterVmwrite == Stage2GuestRipExpected`.
- `VmxoffStatus == 0`.
- `CR8/RFLAGS` seguros.
- Servico final `STOPPED`.

## Arquivos alterados

- `driver/appexhyper/inc/appexhyper.h`
- `driver/appexhyper/driver.c`
- `driver/appexhyper/vmx_helpers.asm`
- `tests/native-backend/vmx_stage2_advance_rip_test.cpp`
- `docs/FASE_4_5O_STAGE2_ADVANCE_RIP_NO_RESUME.md`

## Build/sign/deploy

- Driver build: OK, 0 errors, 0 warnings observados.
- Tests build: OK, incluindo `vmx_stage2_advance_rip_test.exe`.
- Assinatura: OK.
- Certificado: `CN=APPEX Test Driver 2`.
- Signtool verify: 0 warnings, 0 errors.
- Driver implantado: `C:\APPEXTest\appexhyper.sys`.
- SHA256 final implantado: `77BD3A3C3BB9986070930627EA0441FD070DACFB61FDDAFD91C09A96C34488B1`.
- `APPEXHyper`: `STOPPED`.
- StartType: `DEMAND_START`.
- Service binary path: `\??\C:\APPEXTest\appexhyper.sys`.

## Runtime

Nenhum runtime foi executado nesta fase.

Nao foi executado:

- Stage0 antigo.
- Stage0A.
- Stage0B.
- Stage0C.
- Stage1.
- Stage2.
- SAFE antigo.
- Test17 antigo.
- `VMRESUME`.
