# Fase 4.5G - Freeze Diagnostic Stage0

Data: 2026-06-22

## Freeze ocorrido no SAFE anterior

No teste `IOCTL_APPEX_VMLAUNCH_TEST_SAFE` (Fase 4.5F), o PC congelou completamente (hard freeze), exigindo reboot forcado (botao power).

## Ausencia de minidump

Nenhum minidump foi gerado. O sistema nao crashou — apenas parou de responder. Isso indica que o congelamento ocorreu em nivel de privilegio elevado (IRQL >= DISPATCH_LEVEL ou VMX root mode) sem chance de o bug check system executar.

Provaveis causas:
- VMEXIT para `AppexVmexitSafeStubAsm` funcionou, mas a `call AppexVmexitSafeCapture` (C function) causou page fault ou excecao nao tratada em VMX root mode.
- VMREAD dentro de `AppexVmexitSafeCapture` causou `VM-entry failure` ou `VM-exit failure` nao capturado.
- HOST_RSP apontava para memoria pageable ou invalida, e o stack unwind apos VMEXIT falhou.
- Alinhamento de HOST_RSP ou estado do VMCS host corrupto.

## Hipótese tecnica

O VMEXIT em si funciona (a CPU consegue transitar para host), mas qualquer uma destas operacoes dentro do safe stub pode causar freeze:

1. `call AppexVmexitSafeCapture` — C function call em contexto de VMX root.
2. `__vmx_vmread(...)` — 6 VMREADs dentro de `AppexVmexitSafeCapture`.
3. `AppexAsmVmxOffStatus()` — `vmxoff` pode falhar se o estado VMX estiver inconsistente.
4. `__writecr4(...)` — mexer em CR4 apos VMXOFF pode causar #GP se VMX root ainda ativo.
5. Alinhamento do host stack ou memoria pageable acessada pelo C runtime.

## Solucao: Stage0

Foi criado um modo de diagnostico minimo chamado **Stage0** no IOCTL `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0` (0x82B).

### Regras do Stage0

O stub de VMEXIT (`AppexVmexitStage0StubAsm`) faz APENAS:

1. Escreve `g_SafeStageMarker = 0xE1000001` em memoria nonpaged.
2. Executa `vmxoff` inline (sem chamar nenhuma funcao C).
3. Salva o status do VMXOFF em `g_SafeStageVmxoffStatus`.
4. Restaura `rsp = g_VmlaunchOrigRsp`.
5. `jmp g_VmlaunchContRip` (retorna ao trampoline `AppexVmlaunchSafeEnterAsm`).

Nao faz:
- Nenhum `call` para C.
- Nenhum VMREAD.
- Nenhum `DbgPrint`.
- Nenhum `VMRESUME`.
- Nenhum save/restore de registradores.
- Nenhum acesso a memoria pageable.

### Protecoes pre-runtime

Antes de qualquer VMLAUNCH no Stage0:

1. Host stack aumentado de 8 KB (2 pages) para 64 KB (16 pages) `NonPagedPoolNx`.
2. Logs de diagnostico antes do VMLAUNCH:
   - HOST_RSP_requested e readback
   - HOST_RIP_requested e readback
   - HOST_RSP_alignment
   - address `AppexVmexitStage0StubAsm`
   - address `AppexVmlaunchSafeEnterAsm`
   - `g_VmlaunchOrigRsp` e `g_VmlaunchContRip`
3. Test 17 (`IOCTL_APPEX_VMLAUNCH_TEST`, 0x828) continua bloqueado.
4. Stage0 executa EXATAMENTE UMA VEZ (guard `Stage0Executed`).
5. Apos qualquer execucao, `APPEXHyper` deve ser parado.

### Fluxo completo

