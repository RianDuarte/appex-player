# Fase 4.6E - Clean VM-exit and Launch Path Design (No Runtime)

Data: 2026-06-22

## Objetivo

Projetar a infraestrutura de auditoria para um novo caminho de VM-exit e VMLAUNCH limpo, sem executar qualquer runtime VMX. Esta fase:
- Define o `APPEX_VMEXIT_CONTEXT` — um contexto explícito de 15 registradores + campos de saída VMCS, sem dependência de breadcrumbs globais frágeis.
- Cria o `IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH` (0x836) que audita os endereços dos stubs legados e planeja o novo caminho.
- Sinaliza quais stubs novos precisam ser escritos (NEW_STUB_NEEDED, NEW_DISPATCH_NEEDED, NEW_TEARDOWN_NEEDED).
- Não executa VMLAUNCH, VMRESUME ou VMXON.

## Regras cumpridas

1. **NO Stage0 / Stage0A / Stage0B / SAFE / Stage1 / Stage2 / Test17** — nenhum desses caminhos foi executado ou modificado.
2. **NO VMLAUNCH / VMRESUME / VMXON** — zero instruções VMX executadas.
3. **Apenas testes no-launch** — todos os 4 testes existentes passam sem execução de runtime.
4. **Build limpo** — `build_driver.bat` compila sem erros ou warnings.
5. **Driver termina STOPPED / DEMAND_START** — serviço parado após os testes.

## Novos arquivos

| Arquivo | Descrição |
|---------|-----------|
| `driver/appexhyper/inc/appex_vmexit.h` | Define `APPEX_VMEXIT_CONTEXT` (contexto explícito de VM-exit), `APPEX_VMEXIT_PATH_PLAN` (struct de 200 bytes com flags, endereços, auditoria), tipo `PAPPEX_VMEXIT_DISPATCH`, e constantes de flag. |
| `driver/appexhyper/appex_vmexit.c` | Implementa `AppexQueryVmexitPathPlanNoLaunch` — resolve endereços de stubs legados (via símbolos externos da `vmx_helpers.asm`), audita alocação de host stack por CPU, e computa flags de planejamento. |
| `tests/native-backend/vmexit_path_no_launch_test.cpp` | Testa IOCTL 0x836: valida tamanho do struct (200 bytes), endereços de stubs legados não-zero, novos stubs = 0, flags esperadas, rejeição de buffer pequeno/zero. |

## Arquivos modificados

| Arquivo | Mudança |
|---------|---------|
| `driver/appexhyper/inc/appexhyper.h` | Adicionado `IOCTL_APPEX_QUERY_VMEXIT_PATH_PLAN_NO_LAUNCH` (0x836). |
| `driver/appexhyper/driver.c` | Adicionado `#include "inc/appex_vmexit.h"`, forward `AppexQueryVmexitPathPlanNoLaunchWrapper`, `case 0x836` com `AppexGetBufferedOutput` + `sizeof(APPEX_VMEXIT_PATH_PLAN)`. |
| `driver/appexhyper/appexhyper.vcxproj` | Adicionados `appex_vmexit.c`, `inc/appex_vmexit.h`, `inc/appex_device.h`. |
| `driver/appexhyper/build_driver.bat` | Adicionado `cl.exe` para `appex_vmexit.c` e `link` objeto. |
| `tests/native-backend/ioctl_buffer_audit_test.cpp` | Adicionado caso para 0x836: sucesso com 200 bytes, falha com tiny/zero buffer. |

## Estrutura do APPEX_VMEXIT_CONTEXT

```
Offset  Campo
  0     Rax, Rbx, Rcx, Rdx, Rsi, Rdi, Rbp
  56    R8, R9, R10, R11, R12, R13, R14, R15
 120    ExitReason, ExitQualification, GuestRip, GuestRsp, GuestRflags, InstructionLength
 168    HostRspBeforeLaunch, HostRspAfterExit, ReturnStatus, CpuIndex
 200    Total = sizeof(APPEX_VMEXIT_CONTEXT)
```

## Flags do VMEXIT_PATH_PLAN (0x1CFE)

| Bit | Flag | Status |
|-----|------|--------|
| 0   | NEW_EXIT_PATH_PREPARED | **0** — novo caminho não preparado |
| 1   | USES_PER_CPU_VCPU_STATE | 1 — usa estado vCPU por CPU |
| 2   | USES_VMCS_PLAN | 1 — usa plano de build VMCS |
| 3   | USES_GLOBAL_BREADCRUMB | 1 — breadcrumb global existe para diagnóstico |
| 4   | NO_RUNTIME_EXECUTED | 1 — nenhum runtime executado |
| 5   | LEGACY_STAGE0A_BLOCKED | 1 — Stage0A bloqueado |
| 6   | LEGACY_STAGE0B_BLOCKED | 1 — Stage0B bloqueado |
| 7   | LEGACY_VMLAUNCH_BLOCKED | 1 — VMLAUNCH legado (0x828) bloqueado |
| 8   | HAS_PER_CPU_HOST_STACK | 1 — host stack alocado |
| 9   | HAS_GUEST_CODE_REGION | 1 — região de código guest existe |
| 10  | NEW_STUB_NEEDED | 1 — novo stub ASM necessário |
| 11  | NEW_DISPATCH_NEEDED | 1 — novo dispatcher C necessário |
| 12  | NEW_TEARDOWN_NEEDED | 1 — nova lógica de teardown necessária |

## Resultados dos testes

```
ioctl_buffer_audit_test.exe ...... PASS (exit 0)
vcpu_state_no_launch_test.exe .... PASS (exit 0)
vmcs_plan_no_launch_test.exe ..... PASS (exit 0)
vmexit_path_no_launch_test.exe ... PASS (exit 0)
```

## Build info

- SHA256 (signed, deployed): `DAF9C50D3080F2511BBBBC3B37E944DA7ECCF6CB751FBB4E2A77AEB22DBB7639`
- Tamanho: 87.552 bytes (build\appexhyper.sys)
- Nenhuma instrução VMX (VMLAUNCH, VMRESUME, VMXON) foi executada durante o build, deploy, teste ou parada.

## Estado final do serviço

```
STATE      = STOPPED
StartType  = DEMAND_START
BinaryPath = \??\C:\APPEXTest\appexhyper.sys
```

## Próximos passos possíveis (Fase 4.6F+)

- Implementar `AppexVmxLaunchEnterAsm`, `AppexVmExitNewStubAsm`, `AppexVmxLaunchReturnAsm` em ASM.
- Implementar `AppexVmExitDispatch` — dispatcher C baseado em `ExitReason`.
- Associar VMCS plan ao VM-exit path.
- Executar VMLAUNCH controlado com o novo caminho.
