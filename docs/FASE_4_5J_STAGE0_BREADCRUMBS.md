# Fase 4.5J - Stage0 breadcrumbs persistentes

Data: 2026-06-22

## Motivo

`HOST_STATE_AUDIT_NO_LAUNCH` passou e `GUEST_CODE_EXEC_AUDIT_NO_LAUNCH` passou. O guest code Stage0 agora vem da `.text` do driver e os primeiros bytes sao `CPUID; HLT; JMP`. O bitmap diagnostico de excecoes inclui #PF.

Ainda assim, antes de rodar Stage0 novamente, faltava uma forma simples de saber o ultimo ponto atingido caso o sistema congele ou reinicie sem minidump. Esta fase adiciona breadcrumbs globais escritos pelo C, pelo stub de VMEXIT e pelo trampoline ASM.

## Globals

```c
volatile UINT64 g_Stage0Breadcrumb;
volatile UINT64 g_Stage0LastCpu;
volatile UINT64 g_Stage0LaunchStatus;
volatile UINT64 g_Stage0VmxoffStatus;
volatile UINT64 g_Stage0HostRip;
volatile UINT64 g_Stage0HostRsp;
volatile UINT64 g_Stage0GuestRip;
volatile UINT64 g_Stage0GuestRsp;
```

## Valores

```c
#define BC_STAGE0_BEGIN              0xB0000001
#define BC_STAGE0_VMCS_READY         0xB0000002
#define BC_STAGE0_HOST_READY         0xB0000003
#define BC_STAGE0_GUEST_READY        0xB0000004
#define BC_STAGE0_BEFORE_VMLAUNCH    0xB0000005
#define BC_STAGE0_AFTER_VMEXIT_STUB  0xB0000006
#define BC_STAGE0_AFTER_VMXOFF       0xB0000007
#define BC_STAGE0_AFTER_TRAMPOLINE   0xB0000008
#define BC_STAGE0_RETURN_TO_C        0xB0000009
#define BC_STAGE0_FAIL_BEFORE_ENTRY  0xB00000F1
```

## Interpretacao

```text
0xB0000001 BEGIN:
  O IOCTL Stage0 entrou no fluxo e escolheu a CPU alvo.

0xB0000002 VMCS_READY:
  A CPU alvo ja tinha VMXON + VMCS loaded no fluxo Stage0.

0xB0000003 HOST_READY:
  HOST_RIP/HOST_RSP foram escritos/lidos para o stub Stage0.

0xB0000004 GUEST_READY:
  GUEST_RIP/GUEST_RSP foram lidos antes do launch.

0xB0000005 BEFORE_VMLAUNCH:
  Ultimo ponto C antes de chamar AppexVmlaunchSafeEnterAsm.

0xB0000006 AFTER_VMEXIT_STUB:
  O processador chegou ao HOST_RIP do Stage0 apos VMEXIT.

0xB0000007 AFTER_VMXOFF:
  O stub executou VMXOFF e salvou o status.

0xB0000008 AFTER_TRAMPOLINE:
  O jmp para AppexVmlaunchSafeAfterVmexit funcionou.

0xB0000009 RETURN_TO_C:
  O trampoline retornou para o C apos o VMEXIT.

0xB00000F1 FAIL_BEFORE_ENTRY:
  O fluxo abortou antes de tentar VMLAUNCH.
```

Se o sistema congelar com `BEFORE_VMLAUNCH`, o problema provavelmente ocorreu durante guest entry, guest execution, VMEXIT delivery ou HOST_RIP. Se chegar em `AFTER_VMEXIT_STUB`, o VMEXIT atingiu o stub. Se chegar em `AFTER_VMXOFF`, o stub conseguiu executar `VMXOFF`. Se chegar em `RETURN_TO_C`, o caminho destrutivo voltou ao C.

## IOCTL seguro de leitura

```c
#define IOCTL_APPEX_STAGE0_READ_BREADCRUMBS \
    CTL_CODE(FILE_DEVICE_UNKNOWN, 0x82E, METHOD_BUFFERED, FILE_ANY_ACCESS)

typedef struct _APPEX_STAGE0_BREADCRUMBS {
    UINT64 Breadcrumb;
    UINT64 LastCpu;
    UINT64 LaunchStatus;
    UINT64 VmxoffStatus;
    UINT64 HostRip;
    UINT64 HostRsp;
    UINT64 GuestRip;
    UINT64 GuestRsp;
} APPEX_STAGE0_BREADCRUMBS;
```

