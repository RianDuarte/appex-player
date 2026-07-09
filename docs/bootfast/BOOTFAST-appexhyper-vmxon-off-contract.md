# BOOTFAST-APPEXHYPER-VMXON-OFF-CONTRACT — VMXON/OFF IOCTL Contract

## IOCTLs

### 0x90B — VMXON_OFF_BLOCKED_CHECK

**Nome:** `IOCTL_APPEXHYPER_VMXON_OFF_BLOCKED_CHECK`

**Definição:**
```c
#define APPEXHYPER_IOCTL_FUNC_VMXON_OFF_BLOCKED_CHECK 0x90B
#define IOCTL_APPEXHYPER_VMXON_OFF_BLOCKED_CHECK \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_VMXON_OFF_BLOCKED_CHECK, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

**Comportamento:**
- Retorna `APPEXHYPER_VMXON_OFF_RESULT` com `BlockedByDefault=1`
- `VmxonAttempted=0`, `VmxonSucceeded=0`
- `ErrorStage=APPEXHYPER_VMXON_STAGE_BLOCKED` (1)
- **NUNCA executa VMXON**
- Sempre seguro, apenas verificação de estado

### 0x90C — VMXON_OFF_ENABLED_ONCE

**Nome:** `IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE`

**Definição:**
```c
#define APPEXHYPER_IOCTL_FUNC_VMXON_OFF_ENABLED_ONCE 0x90C
#define IOCTL_APPEXHYPER_VMXON_OFF_ENABLED_ONCE \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_VMXON_OFF_ENABLED_ONCE, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

**Comportamento:**
- Executado **exatamente uma vez** por driver load
- Guardado por `InterlockedCompareExchange` — segunda chamada retorna `STATUS_ACCESS_DENIED` (5)
- Single CPU, current thread
- Sequência: alloc VMXON region → write revision → set CR4.VMXE → `__vmx_on` → `__vmx_off` → restore CR4 → free VMXON region

## Struct de Resultado

`APPEXHYPER_VMXON_OFF_RESULT` (~150 bytes):

| Campo | Tipo | Descrição |
|-------|------|-----------|
| Size | ULONG | sizeof(struct) |
| Version | ULONG | APPEXHYPER_CONTRACT_VERSION |
| Magic | ULONG | APPEXHYPER_CONTRACT_MAGIC ('HCPA') |
| RuntimeAllowed | ULONG | Sempre 0 |
| FinalHardBlock | ULONG | Sempre 1 |
| RequestedEnabledOnce | ULONG | 1 se IOCTL foi 0x90C |
| BlockedByDefault | ULONG | 1 se IOCTL foi 0x90B |
| VmxAllowedForNextPhase | ULONG | 1 se hardware permite VMXON |
| CpuidVmxSupported | ULONG | CPUID.1:ECX[5] |
| FeatureControlLocked | ULONG | MSR 0x3A[0] |
| FeatureControlVmxOutsideSmx | ULONG | MSR 0x3A[2] |
| VmxBasicReadable | ULONG | IA32_VMX_BASIC legível |
| VmxRevisionId | ULONG | Revision ID (0x13) |
| VmxRegionSize | ULONG | VMXON region size (1280) |
| VmxMemoryType | ULONG | Memory type (6 = WB) |
| VmxonRegionAllocated | ULONG | 1 se allocado |
| VmxonRevisionWritten | ULONG | 1 se revision escrita |
| Cr4VmxeSetAttempted | ULONG | 1 se tentou set CR4.VMXE |
| Cr4VmxeSetSucceeded | ULONG | 1 se CR4.VMXE setado |
| VmxonAttempted | ULONG | 1 se VMXON foi chamado |
| VmxonSucceeded | ULONG | 1 se VMXON retornou sucesso |
| VmxoffAttempted | ULONG | 1 se VMXOFF foi chamado |
| VmxoffSucceeded | ULONG | 1 se VMXOFF retornou sucesso |
| Cr4Restored | ULONG | 1 se CR4 restaurado |
| VmxonRegionFreed | ULONG | 1 se região liberada |
| VmxEnabledFinal | ULONG | 0 (VMX desligado) |
| VmcsAllocatedFinal | ULONG | 0 (sem VMCS) |
| VmlaunchAllowed | ULONG | 0 |
| AndroidBootAllowed | ULONG | 0 |
| ErrorStage | ULONG | Estágio do erro (0 = NONE) |
| NtStatus | ULONG | 0 se sucesso |
| Cr4Before | ULONGLONG | CR4 antes |
| Cr4AfterSet | ULONGLONG | CR4 após set VMXE |
| Cr4AfterRestore | ULONGLONG | CR4 após restore |
| VmxonPhysicalAddress | ULONGLONG | Endereço físico da VMXON region |

## ErrorStage Values

| Constante | Valor | Descrição |
|-----------|-------|-----------|
| APPEXHYPER_VMXON_STAGE_NONE | 0 | Sem erro |
| APPEXHYPER_VMXON_STAGE_BLOCKED | 1 | Bloqueado (0x90B) |
| APPEXHYPER_VMXON_STAGE_ALLOC | 2 | Falha na alocação |
| APPEXHYPER_VMXON_STAGE_REVISION | 3 | Falha na escrita da revision |
| APPEXHYPER_VMXON_STAGE_CR4_SET | 4 | Falha no set de CR4.VMXE |
| APPEXHYPER_VMXON_STAGE_VMXON | 6 | Falha no VMXON |
| APPEXHYPER_VMXON_STAGE_VMXOFF | 7 | Falha no VMXOFF |
| APPEXHYPER_VMXON_STAGE_CR4_RESTORE | 8 | Falha no restore de CR4 |
| APPEXHYPER_VMXON_STAGE_CLEANUP | 9 | Falha no cleanup |

## Safety Guarantees

- 0x90B nunca executa VMXON
- 0x90C executado no máximo uma vez
- CR4.VMXE sempre restaurado após VMXOFF
- VMXON region sempre liberada após VMXOFF
- VMCS nunca alocado
- VMLAUNCH/VMRESUME nunca executado
- Sem Android, QEMU, legacy driver
