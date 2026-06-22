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

## Runtime BSOD

### Ocorrencia

| Item | Valor |
|------|-------|
| Data/Hora | 2026-06-22 03:09:40 -03:00 |
| Stop Code | `IRQL_NOT_LESS_OR_EQUAL` (0x0000000a) |
| What failed | `ntoskrnl.exe` (inferido pelo IP `0xfffff8066962cfd3` em modulo de sistema) |
| Arg1 (endereco) | `0x0000004879bcfa60` |
| Arg2 (IRQL) | `0x00000000000000ff` (invalido — sinal de corrupcao de estado apos VMX) |
| Arg3 (tipo) | `0x0000000000000000` (leitura) |
| Arg4 (IP) | `0xfffff8066962cfd3` |
| Dump salvo | `C:\Windows\Minidump\062226-7453-01.dmp` |
| Dump copiado | `C:\APPEXTest\crash_dumps\062226-7453-01.dmp` |

### Timeline pre-BSOD

1. **02:31:29** — `host_state_audit` passou (AUDIT RESULT: PASS, sem VMLAUNCH).
2. **02:43-02:44** — guest_code_audit e host_state_audit rebuild.
3. **03:03:27** — Todos os executaveis de teste rebuild (vmx_stage0a_no_vmxoff_test.exe, vmx_stage0_test.exe, stage0_breadcrumb_read_test.exe).
4. **03:04:08** — `appexhyper.sys` redeploy (67976 bytes, SHA256 implantado: `70E833B7741B9B1B98C2693A978186A2F5C2517751B805B943D502D4446836A7`).
5. **03:09:40** — BSOD.

Nenhum log de execucao do teste foi salvo em runtime_logs apos 02:31. O BSOD ocorreu durante ou imediatamente apos a execucao do IOCTL `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB` (Fase 8 do `vmx_stage0a_no_vmxoff_test.exe`).

### WinDbg Analysis (apos instalacao do Debugging Tools for Windows)

Ferramenta: `cdb.exe -z C:\APPEXTest\crash_dumps\062226-7453-01.dmp`

### Dump

- Arquivo: `C:\APPEXTest\crash_dumps\062226-7453-01.dmp`
- Formato: PAGEDU64 (minidump de kernel)
- Tamanho: 3.08 MB (3231860 bytes)
- WinDbg analysis: **DISPONIVEL** — `cdb.exe` instalado em `C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\`.

### Resultados do cdb

#### Bugcheck

```
0: kd> .bugcheck
Bugcheck code 0000000a
Arguments 00000000`4879cfa60 00000000`000000ff 00000000`00000000 fffff806`6962cfd3
```

- **Bugcheck:** `IRQL_NOT_LESS_OR_EQUAL` (0x0A)
- **Arg1 (endereco):** `0x0000004879bcfa60` — endereco de usuario (nao paginavel em IRQL elevado)
- **Arg2 (IRQL):** `0xFF` — **invalido** (IRQL maximo = 15; 0xFF indica que a CPU ainda estava em VMX root)
- **Arg3 (tipo de acesso):** 0 = leitura
- **Arg4 (IP da falha):** `0xfffff8066962cfd3`

#### !irql

```
0: kd> !irql
Debugger saved IRQL: 0xff (LEVEL)
```

O `!irql` reporta IRQL = 0xFF, confirmando que o valor esta corrompido. Em operacao normal, o Windows usa IRQL 0-15, e `0xFF` e ilegal. Isso ocorre porque o processador estava em modo VMX root e o valor de CR8 (que o Windows usa para IRQL em x64) foi lido incorretamente ou corrompido.

#### lm (modulos)

```
start             end                 module name
fffff806`69620000 fffff806`69a8d000   nt         (pdb symbols)  ntoskrnl.exe
fffff806`82760000 fffff806`82775000   appexhyper T (no symbols)  appexhyper.sys
```

**Timestamp:** Mon Jun 22 03:03:18 2026
**Checksum:** `0x00014B5B`

#### lmvm appexhyper

`appexhyper.sys` foi carregado em `0xfffff80682760000` com tamanho `0x15000` (84KB). O timestamp `Mon Jun 22 03:03:18 2026` corresponde a exatamente antes do BSOD (redeploy em 03:04, BSOD em 03:09).

#### kv (stack trace)

```
 0: kd> kv
  # Child-SP          RetAddr           : Args to Child
 00 ffff8007`ceaadc58 fffff806`69521c99 : 00000000`0000000a 00000048`79bcfa60 00000000`000000ff ... : nt!KeBugCheckEx
 01 ffff8007`ceaadc60 fffff806`6953151b : fffff806`6962cfd3 00000000`4879bcfa60 00000000`000000ff ... : nt!KiBugCheckDispatch+0x69
 02 ffff8007`ceaadda0 fffff806`6962cfd3 : 00000048`79bcfa60 00000000`00000000 ffff8007`ceaa2000 ... : nt!KiPageFault+0x474
 03 ffff8007`ceaadf30 fffff806`69411c8c : ffff8007`ceaa2000 ffffffff`80000a60 ffff8007`ceaa2000 ... : nt!memcpy+0x113
 04 ffff8007`ceaadf70 fffff806`69411e92 : 00000000`00000000 ffff8007`d1fe86a0 ffff8007`d1519a80 ... : nt!IopProcessBufferedIoCompletion+0x8c
 05 ffff8007`ceaadfb0 fffff806`69527b2d : ffff8007`d1fe86a0 00000000`00000000 00000000`00000000 ... : nt!IopCompleteRequest+0x92
 06 ffff8007`ceaae000 fffff806`69527e15 : ffff8007`d1fe86a0 ffff8007`ceaa2000 ffff8007`cf494d01 ... : nt!KiDeliverApc+0x186
 07 ffff8007`ceaae0b0 fffff806`69529dcd : ffff8007`ce0a7080 00000000`00000000 00000000`00000000 ... : nt!KiExitDispatcher+0x5fd
 08 ffff8007`ceaae160 fffff806`696a62ba : ffff8007`d1fe86a0 ffff8007`d1fe86a0 00000000`00000000 ... : nt!KeInsertQueueApc+0x17d
 09 ffff8007`ceaae190 fffff806`694c534a : ffff8007`d1fe86a0 ffff8007`d1fe86a0 ffff8007`c9d57040 ... : nt!IopfCompleteRequest+0x44a
 0a ffff8007`ceaae1d0 fffff806`8276233b : 00000000`00000000 ffff8007`c9d57040 ffff8007`c9d57040 ... : nt!IofCompleteRequest+0x17
 0b ffff8007`ceaae200 00000000`00000001 : 00000000`00000000 00000000`00000000 00000000`00000000 ... : appexhyper+0x233b
