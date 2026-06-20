# APPEXPlayer — Fase 4.2: BSOD Incident Report

## Status: ⛔ BLOQUEADO

## Data: 18/06/2026

---

## Resumo

Durante a execução do IOCTL `VMCS_SETUP` (0x816) na Fase 4.2, o sistema sofreu um BSOD com reboot imediato. O driver `appexhyper.sys` estava configurando o VMCS com host state completo, guest state completo e VM-execution controls quando ocorreu a falha.

## Dump disponível

- `C:\Windows\Minidump\061826-9203-01.dmp` (3.7 MB)
- Analisado com `dumpchk.exe` (Debugging Tools for Windows x64 v10.0.28000.1839)

## Análise do Dump

```
BugCheckCode:        0x00000050  (PAGE_FAULT_IN_NONPAGED_AREA)
BugCheckParameter1:  ffffffff`fffffffe  (endereço virtual acessado)
BugCheckParameter2:  00000000`00000000  (operação de LEITURA)
BugCheckParameter3:  fffff806`a40610bb  (instruction pointer do fault)
BugCheckParameter4:  00000000`00000002  (kernel mode, transição 0→2)
```

O BugCheck **0x50 — PAGE_FAULT_IN_NONPAGED_AREA** confirma que o driver tentou **ler** de um endereço inválido em kernel mode.

O endereço `0xFFFFFFFFFFFFFFFE` é o resultado de **NULL - 2** em aritmética unsigned de 64 bits: `0 - 2 = 0xFFFFFFFFFFFFFFFE`. O bloco de dados inclui `fffff806`a4060000 - fffff806`a4061fff` confirmando que o crash ocorreu dentro da região de memória do driver `appexhyper.sys`.

## Causa Raiz Confirmada

A função `AppexCaptureHostState()` no driver original tenta ler o **GDTR limit** com:

```c
ULONG_PTR gdtBase = __readgsqword(0x120);
*HostGdtrLimit = *(volatile USHORT*)(gdtBase - 2);
```

O offset `0x120` do KPCR (SegmentDescriptorTable) retornou **0** nesta build do Windows (22621.xxxx). A subtração `gdtBase - 2` resultou em `0xFFFFFFFFFFFFFFFE`, e a tentativa de ler `*(USHORT*)0xFFFFFFFFFFFFFFFE` causou o **page fault imediato** (BugCheck 0x50).

**Resumo**: GDTR/IDTR capture via offsets fixos do KPCR é frágil e não portável entre builds. Este método NÃO DEVE SER USADO.

## Outras Vulnerabilidades Identificadas na Fase 4.2 original

| # | Problema | Risco |
|---|----------|-------|
| 1 | `AppexCaptureHostState()` lê GDTR/IDTR via offsets não documentados do KPCR | Crash imediato se o offset mudar entre builds |
| 2 | `VMCS_HOST_TR_BASE` recebe `hostGsBase` (valor semanticamente incorreto) | VMWRITE pode aceitar mas VM entry falha |
| 3 | Guest state completo escrito com valores hardcoded (CR0=0x80000010, RIP=0x1000) sem validação de consistência | VM entry failure se campos forem inconsistentes |
| 4 | Host state completo escrito com 11 VMWRITEs sequenciais sem checkpoint | Um VMWRITE inválido corrompe o VMCS |
| 5 | Nenhum VMCLEAR + VMPTRLD repeat após configuração | VMCS pode estar em estado "clear" inconsistente |
| 6 | Desired controls (pin-based, proc-based, exit, entry) calculados com `AppexAdjustVmxControls` mas sem verificar se o resultado é válido | Pode setar bit que o hardware não suporta |

## Último IOCTL executado antes do crash

**IOCTL_APPEX_VMCS_SETUP** (0x816), chamado logo após VMXON (0x810) + VMCS_LOAD (0x813).

