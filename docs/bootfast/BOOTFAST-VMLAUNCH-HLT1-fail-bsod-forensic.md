# BOOTFAST-VMLAUNCH-HLT1-FAIL-BSOD-FORENSIC — SYSTEM_SERVICE_EXCEPTION Containment Report

## Status

**FAIL-BSOD-CONTAINED**

Phase `BOOTFAST-VMLAUNCH-HLT1` (IOCTL 0x910) resulted in **SYSTEM_SERVICE_EXCEPTION (0x3b)** during VMLAUNCH runtime test. Full containment applied per EMERGENCY-VMLAUNCH-HLT1-BSOD-CONTAINMENT1 protocol.

## Timeline

| Event | Timestamp |
|---|---|
| Driver built | 10/07/2026 approx 02:18 (appexhyper.map) |
| Driver fresh compile | 10/07/2026 02:59:22 (timestamp 6A508A3A) |
| BSOD (bugcheck) | 10/07/2026 02:59:36.629 UTC-3 |
| Minidump saved | 10/07/2026 03:00:19 (071026-9703-01.dmp) |
| System reboot | 10/07/2026 03:00:11 (last boot) |
| Forensic containment | 10/07/2026 03:01:33 |

## Phase Context

- **Phase**: BOOTFAST-VMLAUNCH-HLT1
- **IOCTL**: 0x910 — VMLAUNCH HLT runtime test
- **Process**: `test_vmlaunch_` (the IOCTL 0x910 test harness)
- **Driver**: `appexhyper.sys` (official_clean variant, compiled at 02:59:22)
- **Last known state**: Pre-VMLAUNCH or during VMLAUNCH — crash in IOCTL handler at `appexhyper+0x2d44`

## Bugcheck Details

```
Bugcheck:  0x0000003b (SYSTEM_SERVICE_EXCEPTION)
Arg1:     0x00000000c0000005  (ACCESS_VIOLATION)
Arg2:     0xfffff803c01a2d44  (faulting instruction: appexhyper+0x2d44)
Arg3:     0xfffffb0f61dceac0  (context record)
Arg4:     0x0000000000000000
```

## Faulting Instruction (WinDbg !analyze -v)

```
appexhyper+0x2d44:
fffff803c01a2d44  mov rax, qword ptr [rdx+rcx]
```

### Register State at Fault

```
rax=0x0000000000000057  rbx=0x000000000401e1f2  rcx=0xfffbfffe0401ffff
rdx=0x0000000000000040  rsi=0x0000000000001000  rdi=0xffffd4010d6fd000
rip=0xfffff803c01a2d44  rsp=0xfffffb0f61dcf4e0  rbp=0xfffffb0f61dcf701
 r8=0xffffd4010ea9a540   r9=0xffffd4010d534001  r10=0xffffd40105d93d00
r11=0x0000000000001001  r12=0xffffd4010b9f9000  r13=0x0000000000001000
r14=0xffffd4010ea9a540  r15=0x0000000000000000
```

### Key Register Analysis

- **rcx = 0xfffbfffe0401ffff** — non-canonical kernel address; appears to be a corrupted guest physical address or VMCS field value
- **rdx = 0x40** — small positive offset, plausible field size offset
- **rbx = 0x401e1f2** — this matches the VMCS field encoding `VMCS_GUEST_RFLAGS` (0x00000682)?? No — 0x401e1f2 is `0x401e1f2` — this looks like a VMCS encoding value 0x0000401E which could be a VMCS field encoding
- **rsi = r13 = 0x1000** — PAGE_SIZE, suggests page-level operation
- **Memory access**: `[rdx+rcx]` = `[0x40 + 0xfffbfffe0401ffff]` = `0xfffbfffe0402003f` — **invalid/non-canonical address** → GP fault

### Address Calculation Analysis

