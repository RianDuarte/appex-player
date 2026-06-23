# Fase 4.8C - Open-Source Guided VMLAUNCH Fix

Data: 2026-06-22

## Objetivo

Corrigir o `VM instruction error 8` persistente no primeiro `VMLAUNCH` usando projetos open-source como referência técnica, sem substituir o APPEX Hyper e sem copiar blocos de código de terceiros.

Projetos analisados como referência:

| Projeto | Uso nesta fase | Licença/risco |
|---|---|---|
| HyperPlatform | VMCS setup, control adjustment, host/guest state e segmentos | Referência arquitetural; não copiado |
| SimpleVisor | Primeiro VMLAUNCH, VMCS link pointer, host selectors mascarados e segmentos derivados da GDT | Referência arquitetural; não copiado |
| hvpp | Separação lifecycle `load_vmxon/load_vmcs/setup_host/setup_guest/vmx_leave` | Referência arquitetural; não copiado |
| gbhv | Setup coerente de guest segmentation, DR7/RFLAGS/activity state | Referência arquitetural; não copiado |
| AEHD | EPTP, entry/exit control bits, segment access-rights e modelo de EPT | GPL; somente referência conceitual/constantes públicas, sem copiar código |

## Diferenças Encontradas

| Campo VMCS / área | APPEX 4.8A anterior | Referências | Ação 4.8C |
|---|---|---|---|
| `EPT_POINTER` | Usava encoding `0x2C00` em rotas EPT antigas | SimpleVisor/AEHD/hvpp usam `0x201A` | Novo builder usa `VMCS_CTRL_EPT_POINTER = 0x201A` |
| Primary controls para EPT | Comentário/código confundia secondary activation com bits baixos (`0x60`) | EPT exige primary bit 31 `activate secondary controls` | Novo builder solicita bit 31 e valida `ActivateSecondaryControls=1` |
| CPUID exiting | Rota 4.8A não solicitava claramente bit 21 | Primeiro exit CPUID precisa `CPU_BASED_CPUID_EXITING` | Novo builder solicita e valida `CpuidExiting=1` |
| HLT fallback | HLT podia existir sem controle correspondente | Se HLT é fallback, pedir HLT exiting | Novo builder solicita e valida `HltExiting=1` |
| Guest CR3 com EPT | Usava HPA como guest CR3 em uma rota com EPT | Guest CR3 é GPA traduzida por EPT | Novo builder usa `GuestCr3=0x1000` e EPT mapeia GPA `0x1000..0x5000` para HPAs |
| EPT mappings | Mapeava principalmente GPA 0 -> backing HPA | Guest page tables também precisam tradução quando CR3 é GPA | Novo EPT mapeia code, PML4, PDPT, PD, PT e stack |
| DS/ES/FS/GS guest | Mistura de selectors host com AR forçado `0xC093` | Segment tuple deve ser coerente; segmentos não usados podem ser unusable | Novo builder marca DS/ES/FS/GS como selector 0, AR `0x10000` |
| LDTR | Unusable já era usado em diagnósticos | Referências usam LDTR unusable quando não há LDT | Mantido: selector 0, AR `0x10000` |
| TR | TR real da GDT | Referências usam TR real/TSS descriptor | Novo builder calcula base/limit/AR do descritor TSS 64-bit |
| Host selectors | Algumas rotas escreviam selectors brutos | Referências mascaram RPL/TI para host selectors | Novo builder grava host selectors com `& ~7` |
| SYSENTER host | Rota antiga tinha fallback para LSTAR/STAR | Referências escrevem valores de MSR coerentes | Novo builder escreve SYSENTER MSRs como lidos |
| VMRESUME | Não deve existir nesta fase | Primeiro launch deve parar no primeiro VMEXIT | `VmresumeExecuted=0` sempre |

## Implementação

Arquivos alterados/criados:

