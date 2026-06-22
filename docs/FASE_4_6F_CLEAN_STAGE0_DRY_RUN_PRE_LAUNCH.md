# Fase 4.6F - Clean Stage0 Dry-Run Pre-Launch Validation

Data: 2026-06-22

## Objetivo

Criar um novo caminho Stage0 limpo em modo dry-run, usando `APPEX_VCPU` (4.6C), `APPEX_VMCS_BUILD_PLAN` (4.6D) e `APPEX_VMEXIT_CONTEXT` (4.6E), validando todo o estado pré-launch sem executar VMLAUNCH, VMRESUME, VMXON ou qualquer runtime destrutivo.

## Motivo

Os Stage0/Stage0A/Stage0B antigos causaram freeze/BSOD em fases anteriores. Eles não devem ser reutilizados como caminho principal. O novo Stage0 nasce sobre a arquitetura 4.6C/4.6D/4.6E, com validação explícita de todos os pré-requisitos antes de qualquer instrução VMX.

## Regras cumpridas

1. **NO VMLAUNCH** — não executado.
2. **NO VMRESUME** — não executado.
3. **NO VMXON** — não executado (WouldExecuteVmxon=0).
4. **NO Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17 antigo** — todos bloqueados.
5. **NO runtime destrutivo** — RuntimeExecuted=0.
6. **Apenas testes no-launch** — 5/5 testes passam sem execução de runtime.
7. **Build limpo** — `build_driver.bat` compila sem erros ou warnings.
8. **Driver termina STOPPED / DEMAND_START** — serviço parado após os testes.

## Arquivos criados

| Arquivo | Descrição |
|---------|-----------|
| `driver/appexhyper/inc/appex_stage0.h` | Declara `AppexStage0CleanDryRunNoLaunch`. |
| `driver/appexhyper/appex_stage0.c` | Implementa o dry-run: sincroniza vCPU core, valida host stack, guest code, VMCS plan, VM-exit path, legacy block, e preenche `APPEX_STAGE0_CLEAN_DRY_RUN_RESULT`. |
| `tests/native-backend/stage0_clean_dry_run_no_launch_test.cpp` | Testa IOCTL 0x837: valida RuntimeExecuted=0, WouldExecuteVmlaunch=0, WouldExecuteVmxon=0, flags de no-launch, buffer pequeno/zero. |

## Arquivos modificados

| Arquivo | Mudança |
|---------|---------|
| `driver/appexhyper/inc/appexhyper.h` | Adicionado `IOCTL_APPEX_STAGE0_CLEAN_DRY_RUN_NO_LAUNCH` (0x837), struct `APPEX_STAGE0_CLEAN_DRY_RUN_RESULT` (176 bytes), flags `APPEX_STAGE0_DRY_RUN_FLAG_*`. |
| `driver/appexhyper/driver.c` | Adicionado `#include "inc/appex_stage0.h"`, forward `AppexStage0CleanDryRunNoLaunchWrapper`, wrapper function, `case 0x837`. |
| `driver/appexhyper/build_driver.bat` | Adicionado `cl.exe` para `appex_stage0.c` e link objeto. |
| `driver/appexhyper/appexhyper.vcxproj` | Adicionados `appex_stage0.c` e `inc/appex_stage0.h`. |
| `tests/native-backend/ioctl_buffer_audit_test.cpp` | Adicionado caso para 0x837: sucesso com 176 bytes, falha com tiny/zero. |

## Estrutura do APPEX_STAGE0_CLEAN_DRY_RUN_RESULT (176 bytes)

```
Offset  Campo
  0     UINT32 Size (= 176)
  4     UINT32 Version (= 1)
  8     UINT64 Flags
 16     UINT64 ValidationMask
 24     UINT64 FailureMask
 32     UINT64 VcpuCount
 40     UINT64 TargetCpu
 48     UINT64 VmxCoreInitialized
 56     UINT64 HostStackVa
 64     UINT64 HostStackSize
 72     UINT64 GuestCodeVa
 80     UINT64 GuestCodePa
 88     UINT64 VmcsPlanControlsPass
 96     UINT64 VmcsPlanHostStatePass
104     UINT64 VmcsPlanGuestStatePass
112     UINT64 VmcsPlanFailureMask
120     UINT64 VmexitContextSize
128     UINT64 VmexitStubVa
136     UINT64 LaunchEnterStubVa
144     UINT64 LaunchReturnStubVa
152     UINT64 WouldExecuteVmxon
160     UINT64 WouldExecuteVmlaunch
168     UINT64 RuntimeExecuted
176     Total
```

