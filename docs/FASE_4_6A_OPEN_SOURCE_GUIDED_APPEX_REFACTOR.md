# Fase 4.6A - Open-Source Guided APPEX Hyper Architecture Refactor

Data: 2026-06-22

## Objetivo

Usar projetos open-source de hypervisor Windows como referencia arquitetural para corrigir o APPEX Hyper, sem substituir o driver atual e sem copiar blocos grandes de codigo de terceiros.

Regras desta fase:

- APPEX Hyper continua sendo o driver principal.
- Nenhum projeto externo foi importado como base.
- Nenhum bloco grande de codigo de terceiros foi copiado.
- Nenhum Stage0/Stage0A/Stage0B/Stage1/Stage2/SAFE/Test17 foi executado.
- Nenhum `VMLAUNCH` foi executado.
- Nenhum `VMRESUME` foi executado.
- Nenhuma implementacao de EPT foi criada nesta fase.
- O unico teste executado foi no-launch: auditoria de buffers/IOCTL.

## Referencias usadas

| Projeto | Licenca observada | Pontos uteis | Riscos | Importar como ideia | Evitar |
|---|---|---|---|---|---|
| HyperPlatform | MIT | Plataforma fina de VM-exit para pesquisa no Windows; logs no DbgView; boa separacao entre eventos VMX e logica de pesquisa | Projeto arquivado; estilo C++/C misto; pode carregar complexidade alem da fase atual | Separar VMX core, VM-exit dispatch, EPT futuro e teardown por CPU | Copiar EPT/handlers prontos antes do Stage0 limpo |
| SimpleVisor | Permissiva tipo BSD/custom | Exemplo minimo de hypervisor Windows/UEFI, com pouca ASM e fluxo claro de hyperjacking/unhyperjacking | O proprio projeto alerta que nao e robusto e omite muita validacao | Usar como referencia de fluxo minimo: preparar VMCS, entrar, sair, desfazer | Herdar falta de validacoes e falta de guards de erro |
| hvpp | MIT | Arquitetura C++ moderna com objetos como VCPU/EPT; foco em Windows x64/VT-x | C++/OOP pode ser pesado para o driver C atual; dependencias/terceiros | Ideia de `vcpu`, dispatch de exits, ownership de estado por CPU | Migrar APPEX para C++/framework externo agora |
| gbhv | CC-BY-4.0, com atencao a arquivos terceiros no repo | Organizacao por subsistemas, estilo NT-like, EPT hooking educacional | CC-BY em codigo e arquivos terceiros exigem cuidado de licenca | Nomes por subsistema e separacao clara entre VMX, EPT, exits e utilitarios | Copiar codigo por causa da licenca e de dependencias terceiros |
| hypervisor-for-beginners | GPL-2.0 | Codigo minimo didatico para VMCS/EPT/multicore/VM-exit | GPL-2.0 e incompatibilidade potencial com o projeto atual | Usar apenas como checklist conceitual de bring-up | Copiar codigo, structs ou implementacao |
| Bareflank | MIT | SDK modular, separacao por camadas, start/stop, testes e arquitetura extensivel | Grande demais para base direta; abstrai muito para a fase atual | Usar como referencia conceitual de boundary entre loader, core e plataforma | Trazer SDK, build system ou runtime externo |

## Comparacao APPEX vs arquiteturas maduras