`rcx = 0xfffbfffe0401ffff` has bits 47–63 set to `0xffff` but bit 47 is `1`, making this a non-canonical address in the `0xffff800000000000–0xffffffffffffffff` range. The computed effective address `0xfffbfffe0402003f` exceeds the canonical boundary.

This pattern strongly suggests:
1. A **guest physical address (GPA) or VMCS value** was loaded into `rcx` without proper canonical sign-extension
2. The code performed `[rdx + rcx]` assuming host virtual address, but `rcx` held a non-canonical value
3. The fault is a **#GP(0) (General Protection Fault)** escalated to **#PF → 0x3b**

## Stack Trace

```
00 nt!KeBugCheckEx
01 nt!KiBugCheckDispatch+0x69
02 nt!KiSystemServiceHandler+0x7c
03 nt!RtlpExecuteHandlerForException+0xf
04 nt!RtlDispatchException+0x2f3
05 nt!KiDispatchException+0x1ae
06 nt!KiExceptionDispatch+0x13c
07 nt!KiGeneralProtectionFault+0x343          ← #GP escalation
08 appexhyper+0x2d44                          ← fault site
09 0x2004                                     ← corrupt return (non-canonical)
0a 0xffffffff                                 ← corrupt return
0b-f ...                                       ← kernel addresses leaked on stack
```

**Stack is corrupt from frame 08 onward.** Return addresses `0x2004`, `0xffffffff` are invalid. The caller chain above frame 07 is unreliable, indicating the stack was already corrupted at the time of the fault or the frame pointer was overwritten.

## Faulting Module

| Property | Value |
|---|---|
| Module | `appexhyper.sys` |
| ImageBase | `0xfffff803c01a0000` |
| ImageSize | `0xc000` (49152 bytes) |
| Timestamp | `Fri Jul 10 02:59:22 2026 (6A508A3A)` |
| Fault Offset | `+0x2d44` |
| CheckSum | `0x000162B4` |
| Bucket | `AV_appexhyper!unknown_function` |

## Dump Information

| Dump | Path | Size | Status |
|---|---|---|---|
| Minidump (new) | `docs/bootfast/forensics/VMLAUNCH-HLT1/071026-9703-01.dmp` | 3,915,324 bytes | **Preserved** |
| MEMORY.DMP | `C:\Windows\MEMORY.DMP` | N/A | **Does not exist** |

## Service Containment

| Step | Result |
|---|---|
| `sc.exe query APPEXHyper` | Found (KERNEL_DRIVER, STOPPED) |
| `sc.exe stop APPEXHyper` | Already stopped (1077) |
| `sc.exe delete APPEXHyper` | **Deleted successfully** |
| `sc.exe query APPEXHyper` | **1060 — service not found** ✅ |

## C:\APPEXTest Containment

| Artifact | Status |
|---|---|
| `C:\APPEXTest\appexhyper.sys` (loadable) | **Does not exist** ✅ |
| Current active .sys variants | Renamed historical copies only |
| `appexhyper.sys` with VMCS-WRITE-HLT1 | `appexhyper.sys.LAST-PASS-VMCS-WRITE-HLT1` ✅ |
| `appexhyper.sys` with VMCS-WRITE-HLT1-FIXUP1 | `appexhyper.sys.LAST-PASS-VMCS-WRITE-HLT1-FIXUP1` ✅ |

## Event Viewer (System Event 1001)

```
BugcheckCode: 0x0000003b
BugcheckParam1: 0x00000000c0000005  (ACCESS_VIOLATION)
BugcheckParam2: 0xfffff803c01a2d44  (appexhyper+0x2d44)
BugcheckParam3: 0xfffffb0f61dceac0  (context record)
BugcheckParam4: 0x0000000000000000
DumpPath: C:\Windows\Minidump\071026-9703-01.dmp
ReportId: 7b92310b-caba-4a62-a43f-e1e8b7a8adc4
Timestamp: 10/07/2026 03:00:21 UTC-3
```

## Git Repository State

