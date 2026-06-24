# Fase 4.8M-BSOD1 - EPT Map-On-Demand Crash Forensics

## Objetivo

Investigar BSOD ocorrido apos tentativa da fase 4.8M EPT Map-On-Demand. Nao executar novamente nenhum runtime ate coletar e analisar dump.

## Dump Coletado

Diretorio: `C:\APPEXTest\crash_dumps\`

Dump mais recente:

```text
062326-10406-01.dmp    2026-06-23 23:37:07    4,629,752 bytes
```

## Eventos do Windows

```text
2026-06-23 23:36:30Z  EventLog 6008 - Desligamento inesperado
2026-06-23 23:37:01Z  Kernel-Power 41 - Reinicializacao sem desligamento correto
2026-06-23 23:37:09Z  WER-SystemErrorReporting 1001
```

Bugcheck reportado pelo WER:

```text
0x000000d1 (0x0000000000000028, 0x00000000000000ff, 0x0000000000000000, 0xfffff805e2c21604)
```

## WinDbg Analysis

### Bugcheck

```text
DRIVER_IRQL_NOT_LESS_OR_EQUAL (d1)
Arg1: 0000000000000028 - memory referenced (read from NULL+0x28)
Arg2: 00000000000000ff - IRQL (HIGH_LEVEL, interrupts disabled)
Arg3: 0000000000000000 - read operation
Arg4: fffff805e2c21604 - address which referenced memory
```

### Faulting Module

```text
MODULE_NAME: appexhyper
IMAGE_NAME:  appexhyper.sys
SYMBOL_NAME: appexhyper!Appex48mEptMapOnDemandResumeStub+162
FAILURE_BUCKET_ID: DISABLED_INTERRUPT_FAULT_appexhyper!Appex48mEptMapOnDemandResumeStub
```

### Stack Trace

```text
nt!KeBugCheckEx
nt!KiBugCheckDispatch+0x69
nt!KiPageFault+0x474
appexhyper!Appex48mEptMapOnDemandResumeStub+0x162
```

### Process

```text
PROCESS_NAME: ept_map_on_dem
```

Este e o processo de teste da fase 4.8M, confirmando que o crash ocorreu DURANTE a execucao do runtime 4.8M.

### Thread Details

```text
THREAD ffffb00183bc4080 Cid 2050.1870 RUNNING on processor 2
Owning Process ffffb0018d42c100 Image: ept_map_on_dem
```

### IRQL

IRQL = 0xFF (HIGH_LEVEL). Interrupts estavam desabilitados quando o page fault ocorreu.

### Registradores no Momento do Crash

No momento do `KeBugCheckEx`:

```text
rcx=000000000000000a  (bugcheck code)
rdx=0000000000000028  (Arg1 - address referenced)
 r8=00000000000000ff  (Arg2 - IRQL)
r10=fffff805e2c21604  (faulting instruction address - ret from page fault handler)
r13=1122334455667788  (expected value - intact, guest state preserved)
```

### Disassembly do Crash Site

```asm
; appexhyper!Appex48mEptMapOnDemandResumeStub+0x15B:
fffff805e2c215fd  mov rcx, qword ptr [appexhyper!g_48mEptPtVa]

; appexhyper!Appex48mEptMapOnDemandResumeStub+0x162 (CRASH):
fffff805e2c21604  mov qword ptr [rcx+28h], rax   ; PT[5] @ offset 5*8 = 0x28
```

RCX = 0 (g_48mEptPtVa is NULL). Write to [NULL + 0x28] = [0x28] at HIGH_LEVEL IRQL.

## Causa Raiz: Bug de Ordem de Inicializacao de Globais

O codigo C definia os globais `g_48mEptPtVa`, `g_48mNewEptEntry`, `g_48mEptp` e `g_48mExpectedLoadedValue` ANTES de chamar `Appex48mResetGlobals()`. A funcao `Appex48mResetGlobals()` zera TODOS esses campos:

```c
// Antes do fix (INCORRETO):
g_48mEptPtVa = (UINT64)Appex48cAligned(pages.EptPt);
g_48mNewEptEntry = newEptEntry;
g_48mEptp = base.EptpReadback & ~(1ULL << 6);
g_48mExpectedLoadedValue = expectedValue;