| Area | Estado atual APPEX | Padrao observado nos projetos | Direcao 4.6A |
|---|---|---|---|
| Driver dispatch | `AppexDeviceControl` ainda centraliza muitos IOCTLs e chama VMX diretamente | Dispatch fino, core VMX separado, validacao de contrato antes de logica | Criar camada `appex_driver_dispatch.*` depois da base de buffers |
| VMX lifecycle | VMXON/VMCS/VMLAUNCH/VMXOFF ainda acoplados aos testes diagnosticos | Lifecycle por estado e por CPU, com teardown explicito | Mover para `appex_vmx_core.*` e modelar estado |
| Per-CPU state | Ha globals diagnosticos e estado por CPU parcial | `vcpu`/per-processor context central | Criar `appex_vcpu.*` com VMXON, VMCS, host stack, guest state e flags |
| Host stack | Alocacao existe, mas ainda ligada ao fluxo de teste | Host stack pertence ao contexto vCPU | Amarrar host stack ao `APPEX_VCPU` |
| VMCS setup | Funcoes crescidas dentro do driver | VMCS setup separado de launch/exit | Criar `appex_vmcs.*` |
| VM-exit path | Stubs Stage0C/Stage1/Stage2 sao seguros, mas diagnosticos e globais | Stub minimo salva estado e despacha por handler limpo | Criar `appex_vmexit.asm/.c`; manter stubs antigos ate migracao segura |
| Retorno ao Windows | Stage0C validou VMXOFF no stub, CR4.VMXE clear, CR8/RFLAGS/CLD | Retorno deve acontecer so com CPU e IRQL coerentes | Preservar contrato Stage0C como base obrigatoria |
| Teardown | VMXOFF/cleanup existe em varios caminhos | Teardown central, idempotente, por CPU | Centralizar em `AppexVmxTeardownVcpu` futuro |
| IRQL/affinity | Ha pin/affinity em auditorias e testes | CPU alvo e preemption controlados no lifecycle | Levar affinity/IRQL para VMX core, nao para IOCTL |
| IOCTL interface | Antes da 4.5L havia risco de completion inconsistente | IOCTL e contrato de buffer separados do core | 4.5L/4.6A padronizam METHOD_BUFFERED antes da refatoracao maior |

## Problemas atuais atacados

### BSOD de IOCTL completion

Crash analisado na fase 4.5L:

```text
IRQL_NOT_LESS_OR_EQUAL (0xA)
Failure.Bucket: AV_appexhyper!unknown_function
Stack:
nt!memcpy+0x113
nt!IopProcessBufferedIoCompletion+0x8c
nt!IopCompleteRequest+0x92
nt!IofCompleteRequest+0x17
appexhyper+0x234e
0x1
```

Interpretacao mantida:

- O crash ocorreu durante completion de IRP `METHOD_BUFFERED`.
- O retorno `appexhyper+0x234e` foi mapeado por inferencia para o retorno apos `IoCompleteRequest` no fluxo final de `AppexDeviceControl`.
- O PDB/SYS exato do binario antigo nao existia, entao nao foi possivel resolver a instrucao byte-exata.
- Builds novos agora geram PDB/MAP para evitar essa perda de evidencia.

### Confusao Stage0A/Stage0B

Mapeamento estatico preservado:

```text
vmx_stage0a_no_vmxoff_test.exe -> IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB (0x82F)
vmx_stage0b_vmxoff_test.exe    -> IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB (0x830)
```

O dump do crash mostrou:

```text
PROCESS_NAME: vmx_stage0b_vm
```

Portanto, a documentacao registra a divergencia como evidencia bruta. Stage0A e Stage0B seguem bloqueados com `STATUS_NOT_SUPPORTED`.

## Base de IOCTL corrigida antes da refatoracao

A fase 4.5L criou a base que a 4.6A assume como requisito:

```c
static NTSTATUS AppexValidateOutputBuffer(PIO_STACK_LOCATION IrpSp,
                                          PIRP Irp,
                                          ULONG RequiredSize,
                                          PVOID* OutBuffer);
```

Contrato:

- `SystemBuffer` precisa existir quando entrada ou saida sao usadas.
- `OutputBufferLength` precisa ser pelo menos o tamanho da struct de saida.
- O handler nao escreve no output antes de validar.
- Em erro, `IoStatus.Information = 0`.
- `IoStatus.Information` nunca pode exceder `OutputBufferLength`.
- O IRP e completado uma unica vez por `AppexCompleteDeviceControl`.

## Plano modular APPEX

Proposta incremental, sem substituir o driver:

| Modulo | Responsabilidade |
|---|---|
| `appex_driver_dispatch.c/.h` | Dispatch de IOCTL, validacao METHOD_BUFFERED, tabela de contratos, completion unico |
| `appex_vmx_core.c/.h` | VMXON, VMXOFF, VMLAUNCH, VMRESUME futuro, teardown e estado de lifecycle |
| `appex_vcpu.c/.h` | Estado por CPU/vCPU: VMXON region, VMCS, host stack, guest code, flags e ultimo erro |
| `appex_vmcs.c/.h` | Setup de controles, host state, guest state e validacoes VMCS |
| `appex_vmexit.asm/.c` | Stubs ASM minimos, captura de exit, dispatch C somente depois do estado seguro |
| `appex_diag.c/.h` | Breadcrumbs, auditorias no-launch, logs leves e snapshots de diagnostico |

