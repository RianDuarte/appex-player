# Fase 4.5I - GUEST_CODE_EXEC_AUDIT_NO_LAUNCH

Data: 2026-06-22

## Contexto

O `HOST_STATE_AUDIT_NO_LAUNCH` passou. O Stage0 CPUID ainda havia congelado antes dessa fase, mesmo com guest code inicial:

```text
0F A2
```

Como `CPUID` em VMX non-root deve gerar VMEXIT, a nova hipotese principal deixou de ser HOST STATE invalido e passou a ser instruction fetch em pagina NX.

## Hipotese tecnica

O guest usa `Guest CR3 == Host CR3`. O guest code antigo era copiado para pool:

```c
codeAlloc = ExAllocatePool2(POOL_FLAG_NON_PAGED, APPEX_GUEST_CODE_SIZE, 'DCOG');
RtlZeroMemory(codeAlloc, APPEX_GUEST_CODE_SIZE);
*(volatile UCHAR*)codeAlloc = 0x0F;
*((volatile UCHAR*)codeAlloc + 1) = 0xA2;
*((volatile UCHAR*)codeAlloc + 2) = 0xF4;
```

Esse caminho foi tratado como `NonPagedPoolNx` para a analise desta fase. Com `Guest CR3 == Host CR3`, executar instrucoes nessa pagina pode gerar #PF por NX durante instruction fetch. Sem interceptacao/handling de excecao suficientemente maduro, isso pode explicar freeze ou reboot sem minidump.

## Decisao tecnica

O guest code de Stage0 deixou de vir de pool e agora aponta para um stub ASM dentro da `.text` executavel do driver:

```asm
AppexGuestCpuidCodeAsm PROC
    cpuid
    hlt
@@:
    jmp @B
AppexGuestCpuidCodeAsm ENDP
```

O primeiro exit esperado continua sendo `CPUID`. `HLT` e `jmp $` existem somente como fallback diagnostico se `CPUID` nao sair como esperado.

O RIP de guest passa a ser:

```c
GuestRIP = (UINT64)AppexGuestCpuidCodeAsm;
```

## Novo IOCTL

```c
#define IOCTL_APPEX_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82D, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

Struct de retorno:

```c
typedef struct _APPEX_GUEST_CODE_EXEC_AUDIT {
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    UINT32  TargetProcessor;
    UINT32  CurrentSource;
    UINT32  PreviousSource;
    UINT32  IsCurrentPoolNx;
    UINT32  IsCurrentDriverText;
    UINT32  IsExecutableForHostCr3;

    UINT64  CurrentGuestCodeVa;
    UINT64  CurrentGuestCodePa;
    UINT64  CurrentGuestCodeSize;
    UINT64  CurrentGuestCodeAlignment;
    UINT64  CurrentGuestCodeBytes;

    UINT64  PreviousPoolCodeVa;
    UINT64  PreviousPoolCodePa;
    UINT64  PreviousPoolCodeSize;
    UINT64  PreviousPoolCodeAlignment;
    UINT64  PreviousPoolCodeBytes;

    UINT64  DriverTextStubVa;
    UINT64  DriverTextStubPa;
    UINT64  DriverTextStubBytes;
    UINT64  DriverImageBase;
    UINT64  DriverImageSize;
    UINT32  StubInsideDriverImage;

    UINT64  ExceptionBitmap;
    UINT64  GuestCr3EqualsHostCr3Risk;
} APPEX_GUEST_CODE_EXEC_AUDIT;
```

O IOCTL nao executa `VMXON`, nao carrega VMCS, nao chama `VMLAUNCH` e nao chama `VMRESUME`. Ele apenas reporta a fonte atual do guest code, o metodo anterior, VA/PA do stub `.text`, bytes do stub, range da imagem do driver e bitmap diagnostico de excecoes.

## Protecao contra pool NX

Antes de futuros `VMLAUNCH`, o driver aborta se o guest code ativo ainda vier de pool NX:

```c
if (DevExt->VmxState[TargetProc].GuestCodeSource == APPEX_GUEST_CODE_SOURCE_POOL_NX) {
    Result->DriverStatus = STATUS_NOT_SUPPORTED;
    Result->VmlaunchStatus = 1;
    DbgPrint("APPEX: %s abort: guest code in NonPagedPoolNx is not executable with host CR3\n",
             PathName);
    return FALSE;
}
```

## Exception bitmap diagnostico

Para os proximos testes destrutivos, o setup de controles escreve `VMCS_EXCEPTION_BITMAP` com os vetores:

```text
#DE 0, #DB 1, #BP 3, #OF 4, #BR 5, #UD 6, #DF 8,
#TS 10, #NP 11, #SS 12, #GP 13, #PF 14, #AC 17, #MC 18
```

Valor configurado:

```text
APPEX_DIAG_EXCEPTION_BITMAP = 0x67D7B
```

O bit principal para esta hipotese e `#PF`, vetor 14.