- `driver/appexhyper/inc/appexhyper.h`
- `driver/appexhyper/inc/appex_48c_open_source_guided.h`
- `driver/appexhyper/appex_48c_open_source_guided.c`
- `driver/appexhyper/driver.c`
- `driver/appexhyper/build_driver.bat`
- `driver/appexhyper/appex_first_vmlaunch_cpuid_exit.c` (limpeza de warnings)
- `tests/native-backend/open_source_guided_vmcs_audit_no_launch_test.cpp`
- `tests/native-backend/first_vmlaunch_cpuid_exit_test.cpp`
- `tests/native-backend/ioctl_buffer_audit_test.cpp`
- `docs/FASE_4_8C_OPEN_SOURCE_GUIDED_VMLAUNCH_FIX.md`

Novos IOCTLs:

| IOCTL | Código | Runtime? | VMLAUNCH? | VMRESUME? |
|---|---:|---|---|---|
| `IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_VMCS_AUDIT_NO_LAUNCH` | `0x843` | VMXON/VMPTRLD audit | Não | Não |
| `IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH` | `0x844` | Primeiro launch controlado | Sim, uma vez quando autorizado | Não |

Novo builder:

```c
NTSTATUS AppexBuildVmcsOpenSourceGuidedFirstLaunch(
    PAPPEX_48C_OPEN_SOURCE_GUIDED_VMCS_RESULT Result,
    APPEX_48C_PAGES *Pages);
```

Características do builder 4.8C:

- EPTP via VMCS encoding `0x201A`.
- Primary controls incluem `CPU_BASED_ACTIVATE_SECONDARY` bit 31.
- Secondary controls incluem `SECONDARY_ENABLE_EPT`.
- CPU-based controls incluem `CPUID exiting` e `HLT exiting`.
- Guest CR3 é GPA `0x1000`, não HPA.
- EPT mapeia:
  - GPA `0x0000` -> guest code backing page
  - GPA `0x1000` -> guest PML4 backing page
  - GPA `0x2000` -> guest PDPT backing page
  - GPA `0x3000` -> guest PD backing page
  - GPA `0x4000` -> guest PT backing page
  - GPA `0x5000` -> guest stack backing page
- Guest code: `CPUID; HLT; JMP $`, bytes `0F A2 F4 EB FE`.
- DS/ES/FS/GS/LDTR guest unusable com AR `0x10000`.
- TR guest calculado da GDT.
- Host selectors mascarados com `& ~7`.
- VMRESUME nunca executado.

## Build / Sign / Deploy