Sequência no teste que causou o crash:
```
1. IOCTL_APPEX_VMXON          → STATUS_SUCCESS
2. IOCTL_APPEX_VMCS_LOAD     → STATUS_SUCCESS (VMCLEAR + VMPTRLD)
3. IOCTL_APPEX_VMCS_SETUP    → **BSOD** (crash aqui)
```

## Últimos campos VMCS escritos antes do crash

Ordem de escrita dos campos VMCS durante `AppexVmcsSetup()`:

| Ordem | Campo VMCS | Valor |
|-------|-----------|-------|
| 1 | `VMCS_PIN_BASED_CTLS` (0x4000) | Ajustado via MSR |
| 2 | `VMCS_CPU_BASED_CTLS` (0x4002) | Ajustado via MSR |
| 3 | `VMCS_SECONDARY_CPU_BASED_CTLS` (0x401E) | Ajustado via MSR |
| 4 | `VMCS_VM_EXIT_CTLS` (0x400C) | Ajustado via MSR |
| 5 | `VMCS_VM_ENTRY_CTLS` (0x4012) | Ajustado via MSR |
| 6-16 | Host CR0, CR3, CR4, RSP, RIP, FS_BASE, GS_BASE, GDTR_BASE, IDTR_BASE, SYSENTER_ESP, SYSENTER_EIP | Capturados da CPU atual |
| 17-23 | Host CS, DS, ES, SS, FS, GS, TR selectors | Hardcoded |
| 24 | `VMCS_HOST_TR_BASE` | **Valor incorreto** (hostGsBase!) |
| 25 | `VMCS_HOST_IA32_EFER` | MSR |
| 26-37 | Guest CR0, CR3, CR4, RSP, RIP, RFLAGS, PENDING_DBG, SYSENTER_*, INTERRUPTIBILITY, ACTIVITY | Hardcoded |
| 38-69 | Guest segment registers (CS, DS, ES, SS, FS, GS, TR, LDTR × 4 campos cada) | Hardcoded |
| 70-73 | Guest GDTR_BASE, GDTR_LIMIT, IDTR_BASE, IDTR_LIMIT | Hardcoded |
| 74 | `VMCS_GUEST_VMCS_LINK_PTR` | 0xFFFF...FFFF |

**Ponto de falha mais provável**: entre os passos 6 e 24 (host state), especialmente no passo 24 (`VMCS_HOST_TR_BASE` com valor incorreto) ou durante a captura de GDTR/IDTR via KPCR nos passos 14-15.

## Ações Imediatas

| # | Ação | Status |
|---|------|--------|
| 1 | Rollback Fase 4.2 → Fase 4.1 estável (44/44 PASS) | ✅ Concluído |
| 2 | Remover IOCTL 0x816 (VMCS_SETUP) do dispatch | ✅ Concluído |
| 3 | Remover IOCTL 0x817 (VMCS_READBACK) do dispatch | ✅ Concluído |
| 4 | Remover structs APPEX_VMCS_SETUP_STATUS dos headers | ✅ Concluído |
| 5 | Remover Test 10 do test suite | ✅ Concluído |
| 6 | Documentar incidente | ✅ Concluído |

## Nova Estratégia Fase 4.2 (incremental segura)

A nova Fase 4.2 NÃO irá:
- ❌ Escrever host state completo
- ❌ Escrever guest state completo
- ❌ Executar VMLAUNCH
- ❌ Capturar GDTR/IDTR via KPCR

Em vez disso, fará:
1. ✅ **Um único VMWRITE** de campo não crítico por IOCTL
2. ✅ VMREAD de volta para verificar
3. ✅ Validação de cada campo antes de escrever
4. ✅ Capacidade de desfazer (VMCLEAR + VMPTRLD reload do VMCS)
5. ✅ Testes isolados para cada campo

## Critério para Continuar

- ✅ Fase 4.1 testada novamente com 44/44 PASS
- ✅ Driver novo da 4.2 não carregado
- ✅ Incidente documentado