## Arquivos alterados

| Arquivo | Alteracao |
|---------|-----------|
| `driver/appexhyper/vmx_helpers.asm` | Novo stub `AppexGuestCpuidCodeAsm` em `.text`: `cpuid; hlt; jmp $`. |
| `driver/appexhyper/inc/appexhyper.h` | Novo IOCTL `IOCTL_APPEX_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH`, struct `APPEX_GUEST_CODE_EXEC_AUDIT`, fontes de guest code. |
| `driver/appexhyper/driver.c` | Guest code agora vem de `.text`, auditoria sem launch, protecao contra pool NX, exception bitmap diagnostico, cleanup sem liberar simbolo `.text`. |
| `tests/native-backend/guest_code_exec_audit_test.cpp` | Teste user-mode dedicado ao IOCTL novo. Criado e compilado, nao executado nesta fase. |
| `docs/FASE_4_5I_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH.md` | Este documento. |

## Build, assinatura e deploy

```text
Driver build: OK
Driver build errors: 0
Driver build warnings: 0
Test build: OK
Testes compilados:
  build\native-backend\guest_code_exec_audit_test.exe
  build\native-backend\host_state_audit_test.exe
Assinatura: valida
Certificado: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
signtool verify /pa /v: OK
Deploy: C:\APPEXTest\appexhyper.sys
Tamanho implantado: 66952 bytes
SHA256 final implantado: 18E1517B41820700BC164AB1D9FDEE1D25DFC9CE9BE14F14D9BD29DA76710660
APPEXHyper status final: STOPPED
Start type: DEMAND_START
Binary path: \??\C:\APPEXTest\appexhyper.sys
Runtime Stage0/SAFE/Test17/Stage1: NAO EXECUTADO
VMLAUNCH/VMRESUME: NAO EXECUTADO
```

## Status da fase

Nenhum runtime destrutivo foi executado nesta fase. O driver foi buildado, assinado, implantado e deixado com `APPEXHyper` parado. A proxima execucao autorizada deve usar somente `guest_code_exec_audit_test.exe` se a intencao for auditar o IOCTL novo sem entrar no guest.

## Resultado da auditoria runtime

Execucao autorizada em 2026-06-22:

```text
Teste executado: build\native-backend\guest_code_exec_audit_test.exe
Log salvo em: logs\guest_code_exec_audit_20260622_024700.log
Exit code: 0
IOCTL returned: TRUE
DriverStatus: 0x00000000
GetLastError: 0
Bytes returned: 184
TargetProcessor: 4
Resultado: PASS
```

Valores criticos retornados:

```text
GuestCodeSource: DRIVER_TEXT (2)
PreviousSource: POOL_NX (1)
GuestCodeVA: 0xFFFFF8068278A2B0
GuestCodePA: 0x000000033481F2B0
GuestCodeSize: 0x10
GuestCodeAlignment: 0x0
GuestCodeBytes: 0x01010FFEEBF4A20F
Primeiros bytes: 0F A2 F4
DriverTextStubVA: 0xFFFFF8068278A2B0
DriverTextStubPA: 0x000000033481F2B0
DriverImageBase: 0xFFFFF80682780000
DriverImageSize: 0x15000
ExceptionBitmap: 0x67D7B
```

PASS/FAIL por campo:

```text
IOCTL retorna sucesso: PASS
Guest code source = driver .text: PASS
Primeiros bytes = 0F A2 F4: PASS
VA dentro da imagem do driver: PASS
PA traduzido valido: PASS
Guest code nao e pool NX: PASS
Executavel com Host CR3: PASS
Exception bitmap contem #PF vector 14: PASS
Nenhum VMLAUNCH/VMRESUME executado: PASS
Servico parou normalmente: PASS
```

Estado final do servico:

```text
APPEXHyper: STOPPED
Start type: DEMAND_START
Binary path: \??\C:\APPEXTest\appexhyper.sys
```

Confirmacao operacional:

```text
Stage0: NAO EXECUTADO
SAFE antigo: NAO EXECUTADO
Test 17 antigo: NAO EXECUTADO
Stage1: NAO EXECUTADO
VMLAUNCH: NAO EXECUTADO
VMRESUME: NAO EXECUTADO
```

Proximo passo recomendado:

```text
Preparar a proxima execucao Stage0 CPUID usando GuestRIP em AppexGuestCpuidCodeAsm (.text),
mantendo ExceptionBitmap com #PF e preservando o criterio de uma unica execucao autorizada.
Antes disso, revisar se o handler de VMEXIT Stage0 ainda consegue retornar sem depender de
VMREAD no proprio Stage0.
```