Appex48mResetGlobals(pages.VmcsPa);  // ZERA TUDO!!!
VMLAUNCH  // Stub ve g_48mEptPtVa = 0, g_48mNewEptEntry = 0, etc.
```

Quando o stub tenta escrever no EPT PT[5] durante o VMEXIT:

1. `g_48mEptPtVa` = 0 -> RCX = 0
2. `mov [rcx + 0x28], rax` -> `mov [0x28], rax` -> PAGE FAULT at IRQL HIGH_LEVEL
3. BSOD 0xD1

## Bug Secundario: Reserved EPT Memory Type

Alem do bug primario, o codigo usava `0x37ULL` para os bits de permissao/memory type da EPT entry:

```c
newEptEntry = (Appex48cPa(Appex48cAligned(pages.GuestStack)) & ~0xFFFULL) | 0x37ULL;
```

`0x37 = 0b00110111`:

- bit 0 = 1 (R)
- bit 1 = 1 (W)
- bit 2 = 1 (X)
- bit 4 = 1 (MT1)
- bit 5 = 1 (MT2)

MT = bits 5:3 = 110b = 6 = **RESERVED** na especificacao Intel.

Valor correto: `0x27 = 0b00100111`:

- bit 5 = 1 (MT2)
- bit 4 = 0
- bit 3 = 0

MT = 100b = 4 = **WB** (Write-Back).

Este bug nao causou o BSOD diretamente (o crash ocorreu antes da guest tentar usar a EPT entry), mas causaria comportamento indefinido se alcancado.

## Fixes Aplicados

### Fix 1: Ordem de Globais

Movido `g_48mEptPtVa`, `g_48mNewEptEntry`, `g_48mEptp`, `g_48mExpectedLoadedValue` para DEPOIS de `Appex48mResetGlobals()`:

```c
Appex48mResetGlobals(pages.VmcsPa);

g_48mEptPtVa = (UINT64)Appex48cAligned(pages.EptPt);
g_48mNewEptEntry = newEptEntry;
g_48mEptp = base.EptpReadback & ~(1ULL << 6);
g_48mExpectedLoadedValue = expectedValue;

