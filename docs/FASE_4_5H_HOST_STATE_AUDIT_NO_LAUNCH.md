# Fase 4.5H - HOST_STATE_AUDIT_NO_LAUNCH

Data: 2026-06-22

## Contexto

O Stage0 CPUID congelou novamente. Ele usava guest code:

```text
0F A2
```

Como a proxima investigacao nao deve entrar no guest, esta fase cria uma auditoria de HOST STATE sem `VMLAUNCH`.

## Hipotese tecnica

Com `CPUID` como primeiro guest instruction, o suspeito principal deixou de ser apenas "guest nao saiu" e passou a ser HOST STATE invalido no VMEXIT.

Foco da auditoria:

- `HOST_GS_BASE`, critico para KPCR/PRCB no Windows x64.
- `HOST_TR_BASE`, calculado pelo descritor TSS 64-bit da GDT.
- `HOST_RSP`, stack nonpaged e alinhado.
- `HOST_RIP`, stub de VMEXIT.
- `HOST_GDTR_BASE` e `HOST_IDTR_BASE`.
- `HOST_CR0`, `HOST_CR3`, `HOST_CR4`.
- `HOST_IA32_EFER`, quando `VM_EXIT_LOAD_IA32_EFER` esta ligado.

## Novo IOCTL

```c
#define IOCTL_APPEX_HOST_STATE_AUDIT_NO_LAUNCH \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82C, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

Struct de retorno:

```c
typedef struct _APPEX_HOST_STATE_AUDIT {
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    UINT32  TargetProcessor;
    UINT32  DidVmxOn;
    UINT32  DidVmcsLoad;
    UINT32  DidSetupControls;
    UINT32  DidCleanupVmxOff;
    UINT64  ValidationMask;
    UINT64  FailureMask;

    UINT64  PinBasedCtls;
    UINT64  CpuBasedCtls;
    UINT64  CpuBasedCtls2;
    UINT64  ExitCtls;
    UINT64  EntryCtls;

    UINT64  CpuCr0, CpuCr3, CpuCr4;
    UINT64  CpuIa32FsBase;
    UINT64  CpuIa32GsBase;
    UINT64  CpuIa32KernelGsBase;
    UINT64  CpuIa32Efer;
    APPEX_DTR CpuGdtr;
    APPEX_DTR CpuIdtr;
    USHORT  CpuTrSelector;

    UINT64  HostGsBaseWritten;
    UINT64  HostGsBaseReadback;
    UINT64  HostTrBaseWritten;
    UINT64  HostTrBaseReadback;
    /* struct completa em driver/appexhyper/inc/appexhyper.h */
} APPEX_HOST_STATE_AUDIT;
```

## Comportamento

O IOCTL:

1. Faz affinity pin na CPU alvo.
2. Faz `VMXON`, `VMPTRLD` e setup de controls se necessario.
3. Escreve somente campos HOST STATE.
4. Le os campos HOST STATE via `VMREAD`.
5. Valida os campos contra os valores atuais da CPU.
6. Nao escreve guest state.
7. Nao chama `vmlaunch`.
8. Nao chama `vmresume`.
9. Faz limpeza segura se criou estado VMX/VMCS temporario.

## HOST_GS_BASE

`HOST_GS_BASE` agora e auditado contra o MSR real:

```c
Audit->CpuIa32GsBase = __readmsr(MSR_GS_BASE);
Audit->HostGsBaseWritten = Audit->CpuIa32GsBase;
AUDIT_VMWRITE(VMCS_HOST_GS_BASE, Audit->HostGsBaseWritten);
AUDIT_VMREAD(VMCS_HOST_GS_BASE, Audit->HostGsBaseReadback);
```

Validacao:

```c
HostGsBaseReadback == CpuIa32GsBase && HostGsBaseReadback != 0
```

Nao ha calculo de GS base via GDT.

## HOST_FS_BASE

`HOST_FS_BASE` tambem vem do MSR real:

```c
Audit->CpuIa32FsBase = __readmsr(MSR_FS_BASE);
Audit->HostFsBaseWritten = Audit->CpuIa32FsBase;
AUDIT_VMWRITE(VMCS_HOST_FS_BASE, Audit->HostFsBaseWritten);
AUDIT_VMREAD(VMCS_HOST_FS_BASE, Audit->HostFsBaseReadback);
```

Validacao:

```c
HostFsBaseReadback == CpuIa32FsBase
```

FS base pode ser 0, mas precisa bater com o MSR.

## HOST_TR_BASE

`HOST_TR_BASE` e calculado pela GDT usando o offset correto:

```c
trOffset = Audit->CpuTrSelector & ~0x7ULL;
if (Audit->CpuTrSelector != 0 && trOffset + 15 <= gdtr.Limit) {
    Audit->TssDescriptorValid = AppexDecodeGdtDescriptor(
        gdtr.Base,
        gdtr.Limit,
        Audit->CpuTrSelector,
        TRUE,
        &trBase,
        &trLimit,
        &trAccessRights) ? 1 : 0;
}
```

Para TSS 64-bit, o descritor ocupa 16 bytes, mas comeca em `selector & ~0x7`.

Validacao:

```c
TssDescriptorValid &&
CpuTrSelector != 0 &&
HostTrBaseReadback == trBase &&
HostTrBaseReadback != 0
```

## Protecoes para futuros Stage0

Controls diagnosticos agora solicitam:

```c
#define PIN_BASED_EXT_INT_EXITING 0x00000001ULL
#define PIN_BASED_NMI_EXITING     0x00000008ULL
#define CPU_BASED_HLT_EXITING     0x00000080ULL
```

`PinBasedCtls` pede external interrupt exiting e NMI exiting. `CpuBasedCtls` pede HLT exiting.

O guest code preparado para futuro fallback agora e:

```text
CPUID: 0F A2
HLT:   F4
```

Tambem foi adicionada validacao pre-`VMLAUNCH`: se houver `HLT` no guest code, `CPU_BASED_HLT_EXITING` precisa estar ligado. Se nao estiver, aborta antes de qualquer `VMLAUNCH`.

## Arquivos alterados

| Arquivo | Alteracao |
|---------|-----------|
| `driver/appexhyper/inc/appexhyper.h` | Novo IOCTL `IOCTL_APPEX_HOST_STATE_AUDIT_NO_LAUNCH`, struct `APPEX_HOST_STATE_AUDIT`, masks de validacao. |
| `driver/appexhyper/driver.c` | Handler `AppexHostStateAuditNoLaunch`, leitura MSR de FS/GS/KERNEL_GS/EFER, calculo TSS/TR pela GDT, VMREAD dump, validacoes, controls diagnosticos, fallback `CPUID; HLT`. |
| `docs/FASE_4_5H_HOST_STATE_AUDIT_NO_LAUNCH.md` | Este documento. |

## Build, assinatura e deploy

Build do driver:

```text
Resultado: OK
Erros: 0
Warnings: 0
```

Assinatura:

```text
Status: Valid
Certificado: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
signtool verify /pa: OK
Warnings: 0
Errors: 0
Timestamp: ausente
```

Deploy:

```text
C:\APPEXTest\appexhyper.sys
Tamanho: 64904 bytes
SHA256: 537A3593490DAE9FA7B724A4D1D8868916543A880A4D5C463B3F4E3A35A174B6
```

Servico apos deploy:

```text
APPEXHyper: STOPPED
Start type: DEMAND_START
Binary path: \??\C:\APPEXTest\appexhyper.sys
```

## Confirmacao de runtime

Nesta fase:

- Stage0 nao foi executado novamente.
- SAFE antigo nao foi executado.
- Test 17 antigo nao foi executado.
- Stage1 nao foi criado.
- Nenhum `VMLAUNCH` foi executado.
- Nenhum `VMRESUME` foi executado.
- O novo IOCTL de auditoria foi implementado, mas nao foi executado nesta fase.