Ordem segura:

1. Manter `AppexDeviceControl` funcional e coberto por teste de buffer.
2. Extrair tabela de IOCTLs e validacoes para `appex_driver_dispatch`.
3. Criar `APPEX_VCPU` sem mudar runtime.
4. Mover VMCS setup para `appex_vmcs`.
5. Migrar Stage0C validado para novo VM-exit boundary.
6. So entao reintroduzir loop controlado e VMRESUME.

## Tabela de IOCTLs

| Codigo | Nome | Teste conhecido | Runtime VMX? | VMLAUNCH/VMRESUME? | Input | Output | Min output | Seguro agora? |
|---:|---|---|---|---|---|---|---:|---|
| `0x800` | `IOCTL_APPEX_PING` | `test_native_ioctl.exe` | Nao | Nao | `APPEX_PING_INPUT` | `APPEX_PING_OUTPUT` | `sizeof(APPEX_PING_OUTPUT)` | Sim |
| `0x801` | `IOCTL_APPEX_GET_VERSION` | `ioctl_buffer_audit_test.exe` | Nao | Nao | none | `APPEX_DRIVER_VERSION` | `sizeof(APPEX_DRIVER_VERSION)` | Sim |
| `0x802` | `IOCTL_APPEX_GET_CAPABILITIES` | `ioctl_buffer_audit_test.exe` | Nao | Nao | none | `APPEX_CPU_CAPABILITIES` | `sizeof(APPEX_CPU_CAPABILITIES)` | Sim |
| `0x810` | `IOCTL_APPEX_VMXON` | testes VMX antigos | Sim | Nao | none | `NTSTATUS` | `sizeof(NTSTATUS)` | Nao sem autorizacao |
| `0x811` | `IOCTL_APPEX_VMXOFF` | testes VMX antigos | Sim | Nao | none | `NTSTATUS` | `sizeof(NTSTATUS)` | Somente cleanup autorizado |
| `0x812` | `IOCTL_APPEX_GET_VMX_STATE` | `appexhyper_test.exe` | Nao | Nao | none | `APPEX_VMX_STATUS` | `sizeof(APPEX_VMX_STATUS)` | Sim |
| `0x813` | `IOCTL_APPEX_VMCS_LOAD` | testes VMX antigos | Sim | Nao | none | `NTSTATUS` | `sizeof(NTSTATUS)` | Nao sem autorizacao |
| `0x814` | `IOCTL_APPEX_VMCS_UNLOAD` | testes VMX antigos | Sim | Nao | none | `NTSTATUS` | `sizeof(NTSTATUS)` | Nao sem autorizacao |
| `0x815` | `IOCTL_APPEX_GET_VMCS_STATE` | `appexhyper_test.exe` | Nao | Nao | none | `APPEX_VMCS_STATUS` | `sizeof(APPEX_VMCS_STATUS)` | Sim |
| `0x818` | `IOCTL_APPEX_VMCS_WRITE_FIELD` | `appexhyper_test.exe` | Sim | Nao | `APPEX_VMCS_FIELD_RW` | `APPEX_VMCS_FIELD_RW` | `sizeof(APPEX_VMCS_FIELD_RW)` | Nao sem autorizacao |
| `0x819` | `IOCTL_APPEX_VMCS_READ_FIELD` | `appexhyper_test.exe` | Sim | Nao | `APPEX_VMCS_FIELD_RW` | `APPEX_VMCS_FIELD_RW` | `sizeof(APPEX_VMCS_FIELD_RW)` | Nao sem autorizacao |
| `0x81A` | `IOCTL_APPEX_VMCS_SETUP_CONTROLS` | stage tests | Sim | Nao | `APPEX_VMCS_CONTROLS` | `APPEX_VMCS_CONTROLS` | `sizeof(APPEX_VMCS_CONTROLS)` | Nao sem autorizacao |
| `0x81B` | `IOCTL_APPEX_GET_VMCS_CONTROLS` | `appexhyper_test.exe` | Sim se VMCS ativo | Nao | none | `APPEX_VMCS_CONTROLS` | `sizeof(APPEX_VMCS_CONTROLS)` | Nao sem autorizacao |
| `0x81C` | `IOCTL_APPEX_VMCS_STATE_TEST` | `appexhyper_test.exe` | Sim | Nao | none | `APPEX_VMCS_STATE_TEST` | `sizeof(APPEX_VMCS_STATE_TEST)` | Nao sem autorizacao |
| `0x81D` | `IOCTL_APPEX_GET_CPU_TABLE_STATE` | `appexhyper_test.exe` | Nao | Nao | none | `APPEX_CPU_TABLE_STATE` | `sizeof(APPEX_CPU_TABLE_STATE)` | Sim |
| `0x820` | `IOCTL_APPEX_ALLOC_HOST_STACK` | stage tests | Nao | Nao | none | `APPEX_HOST_STACK_STATE` | `sizeof(APPEX_HOST_STACK_STATE)` | Sim com cuidado |
| `0x821` | `IOCTL_APPEX_FREE_HOST_STACK` | stage tests | Nao | Nao | none | none | 0 | Sim com cuidado |
| `0x822` | `IOCTL_APPEX_GET_HOST_STACK_STATE` | `appexhyper_test.exe` | Nao | Nao | none | `APPEX_HOST_STACK_STATE` | `sizeof(APPEX_HOST_STACK_STATE)` | Sim |
| `0x823` | `IOCTL_APPEX_SETUP_REAL_STATE` | stage tests | Sim/VMCS writes | Nao | none | `APPEX_REAL_STATE_INFO` | `sizeof(APPEX_REAL_STATE_INFO)` | Nao sem autorizacao |
| `0x824` | `IOCTL_APPEX_GET_REAL_STATE` | `appexhyper_test.exe` | Sim se VMCS ativo | Nao | none | `APPEX_REAL_STATE_INFO` | `sizeof(APPEX_REAL_STATE_INFO)` | Nao sem autorizacao |
| `0x825` | `IOCTL_APPEX_ALLOC_GUEST_REGIONS` | stage tests | Nao | Nao | none | `APPEX_GUEST_REGION_STATE` | `sizeof(APPEX_GUEST_REGION_STATE)` | Sim com cuidado |
| `0x826` | `IOCTL_APPEX_FREE_GUEST_REGIONS` | stage tests | Nao | Nao | none | none | 0 | Sim com cuidado |
| `0x827` | `IOCTL_APPEX_GET_GUEST_REGIONS` | `appexhyper_test.exe` | Nao | Nao | none | `APPEX_GUEST_REGION_STATE` | `sizeof(APPEX_GUEST_REGION_STATE)` | Sim |
| `0x828` | `IOCTL_APPEX_VMLAUNCH_TEST` | `ioctl_buffer_audit_test.exe` | Bloqueado | Nao | none | `APPEX_VMLAUNCH_RESULT` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Sim, bloqueado |
| `0x829` | `IOCTL_APPEX_VMCS_DUMP_CONTROLS` | stage tests | Sim se VMCS ativo | Nao | none | `APPEX_VMCS_DUMP_RESULT` | `sizeof(APPEX_VMCS_DUMP_RESULT)` | Nao sem autorizacao |
| `0x82A` | `IOCTL_APPEX_VMLAUNCH_TEST_SAFE` | `vmx_safe_test.exe` | Sim | Sim, destrutivo | none | `APPEX_VMLAUNCH_RESULT` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Nao |
| `0x82B` | `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0` | `vmx_stage0_test.exe` | Sim | Sim, destrutivo | none | `APPEX_VMLAUNCH_RESULT` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Nao |
| `0x82C` | `IOCTL_APPEX_HOST_STATE_AUDIT_NO_LAUNCH` | `host_state_audit_test.exe` | Sim setup/no-launch | Nao | none | `APPEX_HOST_STATE_AUDIT` | `sizeof(APPEX_HOST_STATE_AUDIT)` | Sim somente se autorizado |
| `0x82D` | `IOCTL_APPEX_GUEST_CODE_EXEC_AUDIT_NO_LAUNCH` | `guest_code_exec_audit_test.exe` | Nao launch | Nao | none | `APPEX_GUEST_CODE_EXEC_AUDIT` | `sizeof(APPEX_GUEST_CODE_EXEC_AUDIT)` | Sim somente se autorizado |
| `0x82E` | `IOCTL_APPEX_STAGE0_READ_BREADCRUMBS` | `stage0_breadcrumb_read_test.exe` | Nao | Nao | none | `APPEX_STAGE0_BREADCRUMBS` | `sizeof(APPEX_STAGE0_BREADCRUMBS)` | Sim |
| `0x82F` | `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0A_NO_VMXOFF_IN_STUB` | `vmx_stage0a_no_vmxoff_test.exe` | Bloqueado | Nao | none | `APPEX_VMLAUNCH_RESULT` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Sim, retorna `STATUS_NOT_SUPPORTED` |
| `0x830` | `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0B_VMXOFF_IN_STUB` | `vmx_stage0b_vmxoff_test.exe` | Bloqueado | Nao | none | `APPEX_VMLAUNCH_RESULT` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Sim, retorna `STATUS_NOT_SUPPORTED` |
| `0x831` | `IOCTL_APPEX_VMLAUNCH_TEST_STAGE0C_RESTORE_CR8_RFLAGS` | `vmx_stage0c_restore_state_test.exe` | Sim | Sim, destrutivo | none | `APPEX_VMLAUNCH_RESULT` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Nao |
| `0x832` | `IOCTL_APPEX_VMLAUNCH_TEST_STAGE1_EXIT_REASON` | `vmx_stage1_exit_reason_test.exe` | Sim | Sim, destrutivo | none | `APPEX_VMLAUNCH_RESULT` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Nao |
| `0x833` | `IOCTL_APPEX_VMLAUNCH_TEST_STAGE2_ADVANCE_RIP_NO_RESUME` | `vmx_stage2_advance_rip_test.exe` | Sim | Sim, destrutivo | none | `APPEX_VMLAUNCH_RESULT` | `sizeof(APPEX_VMLAUNCH_RESULT)` | Nao |