## Flags do Stage0 Dry-Run

| Bit | Flag | Descrição |
|-----|------|-----------|
| 0   | VCPU_READY | vCPU alocado com host stack |
| 1   | VMCS_PLAN_READY | VMCS plan calculado com todos os estados OK |
| 2   | VMEXIT_PATH_READY | VM-exit path plan presente e válido |
| 3   | HOST_STACK_READY | Pelo menos um host stack alocado |
| 4   | GUEST_CODE_READY | Região de código guest alocada |
| 5   | LEGACY_BLOCKED | Stage0A/Stage0B antigos bloqueados |
| 6   | NO_LAUNCH_EXECUTED | Nenhum VMLAUNCH executado |
| 7   | WOULD_EXECUTE_VMXON | Reservado (0 nesta fase) |
| 8   | WOULD_EXECUTE_VMLAUNCH | Reservado (0 nesta fase) |
| 9   | DRY_RUN_PASS | Todas as validações passaram |

## Resultado do dry-run (no-launch, sem host stack)

```
Flags         = 0x0000000000000064
ValidationMask= 0x000000000000007F
FailureMask   = 0x0000000000000003
VcpuCount     = 20
TargetCpu     = 2
VmxCoreInit   = 1
HostStackVa   = 0x0  (não alocado — esperado em modo no-launch)
GuestCodeVa   = 0x0  (não alocado — esperado em modo no-launch)
VMCS CtrlPass = 1    (controles calculados das MSRs)
VMCS HostPass = 0    (sem host stack → HOST_RSP=0)
VMCS GuestPass= 0    (sem guest stack → GUEST_RSP=0)
VmexitCtxSize = 200
VmexitStubVa  = 0xFFFFF800DA38EB29  (válido)
LaunchEnter   = 0xFFFFF800DA38EB4A  (válido)
WouldVmxon    = 0
WouldVmlaunch = 0
Runtime       = 0
```

**FailureMask=0x3** = bit 0 (VCPU_READY) + bit 1 (VMCS_PLAN_READY) — esperado em modo no-launch puro sem alocações de runtime.

## Resultados dos testes (5/5 PASS)

```
ioctl_buffer_audit_test.exe .............. PASS (exit 0)
vcpu_state_no_launch_test.exe ............ PASS (exit 0)
vmcs_plan_no_launch_test.exe ............. PASS (exit 0)
vmexit_path_no_launch_test.exe ........... PASS (exit 0)
stage0_clean_dry_run_no_launch_test.exe .. PASS (exit 0)
```

## Build info

- SHA256 (signed, deployed): `F515C941B25E7E11F1E59748C31B62B45248E81287CCA2385A05152B946A5767`
- Tamanho: 89.600 bytes (build\appexhyper.sys)
- Nenhuma instrução VMX (VMLAUNCH, VMRESUME, VMXON) foi executada durante o build, deploy, teste ou parada.
- Símbolos: `C:\APPEXTest\symbols\appexhyper.pdb`, `C:\APPEXTest\symbols\appexhyper.map`

## Estado final do serviço

```
STATE      = STOPPED
StartType  = DEMAND_START
BinaryPath = \??\C:\APPEXTest\appexhyper.sys
```

## Riscos e rollback

- Nenhum risco introduzido — o dry-run é puramente consultivo (IOCTL METHOD_BUFFERED somente-leitura).
- Rollback: parar serviço, restaurar `appexhyper.sys` anterior (SHA256 `DAF9C50D...`) e reiniciar.
- Todos os IOCTLs destrutivos (VMLAUNCH_TEST_SAFE, etc.) permanecem bloqueados ou exigem buffer correto para travar antes de qualquer VMLAUNCH.

## Próximo passo seguro (Fase 4.6G+)

- Alocar host stack e guest code via IOCTLs existentes (ALLOC_HOST_STACK, ALLOC_GUEST_REGIONS).
- Reexecutar dry-run para validar FailureMask=0 e DRY_RUN_PASS=1.
- Com pré-requisitos satisfeitos, preparar o primeiro VMLAUNCH controlado com o novo caminho Stage0 limpo.
