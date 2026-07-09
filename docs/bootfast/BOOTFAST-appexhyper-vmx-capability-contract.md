# BOOTFAST-APPEXHYPER-VMX-CAPABILITY-CONTRACT — VMX Capability IOCTL Contract

## IOCTL

**Function code:** `0x90A`

**Nome:** `IOCTL_APPEXHYPER_GET_VMX_CAPABILITY`

**Definição:**
```c
#define APPEXHYPER_IOCTL_FUNC_GET_VMX_CAPABILITY 0x90A

#define IOCTL_APPEXHYPER_GET_VMX_CAPABILITY \
    CTL_CODE(FILE_DEVICE_UNKNOWN, APPEXHYPER_IOCTL_FUNC_GET_VMX_CAPABILITY, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

## Struct de Resultado

`APPEXHYPER_VMX_CAPABILITY_RESULT` (aproximadamente 100 bytes)

| Campo | Tipo | Descrição |
|-------|------|-----------|
| Size | ULONG | sizeof(struct) |
| Version | ULONG | APPEXHYPER_CONTRACT_VERSION |
| Magic | ULONG | APPEXHYPER_CONTRACT_MAGIC ('HCPA') |
| RuntimeAllowed | ULONG | Sempre 0 |
| FinalHardBlock | ULONG | Sempre 1 |
| CpuidVmxSupported | ULONG | CPUID.1:ECX[5] — VMX suportado pelo CPU |
| CpuidHypervisorPresent | ULONG | CPUID.1:ECX[31] — hypervisor presente |
| FeatureControlMsrReadable | ULONG | IA32_FEATURE_CONTROL (0x3A) foi lido com sucesso |
| FeatureControlLocked | ULONG | MSR 0x3A[0] — lock bit |
| FeatureControlVmxInsideSmx | ULONG | MSR 0x3A[1] — VMX inside SMX |
| FeatureControlVmxOutsideSmx | ULONG | MSR 0x3A[2] — VMX outside SMX |
| VmxBasicMsrReadable | ULONG | IA32_VMX_BASIC (0x480) foi lido com sucesso |
| VmxBasicRaw | ULONGLONG | Valor raw do MSR 0x480 |
| VmxRevisionId | ULONG | MSR 0x480[30:0] — revision identifier |
| VmxRegionSize | ULONG | MSR 0x480[44:32] — VMCS region size |
| VmxMemoryType | ULONG | MSR 0x480[53:50] — memory type |
| VmxTrueControlsSupported | ULONG | MSR 0x480[55] — true controls available |
| VmxAllowedForNextPhase | ULONG | 1 se todas as condições de hardware para VMXON forem atendidas |
| VmxEnabled | ULONG | Sempre 0 (VMX não ativado nesta fase) |
| VmcsAllocated | ULONG | Sempre 0 (VMCS não alocado) |
| VmlaunchAllowed | ULONG | Sempre 0 |
| AndroidBootAllowed | ULONG | Sempre 0 |

## VmxAllowedForNextPhase

`VmxAllowedForNextPhase = 1` **somente se** todas as condições forem atendidas:

1. `CpuidVmxSupported == 1` — CPUID leaf 1 indica suporte VMX
2. `FeatureControlMsrReadable == 1` — MSR IA32_FEATURE_CONTROL foi lido com sucesso (sem #GP)
3. `FeatureControlLocked == 1` — firmware lock foi ativado
4. `FeatureControlVmxOutsideSmx == 1` — VMX fora de SMX está habilitado
5. `VmxBasicMsrReadable == 1` — MSR IA32_VMX_BASIC foi lido com sucesso (sem #GP)

**Mesmo se `VmxAllowedForNextPhase == 1`, VMXON NÃO deve ser executado nesta fase.** O flag indica apenas que as condições de hardware são favoráveis para a próxima fase.

## Garantias de Safety

- `RuntimeAllowed = 0` — runtime VMX/guest não está disponível
- `FinalHardBlock = 1` — hard block ativo
- `VmxEnabled = 0` — VMX não ativado
- `VmcsAllocated = 0` — nenhum VMCS alocado
- `VmlaunchAllowed = 0` — VMLAUNCH não permitido
- `AndroidBootAllowed = 0` — Android não autorizado

## Leitura de MSR Segura

O kernel lê IA32_FEATURE_CONTROL (0x3A) e IA32_VMX_BASIC (0x480) usando `__readmsr` dentro de `__try/__except`. Se o MSR não estiver disponível (causaria #GP), a exceção é capturada e `FeatureControlMsrReadable` / `VmxBasicMsrReadable` são marcados como 0.

Nenhuma exceção não tratada atinge o sistema.
