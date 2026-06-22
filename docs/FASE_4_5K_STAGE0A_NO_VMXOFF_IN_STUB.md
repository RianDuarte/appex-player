# Fase 4.5K - Stage0A sem VMXOFF no stub

Data: 2026-06-22

## Motivo

`HOST_STATE_AUDIT_NO_LAUNCH` passou. `GUEST_CODE_EXEC_AUDIT_NO_LAUNCH` passou. O guest code Stage0 esta na `.text` do driver como `CPUID; HLT; JMP`, e os breadcrumbs Stage0 estao disponiveis.

Antes de rodar Stage0 novamente, ainda havia quatro pontos possiveis de congelamento:

```text
1. VMEXIT nao chega no stub.
2. VMEXIT chega no stub, mas VMXOFF congela.
3. Retorno pelo trampoline congela.
4. C pos-retorno congela.
```

Stage0A existe para isolar especificamente o `VMXOFF` dentro do stub.

## Diferenca entre Stage0 e Stage0A

Stage0 antigo:

```text
CPUID -> VMEXIT -> AppexVmexitStage0StubAsm -> VMXOFF no stub -> trampoline -> C
```

Stage0A:

```text
CPUID -> VMEXIT -> AppexVmexitStage0ANoVmxoffStubAsm -> trampoline -> C -> VMXOFF em C
```

O objetivo e descobrir se o freeze ocorre antes de chegar no stub, dentro do `VMXOFF` do stub, no trampoline, ou ja no retorno ao C.

## Novo IOCTL

```c
#define IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82F, METHOD_BUFFERED, FILE_ANY_ACCESS)
```

Esse IOCTL e separado para nao confundir Stage0 antigo com Stage0A.

## Novo breadcrumb

```c
#define BC_STAGE0_VMXOFF_SKIPPED 0xB000000A
```

Sequencia esperada em Stage0A PASS:

```text
BC_STAGE0_BEFORE_VMLAUNCH
BC_STAGE0_AFTER_VMEXIT_STUB
BC_STAGE0_VMXOFF_SKIPPED
BC_STAGE0_AFTER_TRAMPOLINE
BC_STAGE0_RETURN_TO_C
```

## Stub Stage0A

```asm
AppexVmexitStage0ANoVmxoffStubAsm PROC
    mov rax, 0B0000006h
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    mov rax, 0E1000001h
    mov QWORD PTR [g_SafeStageMarker], rax

    mov rax, 0B000000Ah
    mov QWORD PTR [g_Stage0Breadcrumb], rax

    mov rsp, QWORD PTR [g_VmlaunchOrigRsp]
    jmp QWORD PTR [g_VmlaunchContRip]
AppexVmexitStage0ANoVmxoffStubAsm ENDP
```

O stub Stage0A nao executa:

```text
VMXOFF
VMREAD
call C
DbgPrint
VMRESUME
```

## Escolha do modo em C

Stage0 e Stage0A compartilham a funcao comum:

```c
AppexVmLaunchStage0ModeTest(DevExt,
                            Result,
                            (UINT64)AppexVmexitStage0ANoVmxoffStubAsm,
                            TRUE,
                            "STAGE0A_NO_VMXOFF");
```

O Stage0 antigo continua usando:

```c
AppexVmLaunchStage0ModeTest(DevExt,
                            Result,
                            (UINT64)AppexVmexitStage0StubAsm,
                            FALSE,
                            "STAGE0_CPUID");
```

## VMXOFF movido para C

Quando Stage0A retorna com `VmlaunchStatus == 0`, o C executa:

```c
UINT64 vmxoffStatus = AppexAsmVmxOffStatus();
g_Stage0VmxoffStatus = vmxoffStatus;
g_SafeStageVmxoffStatus = vmxoffStatus;
__writecr4(__readcr4() & ~CR4_VMXE);
```

Depois disso o fluxo marca:

```c
g_Stage0Breadcrumb = BC_STAGE0_RETURN_TO_C;
```

## Teste user-mode

Novo teste:

```text
build\native-backend\vmx_stage0a_no_vmxoff_test.exe
```

Ele prepara VMX/VMCS como o Stage0 precisa, mas o unico IOCTL de launch chamado e:

```text
IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB
```

## Arquivos alterados

| Arquivo | Alteracao |
|---------|-----------|
| `driver/appexhyper/inc/appexhyper.h` | Novo IOCTL Stage0A, novo breadcrumb `BC_STAGE0_VMXOFF_SKIPPED`, prototipo do stub Stage0A. |
| `driver/appexhyper/vmx_helpers.asm` | Novo stub `AppexVmexitStage0ANoVmxoffStubAsm`. |
| `driver/appexhyper/driver.c` | Funcao comum Stage0/Stage0A, wrappers separados, VMXOFF em C para Stage0A. |
| `tests/native-backend/vmx_stage0a_no_vmxoff_test.cpp` | Novo teste user-mode Stage0A. |
| `tests/native-backend/vmx_stage0_test.cpp` | Reconhece o novo breadcrumb em logs. |
| `tests/native-backend/stage0_breadcrumb_read_test.cpp` | Reconhece o novo breadcrumb em logs. |
| `docs/FASE_4_5K_STAGE0A_NO_VMXOFF_IN_STUB.md` | Este documento. |

## Build, assinatura e deploy

```text
Driver build: OK
Driver build errors: 0
Driver build warnings: 0
Test build: OK
Testes compilados:
  build\native-backend\vmx_stage0_test.exe
  build\native-backend\vmx_stage0a_no_vmxoff_test.exe
  build\native-backend\stage0_breadcrumb_read_test.exe
Assinatura: valida
Certificado: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
signtool verify /pa /v: OK
Deploy: C:\APPEXTest\appexhyper.sys
Tamanho implantado: 67976 bytes
SHA256 final implantado: 70E833B7741B9B1B98C2693A978186A2F5C2517751B805B943D502D4446836A7
APPEXHyper status final: STOPPED
Start type: DEMAND_START
Binary path: \??\C:\APPEXTest\appexhyper.sys
Runtime Stage0/Stage0A/SAFE/Test17/Stage1: NAO EXECUTADO
VMLAUNCH/VMRESUME nesta fase: NAO EXECUTADO
```

## Proximo passo

Depois de autorizacao explicita, rodar `vmx_stage0a_no_vmxoff_test.exe` uma unica vez, parar `APPEXHyper` imediatamente e ler os breadcrumbs finais.
