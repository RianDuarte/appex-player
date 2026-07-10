# BOOTFAST-APPEXHYPER-VMX-MSR-CAPS-CONTRACT — VMX MSR Caps IOCTL Contract

## IOCTL

### 0x90D — GET_VMX_MSR_CAPS

**Nome:** `IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS`

**Definição:**
```c
#define APPEXHYPER_IOCTL_FUNC_GET_VMX_MSR_CAPS 0x90D
#define IOCTL_APPEXHYPER_GET_VMX_MSR_CAPS \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_GET_VMX_MSR_CAPS, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

**Comportamento:**
- Read-only: lê MSRs de capability/control VMX via `__readmsr` com SEH
- Não executa VMXON, VMXOFF, VMCS, VMLAUNCH
- Calcula allowed0/allowed1 para cada par de controle
- Gera planned controls mínimos (validados contra allowed0/allowed1)
- True controls usados como base se suportados

## Struct APPEXHYPER_VMX_CONTROL_MSR_PAIR

| Campo | Tipo | Descrição |
|-------|------|-----------|
| Msr | ULONG | Endereço MSR |
| Readable | ULONG | 1 se MSR foi lido com sucesso |
| Allowed0 | ULONG | Bits 31:0 do raw = fixed0/allowed0 |
| Allowed1 | ULONG | Bits 63:32 do raw = fixed1/allowed1 |
| Raw | ULONGLONG | Valor bruto do MSR |

## Struct APPEXHYPER_VMX_MSR_CAPS_RESULT

| Campo | Tipo | Descrição |
|-------|------|-----------|
| Size | ULONG | sizeof(struct) |
| Version | ULONG | APPEXHYPER_CONTRACT_VERSION |
| Magic | ULONG | APPEXHYPER_CONTRACT_MAGIC ('HCPA') |
| RuntimeAllowed | ULONG | Sempre 0 |
| FinalHardBlock | ULONG | Sempre 1 |
| VmxAllowedForNextPhase | ULONG | Re-validação de capacidade |
| VmxEnabled | ULONG | 0 |
| VmcsAllocated | ULONG | 0 |
| VmlaunchAllowed | ULONG | 0 |
| AndroidBootAllowed | ULONG | 0 |
| VmxBasicTrueControlsSupported | ULONG | MSR 0x480 bit 55 |
| PinBased | APPEXHYPER_VMX_CONTROL_MSR_PAIR | Legacy pin-based |
| PrimaryProcessorBased | APPEXHYPER_VMX_CONTROL_MSR_PAIR | Legacy primary proc |
| ExitControls | APPEXHYPER_VMX_CONTROL_MSR_PAIR | Legacy exit |
| EntryControls | APPEXHYPER_VMX_CONTROL_MSR_PAIR | Legacy entry |
| TruePinBased | APPEXHYPER_VMX_CONTROL_MSR_PAIR | True pin-based |
| TruePrimaryProcessorBased | APPEXHYPER_VMX_CONTROL_MSR_PAIR | True primary proc |
| TrueExitControls | APPEXHYPER_VMX_CONTROL_MSR_PAIR | True exit |
| TrueEntryControls | APPEXHYPER_VMX_CONTROL_MSR_PAIR | True entry |
| SecondaryControlsAvailable | ULONG | 1 se secondary controls lidos |
| SecondaryProcessorBased | APPEXHYPER_VMX_CONTROL_MSR_PAIR | Secondary proc controls |
| EptVpidCapReadable | ULONG | 1 se EPT/VPID cap lido |
| EptVpidCapRaw | ULONGLONG | Valor raw do MSR 0x48C |
| Cr0Fixed0Readable | ULONG | 1 se CR0 fixed0 lido |
| Cr0Fixed1Readable | ULONG | 1 se CR0 fixed1 lido |
| Cr4Fixed0Readable | ULONG | 1 se CR4 fixed0 lido |
| Cr4Fixed1Readable | ULONG | 1 se CR4 fixed1 lido |
| Cr0Fixed0Raw | ULONGLONG | MSR 0x486 raw |
| Cr0Fixed1Raw | ULONGLONG | MSR 0x487 raw |
| Cr4Fixed0Raw | ULONGLONG | MSR 0x488 raw |
| Cr4Fixed1Raw | ULONGLONG | MSR 0x489 raw |
| PlannedPinBasedControls | ULONG | Pin-based planejado |
| PlannedPrimaryProcessorControls | ULONG | Primary proc planejado |
| PlannedSecondaryProcessorControls | ULONG | Secondary proc planejado |
| PlannedExitControls | ULONG | Exit planejado |
| PlannedEntryControls | ULONG | Entry planejado |
| PlannedControlsValid | ULONG | 1 se todos os planned satisfazem allowed0/allowed1 |
| ErrorStage | ULONG | Estágio do erro |
| NtStatus | ULONG | Status NT se erro |

## ErrorStage Values

| Constante | Valor | Descrição |
|-----------|-------|-----------|
| APPEXHYPER_MSR_CAPS_STAGE_NONE | 0 | Sem erro |
| APPEXHYPER_MSR_CAPS_STAGE_CAPABILITY | 1 | Falha na capability |
| APPEXHYPER_MSR_CAPS_STAGE_BASIC | 2 | Falha no MSR basic |
| APPEXHYPER_MSR_CAPS_STAGE_CONTROL_READ | 3 | Falha na leitura de controle |
| APPEXHYPER_MSR_CAPS_STAGE_EPT_VPID | 4 | Falha no EPT/VPID |
| APPEXHYPER_MSR_CAPS_STAGE_CR_FIXED | 5 | Falha no CR fixed |
| APPEXHYPER_MSR_CAPS_STAGE_PLANNING | 6 | Falha no planejamento |

## Allowed0/Allowed1 Interpretation

Para cada control MSR:
- `Allowed0` = low 32 bits: bits que DEVEM ser 1 (must-be-1)
- `Allowed1` = high 32 bits: bits que PODEM ser 1 (allowed-1)

Para ajustar um valor desejado:
```c
adjusted = desired;
adjusted |= Allowed0;   // força bits must-be-1
adjusted &= Allowed1;   // limpa bits not-allowed
```

## Planned Controls Strategy

- PinBased: 0 ajustado → always 0x16 (must-be-1 bits from hardware)
- Primary: 0 ajustado → 0x04006172 (activate secondary if needed)
- Secondary: 0 ajustado (no secondary features in this phase)
- Exit: host address-space size (bit 9) se x64
- Entry: 0 ajustado
