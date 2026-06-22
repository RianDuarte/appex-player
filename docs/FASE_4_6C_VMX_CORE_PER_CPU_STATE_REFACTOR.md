# Fase 4.6C - APPEX VMX Core and Per-CPU State Refactor

Data: 2026-06-22

## Objetivo

Separar o caminho de IOCTL/driver dispatch do inicio de um nucleo VMX explicito, criando uma base de estado por CPU/vCPU sem executar runtime VMX.

Esta fase usa HyperPlatform, hvpp, SimpleVisor e gbhv apenas como referencia arquitetural. O APPEX Hyper nao foi substituido e nenhum bloco grande de codigo externo foi copiado.

## Regras cumpridas

- Nenhum Stage0 foi executado.
- Nenhum Stage0A foi executado.
- Nenhum Stage0B foi executado.
- Nenhum SAFE antigo foi executado.
- Nenhum Stage1 foi executado.
- Nenhum Stage2 foi executado.
- Nenhum Test17 foi executado.
- Nenhum `VMLAUNCH` foi executado.
- Nenhum `VMRESUME` foi executado.
- Somente testes no-launch foram executados.

## Arquivos alterados/criados

- `driver/appexhyper/driver.c`
- `driver/appexhyper/build_driver.bat`
- `driver/appexhyper/inc/appexhyper.h`
- `driver/appexhyper/inc/appex_vcpu.h`
- `driver/appexhyper/appex_vcpu.c`
- `tests/native-backend/ioctl_buffer_audit_test.cpp`
- `tests/native-backend/vcpu_state_no_launch_test.cpp`
- `docs/FASE_4_6C_VMX_CORE_PER_CPU_STATE_REFACTOR.md`

## Nova struct interna

Arquivo:

```text
driver/appexhyper/inc/appex_vcpu.h
```

Struct:

```c
typedef struct _APPEX_VCPU {
    ULONG CpuIndex;
    BOOLEAN VmxOn;
    BOOLEAN VmcsLoaded;
    BOOLEAN Launched;
    BOOLEAN Reserved0;
    PVOID VmxonRegionVa;
    PHYSICAL_ADDRESS VmxonRegionPa;
    PVOID VmcsRegionVa;
    PHYSICAL_ADDRESS VmcsRegionPa;
    PVOID HostStackVa;
    SIZE_T HostStackSize;
    UINT64 HostRsp;
    UINT64 HostRip;
    UINT64 GuestRip;
    UINT64 GuestRsp;
    UINT64 LastExitReason;
    UINT64 LastVmInstructionError;
} APPEX_VCPU;
```

Core:

```c
typedef struct _APPEX_VMX_CORE {
    BOOLEAN Initialized;
    ULONG CpuCount;
    SIZE_T VcpuStructSize;
    APPEX_VCPU Vcpus[APPEX_VCPU_MAXIMUM];
} APPEX_VMX_CORE;
```

`APPEX_DEVICE_EXTENSION` agora contem:

```c
APPEX_VMX_CORE VmxCore;
```

## Funcoes criadas

Modulo `appex_vcpu.c`:

```text
AppexVcpuInitialize
AppexVcpuAllocateRegions
AppexVcpuFreeRegions
AppexVcpuReset
AppexVcpuQueryState
AppexVmxCoreInitialize
AppexVmxCoreShutdown
```

Observacao:

- `AppexVcpuAllocateRegions` e uma funcao segura/no-launch nesta fase e nao executa nenhuma instrucao VMX.
- `AppexVmxCoreInitialize` apenas inicializa contadores e snapshots por CPU.
- `AppexVmxCoreShutdown` apenas limpa a camada nova de estado.

Ponte temporaria em `driver.c`:

```text
AppexSyncVcpuCoreFromLegacy
AppexQueryVcpuStateNoLaunch
```

Essas funcoes espelham o estado legado `VmxState[]` para `VmxCore.Vcpus[]` antes da query. O runtime antigo nao foi migrado ainda.

## Novo IOCTL no-launch

Header:

```text
driver/appexhyper/inc/appexhyper.h
```

Codigo:

```c
#define IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x834, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

Output:

```c
typedef struct _APPEX_VCPU_QUERY_STATE {
    NTSTATUS DriverStatus;
    UINT32  CpuCount;
    UINT32  VcpuStructSize;
    UINT32  VmxCoreInitialized;
    UINT32  AnyVmxOn;
    UINT32  AnyLaunched;
    UINT32  SnapshotCount;
    UINT64  Reserved0;
    APPEX_VCPU_SNAPSHOT Snapshots[APPEX_MAX_VCPU_SNAPSHOTS];
} APPEX_VCPU_QUERY_STATE;
```

Contrato:

- Nao executa VMXON.
- Nao executa VMLAUNCH.
- Nao executa VMRESUME.
- Usa `AppexGetBufferedOutput` antes de escrever output.
- Buffer pequeno/zero retorna erro controlado e `bytes=0`.

## Compatibilidade preservada

Validados por teste no-launch:

- `GET_VERSION`
- `GET_CAPABILITIES`
- `PING`
- `STAGE0_READ_BREADCRUMBS`
- `IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH`
- Stage0A/Stage0B seguem bloqueados com `STATUS_NOT_SUPPORTED`.
- IOCTLs destrutivos seguem proibidos e foram testados apenas com buffer pequeno/zero no audit test.

## Build / sign / deploy

Build:

```text
build_driver.bat
Resultado: sucesso
Warnings observados: 0
Errors: 0
```

Assinatura:

```text
Certificado: CN=AppexHyperTest
Thumbprint: 0F492204BBB15B52565FC1EBAE19B82D241E841E
signtool sign: sucesso
signtool verify /pa /v: certificado auto-assinado nao confiavel (esperado)
Observacao: arquivo nao timestamped por TSA externo
```

Driver implantado:

```text
C:\APPEXTest\appexhyper.sys
SHA256: CA1126D79D49A4EC35B7B11793DA8019AF4EDA9652B5C51680A94FB8B4E0DE71
LastWriteTime: 2026-06-22 16:10:15
Size: 83872 bytes
```

Simbolos:

```text
C:\APPEXTest\appexhyper.pdb
C:\APPEXTest\appexhyper.map
C:\APPEXTest\symbols\appexhyper.pdb
C:\APPEXTest\symbols\appexhyper.map
```

## Testes no-launch

### ioctl_buffer_audit_test.exe

Resultado:

```text
=== IOCTL BUFFER AUDIT PASS ===
ExitCode=0
```

Trecho novo:

```text
[SUCCESS] QUERY_VCPU_STATE_NO_LAUNCH         ok=TRUE err=0 bytes=7720 outLen=7720
[FAILURE] QUERY_VCPU_STATE_NO_LAUNCH         ok=FALSE err=122 bytes=0 outLen=1
[FAILURE] QUERY_VCPU_STATE_NO_LAUNCH         ok=FALSE err=122 bytes=0 outLen=0
```

### vcpu_state_no_launch_test.exe

Resultado:

```text
=== VCPU STATE NO-LAUNCH PASS ===
ExitCode=0
```

Valores principais:

```text
DriverStatus=0x00000000
CpuCount=20
VcpuStructSize=104
VmxCoreInitialized=1
AnyVmxOn=0
AnyLaunched=0
SnapshotCount=20
Snapshot[0]: Cpu=0 VmxOn=0 VmcsLoaded=0 Launched=0 HostStack=0x0 GuestRip=0x0
QUERY_SMALL_BUFFER ok=FALSE err=122 bytes=0 outLen=1
QUERY_ZERO_BUFFER  ok=FALSE err=122 bytes=0 outLen=0
```

## Status final do servico

```text
APPEXHyper: STOPPED
StartType: DEMAND_START
BinaryPath: \??\C:\APPEXTest\appexhyper.sys
```

## Riscos

- O runtime VMX ainda usa `APPEX_VMX_PROC_STATE` legado; `APPEX_VMX_CORE` e uma camada espelhada/no-launch nesta fase.
- A proxima migracao deve evitar mudar comportamento de Stage0C/Stage1/Stage2 sem nova autorizacao.
- O novo IOCTL aumenta a superficie de query, mas segue `METHOD_BUFFERED` validado pela 4.6B.

## Rollback

Rollback seguro:

1. Reverter `appex_vcpu.c/.h`.
2. Remover `IOCTL_APPEX_QUERY_VCPU_STATE_NO_LAUNCH` e structs publicas.
3. Remover `VmxCore` do `APPEX_DEVICE_EXTENSION`.
4. Remover `appex_vcpu.obj` do build.
5. Rebuild/sign/deploy.

## Proximo passo seguro

Fase 4.6D recomendada:

- Migrar apenas VMXON/VMXOFF bookkeeping para `APPEX_VCPU`, mantendo o comportamento externo igual.
- Rodar somente testes no-launch.
- Nao reativar Stage0A/Stage0B.
- Nao executar VMLAUNCH/VMRESUME sem autorizacao explicita.

## PASS/FAIL

Resultado da fase: PASS.

Motivos:

- APPEX Hyper nao foi substituido.
- A base `APPEX_VCPU/APPEX_VMX_CORE` foi criada.
- Novo IOCTL no-launch passou.
- Teste de buffer passou.
- Build/sign/deploy passaram.
- Servico terminou `STOPPED`.
- Nenhum runtime VMX foi executado.