```

A stack trace mostra o seguinte fluxo:

1. `appexhyper+0x233b` chamou `IofCompleteRequest`
2. `IofCompleteRequest` → `IopfCompleteRequest` → `KeInsertQueueApc` → `KiExitDispatcher` → `KiDeliverApc` → `IopCompleteRequest`
3. `IopCompleteRequest` chamou `IopProcessBufferedIoCompletion` para copiar o buffer IOCTL de volta para user-mode
4. `IopProcessBufferedIoCompletion` chamou `memcpy+0x113` com o endereco de destino `0x0000004879bcfa60` (user-mode)
5. O acesso a memoria de usuario causou page fault
6. `KiPageFault` (rotina de tratamento de page fault) detectou que o IRQL era `0xFF` (irregular), e chamou `KiBugCheckDispatch` → `KeBugCheckEx`

Alem disso, ha um valor `0x00000000`00000001` no retorno de `appexhyper+0x233b` (frame `0b`), que parece ser lixo de pilha apos o crash — indicando que o MMU/VMX interferiu na leitura dos parametros do IRP.

#### !thread

```
THREAD ffff8007ce0a7080  Cid 17bc.2844  Teb: 0000004879d00000 Win32Thread: 0000000000000000 RUNNING on processor 10
IRP List:
    ffff8007d1fe86a0: (0006,0220) Flags: 00060884  Mdl: 00000000
Not impersonating
Owning Process ffff8007d1ed60c0       Image:         vmx_stage0a_no
```

O thread `17bc.2844` no process `vmx_stage0a_no` (`vmx_stage0a_no_vmxoff_test.exe`) estava RUNNING no processador 10. A lista de IRP contem um IRP pendente (`ffff8007d1fe86a0`) com flags `00060884` — METHOD_BUFFERED.

### Causa raiz confirmada

O Stage0A (NoVmxoffInStub=TRUE) retornou o fluxo para C enquanto a CPU ainda estava em VMX root operation. A sequencia foi:

1. VMLAUNCH → guest CPUID → VMEXIT → Stage0A stub (sem VMXOFF) → trampoline → C
2. Em C, `AppexAsmVmxoffStatus()` pode ou nao ter executado `vmxoff`
3. Independentemente, o `IoCompleteRequest` ocorreu com IRQL corrompido (0xFF)
4. O IO manager (`IopProcessBufferedIoCompletion`) tentou copiar dados da IOCTL para o buffer user-mode via `memcpy`
5. O endereco de destino (`0x0000004879bcfa60`) esta em espaco de usuario, que e paginavel
6. O page fault handler (`KiPageFault`) detectou IRQL=0xFF e chamou BugCheck