```
User-mode                  Driver C                    ASM
   |                          |                          |
   |-- IOCTL_STAGE0 ------> AppexVmLaunchStage0Test     |
   |                          |                          |
   |                          |-- pin affinity           |
   |                          |-- arma SafeExit          |
   |                          |-- VMREAD HOST_RIP/RSP    |
   |                          |-- VMWRITE HOST_RIP =     |
   |                          |   AppexVmexitStage0Stub  |
   |                          |-- chama                  |
   |                          |   AppexVmlaunchSafeEnter |
   |                          |       |                  |
   |                          |       |-- save rbx..r15  |
   |                          |       |-- sub rsp, 20h   |
   |                          |       |-- g_VmlaunchOrigRsp = rsp
   |                          |       |-- g_VmlaunchContRip = label
   |                          |       |-- VMLAUNCH ----->|
   |                          |       |                  |
   |                          |       |         Guest PAUSE (F3 90)
   |                          |       |                  |
   |                          |       |    <<< VMEXIT >>>|
   |                          |       |                  |
   |                          |       |  AppexVmexitStage0StubAsm:
   |                          |       |  1. g_SafeStageMarker = 0xE1000001
   |                          |       |  2. vmxoff
   |                          |       |  3. g_SafeStageVmxoffStatus = status
   |                          |       |  4. rsp = g_VmlaunchOrigRsp
   |                          |       |  5. jmp g_VmlaunchContRip
   |                          |       |                  |
   |                          |       |<-- label         |
   |                          |       |-- xor eax, eax    |
   |                          |       |-- add rsp, 20h   |
   |                          |       |-- pop r15..rbx   |
   |                          |       |-- ret ---------->|
   |                          |                          |
   |                          |<-- st=0                  |
   |                          |-- le g_SafeStageMarker   |
   |                          |-- le g_SafeStageVmxoff   |
   |                          |-- Status = CR4.VMXE      |
   |                          |-- preenche Result        |
   |                          |-- guard Stage0Executed=1 |
   |<-- IOCTL retorna --------|                          |
```

## Arquivos alterados

| Arquivo | Alteracao |
|---------|-----------|
| `driver/appexhyper/inc/appexhyper.h` | Add `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0`, `APPEX_VMLAUNCH_STAGE0_RESULT`, extern declarations de `g_SafeStageMarker`, `g_SafeStageVmxoffStatus`, `AppexVmexitStage0StubAsm` |
| `driver/appexhyper/vmx_helpers.asm` | Add EXTERNs para globais Stage0, add `AppexVmexitStage0StubAsm` PROC |
| `driver/appexhyper/driver.c` | Add `Stage0Executed` field, add `g_SafeStageMarker`/`g_SafeStageVmxoffStatus` globals, add `AppexVmLaunchStage0Helper`, add `AppexVmLaunchStage0Test`, add IOCTL case 0x82B, increase host stack to 64KB |
| `tests/native-backend/vmx_stage0_test.cpp` | Novo teste user-mode para Stage0 |

## Build/sign status

### Bloqueio pre-runtime confirmado

Antes de rodar o Stage0, a execucao foi bloqueada corretamente por duas pre-condicoes falhas:

- Hash autorizado antigo esperado: `38E071C11AD822DE7845E64D6F5B8B74B63191A7AADAC885BE3C12B5F432B6E0`
- Hash encontrado em `C:\APPEXTest\appexhyper.sys`: `1AECF68BFE91BC9D4F3786EF486916CEEAD4D18307B1DD1C199FDE2C659FE233`
- Assinatura encontrada: `CN=AppexHyperTest`
- Thumbprint encontrado: `0F492204BBB15B52565FC1EBAE19B82D241E841E`
- Status da assinatura encontrada: `UnknownError`
- Motivo: cadeia terminando em raiz nao confiavel pelo trust provider

Nenhum runtime foi executado nesse estado: sem `sc start APPEXHyper`, sem Stage0, sem SAFE e sem Test 17 antigo.

### Correcao aplicada em build/sign/deploy

1. Confirmada a arvore de source Stage0:
   - `AppexVmexitStage0StubAsm`
   - `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0`
   - `g_SafeStageMarker`
   - `g_SafeStageVmxoffStatus`
   - `Stage0Executed`
2. Recompilado o driver com `ml64`, `cl /W4` e `link`.
3. Recompilado o teste user-mode `vmx_stage0_test.cpp`.
4. Assinado o `.sys` final com certificado de teste de maquina ja confiado.
5. Validada assinatura antes do deploy.
6. Copiado o binario assinado para `C:\APPEXTest\appexhyper.sys`.
7. Confirmado que o servico continua apontando para esse caminho e permanece `STOPPED`.