| Property | Value |
|---|---|
| Branch | `safety/5.4-redesign-baseline` |
| HEAD | `c7ecc80 BOOTFAST-VMCS-CLEAN-WRITE-HLT1: write clean VMCS controls host and guest HLT state` |
| Status | **DIRTY** — modified files and untracked files present |

### Modified (tracked)
```
M driver/appexhyper_official_clean/appexhyper_official_clean.c
M driver/appexhyper_official_clean/appexhyper_official_clean.h
M query
M shared/appexhyper/appexhyper_contract.h
M stop
```

### Untracked (new)
```
?? tests/native-backend/test_appexhyper_vmlaunch_hlt_offline.cpp
?? tests/native-backend/test_appexhyper_vmlaunch_hlt_runtime.cpp
?? docs/bootfast/forensics/VMLAUNCH-HLT1/071026-9703-01.dmp
?? docs/bootfast/forensics/VMLAUNCH-HLT1/windbg_analysis.txt
```

## Files Marked NON-COMMITTABLE

The following artifacts from the VMLAUNCH-HLT1 phase are NOT to be committed until forensics are complete:
- `driver/appexhyper_official_clean/appexhyper_official_clean.c` (build/code from 0x910 phase)
- `driver/appexhyper_official_clean/appexhyper_official_clean.h` (build/code from 0x910 phase)
- `shared/appexhyper/appexhyper_contract.h` (IOCTL 0x910 contract)
- `tests/native-backend/test_appexhyper_vmlaunch_hlt_offline.cpp` (test 0x910)
- `tests/native-backend/test_appexhyper_vmlaunch_hlt_runtime.cpp` (test 0x910)
- `query` (runtime script for 0x910)
- `stop` (runtime script for 0x910)
- `docs/bootfast/forensics/VMLAUNCH-HLT1/071026-9703-01.dmp` (dump)
- `docs/bootfast/forensics/VMLAUNCH-HLT1/windbg_analysis.txt` (WinDbg output)
- `C:\APPEXTest\*` (entire test directory)

## WinDbg Analysis

| Question | Answer |
|---|---|
| WinDbg available? | Yes (`C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\windbg.exe`) |
| WinDbg used? | **Yes** (cdb.exe console mode) |
| Commands run | `!analyze -v`, `kb`, `lmvm appexhyper` |
| Output saved | `docs/bootfast/forensics/VMLAUNCH-HLT1/windbg_analysis.txt` |

## Resultado Forense Final (FORENSIC-VMLAUNCH-HLT1-DUMP1)

Após análise completa com MAP + WinDbg + correlação de fonte:

- **appexhyper+0x2d44 = `AppexHyperReadTrBaseFromGdt()` inlined, `appexhyper_official_clean.c:380`**
- **Crash ocorreu ANTES do VMLAUNCH** — durante setup de HOST_TR_BASE
- **VMLAUNCH nunca foi executado**
- **VMEXIT não ocorreu**
- **HostRIP/HostRSP não foram usados pela CPU**
- **Causa raiz: ROOTCAUSE-A** — stack slot da variável `gdtr.Base` foi compartilhado com resultado de `__readmsr(0x482)` devido a inlining do compilador MSVC
- **Fix**: `AppexHyperReadTrBaseFromGdt` precisa de `__declspec(noinline)` para isolar seu frame de pilha do caller

Todas as suspeitas de VMEXIT/resume na lista abaixo foram **DESCARTA-DAS** — o crash é pré-VMLAUNCH, não pós-VMEXIT.

## Suspeitas Iniciais (sem corrigir — preservadas para referência)

1. **Host RIP/RSP inválido**: RIP em `appexhyper+0x2d44` é válido (dentro da imagem), mas RSP (`0xfffffb0f61dcf4e0`) retornou valores de stack corrompidos com endereços não-canônicos (`0x2004`, `0xffffffff`). O stack trace além do frame 07 é lixo.

