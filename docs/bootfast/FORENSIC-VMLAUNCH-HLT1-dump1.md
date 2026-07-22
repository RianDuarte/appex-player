# FORENSIC-VMLAUNCH-HLT1-DUMP1 — appexhyper+0x2d44 Function/Line Resolution

## Objective

Resolve `appexhyper+0x2d44` to exact function, file, and line. Determine whether VMLAUNCH was reached and classify root cause.

## Dump Path

`docs/bootfast/forensics/VMLAUNCH-HLT1/071026-9703-01.dmp`

## Binary / PDB / MAP Used

| File | Path | SHA256 | Size | Timestamp |
|---|---|---|---|---|
| `appexhyper.sys` | `driver/appexhyper_official_clean/build/appexhyper.sys` | `B58B8F56040C40911A945841DC3CC21B1279509E5E1BC78F17FC12A740F47173` | 29184 | PE timestamp `6A508A3A` (10/07/2026 02:59:22) |
| `appexhyper.pdb` | `driver/appexhyper_official_clean/build/appexhyper.pdb` | `AE22E4EAA4EF6D4183A4A6DA4192EC0A75B89A9B7C3F14D0FB3E03F143FD4909` | 225280 | 10/07/2026 02:59:22 |
| `appexhyper.map` | `driver/appexhyper_official_clean/build/appexhyper.map` | `E11B2619487E02D5E6A9C1533628239714209FFEC74AF8FFB1A727EC65818D9D` | 25823 | 10/07/2026 02:59:22 |

Build info: commit `c7ecc80846b89554c5e90332550800bbba8231c1`, built `02:59:22`.

## Symbol Resolution

### WinDbg Symbol Path

`srv*;C:\Users\Rian\Desktop\appex player\driver\appexhyper_official_clean\build`

### Símbolos Carregaram

**Parcialmente**. O PDB carregou mas as funções resolveram com offsets negativos relativos a `DriverEntry` devido a aparente reorganização do linker. O MAP foi usado como fonte primária.

### appexhyper+0x2d44 → Função/Arquivo/Linha

| Resolução | Valor |
|---|---|
| **Offset do crash** | `+0x2d44` from image base |
| **Função** | `AppexHyperExecuteVmlaunchHltOnce` (RVA `0x2590`) |
| **Offset na função** | `+0x7B4` |
| **Função inline real** | `AppexHyperReadTrBaseFromGdt` (inlined em `AppexHyperExecuteVmlaunchHltOnce`) |
| **Arquivo** | `driver/appexhyper_official_clean/appexhyper_official_clean.c` |
| **Linha** | **Linha 380**: `ULONG64* gdtEntry = (ULONG64*)((ULONG_PTR)gdtr.Base + trIndex * 8);` |
| **Chamada original** | **Linha 1090**: `ULONG64 hostTrBase = AppexHyperReadTrBaseFromGdt();` |

## Disassembly Relevante (WinDbg)

```
Crash site:
fffff803c01a2d21  shr     eax,3                  ; trIndex = trSelector >> 3
fffff803c01a2d24  lea     edx,[rax*8]             ; edx = trIndex * 8 (0x40)
fffff803c01a2d2b  lea     ecx,[rdx+10h]           ; ecx = trIndex*8 + 16
fffff803c01a2d2e  movzx   eax,word ptr [rsp+78h]  ; gdtr.Limit (0x01ff = stale MSR data)
fffff803c01a2d33  cmp     ecx,eax                 ; bounds check
fffff803c01a2d35  jbe     appex+2d3c              ; pass → continue
fffff803c01a2d37  mov     r13,r15                 ; fail → return 0
fffff803c01a2d3a  jmp     appex+2d7c
fffff803c01a2d3c  mov     rcx,[rsp+80h]           ; rcx = gdtr.Base (0xfffbfffe0401ffff)
fffff803c01a2d44  mov     rax,[rdx+rcx]           ; *** CRASH *** [0x40 + 0xfffbfffe0401ffff]
```

## Register State (Context Record)

```
rax=0x0000000000000057   rbx=0x000000000401e1f2   rcx=0xfffbfffe0401ffff
rdx=0x0000000000000040   rsi=0x0000000000001000   rdi=0xffffd4010d6fd000
rip=0xfffff803c01a2d44   rsp=0xfffffb0f61dcf4e0   rbp=0xfffffb0f61dcf701
 r8=0xffffd4010ea9a540    r9=0xffffd4010d534001   r10=0xffffd40105d93d00
r11=0x0000000000001001   r12=0xffffd4010b9f9000   r13=0x0000000000001000
r14=0xffffd4010ea9a540   r15=0x0000000000000000
```

