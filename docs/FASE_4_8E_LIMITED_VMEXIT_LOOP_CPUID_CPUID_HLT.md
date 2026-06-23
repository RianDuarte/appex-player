# Fase 4.8E - Limited VMEXIT Loop CPUID CPUID HLT

## Objetivo

Evoluir a fase 4.8D-FIX1 de um unico `VMRESUME` para um loop limitado e seguro de VMEXIT, sem loop infinito:

1. `VMLAUNCH`
2. VMEXIT #1 por CPUID em RIP 0
3. avancar RIP 0 -> 2
4. `VMRESUME`
5. VMEXIT #2 por CPUID em RIP 2
6. avancar RIP 2 -> 4
7. `VMRESUME`
8. VMEXIT #3 por HLT em RIP 4
9. cleanup seguro: `VMCLEAR`, `VMXOFF`, CR4 restore

## Guest Code

Bytes:

```text
0F A2 0F A2 F4
```

Assembly:

```asm
cpuid
cpuid
hlt
```

Valor registrado no resultado:

```text
GuestCodeBytes = 0xF4A20FA20F
```

## IOCTL

```c
IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT = 0x846
```

Struct:

```c
APPEX_48E_LIMITED_VMEXIT_LOOP_RESULT
```

Campos principais:

- `ExitCount`
- `VmresumeCount`
- `ExitReason[4]`
- `ExitRipBeforeAdvance[4]`
- `ExitInstructionLength[4]`
- `ExitRipTarget[4]`
- `ExitRipReadbackAfterWrite[4]`
- `ExitRipReadbackMatchesTarget[4]`
- `VmwriteGuestRipStatus[4]`
- `VmreadGuestRipAfterWriteStatus[4]`
- `FinalExitReason`
- `FinalGuestRip`
- `FailureMask`
- `Flags`

## Implementacao

Arquivos alterados:

- `driver/appexhyper/inc/appexhyper.h`
- `driver/appexhyper/inc/appex_48c_open_source_guided.h`
- `driver/appexhyper/appex_48c_open_source_guided.c`
- `driver/appexhyper/vmx_helpers.asm`
- `driver/appexhyper/driver.c`
- `tests/native-backend/ioctl_buffer_audit_test.cpp`
- `tests/native-backend/limited_vmexit_loop_cpuid_cpuid_hlt_test.cpp`
- `docs/FASE_4_8D_FIRST_CONTROLLED_VMRESUME_CPUID_HLT.md`
- `docs/FASE_4_8E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT.md`

Notas tecnicas:

- O builder open-source guided 4.8C foi reutilizado.
- A rota 4.8E sobrescreve somente a pagina de guest code deste teste com `CPUID; CPUID; HLT`.
- O stub `Appex48eLimitedVmexitLoopCpuidCpuidHltStub` nao chama C e nao faz `DbgPrint`.
- O stub limita `VMRESUME` a no maximo 2.
- Para exits CPUID, o stub calcula `GUEST_RIP += VM_EXIT_INSTRUCTION_LEN`.
- O `VMWRITE GUEST_RIP` usa a ordem validada na 4.8D-FIX1: `field, value`.
- Apos cada `VMWRITE`, o stub faz `VMREAD GUEST_RIP` e so executa `VMRESUME` se o readback bater.
- No HLT, o stub nao executa `VMRESUME`; ele faz cleanup seguro.

## Build / Sign / Deploy

```text
Driver build: OK
Tests build: OK
Unsigned SHA256: B313C4281F7200D42D7FA8DCC92CF75BEA08E670FA0A5380EE6F0E68319F7E3A
Signed/deployed SHA256: FA642A686FED204456F5540F27D900B48C2705A94A7375B0A62FDD6A424EF58C
Certificate: CN=APPEX Test Driver 2
Signature verify: OK
Service path: \??\C:\APPEXTest\appexhyper.sys
Final service status: APPEXHyper STOPPED
StartType: DEMAND_START
```

## Logs

```text
C:\APPEXTest\logs\48e_sequence_20260622_213526.log
C:\APPEXTest\logs\48e_ioctl_buffer_audit_20260622_213526.log
C:\APPEXTest\logs\48e_48c_audit_0x843_20260622_213526.log
C:\APPEXTest\logs\48e_limited_vmexit_loop_0x846_20260622_213526.log
```

## Regressao No-Launch

### Buffer audit

Resultado: PASS.

O novo IOCTL `0x846` foi testado somente com buffer pequeno/zero:

```text
48E_LIMITED_LOOP_SMALL_ONLY ok=FALSE err=122 bytes=0 outLen=1
48E_LIMITED_LOOP_SMALL_ONLY ok=FALSE err=122 bytes=0 outLen=0
```

Nenhum `VMLAUNCH`/`VMRESUME` foi executado pelo audit de buffer.

### Audit 4.8C `0x843`

Resultado: PASS.

```text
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

## Runtime 4.8E `0x846`

Resultado: PASS.

```text
Using IOCTL: 0x846 / IOCTL_APPEX_48E_LIMITED_VMEXIT_LOOP_CPUID_CPUID_HLT
DeviceIoControl = TRUE
VmlaunchExecuted = 1
VmlaunchSucceeded = 1
ExitCount = 3
VmresumeCount = 2

Exit[0]:
Reason = 0xA
Basic = 0xA
RIP before = 0x0
Len = 2
Target = 0x2
Readback = 0x2
Match = 1
Vmwrite = 0
VmreadAfter = 0

Exit[1]:
Reason = 0xA
Basic = 0xA
RIP before = 0x2
Len = 2
Target = 0x4
Readback = 0x4
Match = 1
Vmwrite = 0
VmreadAfter = 0

Exit[2]:
Reason = 0xC
Basic = 0xC
RIP before = 0x4
Len = 1
FinalGuestRip = 0x4

VmInstructionErrorAfterLaunch = 0
VmInstructionErrorAfterResume = 0
FinalVmclearStatus = 0
VmxoffStatus = 0
Cr4Orig = 0xB50EF8
Cr4Rest = 0xB50EF8
AnyVmxOnAfter = 0
AnyVmcsLoadedAfter = 0
AnyLaunchedAfter = 0
FailureMask = 0x0
Flags = 0x3F
```

## Status

PASS.

- Houve exatamente 1 `VMLAUNCH`.
- Houve exatamente 2 `VMRESUME`.
- Nao houve loop infinito.
- Nao houve BSOD/freeze.
- Nao foi executado Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17.
- A rota antiga `0x841` nao foi executada.
- O servico terminou `STOPPED / DEMAND_START`.

Proximo passo seguro:

- Evoluir para um VM-exit dispatch C/ASM mais geral, ainda com limite estrito de exits/resumes, antes de qualquer handler de CPUID real ou loop permanente.
