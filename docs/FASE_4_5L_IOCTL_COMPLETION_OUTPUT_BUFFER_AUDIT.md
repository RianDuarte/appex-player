# Fase 4.5L - IOCTL Completion / Output Buffer Crash Audit

Data: 2026-06-22

## Objetivo

Investigar e corrigir riscos no caminho `METHOD_BUFFERED` / `IoCompleteRequest` apos o BSOD:

```text
IRQL_NOT_LESS_OR_EQUAL (0xA)
```

Regras desta fase:

- Nao executar Stage0A.
- Nao executar Stage0B.
- Nao executar Stage0/Stage1/Stage2.
- Nao executar SAFE antigo.
- Nao executar Test17.
- Nao executar `VMLAUNCH`.
- Nao executar `VMRESUME`.
- Permitido: analise estatica, dump, PDB/MAP, build/sign/deploy e teste no-launch de buffers.

## Crash analisado

Dump principal:

```text
C:\APPEXTest\crash_dumps\062226-9078-01.dmp
```

Dados:

```text
Stop Code: IRQL_NOT_LESS_OR_EQUAL (0xA)
Arg1: 000000be5513fa50
Arg2: 00000000000000ff
Arg3: 0000000000000000
Arg4: fffff8071102cfd3
PROCESS_NAME: vmx_stage0b_vm
Failure.Bucket: AV_appexhyper!unknown_function
MODULE_NAME: appexhyper
IMAGE_NAME: appexhyper.sys
```

Stack relevante:

```text
nt!memcpy+0x113
nt!IopProcessBufferedIoCompletion+0x8c
nt!IopCompleteRequest+0x92
nt!IofCompleteRequest+0x17
appexhyper+0x234e
0x1
```

Interpretação:

- A falha ocorreu no caminho de completion de IRP com buffer `METHOD_BUFFERED`.
- `IopProcessBufferedIoCompletion` chamou `memcpy` para copiar o `SystemBuffer` ao buffer user-mode.
- O bugcheck Arg2 `0xff` indica estado de IRQL/CPU invalido para esse acesso.
- `appexhyper.sys` aparece como chamador de `IofCompleteRequest`.

## Resolucao de `appexhyper+0x234e`

Resultado:

```text
Funcao: AppexDeviceControl
Instrucao/local: retorno imediatamente apos chamada a IoCompleteRequest/IofCompleteRequest no caminho final de completion do IRP.
```

Limitacao:

- O dump carrega `appexhyper.sys` timestamp `Mon Jun 22 03:22:11 2026`, `ImageSize = 0x15000`.
- O PDB/SYS exato desse binario nao foi encontrado no workspace.
- O minidump e triage e nao contem as paginas de codigo do `appexhyper.sys`, entao `u appexhyper+0x234e` falha com memory access error.
- Portanto, nao foi possivel resolver a instrucao de byte exata do binario antigo.

Evidencia suficiente:

- A stack mostra `nt!IofCompleteRequest+0x17 -> appexhyper+0x234e`.
- O unico caminho normal no driver que chama `IoCompleteRequest` para IOCTL e o final de `AppexDeviceControl`.
- O crash ocorre durante `IopProcessBufferedIoCompletion`, que depende de `Irp->IoStatus.Information` e do buffer do IRP.

Correcao preventiva para proximos dumps:

- `build_driver.bat` agora gera e copia:
  - `build\appexhyper.pdb`
  - `build\appexhyper.map`
- Os mesmos artefatos foram copiados para:
  - `C:\APPEXTest\appexhyper.pdb`
  - `C:\APPEXTest\appexhyper.map`

MAP do novo build:

```text
AppexCompleteDeviceControl  0000000140001870
AppexDeviceControl          0000000140001bd0
AppexValidateOutputBuffer   0000000140004cc0
IofCompleteRequest          000000014000cb00
__imp_IofCompleteRequest    000000014000f060
```

## IOCTLs auditados

| IOCTL | Codigo | Runtime? | Resultado da auditoria |
|---|---:|---|---|
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB` | `0x82F` | Bloqueado | Retorna `STATUS_NOT_SUPPORTED`, sem preencher output |
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB` | `0x830` | Bloqueado | Retorna `STATUS_NOT_SUPPORTED`, sem preencher output |
| `IOCTL_APPEX_STAGE0_READ_BREADCRUMBS` | `0x82E` | No-launch | Validado com helper antes de escrever output |
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0` | `0x82B` | Destrutivo se buffer valido | Agora valida output antes de qualquer escrita/runtime |
| `IOCTL_APPEX_VMLAUNCH_TEST_SAFE` | `0x82A` | Destrutivo se buffer valido | Agora valida output antes de qualquer escrita/runtime |
| `IOCTL_APPEX_VMLAUNCH_TEST` | `0x828` | Bloqueado | Agora valida output antes de preencher struct bloqueada |
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS` | `0x831` | Destrutivo se buffer valido | Agora valida output antes de qualquer escrita/runtime |
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON` | `0x832` | Destrutivo se buffer valido | Agora valida output antes de qualquer escrita/runtime |
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME` | `0x833` | Destrutivo se buffer valido | Agora valida output antes de qualquer escrita/runtime |

## Stage0A/Stage0B - executaveis e IOCTLs

Verificado estaticamente:

```text
vmx_stage0a_no_vmxoff_test.exe -> IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB (0x82F)
vmx_stage0b_vmxoff_test.exe    -> IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB (0x830)
```

O dump `062226-9078-01.dmp` mostra:

```text
PROCESS_NAME: vmx_stage0b_vm
```

Isso indica que o dump analisado pertence ao executavel Stage0B, embora o contexto operacional tenha mencionado Stage0A. A documentacao preserva essa divergencia como evidencia bruta.