### Register Decoding

| Register | Value | Interpretation |
|---|---|---|
| `rcx` | `0xfffbfffe0401ffff` | **GDTR.Base corrompido**. Valor idêntico ao raw MSR `IA32_VMX_PROCBASED_CTLS` (0x482): Allowed0=0x0401ffff, Allowed1=0xfffbfffe. Stack stale data. |
| `rdx` | `0x40` | `trIndex * 8` = 8 * 8 = 64. TR selector = 8 (trIndex=8 → TSS entry at index 8 in GDT). |
| `rbx` | `0x401e1f2` | Possível partial MSR ou `adjustedPrimary` com bit modificado. |
| `rsi`/`r13` | `0x1000` | `PAGE_SIZE`. Tamanho de alocação. |
| `r14`/`r8` | `0xffffd4010ea9a540` | Ponteiro para `APPEXHYPER_VMLAUNCH_HLT_RESULT` (`wr`). |
| `rsp` | `0xfffffb0f61dcf4e0` | Host kernel stack (IOCTL call stack). |

## Stack Analysis

```
#07 nt!KiGeneralProtectionFault+0x343 (TrapFrame @ ...)
#08 appexhyper!AppexHyperExecuteVmlaunchHltOnce+0x7B4  ← fault site
#09 appexhyper!AppexHyperOfficialCleanDeviceControl+0x472  ← IOCTL dispatch
#10 nt!IofCallDriver+0x55
```