VMLAUNCH
```

### Fix 2: EPT Memory Type

`0x37` corrigido para `0x27` (WB):

```c
newEptEntry = (Appex48cPa(Appex48cAligned(pages.GuestStack)) & ~0xFFFULL) | 0x27ULL;
```

### Fix 3: NULL Check no Stub

Adicionado `test rcx, rcx; jz Appex48mCleanup` no ASM stub:

```asm
mov rax, QWORD PTR [g_48mNewEptEntry]
mov rcx, QWORD PTR [g_48mEptPtVa]
test rcx, rcx
jz Appex48mCleanup          ; Se NULL, vai pro cleanup em vez de crashar
mov QWORD PTR [rcx + 028h], rax
```

### Fix 4: IOCTL Audit No-Runtime

Criado `IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME` (0x850):

- Aloca backing page NonPaged
- Computa HPA com `Appex48cPa`
- Valida EPT entry (0x27, R+W+X+WB, sem reserved bits)
- Valida NONPAGED
- Valida HPA != GPA (0x5000)
- Valida HPA != VA
- Verifica INVEPT support via MSR

## Status

### Runtime 4.8M: BLOQUEADO

Nao reexecutar ate:

- [x] dump analisado
- [x] causa provavel documentada
- [x] EPT mapping audit no-runtime criado (IOCTL 0x850)
- [x] bugs corrigidos
- [ ] audit no-runtime executado e PASS
- [ ] contexto audit PASS
- [ ] docs atualizados

### APPEXHyper Service

```text
sc query APPEXHyper
STATE: RUNNING
START_TYPE: DEMAND_START
```

## Audit 4.8M-BSOD1-AUDIT1 Results

Realizado em: 2026-06-24

### Driver Build

```text
Build: build_driver.bat -> success
Sign: signtool /sm /sha1 3C795E... /fd SHA256 -> success
Deploy: C:\APPEXTest\appexhyper.sys (169984 bytes)
Service: APPEXHyper RUNNING
```

### Auditorias Padrao (no-launch/no-runtime)

| Teste | Resultado | VMLAUNCH | VMRESUME | FailureMask |
|-------|-----------|----------|----------|-------------|
| ioctl_buffer_audit_test | PASS | 0 | 0 | 0x0 |
| vmexit_stub_context_audit_no_runtime_test | PASS | 0 | 0 | 0x0 |
| open_source_guided_vmcs_audit_no_launch_test | PASS | 0 | 0 | 0x0 |

### Audit 0x850 - IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME

| Validacao | Resultado |
|-----------|-----------|
| BackingVaNonNull | PASS (0xFFFFE38C3E8FC000) |
| BackingHpaValid | PASS (0x1816FC000) |
| DoesNotUseGpaAsHpa | PASS (HPA != 0x5000) |
| DoesNotUseVaAsHpa | PASS (HPA != VA) |
| NewEptEntryNonZero | PASS (0x1816FC027) |
| LowBits=0x27 | PASS (R+W+X+WB, NOT 0x37) |
| EptMemoryTypeValid(WB) | PASS |
| NoReservedBits | PASS |
| BackingPageIsNonPaged | PASS |
| InveptCapable | PASS (Supported=1, SingleCtx=0) |
| FailureMask=0x0 | PASS |
| FinalPass | PASS |

### Fix Ordering Verification

No codigo fonte (`appex_48c_open_source_guided.c`):

```text
Line 3564: Appex48mResetGlobals(pages.VmcsPa);     // Reset primeiro
Line 3566: g_48mEptPtVa = ...;                       // Set depois do reset
Line 3567: g_48mNewEptEntry = newEptEntry;            // Set depois do reset
Line 3568: g_48mEptp = base.EptpReadback & ~(1<<6);  // Set depois do reset
Line 3569: g_48mExpectedLoadedValue = expectedValue;  // Set depois do reset
Line 3573: AppexVmlaunchSafeEnterAsm();               // VMLAUNCH - sem reset entre
```

Nenhum reset acontece entre o setup dos globais e a entrada no stub. No caminho de erro, o VMLAUNCH retorna com codigo de erro e o cleanup nao usa esses ponteiros.

No ASM stub (`vmx_helpers.asm`):

```asm
mov rcx, [g_48mEptPtVa]
test rcx, rcx
jz Appex48mCleanup          ; NULL check -> cleanup controlado
mov [rcx + 028h], rax       ; Escreve PT[5] - seguro
```

### EPT Entry Verification

```text
Entry low bits: 0x027 = 0b00100111
  bit 0 (R) = 1
  bit 1 (W) = 1
  bit 2 (X) = 1
  bit 3 (MT0) = 0
  bit 4 (MT1) = 0
  bit 5 (MT2) = 1
  bit 6 (IPAT) = 0