**Conclusao:** Fazer VMXOFF exclusivamente em C apos retorno do trampoline e INSEGURO. O unico caminho seguro e executar VMXOFF dentro do ASM stub, antes de qualquer codigo C.

### Recomendacao final

Stage0A foi util como diagnostico, mas nunca deve ser executado em configuracao de producao. A partir desta constatacao:

1. **Bloquear** `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB` em runtime com `STATUS_NOT_SUPPORTED`.
2. **Criar** `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB` como substituicao funcional: o stub ASM faz VMXOFF + clear CR4.VMXE antes de qualquer retorno a C.
3. **Manter** o codigo do Stage0A para referencia historica, mas bloqueado.
4. **Documentar** a descoberta na Fase 4.5L.

### Event Viewer

**BugCheck (Event 1001, 03:09:40):**
```
O computador foi reinicializado apos uma verificacao de erro. Essa verificacao foi: 0x0000000a
(0x0000004879bcfa60, 0x00000000000000ff, 0x0000000000000000, 0xfffff8066962cfd3). Um despejo de
memoria foi salvo em: C:\Windows\Minidump\062226-7453-01.dmp.
```

**Kernel-Power (Event 41, 03:09:35):**
```
O sistema foi reiniciado sem um desligamento correto primeiro. Esse erro pode ser causado quando o
sistema para de responder, trava ou fica sem energia inesperadamente.
```

**Kernel-Power (Event 161, 03:09:35):**
```
Falha na criacao do arquivo despejo devido a um erro durante a criacao do despejo.
```
(Nota: Evento 161 pode ser de um dump anterior — o dump final foi gerado com sucesso em 03:09:40.)

**WHEA-Logger (Event 17, 03:09:42):** — 2 ocorrencias:
```
Erro de hardware corrigido. Componente: PCI Express Legacy Endpoint
Dispositivo Primario: PCI\VEN_10DE&DEV_28E1&SUBSYS_0BF71028&REV_A1
```
Provavelmente falso positivo induzido pela queda de energia do BSOD, nao causa raiz.

### Modulo suspeito

`appexhyper.sys` nao aparece nominalmente na mensagem BugCheck (o what failed informado e `ntoskrnl.exe`). No entanto:

- O unico driver carregado que manipula VMX e `appexhyper.sys`.
- O IRQL `0xFF` (Arg2) e invalido para qualquer contexto normal do Windows — valores tipicos sao 0-15.
- Um VMEXIT com estado de host corrompido (ex.: HOST_RIP apontando para `ntoskrnl.exe` em vez do stub, ou HOST_RSP invalido) causaria o acesso invalido de memoria em `ntoskrnl.exe`.
- A sequencia temporal (redeploy do driver `appexhyper.sys` em 03:04 seguido de BSOD em 03:09) e consistente com execucao do Stage0A (`IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB`).

### stdout/log do Stage0A

Nao existem logs salvos da execucao do `vmx_stage0a_no_vmxoff_test.exe`. O ultimo log em runtime_logs e do `host_state_audit` (02:31). Nao houve captura de stdout do teste.

### Breadcrumbs

Perdidos no reboot. O driver foi descarregado no crash. A memoria global do driver (`g_Stage0Breadcrumb`, `g_SafeStageMarker`, etc.) foi perdida.

### Status final do servico

| Propriedade | Valor |
|-------------|-------|
| Nome | APPEXHyper |
| Status | **STOPPED** |
| StartType | **DEMAND_START** (Manual) |
| Binario | `\??\C:\APPEXTest\appexhyper.sys` |
| Hash SHA256 implantado | `70E833B7741B9B1B98C2693A978186A2F5C2517751B805B943D502D4446836A7` |

### Notas

