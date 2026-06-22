# Fase 4.6B - APPEX IOCTL Dispatch Hardening and Symbol Mapping

Data: 2026-06-22

## Objetivo

Aplicar no APPEX Hyper as correcoes estruturais preparadas na fase 4.6A, focando em:

- IOCTL `METHOD_BUFFERED`.
- Completion unico de IRP.
- `IoStatus.Information` sempre coerente com `OutputBufferLength`.
- Validacao de buffer antes de qualquer escrita.
- Geracao e preservacao de PDB/MAP para resolver offsets como `appexhyper+0x234e` em crashes futuros.

## Relacao com o BSOD anterior

Crash de referencia:

```text
IRQL_NOT_LESS_OR_EQUAL (0xA)
Failure.Bucket: AV_appexhyper!unknown_function
MODULE_NAME: appexhyper

nt!memcpy
nt!IopProcessBufferedIoCompletion
nt!IopCompleteRequest
nt!IofCompleteRequest
appexhyper+0x234e
```

Interpretacao:

- A falha aconteceu durante completion de IRP `METHOD_BUFFERED`.
- O Windows tentou copiar o `SystemBuffer` de volta ao user-mode em `IopProcessBufferedIoCompletion`.
- O caminho do driver chamador foi `appexhyper.sys`.
- A fase 4.6B endurece o contrato de output para reduzir risco de `IoStatus.Information` invalido, buffer pequeno tratado como sucesso, ou escrita antes de validacao.

## Helper criado

Arquivo:

```text
driver/appexhyper/driver.c
```

Helper:

```c
static NTSTATUS AppexGetBufferedOutput(PIRP Irp,
                                       PIO_STACK_LOCATION IrpSp,
                                       SIZE_T RequiredSize,
                                       PVOID* OutBuffer)
```

Contrato:

- Valida `Irp != NULL`.
- Valida `IrpSp != NULL`.
- Valida `OutBuffer != NULL`.
- Zera `*OutBuffer` antes de qualquer retorno.
- Retorna `STATUS_BUFFER_TOO_SMALL` se `OutputBufferLength < RequiredSize`.
- Retorna `STATUS_INVALID_USER_BUFFER` se output e necessario e `SystemBuffer == NULL`.
- Retorna ponteiro de output apenas depois da validacao.
- Nunca escreve no output.

## Completion padronizado

Helper:

```c
static VOID AppexCompleteDeviceControl(PIRP Irp,
                                       NTSTATUS Status,
                                       ULONG_PTR BytesReturned,
                                       ULONG OutputLength)
```

Regras:

- `AppexDeviceControl` inicia com `status = STATUS_INVALID_DEVICE_REQUEST`.
- `bytesReturned` inicia com `0`.
- Em qualquer erro, `BytesReturned` e forcado para `0`.
- Se `BytesReturned > OutputLength`, o status vira `STATUS_INVALID_BUFFER_SIZE` e `BytesReturned = 0`.
- O IRP e completado uma unica vez no fim do dispatcher.
- `IoStatus.Information` nunca fica maior que o output validado.

## IOCTLs auditados/corrigidos

Todos os IOCTLs com output passam a validar o output via `AppexGetBufferedOutput` antes de escrever ou chamar a rotina que preenche a struct.