- Driver build: 0 errors, 0 warnings.
- Tests build: OK depois de recompilar `open_source_guided_vmcs_audit_no_launch_test.exe`, `first_vmlaunch_cpuid_exit_test.exe` e `ioctl_buffer_audit_test.exe`.
- Certificado: `CN=APPEX Test Driver 2`.
- `signtool verify /pa /v`: OK.
- PDB/MAP copiados para `C:\APPEXTest\symbols\`.
- Unsigned SHA256: `E67F3570BEF47C393B39E3860674ADB6266CF3891438B4251E5FEC46EA97C0DE`.
- Signed/deployed SHA256: `61A1D294E78C40B542FFBB8982B6CF0FD5273A7189BCBCB34B5342E484847D6D`.
- Service path: `\??\C:\APPEXTest\appexhyper.sys`.
- StartType: `DEMAND_START`.
- Final service status: `STOPPED`.

## Testes Executados

### Regressão no-launch de buffers

Log: `C:\APPEXTest\logs\48c_ioctl_buffer_audit_rerun_20260622_210359.log`

Resultado: PASS.

Observações:

- IOCTLs safe/no-launch retornaram sucesso com buffer correto.
- IOCTLs destrutivos foram testados apenas com buffer pequeno/zero.
- `IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH` foi testado apenas com buffer pequeno/zero nessa regressão.
- Nenhum VMLAUNCH/VMRESUME foi executado nessa regressão.

### Auditoria 4.8C no-launch

Log: `C:\APPEXTest\logs\48c_open_source_guided_audit_rerun_20260622_210359.log`

Resultado: PASS.

Valores principais:

```text
OpenSourceGuidedValidationPass = 1
FailureMask = 0x0
NoLaunch = 1
Runtime = 0
VMLAUNCH = 0
VMRESUME = 0
PinBasedControls = 0x1F
CpuBasedControls = 0x842061F2
SecondaryControls = 0x2
ExitControls = 0x236FFB
EntryControls = 0x93FB
EptPointerEncoding = 0x201A
EPTP = 0x3AB5FE05E
EPTP readback = 0x3AB5FE05E
GuestCR3 = 0x1000
GuestRIP = 0x0
GuestRSP = 0x6000
GuestCodeBytes = 0xFEEBF4A20F
CS AR = 0xA09B
SS AR = 0xC093
DS/ES/FS/GS/LDTR AR = 0x10000
TR selector = 0x40
TR base = 0xFFFFAA007B8B1000
TR limit = 0x67
TR AR = 0x8B
Cr4Orig = 0xB50EF8
Cr4Rest = 0xB50EF8
```

### Runtime VMLAUNCH

Incidente de execução: antes de recompilar os testes user-mode, o executável `first_vmlaunch_cpuid_exit_test.exe` ainda estava stale e chamou a rota antiga `IOCTL_APPEX_FIRST_VMLAUNCH_CPUID_EXIT` (`0x841`) em vez do novo `0x844`.

Resultado dessa tentativa stale:

```text
Sem BSOD/freeze
IOCTL retornou TRUE
VMLAUNCH executed = 1
VMLAUNCH succeeded = 0
VMEXIT reached = 0
VmInstructionError = 8
FailureMask = 0x600
Service final = STOPPED
```

Por regra de segurança da fase, nenhum segundo VMLAUNCH foi executado depois disso. Portanto:

- `IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH` ainda não foi executado.
- O teste 4.8C correto foi recompilado depois do incidente.
- A auditoria 4.8C no-launch passou depois do incidente.
- VMRESUME não foi executado.

## Finalizacao Correta

Data: 2026-06-22 21:09

Antes do runtime final, o teste `first_vmlaunch_cpuid_exit_test.cpp` foi ajustado para imprimir e validar o IOCTL antes do `DeviceIoControl`:

```text
Using IOCTL: 0x844 / IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH
```

Foi adicionado guard: se o function code calculado nao for `0x844`, o teste sai antes de chamar `DeviceIoControl`.

Binarios stale removidos/recompilados:

- `tests/native-backend/first_vmlaunch_cpuid_exit_test.exe`
- `build/native-backend/first_vmlaunch_cpuid_exit_test.exe`
- `C:\APPEXTest\first_vmlaunch_cpuid_exit_test.exe`

Executaveis novos copiados para:

- `C:\APPEXTest\first_vmlaunch_cpuid_exit_test.exe`
- `C:\APPEXTest\open_source_guided_vmcs_audit_no_launch_test.exe`

## Resultado Final 0x843

Com o `.sys` implantado SHA256 `61A1D294E78C40B542FFBB8982B6CF0FD5273A7189BCBCB34B5342E484847D6D`, o audit no-launch 4.8C foi executado novamente.

Log: `C:\APPEXTest\logs\48c_final_audit_0x843_20260622_210900.log`

Resultado: PASS.

Valores principais:

```text
OpenSourceGuidedValidationPass = 1
FailureMask = 0x0
NoLaunch = 1
Runtime = 0
VMLAUNCH = 0
VMRESUME = 0
PinBasedControls = 0x1F
CpuBasedControls = 0x842061F2
SecondaryControls = 0x2
ExitControls = 0x236FFB
EntryControls = 0x93FB
EptPointerEncoding = 0x201A
EPTP = 0x53E7E05E
EPTP readback = 0x53E7E05E
GuestCR3 = 0x1000
GuestRIP = 0x0
GuestRSP = 0x6000
GuestCodeBytes = 0xFEEBF4A20F
CS AR = 0xA09B
SS AR = 0xC093
DS/ES/FS/GS/LDTR AR = 0x10000
TR selector = 0x40
TR base = 0xFFFFAA007BBC1000
TR limit = 0x67
TR AR = 0x8B
Cr4Orig = 0xB50EF8
Cr4Rest = 0xB50EF8
```

## Resultado Final 0x844

O VMLAUNCH 4.8C correto foi executado uma unica vez via:

```text
IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH = 0x844
```

Log: `C:\APPEXTest\logs\48c_final_launch_0x844_20260622_210900.log`

Resultado: PASS.

Valores principais:

```text
Using IOCTL: 0x844 / IOCTL_APPEX_48C_OPEN_SOURCE_GUIDED_FIRST_VMLAUNCH
DeviceIoControl = TRUE
OpenSourceGuidedValidationPass = 1
SegmentValidationPass = 1
ControlsValidationPass = 1
EptTranslationPlanValid = 1
EptPointerEncodingValid = 1
VmlaunchExecuted = 1
VmlaunchSucceeded = 1
VmexitReached = 1
ExitReason = 10
ExitReasonBasic = 0xA
ExitQualification = 0x0
InstructionLength = 2
GuestRipAfterExit = 0x0
GuestRspAfterExit = 0x6000
GuestRflagsAfterExit = 0x2
VmInstructionError = 0
VmxoffExecuted = 1
VmxoffSucceeded = 1
Cr4Orig = 0xB50EF8
Cr4Rest = 0xB50EF8
FailureMask = 0x0
Flags = 0x3F
```

Controls finais do launch:

```text
PinBasedControls = 0x1F
CpuBasedControls = 0x842061F2
SecondaryControls = 0x2
ExitControls = 0x236FFB
EntryControls = 0x93FB
EPTP = 0x2D104605E
GuestCR0 = 0x80050033
GuestCR3 = 0x1000
GuestCR4 = 0xB52EF8
GuestEFER = 0xD01
HostRIP = AppexVmlaunchFirstCpuidExitStub
HostRSP = dedicated nonpaged host stack
```

Servico final:

```text
APPEXHyper = STOPPED
StartType = DEMAND_START
Path = \??\C:\APPEXTest\appexhyper.sys
```

Confirmacoes:

- `0x841` foi executado anteriormente por engano devido a binario stale; falhou controlado com `VmInstructionError=8`, sem BSOD/freeze.
- `0x844` foi executado depois da recompilacao correta e passou.
- Nenhum Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17 foi executado na finalizacao.
- `VMRESUME` nao foi executado.
- Nao houve loop de VMEXIT.
- Nenhuma segunda tentativa de `0x844` foi feita.

## Status

PASS final da fase:

- Implementacao 4.8C: PASS.
- Build/sign/deploy: PASS.
- Regressao no-launch: PASS.
- Auditoria 4.8C no-launch `0x843`: PASS.
- VMLAUNCH 4.8C `0x844`: PASS.
- CPUID confirmado por `ExitReasonBasic = 0xA`.
- Instruction length confirmado: `0x2`.
- VMXOFF no stub: PASS.
- CR4 restaurado: PASS.
- FailureMask final: `0x0`.

## Nota Pos-4.8D

Em 2026-06-22, a fase seguinte `4.8D - First Controlled VMRESUME CPUID-to-HLT` foi implementada e executada uma unica vez.

O PASS da 4.8C permanece valido:

```text
Audit 0x843 = PASS
Launch 0x844 = PASS
ExitReasonBasic = 0xA CPUID
InstructionLength = 2
FailureMask = 0
```

Resultado da 4.8D:

```text
VMLAUNCH = PASS
First VMEXIT = CPUID 0xA
VMRESUME count = 1
Second VMEXIT = CPUID 0xA, nao HLT 0xC
FailureMask = 0x800
Sem BSOD/freeze
Servico final STOPPED
```

Interpretacao: a 4.8D nao invalida a 4.8C. Ela indica um problema novo e mais estreito no caminho de `VMWRITE GUEST_RIP`/readback antes do `VMRESUME`.