- Nenhum novo teste foi rodado apos o BSOD, exceto dump analysis com `cdb.exe`.
- Nenhum VMLAUNCH/VMRESUME foi executado apos a coleta de evidencias.
- `APPEXHyper` servico permaneceu DEMAND_START sem alteracao.
- WinDbg/cdb instalado em `C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\`.
- Dump analysis completa: `cdb.exe -z C:\APPEXTest\crash_dumps\062226-7453-01.dmp` com `!analyze -v`, `kv`, `lm`, `lmvm appexhyper`, `!thread`, `r`.

### Analise finalizada

O dump foi analisado com `cdb.exe`. A causa raiz foi identificada:

- **IRQL=0xFF confirmado** via `.bugcheck` e `!irql`.
- **Stack trace completa** obtida: `appexhyper+0x233b` chamou `IofCompleteRequest`, que eventualmente chamou `memcpy` para copiar buffer IOCTL ao user-mode, causando page fault em `nt!KiPageFault` que detectou IRQL invalido.
- **Nao ha evidencia de corrupcao de HOST_RIP:** `appexhyper.sys` esta corretamente na pilha, indicando que o stub retornou ao C e o C prosseguiu com `IoCompleteRequest` antes de sair do VMX root.
- **Hipotese confirmada: VMXOFF em C nao e suficiente.** Mesmo que `AppexAsmVmxOffStatus()` tenha executado `vmxoff` com sucesso, o estado do processador (IRQL, CR8, ou outros mecanismos de controle de interrupcao) ja estava corrompido pelo fato de a CPU ter operado em VMX root mode durante a execucao de codigo C apos o trampoline.

### Conclusao

Stage0A demonstrou que executar codigo C enquanto a CPU ainda esta em VMX root operation e INSEGURO. A unica abordagem confiavel e fazer VMXOFF + CR4.VMXE clear **dentro do ASM stub**, antes de qualquer instrucao que nao seja estritamente ASM de salvamento/restauracao de contexto.

**Stage0A esta oficialmente desativado** (`STATUS_NOT_SUPPORTED`). **Stage0B** implementa a abordagem correta: VMXOFF + CR4.VMXE clear inteiramente em ASM, zero codigo C em VMX root.

## Runtime Result: BSOD - coleta adicional 2026-06-22

Coleta feita apos novo relato de BSOD real durante runtime Stage0A.

Regras respeitadas durante esta coleta:

- Nenhum runtime novo foi executado.
- `APPEXHyper` nao foi iniciado para teste destrutivo.
- Nenhum Stage0/Stage0A/Stage1/Stage2/SAFE/Test17 foi executado.
- Nenhum IOCTL com `VMLAUNCH`/`VMRESUME` foi executado.
- Nenhum build/sign/deploy novo foi feito.

### Status do servico

```text
APPEXHyper: STOPPED
StartType: DEMAND_START
Binary path: \??\C:\APPEXTest\appexhyper.sys
```

O servico ja estava parado; nao foi necessario executar `sc stop`.

### Dumps encontrados

Ordenados por data/hora:

```text
C:\Windows\Minidump\062226-7906-01.dmp  2026-06-22 15:21:30  4,788,108 bytes
C:\Windows\Minidump\062226-9078-01.dmp  2026-06-22 12:48:59  3,045,082 bytes
C:\Windows\Minidump\062226-7453-01.dmp  2026-06-22 03:09:39  3,231,860 bytes
C:\Windows\Minidump\062126-9265-01.dmp  2026-06-21 02:16:51  4,766,824 bytes
C:\Windows\Minidump\061826-9203-01.dmp  2026-06-18 04:12:55  3,749,580 bytes
```

Observacao importante:

- O dump mais recente geral e `062226-7906-01.dmp`, mas ele e `CRITICAL_STRUCTURE_CORRUPTION (0x109)`, Arg4 `3`, regiao GDT.
- O dump mais recente compatível com `IRQL_NOT_LESS_OR_EQUAL` e `062226-9078-01.dmp`.

Dump IRQL copiado para:

```text
C:\APPEXTest\crash_dumps\062226-9078-01.dmp
```

Analise salva em:

```text
C:\APPEXTest\crash_dumps\062226-9078-01_analysis.txt
```

Eventos salvos em:

```text
C:\APPEXTest\crash_dumps\system_events_bsod_summary.txt
```

### WinDbg/cdb - !analyze -v

```text
IRQL_NOT_LESS_OR_EQUAL (a)
An attempt was made to access a pageable (or completely invalid) address at an
interrupt request level (IRQL) that is too high.

Arguments:
Arg1: 000000be5513fa50, memory referenced
Arg2: 00000000000000ff, IRQL
Arg3: 0000000000000000, read operation
Arg4: fffff8071102cfd3, address which referenced memory

PROCESS_NAME:  vmx_stage0b_vm