| IOCTL | Output minimo | Resultado |
|---|---:|---|
| `IOCTL_APPEX_PING` | `sizeof(APPEX_PING_OUTPUT)` | Validado antes de preencher output |
| `IOCTL_APPEX_GET_VERSION` | `sizeof(APPEX_DRIVER_VERSION)` | Validado antes de `RtlCopyMemory` |
| `IOCTL_APPEX_GET_CAPABILITIES` | `sizeof(APPEX_CPU_CAPABILITIES)` | Validado antes de `RtlCopyMemory` |
| `IOCTL_APPEX_VMXON` | `sizeof(NTSTATUS)` | Validado antes de chamar `AppexVmxOn` |
| `IOCTL_APPEX_VMXOFF` | `sizeof(NTSTATUS)` | Validado antes de chamar `AppexVmxOff` |
| `IOCTL_APPEX_GET_VMX_STATE` | `sizeof(APPEX_VMX_STATUS)` | Validado antes de preencher estado |
| `IOCTL_APPEX_VMCS_LOAD` | `sizeof(NTSTATUS)` | Validado antes de chamar `AppexVmcsLoad` |
| `IOCTL_APPEX_VMCS_UNLOAD` | `sizeof(NTSTATUS)` | Validado antes de chamar `AppexVmcsUnload` |
| `IOCTL_APPEX_GET_VMCS_STATE` | `sizeof(APPEX_VMCS_STATUS)` | Validado antes de preencher estado |
| `IOCTL_APPEX_VMCS_WRITE_FIELD` | `sizeof(APPEX_VMCS_FIELD_RW)` | Input e output validados antes de copiar input para output |
| `IOCTL_APPEX_VMCS_READ_FIELD` | `sizeof(APPEX_VMCS_FIELD_RW)` | Input e output validados antes de copiar input para output |
| `IOCTL_APPEX_VMCS_SETUP_CONTROLS` | `sizeof(APPEX_VMCS_CONTROLS)` | Input e output validados antes de setup |
| `IOCTL_APPEX_GET_VMCS_CONTROLS` | `sizeof(APPEX_VMCS_CONTROLS)` | Validado antes de preencher output |
| `IOCTL_APPEX_VMCS_STATE_TEST` | `sizeof(APPEX_VMCS_STATE_TEST)` | Input e output validados antes do teste |
| `IOCTL_APPEX_GET_CPU_TABLE_STATE` | `sizeof(APPEX_CPU_TABLE_STATE)` | Validado antes de preencher output |
| `IOCTL_APPEX_ALLOC_HOST_STACK` | `sizeof(APPEX_HOST_STACK_STATE)` | Validado antes de alocar/preencher |
| `IOCTL_APPEX_GET_HOST_STACK_STATE` | `sizeof(APPEX_HOST_STACK_STATE)` | Validado antes de preencher output |
| `IOCTL_APPEX_SETUP_REAL_STATE` | `sizeof(APPEX_REAL_STATE_INFO)` | Validado antes de setup |
| `IOCTL_APPEX_GET_REAL_STATE` | `sizeof(APPEX_REAL_STATE_INFO)` | Validado antes de preencher output |
| `IOCTL_APPEX_HOST_STATE_AUDIT_NO_LAUNCH` | `sizeof(APPEX_HOST_STATE_AUDIT)` | Validado antes da auditoria no-launch |
| `IOCTL_APPEX_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH` | `sizeof(APPEX_GUEST_CODE_EXEC_AUDIT)` | Validado antes da auditoria no-launch |
| `IOCTL_APPEX_STAGE0_READ_BREADCRUMBS` | `sizeof(APPEX_STAGE0_BREADCRUMBS)` | Validado antes de ler breadcrumbs |
| `IOCTL_APPEX_ALLOC_GUEST_REGIONS` | `sizeof(APPEX_GUEST_REGION_STATE)` | Validado antes de alocar/preencher |
| `IOCTL_APPEX_GET_GUEST_REGIONS` | `sizeof(APPEX_GUEST_REGION_STATE)` | Validado antes de preencher output |
| `IOCTL_APPEX_VMLAUNCH_TEST` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Validado antes de preencher resultado bloqueado |
| `IOCTL_APPEX_VMLAUNCH_TEST_SAFE` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Validado antes de qualquer runtime |
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Validado antes de qualquer runtime |
| `IOCTL_APPEX_VMCS_DUMP_CONTROLS` | `sizeof(APPEX_VMCS_DUMP_RESULT)` | Validado antes de dump |
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Validado antes de qualquer runtime |
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Validado antes de qualquer runtime |
| `IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Validado antes de qualquer runtime |

IOCTLs sem output continuam com `bytesReturned = 0`.

## Stage0A / Stage0B

Auditoria estatica:

```text
tests/native-backend/vmx_stage0a_no_vmxoff_test.cpp
  -> IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB (0x82F)

tests/native-backend/vmx_stage0b_vmxoff_test.cpp
  -> IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB (0x830)