Memory type = bits 5:3 = 100b = 4 = WB (Write-Back)
Permissoes = R+W+X (tudo habilitado)
Sem bits reservados
Nao usa GPA (0x5000) como HPA
Nao usa VA como HPA
```

### INVEPT Observation (Audit 1)

O audit 1 mostrou `InveptSupported=1, InveptSingleContextSupported=0`. Necessario verificar all-context.

### INVEPT Fix: 4.8M-INVEPT-FIX1

Implementado em 2026-06-24:

* Adicionado `g_48mInveptType` global, setado pela C code baseado em `IA32_VMX_EPT_VPID_CAP`
* Stub le `g_48mInveptType` em vez de hardcodar type 0
* Se INVEPT falha, stub vai para cleanup (nao tenta VMRESUME)
* Audit 0x850 expandido com `InveptAllContextSupported`, `SelectedInveptType`, `RuntimeAllowedAfterInveptPolicy`

### INVEPT Caps Fix: 4.8M-INVEPT-CAPS-FIX2

Implementado em 2026-06-24:

Identificado bug critico de decodificacao de bits. O codigo anterior usava `bit 0` para INVEPT supported, `bit 1` para single-context e `bit 2` para all-context. Os bits arquiteturais corretos (Intel SDM Vol 3C, IA32_VMX_EPT_VPID_CAP) sao:

* `bit 20` = INVEPT supported
* `bit 25` = INVEPT single-context type
* `bit 26` = INVEPT all-context type

A CPU tem **ambos os tipos** suportados. O gate falso bloqueou indevidamente o runtime.

### Resultado Audit 0x850 Atualizado (INVEPT-CAPS-FIX2)

```text
EptVpidCapRaw=0xF0106F34141
INVEPT arch bits:  bit20=1  bit25=1  bit26=1
INVEPT old bits:   bit1=0   bit2=0       (decode errado)
Invept=1 SingleCtx=1 AllCtx=1
SelectedInveptType=0 (SINGLE_CONTEXT)
RuntimeAllowedAfterPolicy=1
FailureMask=0x0
FinalPass=PASS
```

### Bit Positions - Correcao

| Bit | Nome | Antigo (errado) | Correto (Intel SDM) | Valor nesta CPU |
|-----|------|-----------------|---------------------|-----------------|
| INVEPT suportado | `InveptSupported` | bit 0 (EPT bit) | **bit 20** | 1 |
| Single-context | `InveptSingleCtx` | bit 1 | **bit 25** | 1 |
| All-context | `InveptAllCtx` | bit 2 | **bit 26** | 1 |

O raw `0xF0106F34141` tem bit 0 = 1 (EPT suportado), mas bit 1 = 0 e bit 2 = 0. Os bits 20, 25 e 26 sao todos 1.

### Capability Gate (4.8M-COMPAT1)

O gate de compatibilidade agora funciona corretamente: como SingleCtx=1 e AllCtx=1, o runtime 4.8M e permitido.

### Status Runtime 4.8M

**Runtime 4.8M (IOCTL 0x84F): VMLAUNCH+EPT violation OK, VMRESUME ainda com problema.**

Com o decode corrigido:

```text
VmlaunchExecuted=1 VmlaunchSucceeded=1
FirstExitReason=0x30 (EPT violation) PASS
EPT PT[5] mapped: PASS (entry=0x39C3FB027, low bits 0x27)
INVEPT attempted=1 succeeded=1
VMRESUME: VMfail (status 0xFFFFFFFFFFFFFFFF)
FailureMask=0xE82
```

O runtime agora passa pelo gate e executa VMLAUNCH com sucesso. A EPT violation e capturada e o PT[5] e mapeado. Mas o VMRESUME ainda falha com VMfailValid.

Suspeita: INVEPT single-context pode estar falhando porque o EPTP usado no descritor nao corresponde exatamente ao EPTP ativo (possivel diferenca em bit 6 ou outros bits), ou a EPTP tem formato invalido para INVEPT.

4.8M-RERUN1: **PARCIALMENTE LIBERADO** - gate de compatibilidade removido, mas VMRESUME precisa ser corrigido. Fase separada necessaria para debugar VMfail no VMRESUME.

### SysmonDrv

SysmonDrv NAO aparece na stack e NAO e mencionado na analise. O crash foi 100% dentro de `appexhyper.sys` na funcao `Appex48mEptMapOnDemandResumeStub`. SysmonDrv provavelmente NAO e vitima neste caso - foi apenas o modulo que o Windows associou devido a heuristicas de bucket de falha. A interpretacao inicial estava incorreta - o bugcheck e 0xD1 (appexhyper), nao 0x7E (SysmonDrv).

## Arquivos Alterados

```text
driver/appexhyper/appex_48c_open_source_guided.c
  - Fix ordem de globais (lines 3566-3569 movidos apos ResetGlobals)
  - Fix EPT memory type 0x37 -> 0x27 (line 3543)
  - Adicionado Appex48mEptMapOnDemandAuditNoRuntime()

driver/appexhyper/vmx_helpers.asm
  - Adicionado NULL check em g_48mEptPtVa antes de dereferencia (lines 2871-2872)

driver/appexhyper/driver.c
  - Adicionado Appex48mEptMapOnDemandAuditNoRuntimeWrapper()
  - Adicionado case IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME

driver/appexhyper/inc/appexhyper.h
  - Adicionado IOCTL_APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_NO_RUNTIME (0x850)
  - Adicionado APPEX_48M_EPT_MAP_ON_DEMAND_AUDIT_RESULT struct
  - Adicionado flags/failure defines para audit

driver/appexhyper/inc/appex_48c_open_source_guided.h
  - Adicionado declaracao Appex48mEptMapOnDemandAuditNoRuntime()

docs/FASE_4_8M_BSOD1_EPT_MAP_ON_DEMAND_FORENSICS.md
  - Documento atual (criado)
```
