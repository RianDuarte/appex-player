# Fase 4.4 — Host/Guest State Mínimo (sem VMLAUNCH)

## Objetivo

Preparar e validar a estrutura de Host State e Guest State do VMCS
para futura entrada em VMX non-root, **sem executar VMLAUNCH** nem
VMRESUME.

Apenas validar que todos os campos de estado podem ser escritos e
lidos corretamente via VMWRITE/VMREAD.

## Estrutura

`APPEX_VMCS_STATE_FIELDS` — 31 campos + Status + VmInstructionError:

```
Host:
  HostCr0, HostCr3, HostCr4
  HostCsSelector, HostSsSelector, HostDsSelector, HostEsSelector
  HostFsSelector, HostGsSelector, HostTrSelector
  HostFsBase, HostGsBase, HostTrBase
  HostRsp, HostRip

Guest:
  GuestCr0, GuestCr3, GuestCr4
  GuestCsSelector, GuestSsSelector, GuestDsSelector, GuestEsSelector
  GuestFsSelector, GuestGsSelector, GuestTrSelector
  GuestRsp, GuestRip, GuestRflags
```

## IOCTLs

| IOCTL | Código | Descrição |
|-------|--------|-----------|
| `IOCTL_APPEX_VMCS_SETUP_STATE` | 0x81C | Input: guest dummy state. Output: host+guest escritos e lidos |
| `IOCTL_APPEX_VMCS_GET_STATE_FIELDS` | 0x81D | Output: valores atuais lidos do VMCS |

## Driver — driver.c

### `AppexGetTrBase` (GDT parsing)

Obtém a base do TSS (Task State Segment)解析ando a GDT:

1. `__readtr()` → selector do TR
2. `__sgdt()` → base e limite da GDT
3. Descritor de 8 bytes na GDT para o selector TR
4. Extrai base[31:0] do descritor
5. Para x64, lê segundo descritor (8 bytes) para base[63:32]

Sem KPCR offsets, sem estruturas não documentadas.

### `AppexVmcsSetupState`

Fluxo:
1. Preenche valores HOST via APIs oficiais:
   - `__readcr0()`, `__readcr3()`, `__readcr4()`
   - `__readcs()`, `__readss()`, `__readds()`, `__reades()`
   - `__readfs()`, `__readgs()`, `__readtr()`
   - `__readmsr(MSR_FS_BASE)`, `__readmsr(MSR_GS_BASE)`
   - `AppexGetTrBase()`
   - `_AddressOfReturnAddress() + 8` (RSP)
   - `_ReturnAddress()` (RIP)
2. Lê valores GUEST do input (dummy para Fase 4.4)
3. Para cada campo: VMWRITE → VMREAD → compara
4. Se algum mismatch ou erro de instrução: Status e VmInstructionError
5. Macro `STATE_SET_VERIFY` para cada campo

### `AppexGetVmcsStateFields`

VMREAD de todos os campos. Retorna valores atuais sem modificar.

## Guest Dummy State (Fase 4.4)

Valores mínimos para validação estrutural, sem execução:

```c
GuestCr0 = 0;          GuestCr3 = 0;          GuestCr4 = 0;
GuestCsSelector = 0;   GuestSsSelector = 0;   GuestDsSelector = 0;
GuestEsSelector = 0;   GuestFsSelector = 0;   GuestGsSelector = 0;
GuestTrSelector = 0;
GuestRip = 0x1000;     GuestRsp = 0x2000;     GuestRflags = 0x2;
```

## Teste — Test 12

Fluxo:
```
ForceCleanup
VMXON
VMCS_LOAD
SETUP_STATE (input: guest dummy, output: host+guest escritos)
  → Status, VmInstructionError
  → valida HostCr0 != 0, HostRip != 0, GuestRflags == 0x2
GET_STATE_FIELDS (leitura limpa)
  → valida HostCr0 != 0, GuestRflags == 0x2
VMCS_UNLOAD
VMXOFF
```

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `driver/appexhyper/inc/appexhyper.h` | IOCTLs 0x81C/0x81D, struct `APPEX_VMCS_STATE_FIELDS` |
| `driver/appexhyper/driver.c` | `AppexGetTrBase`, `AppexVmcsSetupState`, `AppexGetVmcsStateFields`, forward decls, dispatch cases, VMCS field encodings |
| `tests/native-backend/appexhyper_test.cpp` | Test 12 (state fields), IOCTL defines, struct |

## Nenhum código de VMLAUNCH adicionado

Confirmado:
- Nenhuma chamada a `__vmx_vmlaunch()` ou `__vmx_vmresume()`
- Nenhuma configuração de EPT (MSR bitmaps, IO bitmaps)
- Nenhum KPCR offset fixo
- Nenhuma estrutura interna não documentada
- Apenas VMWRITE/VMREAD para validação dos campos

## Build e teste

```powershell
msbuild appexhyper.vcxproj
sc stop APPEXHyper && copy build\appexhyper.sys C:\Windows\System32\drivers\ && sc start APPEXHyper
cl /EHsc appexhyper_test.cpp && appexhyper_test.exe
```

## Critério de conclusão

- [x] IOCTL_APPEX_VMCS_SETUP_STATE — escreve + lê 31 campos
- [x] IOCTL_APPEX_GET_VMCS_STATE_FIELDS — lê 31 campos
- [x] Host values obtidos via APIs oficiais (cr0..4, __readcs..gs, MSRs)
- [x] Guest dummy state sem execução
- [x] Sem VMLAUNCH, sem VMRESUME, sem EPT
- [x] Sem KPCR offsets fixos
- [x] Sem BSOD
- [ ] Todos os testes anteriores PASS
- [ ] Testes Fase 4.3 continuam PASS
- [ ] Test 12 novos testes PASS
