# Fase 4.4A — VMCS Host/Guest State Validation

## Objetivo

Validar todos os campos de estado Host e Guest do VMCS usando apenas
VMWRITE + VMREAD seguros. Sem VMLAUNCH, sem alocação de guest,
sem fake TSS, sem risco de BSOD.

## Motivação

A Fase 4.4 original (VMLAUNCH) foi abortada por risco de BSOD devido a:
- HOST_RIP via `_ReturnAddress()` não confiável
- HOST_RSP com headroom imprevisível
- HOST_GDTR/IDTR base=0 dummy
- HOST_TR com fake TSS em pool
- Guest sem identity mapping

A Fase 4.4A valida os campos que a Fase 4.4 precisaria sem jamais
executar VMLAUNCH.

## O que foi implementado

### IOCTL

`IOCTL_APPEX_VMCS_STATE_TEST` (0x81C)

Input/Output: `APPEX_VMCS_STATE_TEST`

```c
#define APPEX_VMCS_STATE_TEST_MAX_SLOTS 40

typedef struct _APPEX_VMCS_STATE_SLOT {
    UINT32  FieldEncoding;      // encoding do campo VMCS
    UINT32  Reserved;
    UINT64  WriteValue;         // valor desejado
    UINT64  ReadbackValue;      // valor lido de volta
    NTSTATUS Status;            // STATUS_SUCCESS se write+read ok
    UINT32  VmInstructionError;
} APPEX_VMCS_STATE_SLOT;

typedef struct _APPEX_VMCS_STATE_TEST {
    UINT32  SlotCount;
    UINT32  Reserved;
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    APPEX_VMCS_STATE_SLOT Slots[APPEX_VMCS_STATE_TEST_MAX_SLOTS];
} APPEX_VMCS_STATE_TEST;
```

### Funcionamento

Para cada slot:
1. `__vmx_vmwrite(FieldEncoding, WriteValue)`
2. `__vmx_vmread(FieldEncoding, &ReadbackValue)`
3. Compara: se `ReadbackValue != WriteValue`, marca `Status = UNSUCCESSFUL`

### Campos testados

**Guest state (16-bit):**
- CS, SS, DS, ES, FS, GS, LDTR, TR selectors

**Guest state (32-bit):**
- CS/SS/DS/ES limits, Interruptibility, Activity
- CS/SS/DS/ES access rights

**Guest state (64-bit):**
- CR0, CR4, RSP, RIP, RFLAGS

**Host state (16-bit):**
- CS, SS, DS, ES, FS, GS, TR selectors

**Host state (64-bit):**
- FS_BASE, GS_BASE, TR_BASE, GDTR_BASE, IDTR_BASE, RSP, RIP

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `inc/appexhyper.h` | IOCTL 0x81C, structs `APPEX_VMCS_STATE_SLOT` + `APPEX_VMCS_STATE_TEST` |
| `driver.c` | `AppexVmcsStateTest`, IOCTL dispatch |
| `appexhyper_test.cpp` | Test 12 com 34 slots de validação |
| `docs/FASE_4_4A_VMCS_STATE_VALIDATION.md` | Esta documentação |

## Segurança

- **Sem VMLAUNCH** — nunca executa VM entry
- **Sem alocação de guest** — não precisa de guest code/stack/TSS
- **Sem valores dummy** — apenas testa round-trip de campos
- **VMWRITE + VMREAD apenas** — operações já validadas na Fase 4.2
- **Respeita máscaras MSR** — campos de controle são ajustados via `AppexAdjustVmxControls`

## Próximos passos (Fase 4.4)

Antes de tentar VMLAUNCH novamente, será necessário:
1. Criar helpers ASM seguros para SGDT/SIDT/STR (ler valores reais do processador)
2. Alocar host stack dedicada em pool não paginável
3. Usar host RIP de função stub real (não `_ReturnAddress`)
4. Garantir identity mapping ou usar guest físico identity para execução