```

Status no driver:

- Stage0A retorna `STATUS_NOT_SUPPORTED`.
- Stage0B retorna `STATUS_NOT_SUPPORTED`.
- Ambos retornam `bytes=0`.
- Nenhum dos dois foi executado como runtime nesta fase.

O dump antigo mostra `PROCESS_NAME: vmx_stage0b_vm`, entao a evidencia bruta segue indicando Stage0B no crash de `062226-9078-01.dmp`, mesmo quando o contexto operacional mencionava Stage0A.

## Symbol mapping

Build configurado para gerar:

```text
driver/appexhyper/build/appexhyper.pdb
driver/appexhyper/build/appexhyper.map
C:\APPEXTest\appexhyper.pdb
C:\APPEXTest\appexhyper.map
C:\APPEXTest\symbols\appexhyper.pdb
C:\APPEXTest\symbols\appexhyper.map
```

PE timestamp do build implantado:

```text
6A398327 time date stamp Mon Jun 22 15:47:03 2026
Image base: 0x140000000
SizeOfImage: 0x18000
```

MAP relevante do build atual:

```text
AppexCompleteDeviceControl 0000000140001870
AppexDeviceControl         0000000140001bd0
AppexGetBufferedOutput     0000000140003020
IofCompleteRequest         000000014000cd40
__imp_IofCompleteRequest   000000014000f060
```

Observacao importante:

- O dump antigo nao deve ser remapeado usando o MAP novo, porque o binario mudou.
- No build atual, o offset `appexhyper+0x234e` cairia em `AppexDeviceControl+0x77e`, mas isso serve apenas para validar que os simbolos novos permitem resolucao futura.
- Para o dump antigo, a conclusao permanece: `appexhyper+0x234e` foi inferido como caminho de `AppexDeviceControl` apos/ao redor da completion, mas sem PDB/SYS exato nao ha instrucao byte-exata confiavel.

## Build / sign / deploy

Build:

```text
build_driver.bat
Resultado: sucesso
Warnings: 0 observados na saida
Errors: 0
```

Assinatura:

```text
Certificado: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
signtool sign: sucesso
signtool verify /pa /v: sucesso
Observacao: arquivo nao timestamped por TSA externo
```

Driver implantado:

```text
C:\APPEXTest\appexhyper.sys
SHA256: 49DE608277F98EC76968831C1A73FC904F9774122E1F2252CCA87FB6999386A5
LastWriteTime: 2026-06-22 15:47:56
Size: 80776 bytes
```

## Teste no-launch executado

Teste:

```text
build\native-backend\ioctl_buffer_audit_test.exe
```

Log:

```text
C:\APPEXTest\logs\ioctl_buffer_audit_4_6b_20260622_154810.log
```

Resultado:

```text
=== IOCTL BUFFER AUDIT PASS ===
TestExitCode=0
```

Trecho principal:

```text
[SUCCESS] GET_VERSION                        ok=TRUE err=0 bytes=136 outLen=136
[SUCCESS] GET_CAPABILITIES                   ok=TRUE err=0 bytes=132 outLen=132
[SUCCESS] STAGE0_READ_BREADCRUMBS            ok=TRUE err=0 bytes=64 outLen=64
[FAILURE] GET_VERSION                        ok=FALSE err=122 bytes=0 outLen=1
[FAILURE] STAGE0_READ_BREADCRUMBS            ok=FALSE err=122 bytes=0 outLen=1
[FAILURE] STAGE0_READ_BREADCRUMBS            ok=FALSE err=122 bytes=0 outLen=0
[FAILURE] INVALID_IOCTL                      ok=FALSE err=1 bytes=0 outLen=1
[FAILURE] INVALID_IOCTL                      ok=FALSE err=1 bytes=0 outLen=0
[SUCCESS] VMLAUNCH_TEST_BLOCKED              ok=TRUE err=0 bytes=424 outLen=424
[FAILURE] STAGE0A_DISABLED                   ok=FALSE err=50 bytes=0 outLen=424
[FAILURE] STAGE0B_DISABLED                   ok=FALSE err=50 bytes=0 outLen=424
[FAILURE] VMLAUNCH_TEST_SAFE_SMALL_ONLY      ok=FALSE err=122 bytes=0 outLen=1
[FAILURE] VMLAUNCH_TEST_SAFE_SMALL_ONLY      ok=FALSE err=122 bytes=0 outLen=0
[FAILURE] STAGE0_SMALL_ONLY                  ok=FALSE err=122 bytes=0 outLen=1
[FAILURE] STAGE0_SMALL_ONLY                  ok=FALSE err=122 bytes=0 outLen=0
[FAILURE] STAGE0C_SMALL_ONLY                 ok=FALSE err=122 bytes=0 outLen=1
[FAILURE] STAGE1_SMALL_ONLY                  ok=FALSE err=122 bytes=0 outLen=1
[FAILURE] STAGE2_SMALL_ONLY                  ok=FALSE err=122 bytes=0 outLen=1
```

## Status final do servico

```text
APPEXHyper: STOPPED
StartType: DEMAND_START
BinaryPath: \??\C:\APPEXTest\appexhyper.sys
```

## Arquivos alterados

- `driver/appexhyper/driver.c`
- `driver/appexhyper/build_driver.bat`
- `docs/FASE_4_6B_IOCTL_DISPATCH_HARDENING_SYMBOL_MAPPING.md`

## Confirmacao de seguranca

- Nenhum Stage0 foi executado.
- Nenhum Stage0A foi executado.
- Nenhum Stage0B foi executado.
- Nenhum Stage1 foi executado.
- Nenhum Stage2 foi executado.
- Nenhum SAFE antigo foi executado.
- Nenhum Test17 foi executado.
- Nenhum `VMLAUNCH` foi executado.
- Nenhum `VMRESUME` foi executado.
- O unico runtime foi o teste no-launch de buffer/IOCTL.

## PASS/FAIL

Resultado da fase: PASS.

Proximo passo seguro:

- Fase 4.6C: extrair a tabela de contratos de IOCTL para um modulo dedicado ou iniciar `APPEX_VCPU` per-CPU sem runtime.
- Continuar rodando apenas `ioctl_buffer_audit_test.exe` ate a camada de dispatch estar totalmente isolada.