Esse IOCTL apenas copia os globals atuais. Ele nao faz `VMXON`, nao carrega VMCS, nao executa `VMLAUNCH` e nao executa `VMRESUME`.

## Pontos instrumentados

Fluxo C antes do launch:

```text
BEGIN -> VMCS_READY -> HOST_READY -> GUEST_READY -> BEFORE_VMLAUNCH
```

Stub Stage0:

```asm
mov rax, 0B0000006h
mov QWORD PTR [g_Stage0Breadcrumb], rax
...
vmxoff
...
mov QWORD PTR [g_Stage0VmxoffStatus], rax
mov rcx, 0B0000007h
mov QWORD PTR [g_Stage0Breadcrumb], rcx
```

Trampoline:

```asm
AppexVmlaunchSafeAfterVmexit:
    mov rax, 0B0000008h
    mov QWORD PTR [g_Stage0Breadcrumb], rax
    xor eax, eax
```

Retorno ao C:

```c
g_Stage0LaunchStatus = st;
g_Stage0Breadcrumb = BC_STAGE0_RETURN_TO_C;
```

## Testes

`vmx_stage0_test.exe` foi atualizado para ler breadcrumbs antes de Stage0 e depois de Stage0, se retornar.

Novo teste seguro:

```text
build\native-backend\stage0_breadcrumb_read_test.exe
```

Esse teste apenas chama `IOCTL_APPEX_STAGE0_READ_BREADCRUMBS`.

## Arquivos alterados

| Arquivo | Alteracao |
|---------|-----------|
| `driver/appexhyper/inc/appexhyper.h` | Novo IOCTL, struct e constantes de breadcrumbs; snapshot no resultado Stage0. |
| `driver/appexhyper/driver.c` | Globals, helper de copia, IOCTL de leitura, marcadores no fluxo Stage0 C. |
| `driver/appexhyper/vmx_helpers.asm` | Breadcrumbs no stub Stage0 e no trampoline. |
| `tests/native-backend/vmx_stage0_test.cpp` | Leitura e impressao de breadcrumbs antes/depois do Stage0. |
| `tests/native-backend/stage0_breadcrumb_read_test.cpp` | Leitor isolado, sem Stage0. |
| `docs/FASE_4_5J_STAGE0_BREADCRUMBS.md` | Este documento. |

## Build, assinatura e deploy

```text
Driver build: OK
Driver build errors: 0
Driver build warnings: 0
Test build: OK
Testes compilados:
  build\native-backend\vmx_stage0_test.exe
  build\native-backend\stage0_breadcrumb_read_test.exe
Assinatura: valida
Certificado: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
signtool verify /pa /v: OK
Deploy: C:\APPEXTest\appexhyper.sys
Tamanho implantado: 67976 bytes
SHA256 final implantado: 972E965D281D17EFBD1BC051C66129A5F31CE044CC29216BC0B8FEB01AFA1E03
APPEXHyper status final: STOPPED
Start type: DEMAND_START
Binary path: \??\C:\APPEXTest\appexhyper.sys
Stage0 runtime: NAO EXECUTADO
SAFE antigo/Test17/Stage1: NAO EXECUTADO
VMLAUNCH/VMRESUME nesta fase: NAO EXECUTADO
```

## Resultado do teste seguro de leitura

Execucao autorizada em 2026-06-22:

```text
Teste executado: build\native-backend\stage0_breadcrumb_read_test.exe
Log salvo em: logs\stage0_breadcrumb_read_20260622_025624.log
Exit code: 0
IOCTL returned: TRUE
GetLastError: 0
Bytes returned: 64
Resultado: PASS
```

Valores retornados:

```text
Breadcrumb:   0x0000000000000000 (UNKNOWN/inicial)
LastCpu:      0x00000000FFFFFFFF
LaunchStatus: 0x00000000FFFFFFFF
VmxoffStatus: 0x00000000FFFFFFFF
HostRip:      0x0000000000000000
HostRsp:      0x0000000000000000
GuestRip:     0x0000000000000000
GuestRsp:     0x0000000000000000
```

Interpretacao:

```text
O driver foi carregado, mas Stage0 ainda nao foi executado nesta instancia.
Os valores 0/0xFFFFFFFF sao o estado inicial esperado dos globals.
```

Confirmacao operacional:

```text
Stage0: NAO EXECUTADO
SAFE antigo: NAO EXECUTADO
Test17 antigo: NAO EXECUTADO
Stage1: NAO EXECUTADO
VMLAUNCH: NAO EXECUTADO
VMRESUME: NAO EXECUTADO
APPEXHyper status final: STOPPED
```