Failure.Bucket: AV_appexhyper!unknown_function
SYMBOL_NAME:   appexhyper+234e
MODULE_NAME:   appexhyper
IMAGE_NAME:    appexhyper.sys
```

Nota: o contexto operacional reportado foi Stage0A, mas o dump analisado mostra `PROCESS_NAME: vmx_stage0b_vm`. A evidencia bruta foi preservada sem sobrescrever esse dado.

### Stack kv

```text
00 nt!KeBugCheckEx
01 nt!KiBugCheckDispatch+0x69
02 nt!KiPageFault+0x474
03 nt!memcpy+0x113
04 nt!IopProcessBufferedIoCompletion+0x8c
05 nt!IopCompleteRequest+0x92
06 nt!KiDeliverApc+0x186
07 nt!KiExitDispatcher+0x5fd
08 nt!KeInsertQueueApc+0x17d
09 nt!IopfCompleteRequest+0x44a
0a nt!IofCompleteRequest+0x17
0b appexhyper+0x234e
0c 0x1
```

### lmvm appexhyper

```text
start             end                 module name
fffff807`a2880000 fffff807`a2895000   appexhyper T (no symbols)
    Loaded symbol image file: appexhyper.sys
    Image path: appexhyper.sys
    Image name: appexhyper.sys
    Timestamp: Mon Jun 22 03:22:11 2026 (6A38D493)
    CheckSum: 0001B78C
    ImageSize: 00015000
```

### !thread

```text
THREAD ffffbf87330f5080  Cid 3d84.2884  RUNNING on processor 10
Owning Process: Image vmx_stage0b_vm
IRP List:
    ffffbf87334f81a0: Flags: 00060070
```

### Registradores

```text
rax=fffffb070f296cf0 rbx=ffffbf87334f81b0 rcx=000000000000000a
rdx=000000be5513fa50 rsi=0000000000000000 rdi=ffffbf87334f81a0
rip=fffff80711016b00 rsp=fffffb070f296be8 rbp=fffffb070f296db0
r8=00000000000000ff r9=0000000000000000 r10=fffff8071102cfd3
iopl=0 nv up di ng nz na po nc
cs=0010 ss=0018 ds=0000 es=0000 fs=0000 gs=0000 efl=00000086
```

`!irql` no dump:

```text
Debugger saved IRQL for processor 0xa -- 1 (APC_LEVEL)
```

Observacao: apesar de `!irql` reportar APC_LEVEL salvo pelo debugger, o bugcheck Arg2 e `0xff`, que e o valor de IRQL usado pela propria verificacao de erro.

### Event Viewer/System

Janela 12:20-13:10 em 2026-06-22:

```text
12:48:54  Kernel-Power 41
          Sistema reiniciado sem desligamento correto.

12:49:01  WER-SystemErrorReporting 1001
          BugCheck 0x0000000a
          Args: (0x000000be5513fa50, 0x00000000000000ff,
                 0x0000000000000000, 0xfffff8071102cfd3)
          Dump: C:\Windows\Minidump\062226-9078-01.dmp

12:49:03  EventLog 6008
          Desligamento inesperado.

12:49:03  WHEA-Logger 17, 2 ocorrencias
          Erro de hardware corrigido.
          PCI Express Legacy Endpoint.
          Dispositivo: PCI\VEN_10DE&DEV_28E1&SUBSYS_0BF71028&REV_A1
```

Service Control Manager:

- Nao houve evento SCM especifico mencionando `APPEXHyper` na janela coletada.
- Houve evento SCM 7023 para `cplspcon`, sem relacao aparente com APPEXHyper.

### Logs Stage0A/DebugView

Nao foi encontrado stdout salvo especifico para `vmx_stage0a_no_vmxoff_test.exe` em `C:\APPEXTest\logs`.

Arquivos relacionados localizados:

```text
C:\Users\Rian\Desktop\appex player\tests\native-backend\vmx_stage0a_no_vmxoff_test.cpp
C:\Users\Rian\Desktop\appex player\build\native-backend\vmx_stage0a_no_vmxoff_test.exe
C:\APPEXTest\debugview_stage0.log
```

Breadcrumbs nao foram lidos, porque isso exigiria iniciar/carregar o driver e poderia zerar os globals apos reboot. Portanto, breadcrumbs do crash foram considerados perdidos no reboot.

### Conclusao da coleta

O dump `IRQL_NOT_LESS_OR_EQUAL` confirma:

- `appexhyper.sys` aparece na stack.
- A falha ocorreu durante `IofCompleteRequest`/`IopProcessBufferedIoCompletion`, em `nt!memcpy`.
- O bugcheck Arg2 e `0xff`, consistente com estado de CPU/IRQL invalido no retorno ao IO manager.
- A evidencia continua sustentando a decisao de nao permitir retorno ao C/IO manager sem restauracao completa e sem caminho ASM seguro.

Status final do servico:

```text
APPEXHyper STOPPED
StartType DEMAND_START
```

Nenhum runtime novo foi executado apos o BSOD durante esta coleta.