### Build
```
ml64.exe /Fo x64\Release\vmx_helpers.obj /c vmx_helpers.asm
cl.exe /W4 /O2 /GS- ... driver.c
cl.exe /W4 /O2 /GS- ... cpuid.c
link.exe /OUT:x64\Release\appexhyper.sys ... ntoskrnl.lib hal.lib
```

### Status
- Driver build: OK, 0 errors, 0 warnings
- Stage0 user-mode test build: OK
- Stage0 user-mode test warnings: C4533 existentes por `goto` cruzando inicializacao; nao alterado nesta fase
- Test signing do Windows: `Yes`
- Assinatura: OK, `Status: Valid`
- Verificacao `signtool verify /pa`: OK, 0 warnings, 0 errors
- Driver copiado para `C:\APPEXTest\appexhyper.sys`

### Hash do driver unsigned apos rebuild
```
SHA256: A5271B29E63B675426F761D7DFD22E1AE62A71E060D144686CD2A21E459AFC51
```

### Novo hash autorizado para o proximo Stage0
```
SHA256: 279C78282756B1BBDAC4F6232FCE50E0A33B5967E639404FB52D0E110FDDC237
```

### Assinatura
```
Status: Valid
StatusMessage: Assinatura verificada.
Certificado: CN=APPEX Test Driver 2
Issuer: CN=APPEX Test Driver 2
Thumbprint: 58936F9FB35A1D605B8E108628DEC0D22FC13761
Serial: 6BDD2263F88B89B34A15C9645FC88C82
Validade: 2026-06-18 03:13:48 ate 2027-06-18 03:33:48
Cadeia confiavel: sim, certificado presente em LocalMachine\Root e LocalMachine\TrustedPublisher
Arquivo assinado corretamente: sim
```

## Servico antes/depois

### Antes (Fase 4.5F)
```
PS> sc query APPEXHyper
SERVICE_NAME: APPEXHyper
STATE: STOPPED
```

### Depois (Fase 4.5G)
```
PS> sc query APPEXHyper
SERVICE_NAME: APPEXHyper
STATE: STOPPED
```

## Testes executados

- Build do driver
- Build do teste user-mode (`vmx_stage0_test.cpp`)
- Assinatura do driver
- Copia do driver assinado para `C:\APPEXTest\appexhyper.sys`
- Consulta do servico para confirmar `STOPPED`
- Verificacao de assinatura com `Get-AuthenticodeSignature`
- Verificacao de assinatura com `signtool verify /pa`

## Testes NAO executados

- Nenhum `sc start APPEXHyper`
- Nenhum carregamento do driver
- Nenhum Stage0 runtime
- Nenhum VMLAUNCH
- Nenhum SAFE test (Fase 4.5F)

## Proximo passo

### Se Stage0 passar (sistema nao congelar)

Criar Stage1:
- Adicionar VMREAD minimo em ASM (somente VM_EXIT_REASON) dentro do stub.
- Adicionar `DbgPrint` apos retorno do stub, nao dentro dele.
- Verificar se `g_SafeStageMarker == 0xE1000001`.
- Verificar `g_SafeStageVmxoffStatus == 0`.
- Confirmar que `SafeLaunched` foi setado para TRUE via C apos retorno.

### Se Stage0 congelar

O problema esta em um destes:
- HOST_RIP invalido ou pointing para pageable memory.
- HOST_RSP invalido ou pointing para pageable memory.
- Estado do VMCS host segment registers corrompido.
- VMXOFF causa freeze (CPU em estado inconsistente).
- Trampoline return (jmp g_VmlaunchContRip ou rsp restoration).
- CPU affinity mudou entre VMWRITE de HOST_RSP e VMLAUNCH.
- Alinhamento de pilha (16-byte alignment).

Diagnostico adicional:
- Testar com HOST_RSP pointing para stack do IOCTL (nao pool allocation).
- Testar com HOST_RIP pointing para `AppexVmexitSafeStubAsm` (mas sem `call`).
- Remover VMXOFF, apenas escrever marker e retornar (perigoso: deixa VMX root ativo).