2. **Retorno pós-VMEXIT mal implementado**: O fato do crash ocorrer durante IOCTL 0x910 (VMLAUNCH-HLT) e o processo ser `test_vmlaunch_` sugere que o **VMEXIT handler** ou o **código de resume pós-VMEXIT** retornou para um contexto inválido. O registrador `rcx` contendo `0xfffbfffe0401ffff` parece ser um **GPA (guest physical address)** que vazou no lugar de um host virtual address.

3. **Guest RIP usando kernel VA com host CR3**: O endereço em `rcx` (`0xfffbfffe0401ffff`) está no espaço de endereço do kernel. Se o guest RIP foi carregado em um registrador de propósito geral e depois usado como ponteiro, o código tentou dereferenciar um endereço guest como se fosse host — característico de **CR3 não restaurado** antes do acesso à memória guest.

4. **VM-entry invalid state não tratado**: VMLAUNCH/VMRESUME pode falhar com `VM-entry invalid state` se o VMCS não estiver configurado corretamente. Se o código após o launch tenta `VMFail` ou um caminho de erro que acessa memória guest sem verificar o estado, isso pode levar ao crash observado.

5. **VMLAUNCH retornando em caminho inesperado**: Se VMLAUNCH retornou (em vez de fazer VM entry), o código pode ter seguido um caminho que esperava estar em guest mode e tentou acessar estruturas de dados que não estavam mapeadas, corrompendo `rcx` com um valor de VMCS.

6. **Stack/calling convention de host resume**: A corrupção massiva do stack (frames 08+ mostram `0x2004`, `0xffffffff`, e endereços kernel sem sentido) sugere que o **host stack pointer** (`RSP`) não foi configurado corretamente no VMCS (HOST_RSP), ou o stack da rotina de retorno pós-VMEXIT usou um stack frame incompatível, sobrescrevendo o return address.

7. **VMEXIT handler/stub incorreto**: A falta de símbolos (`appexhyper!unknown_function`) em `+0x2d44` e o fato do crash ser um `mov rax, [rdx+rcx]` com endereço não-canônico aponta para um **acesso à memória guest** feito dentro do handler de VMEXIT sem validação ou tradução correta de endereço.

## FORENSIC-VMLAUNCH-HLT1-DUMP1 — Resultados da Análise

### Função/Arquivo/Linha Exata

`appexhyper+0x2d44` resolveu para **`AppexHyperReadTrBaseFromGdt()`** (inlined em `AppexHyperExecuteVmlaunchHltOnce`), **`appexhyper_official_clean.c:380`**.

A função é chamada na **linha 1090** (`ULONG64 hostTrBase = AppexHyperReadTrBaseFromGdt();`) durante a preparação do estado HOST_TR_BASE para VMWRITE.

### Disassembly da Falha

```
+0x2d21  shr     eax,3                    ; trIndex = trSelector >> 3
+0x2d24  lea     edx,[rax*8]              ; edx = trIndex * 8 = 0x40
+0x2d2b  lea     ecx,[rdx+10h]            ; bounds check arg
+0x2d2e  movzx   eax,word ptr [rsp+78h]   ; gdtr.Limit (stale: 0x01ff)
+0x2d33  cmp     ecx,eax                  ; bounds check passou!
+0x2d35  jbe     +0x2d3c                 
+0x2d3c  mov     rcx,[rsp+80h]            ; gdtr.Base = 0xfffbfffe0401ffff ← **STALE MSR DATA**
+0x2d44  mov     rax,[rdx+rcx]            ; *** CRASH *** [0x40 + 0xfffbfffe0401ffff]
```

### Causa Raiz

**ROOTCAUSE-A: fault em helper/tabela antes do VMLAUNCH.**

O crash ocorreu ANTES do VMLAUNCH: na linha 380 durante a leitura de TR base da GDT (chamada na linha 1090 como parte da preparação do VMCS host state).