## Problemas encontrados

1. Nao havia helper central para validar output de `METHOD_BUFFERED`.
2. O dispatcher repetia validacoes manuais e podia ficar inconsistente entre IOCTLs.
3. O caminho final sempre copiava `bytesReturned` para `Irp->IoStatus.Information`, mesmo quando `status` fosse erro em alguns caminhos futuros.
4. Nao havia guarda final para impedir `IoStatus.Information > OutputBufferLength`.
5. O build padrao nao gerava PDB/MAP implantados, dificultando resolver offsets de crash antigo.

Nenhuma evidencia estatica mostrou escrita deliberada alem do tamanho da struct nos handlers auditados, mas a ausencia de uma guarda final era uma falha defensiva importante para o caminho exato do crash.

## Correcoes feitas

### Helper de output

```c
static NTSTATUS AppexValidateOutputBuffer(PIO_STACK_LOCATION IrpSp,
                                          PIRP Irp,
                                          ULONG RequiredSize,
                                          PVOID* OutBuffer)
```

Comportamento:

- Retorna `STATUS_BUFFER_TOO_SMALL` se `OutputBufferLength < RequiredSize`.
- Retorna `STATUS_INVALID_USER_BUFFER` se `RequiredSize != 0` e `SystemBuffer == NULL`.
- Nunca entrega `OutBuffer` valido antes da validacao.

### Completion centralizado

```c
static VOID AppexCompleteDeviceControl(PIRP Irp,
                                       NTSTATUS Status,
                                       ULONG_PTR BytesReturned,
                                       ULONG OutputLength)
```

Comportamento:

- Se `!NT_SUCCESS(Status)`, força `BytesReturned = 0`.
- Se `BytesReturned > OutputLength`, troca status para `STATUS_INVALID_BUFFER_SIZE` e força `BytesReturned = 0`.
- Completa o IRP uma unica vez.

### Guarda de SystemBuffer

No inicio de `AppexDeviceControl`:

```c
if ((inputLength != 0 || outputLength != 0) &&
    Irp->AssociatedIrp.SystemBuffer == NULL) {
    status = STATUS_INVALID_USER_BUFFER;
    AppexCompleteDeviceControl(Irp, status, 0, outputLength);
    return status;
}
```

### Build com simbolos/mapa

`build_driver.bat` agora linka com:

```text
/DEBUG /PDB:"%BLD%\appexhyper.pdb" /MAP:"%BLD%\appexhyper.map"
```

## Teste no-launch executado

Teste:

```text
build\native-backend\ioctl_buffer_audit_test.exe
```

Log:

```text
C:\APPEXTest\logs\ioctl_buffer_audit_20260622_153409.log
```

Resultado:

```text
=== IOCTL BUFFER AUDIT PASS ===
TestExitCode: 0
```

Resumo:

```text
GET_VERSION                         correct output -> success, bytes=136
GET_CAPABILITIES                    correct output -> success, bytes=132
STAGE0_READ_BREADCRUMBS             correct output -> success, bytes=64
GET_VERSION                         tiny output   -> controlled failure, bytes=0
STAGE0_READ_BREADCRUMBS             tiny output   -> controlled failure, bytes=0
STAGE0_READ_BREADCRUMBS             zero output   -> controlled failure, bytes=0
VMLAUNCH_TEST_BLOCKED               correct output -> success, blocked result, bytes=424
STAGE0A_DISABLED                    correct output -> controlled failure, bytes=0
STAGE0B_DISABLED                    correct output -> controlled failure, bytes=0
VMLAUNCH_TEST_SAFE                  tiny/zero output -> controlled failure before runtime, bytes=0
STAGE0                              tiny/zero output -> controlled failure before runtime, bytes=0
STAGE0C                             tiny output -> controlled failure before runtime, bytes=0
STAGE1                              tiny output -> controlled failure before runtime, bytes=0
STAGE2                              tiny output -> controlled failure before runtime, bytes=0
```

Nenhum `VMLAUNCH` ou `VMRESUME` foi executado pelo teste. Os IOCTLs destrutivos ativos foram chamados apenas com output buffer pequeno/zero, para validar que o dispatcher retorna antes do runtime.

## Build/sign/deploy

- Driver build: OK, 0 errors, 0 warnings observados.
- Tests build: OK, incluindo `ioctl_buffer_audit_test.exe`.
- Assinatura: OK.
- Certificado: `CN=APPEX Test Driver 2`.
- Signtool verify: 0 warnings, 0 errors.
- Driver implantado: `C:\APPEXTest\appexhyper.sys`.
- PDB implantado: `C:\APPEXTest\appexhyper.pdb`.
- MAP implantado: `C:\APPEXTest\appexhyper.map`.
- SHA256 final implantado: `BDF130101168AC1FD595639B876FD90EC41A07AC0BB95F201FFD60170CFC90E3`.
- `APPEXHyper`: `STOPPED`.
- StartType: `DEMAND_START`.
- Service binary path: `\??\C:\APPEXTest\appexhyper.sys`.

## Status

PASS para a Fase 4.5L de auditoria de completion/output buffer.

Proximo passo seguro:

- Antes de qualquer runtime destrutivo novo, manter `APPEXHyper` em `DEMAND_START`.
- Usar PDB/MAP implantados para correlacionar qualquer novo crash.
- Nao reabilitar Stage0A/Stage0B.
- Se continuar investigando VM runtime, partir apenas de Stage0C/Stage1/Stage2 ja endurecidos e autorizados caso a caso.

## Confirmacao

Nenhum runtime `VMLAUNCH`/`VMRESUME` foi executado nesta fase.