- A pilha NÃO está corrompida nos frames superiores (#09, #10)
- A corrupção observada no relatório anterior (`0x2004`, `0xffffffff`) era artefato do `kb` sem contexto de exceção (TrapFrame)
- Com `.cxr` (context record) o stack trace resolve corretamente para `DeviceControl`
- VMLAUNCH **nunca foi executado**

## Análise do Mecanismo de Falha

### Sequência de Eventos

1. `AppexHyperExecuteVmlaunchHltOnce` lê `IA32_VMX_PROCBASED_CTLS` (MSR 0x482) → `raw = 0xfffbfffe0401ffff`
2. `raw` é armazenado na pilha (variável local, `[rsp+80h]`)
3. O valor é extraído para `Allowed0` (0x0401ffff) e `Allowed1` (0xfffbfffe)
4. `adjustedPrimary` é calculado: `(0x80 \| 0x0401ffff) & 0xfffbfffe = 0x0401fffe`
5. Múltiplas operações ocorrem (VMXON, VMCLEAR, VMPTRLD)
6. **Linha 1075**: `AppexHyperAsmSgdt(&gdtr)` → escreve GDTR real no struct da outer function
7. **Linha 1090**: `AppexHyperReadTrBaseFromGdt()` → **INLINED** com seu próprio `gdtr` local
8. O `gdtr` do código inlinado aloca na pilha em `[rsp+78h]` (Limit) e `[rsp+80h]` (Base)
9. O slot `[rsp+80h]` AINDA contém o valor `raw` do passo 1 (não foi sobrescrito pelo SGDT inlinado)
10. O SGDT inlinado escreveu em **outro** slot de pilha (diferente do que o código lê)
11. `mov rcx, [rsp+80h]` carrega `0xfffbfffe0401ffff` como `gdtr.Base`
12. `mov rax, [rdx+rcx]` = `[0x40 + 0xfffbfffe0401ffff]` = **#GP por endereço não-canônico**

### Causa Raiz

O compilador (MSVC) **inlinou** `AppexHyperReadTrBaseFromGdt()` e o struct `gdtr` da função inlinada compartilhou o mesmo slot de pilha (`[rsp+80h]`) que anteriormente armazenou o resultado de `__readmsr(0x482)`. O `SGDT` no código inlinado não escreveu no slot esperado — seja porque o compilador alocou o struct em offset diferente, ou porque a instrução `sgdt [rcx]` da função ASM separada escreveu em localização diferente do que o código subsequente leu.

O **resultado líquido**: `gdtr.Base` contém lixo (= MSR raw value) causando #GP ao dereferenciar.

## O VMLAUNCH Chegou a Succeeded?

**Não.** O crash ocorreu em `AppexHyperReadTrBaseFromGdt()` na linha 380, que é chamada na linha 1090 — ANTES do VMLAUNCH (linha 1191). VMXON, VMCLEAR e VMPTRLD já tinham sido executados com sucesso, mas VMLAUNCH nunca foi tentado.

## Classificação da Causa Raiz

**ROOTCAUSE-A: fault em helper/tabela antes do VMLAUNCH**

O crash ocorreu durante a fase de preparação do estado VMCS (especificamente leitura de TR base para `VMCS_HOST_TR_BASE`), em um helper de acesso à GDT que foi inlinado com alocação de pilha incorreta.

### Evidências

1. O offset da falha (`+0x7B4`) está DENTRO de `AppexHyperExecuteVmlaunchHltOnce` mas ANTES do VMLAUNCH
2. A instrução `mov rax, [rdx+rcx]` acessa a GDT via `gdtr.Base + trIndex*8` (linha 380)
3. `gdtr.Base` = `0xfffbfffe0401ffff` = raw MSR 0x482 → stack slot não inicializado pelo SGDT
4. O processo `test_vmlaunch_` enviou IOCTL 0x910 e o handler estava na fase de setup de host state
5. VMLAUNCH (linha 1191) não foi executado

## Próximos Passos

1. **Fix**: `AppexHyperReadTrBaseFromGdt()` não deve ser inlinado. Adicionar `__declspec(noinline)` ou mover a lógica para um arquivo separado para prevenir reuso de stack slot.
2. **Alternativa**: Usar variável separada para `gdtr` na função inlinada com lifetime curto que force o compilador a alocar slot exclusivo.
3. **Validação**: Após fix, verificar disassembly para confirmar que `gdtr.Base` é lido da localização correta.
4. **Sem runtime** até fix aprovado por code review e verificação de disassembly offline.

## Regras

- **NÃO repetir VMLAUNCH** até fix ser validado.
- **NÃO carregar driver.**
- **NÃO chamar IOCTL.**
- **NÃO fazer commit automático.**

## Relatório Final

| # | Item | Resposta |
|---|---|---|
| 1 | Status final | **FORENSIC-PASS** |
| 2 | Dump analisado | `071026-9703-01.dmp` |
| 3 | PDB/MAP usado | `build/appexhyper.pdb` / `build/appexhyper.map` |
| 4 | Símbolos carregaram | Parcialmente (PDB com offsets relativos incorretos; MAP usado) |
| 5 | `appexhyper+0x2d44` resolveu para | `AppexHyperReadTrBaseFromGdt` (inlined) / `appexhyper_official_clean.c:380` |
| 6 | Instrução exata | `mov rax, qword ptr [rdx+rcx]` onde `rdx=0x40` (trIndex*8), `rcx=gdtr.Base` |
| 7 | Registradores relevantes | `rcx=0xfffbfffe0401ffff` (MSR raw stale), `rdx=0x40`, `rbx=0x401e1f2` |
| 8 | Stack relevante | Frame 08: `AppexHyperExecuteVmlaunchHltOnce+0x7B4`; Frame 09: `AppexHyperOfficialCleanDeviceControl+0x472` |
| 9 | Crash ocorreu antes/durante/depois do VMLAUNCH? | **Antes** |
| 10 | VMLAUNCH chegou a succeeded? | **Não** |
| 11 | VMEXIT chegou a ocorrer? | **Não** |
| 12 | HostRip/HostRsp suspeitos | **Não** (nunca alcançados) |
| 13 | GuestRip/CR3 suspeitos | **Não** (nunca usados) |
| 14 | Valor não-canônico rcx origem | **Stack stale data** — raw MSR `IA32_VMX_PROCBASED_CTLS` (0x482) leftover no slot `[rsp+80h]` |
| 15 | Causa raiz classificada | **ROOTCAUSE-A**: fault em helper/tabela antes do VMLAUNCH |
| 16 | Arquivos docs criados | `FORENSIC-VMLAUNCH-HLT1-dump1.md` (new) |
| 17 | Arquivos docs atualizados | `BOOTFAST-VMLAUNCH-HLT1-fail-bsod-forensic.md` |
| 18 | Arquivos que NÃO devem ser commitados | `driver/appexhyper_official_clean/*`, `shared/appexhyper/appexhyper_contract.h`, `tests/native-backend/test_appexhyper_vmlaunch_hlt_*.cpp`, `query`, `stop`, `docs/bootfast/forensics/VMLAUNCH-HLT1/*`, `C:\APPEXTest\*` |
| 19 | Próxima recomendação | Fix: `AppexHyperReadTrBaseFromGdt` isolado com `__declspec(noinline)`. Após fix, verificar disassembly, depois re-test offline. |
| 20 | Decisão de commit | **NÃO fazer commit. Aguardar autorização.** |