O compilador inlinou `AppexHyperReadTrBaseFromGdt()` e sua variável `gdtr` local compartilhou o slot de pilha `[rsp+80h]` com o resultado anterior de `__readmsr(IA32_VMX_PROCBASED_CTLS (0x482))` que retornou `0xfffbfffe0401ffff`. O SGDT inlinado não escreveu no slot esperado → `gdtr.Base` = stale MSR raw → `[rdx+rcx]` = acesso não-canônico → #GP → 0x3b.

### Evidências Conclusivas

- `rcx` = `0xfffbfffe0401ffff` = exatamente o raw MSR 0x482 (Allowed0=0x0401ffff, Allowed1=0xfffbfffe)
- `rdx` = `0x40` = `trIndex * 8` (TR selector = 8 → trIndex = 8)
- `rbx` = `0x401e1f2` = `adjustedPrimary` parcialmente modificado
- VMLAUNCH **nunca foi executado** (linha 1191 não alcançada)
- VMEXIT **não ocorreu**
- HostRIP/HostRSP no VMCS foram escritos mas nunca usados pela CPU

## Regras para Próximos Passos

1. **NÃO repetir VMLAUNCH** até fix ser validado.
2. **FORENSIC-VMLAUNCH-HLT1-DUMP1** concluído — ver `FORENSIC-VMLAUNCH-HLT1-dump1.md`.
3. **Fix**: Isolar `AppexHyperReadTrBaseFromGdt` com `__declspec(noinline)` para prevenir reuso de stack slot durante inlining.
4. **NÃO carregar driver** — `sc.exe delete APPEXHyper` confirmado.
5. **NÃO chamar IOCTL** — serviço deletado, driver não carregável.

## Relatório Final

| # | Item | Resposta |
|---|---|---|
| 1 | Status final | **FAIL-BSOD-CONTAINED** |
| 2 | Serviço APPEXHyper final | **DELETED** (sc.exe retorna 1060) |
| 3 | `C:\APPEXTest\appexhyper.sys` existe | **Não** — renomeado para `.BROKEN-*` em fases anteriores; nenhum `.sys` ativo/puro presente |
| 4 | Nome para qual o .sys foi renomeado | N/A — já não existia como `appexhyper.sys` puro. O mais recente é `appexhyper.sys.LAST-PASS-VMCS-WRITE-HLT1-FIXUP1` |
| 5 | Dump novo encontrado | **Sim** |
| 6 | Caminho do dump | `docs/bootfast/forensics/VMLAUNCH-HLT1/071026-9703-01.dmp` |
| 7 | MEMORY.DMP existe | **Não** |
| 8 | Event Viewer bugcheck code/params | `0x3b`, `0xc0000005`, `0xfffff803c01a2d44`, `0xfffffb0f61dceac0`, `0x0` |
| 9 | Faulting module/function/offset | `appexhyper.sys` / `AppexHyperReadTrBaseFromGdt()` (inlined in `AppexHyperExecuteVmlaunchHltOnce`) / `+0x2d44` = `appexhyper_official_clean.c:380` |
| 10 | WinDbg usado | **Sim** (cdb.exe, console mode, 2 passes) |
| 11 | Git branch/HEAD/status | `safety/5.4-redesign-baseline` / `c7ecc80` / **DIRTY** |
| 12 | Arquivos NÃO commitáveis | `driver/appexhyper_official_clean/*`, `shared/appexhyper/appexhyper_contract.h`, `tests/native-backend/test_appexhyper_vmlaunch_hlt_*.cpp`, `query`, `stop`, `docs/bootfast/forensics/VMLAUNCH-HLT1/071026-9703-01.dmp`, `docs/bootfast/forensics/VMLAUNCH-HLT1/windbg_analysis.txt`, `docs/bootfast/forensics/VMLAUNCH-HLT1/windbg_forensic2.txt`, `C:\APPEXTest\*` |
| 13 | Próxima recomendação | **Fix approved**: Isolar `AppexHyperReadTrBaseFromGdt` com `__declspec(noinline)`. Verificar disassembly. Re-test offline. |
