# Fase 4.5F - SAFE VMEXIT ASM trampoline

Data: 2026-06-21

## Objetivo

Estabilizar o primeiro VMEXIT apos VMLAUNCH usando um caminho seguro, sem VMRESUME, sem loop e sem retorno por frame C improvisado.

## Arquivos alterados

- `driver/appexhyper/vmx_helpers.asm`
- `driver/appexhyper/driver.c`
- `driver/appexhyper/inc/appexhyper.h`
- `tests/native-backend/appexhyper_test.cpp`

## Problema encontrado na auditoria

O safe stub anterior nao usava `ret`, mas fazia `jmp [g_VmlaunchContRip]` para uma funcao C (`AppexVmlaunchContinuation`). Isso ainda era inseguro porque o VMEXIT nao acontece por uma `call` normal, nao ha return address automaticamente preparado pela CPU, e o epilogo/frame gerado pelo compilador no helper C podia ser bypassado.

## Por que a continuacao C era insegura

O fluxo antigo dependia de:

- `_AddressOfReturnAddress()` dentro de C.
- `g_VmlaunchContRip` apontando para uma funcao C.
- O safe stub restaurando `rsp` e pulando para essa funcao C.

Esse modelo nao garante que os registradores nao-volateis e o frame esperado pelo compilador sejam restaurados corretamente, porque o controle nao retorna pelo caminho normal do helper C.

## Solucao aplicada

Foi criado o wrapper ASM `AppexVmlaunchSafeEnterAsm`.

Fluxo novo:

1. C prepara VMCS.
2. C escreve `HOST_RSP = hostStackEnd`.
3. C escreve `HOST_RIP = AppexVmexitSafeStubAsm`.
4. C chama `AppexVmlaunchSafeEnterAsm()`.
5. `AppexVmlaunchSafeEnterAsm` salva contexto em seu proprio frame ASM.
6. `AppexVmlaunchSafeEnterAsm` grava:
   - `g_VmlaunchOrigRsp = rsp`
   - `g_VmlaunchContRip = label ASM interna`
7. `AppexVmlaunchSafeEnterAsm` executa `vmlaunch`.
8. Em VMEXIT, a CPU entra em `AppexVmexitSafeStubAsm`.
9. `AppexVmexitSafeStubAsm` chama apenas `AppexVmexitSafeCapture`.
10. `AppexVmexitSafeCapture` faz VMREAD minimo, VMXOFF unico e marca o estado.
11. `AppexVmexitSafeStubAsm` restaura `rsp` para `g_VmlaunchOrigRsp` e pula para a label ASM interna.
12. A label ASM executa o epilogo do wrapper e retorna para C normalmente.

## Ajustes pre-runtime adicionais

Antes de qualquer runtime SAFE, foram aplicados tres endurecimentos pequenos:

1. Validacao de alinhamento de `HOST_RSP`:
   - O helper SAFE valida `(hostStackEnd & 0xF) == 0`.
   - Se falhar, aborta antes de VM entry.
   - Logs adicionados: `HOST_RSP_requested`, `HOST_RSP_readback`, `HOST_RSP_alignment`, `HOST_RIP_requested`, `HOST_RIP_readback`, endereco de `AppexVmexitSafeStubAsm`, `g_VmlaunchOrigRsp` e `g_VmlaunchContRip`.

2. Status real de `VMXOFF`:
   - Foi criado `AppexAsmVmxOffStatus()` em ASM.
   - O SAFE capture e o caminho de VMfail antes de entrar no guest usam esse helper.
   - `SafeVmxoffStatus` recebe o status retornado pelo helper.

3. Garantia contra segundo `VMXOFF`:
   - Quando `AppexVmlaunchSafeEnterAsm()` retorna `0` pelo caminho pos-VMEXIT, o helper C nao executa VMXOFF novamente.
   - VMXOFF fica restrito ao capture pos-VMEXIT ou ao caminho de VMfail antes da entrada no guest.

## Status do servico APPEXHyper

Confirmado `STOPPED` apos o patch.

Nao foi executado:

- `sc start APPEXHyper`
- Test 17
- Test 17 SAFE
- DebugView runtime

## Build/sign status

- Driver build: OK
- Test build: OK
- SignTool: OK, 0 warnings, 0 errors
- Driver copiado para `C:\APPEXTest\appexhyper.sys`

Hash SHA256 do driver implantado:

`16A00054CEDB00C1F24EFF77849BC7C0F304AC977E3ECA1DA8A99F91829EBE91`

Assinatura:

- Status: valid
- Certificado: `CN=APPEX Test Driver 2`
- Thumbprint: `58936F9FB35A1D605B8E108628DEC0D22FC13761`

## Testes executados

- Build do driver.
- Build do teste user-mode.
- Assinatura do driver.
- Copia do driver assinado para `C:\APPEXTest\appexhyper.sys`.
- Consulta do servico para confirmar `STOPPED`.

## Testes NAO executados

- Nenhum carregamento do driver.
- Nenhum VMLAUNCH.
- Nenhum teste SAFE runtime.

## Riscos restantes

- `AppexVmexitSafeCapture()` ainda executa `VMXOFF` no caminho de VMEXIT; se o estado de VMX root estiver inesperado, isso ainda pode falhar de forma critica.
- `HOST_RSP` precisa continuar apontando para stack nonpaged valida e nao liberada.
- `HOST_RIP` precisa continuar apontando para `AppexVmexitSafeStubAsm`.
- O primeiro runtime deve ser feito isoladamente, com o minimo de IOCTLs e captura curta.

## Proximo passo

Fazer nova auditoria estatica final do ASM gerado/logico:

- Confirmar que `g_VmlaunchContRip` aponta para label interna de `AppexVmlaunchSafeEnterAsm`.
- Confirmar que o safe stub nao usa `ret` apos VMEXIT.
- Confirmar que `AppexVmlaunchSafeEnterAsm` retorna para C por epilogo ASM normal.

## Criterio para rodar runtime com seguranca

So rodar quando todos estes pontos estiverem verdadeiros:

- `APPEXHyper` parado antes do teste.
- Driver assinado e hash conhecido.
- Teste user-mode chamando somente `IOCTL_APPEX_VMLAUNCH_TEST_SAFE`.
- `IOCTL_APPEX_VMLAUNCH_TEST` antigo bloqueado.
- DebugView pronto antes do start.
- Plano de parada definido caso `SafeExitSeen` nao volte.
- Nenhum teste normal de VMLAUNCH executado.