## Teste no-launch executado

Teste:

```text
build\native-backend\ioctl_buffer_audit_test.exe
```

Log:

```text
C:\APPEXTest\logs\ioctl_buffer_audit_4_6a_20260622_154010.log
```

Resultado:

```text
=== IOCTL BUFFER AUDIT PASS ===
TestExitCode=0
```

Casos cobertos:

- Buffer correto em `GET_VERSION`, `GET_CAPABILITIES`, `STAGE0_READ_BREADCRUMBS`.
- Buffer pequeno em `GET_VERSION`.
- Buffer pequeno e zero em `STAGE0_READ_BREADCRUMBS`.
- IOCTL invalido com buffer pequeno e zero.
- `VMLAUNCH_TEST` correto retorna sucesso bloqueado, sem launch.
- Stage0A e Stage0B retornam `STATUS_NOT_SUPPORTED`.
- IOCTLs destrutivos Stage0/SAFE/Stage0C/Stage1/Stage2 foram testados somente com buffer pequeno/zero para falhar antes de qualquer runtime.

Trecho principal do stdout:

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

## Build/sign/deploy/status

Driver:

- Nenhum codigo do driver foi alterado nesta fase 4.6A.
- Nenhum build/sign/deploy novo do driver foi necessario.
- Hash implantado permanece:

```text
C:\APPEXTest\appexhyper.sys
SHA256: BDF130101168AC1FD595639B876FD90EC41A07AC0BB95F201FFD60170CFC90E3
```

Teste user-mode:

- `ioctl_buffer_audit_test.cpp` foi atualizado para cobrir IOCTL invalido.
- `build\native-backend\ioctl_buffer_audit_test.exe` recompilado com sucesso.

Servico final:

```text
APPEXHyper: STOPPED
StartType: DEMAND_START
Path: \??\C:\APPEXTest\appexhyper.sys
```

## Arquivos alterados

- `tests/native-backend/ioctl_buffer_audit_test.cpp`
- `docs/FASE_4_6A_OPEN_SOURCE_GUIDED_APPEX_REFACTOR.md`

## PASS/FAIL

Resultado da fase: PASS.

Motivos:

- APPEX Hyper nao foi substituido.
- Nenhum runtime destrutivo foi executado.
- Nenhum `VMLAUNCH` foi executado.
- Nenhum `VMRESUME` foi executado.
- Teste no-launch de buffers passou.
- IOCTL invalido agora esta coberto pelo teste no-launch.
- O servico terminou `STOPPED`.

## Proximo passo seguro

Fase 4.6B recomendada:

- Extrair apenas a camada de dispatch/contratos de IOCTL para um modulo dedicado.
- Manter a mesma semantica de `AppexValidateOutputBuffer` e `AppexCompleteDeviceControl`.
- Rodar somente `ioctl_buffer_audit_test.exe`.
- Nao tocar no VM-exit path ainda.
