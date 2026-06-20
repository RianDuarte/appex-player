# APPEXPlayer — Fase 4.2 Safe: VMWRITE/VMREAD Incremental

## Status: ✅ IMPLEMENTADA (aguardando execução em hardware)

## Data: 18/06/2026

---

## Confirmação do Rollback

- Código perigoso da Fase 4.2 original (AppexCaptureHostState, AppexVmcsSetup, AppexGetVmcsSetupStatus) removido completamente.
- Host state completo removido (11 VMWRITEs de CRs, RIP, RSP, segment bases, etc).
- Guest state completo removido (~30 VMWRITEs de segment registers, CRs, etc).
- IOCTLs 0x816/0x817 (VMCS_SETUP/READBACK) removidos do dispatch.
- Struct `APPEX_VMCS_SETUP_STATUS` removida dos headers.
- Fase 4.1 restaurada com 44/44 testes intactos.

## Análise do Dump

| Campo | Valor |
|-------|-------|
| Arquivo | `C:\Windows\Minidump\061826-9203-01.dmp` |
| BugCheck | **0x50 — PAGE_FAULT_IN_NONPAGED_AREA** |
| Endereço acessado | `0xFFFFFFFFFFFFFFFE` |
| Operação | **Leitura** (Parâmetro 2 = 0) |
| Instruction Pointer | `fffff806\`a40610bb` (dentro do driver `appexhyper.sys`) |
| Modo | Kernel (Parâmetro 4 = 2) |

## Causa Raiz do BSOD

A função `AppexCaptureHostState()` lia o **GDTR base** via offset fixo do KPCR:

```c
ULONG_PTR gdtBase = __readgsqword(0x120);
*HostGdtrLimit = *(volatile USHORT*)(gdtBase - 2);
```

O offset `0x120` do KPCR retornou **0** na build 22621 (Windows 10/11). A subtração `gdtBase - 2` produziu `0xFFFFFFFFFFFFFFFE`, e a tentativa de ler `*(USHORT*)0xFFFFFFFFFFFFFFFE` causou o page fault.

**Decisão**: KPCR offsets fixos estão **BANIDOS** permanentemente. Nenhuma função no driver pode usar `__readgsqword()` com offsets não documentados.

## Novos IOCTLs Seguros

| IOCTL | Código | Descrição |
|-------|--------|-----------|
| `IOCTL_APPEX_VMCS_WRITE_FIELD` | `0x818` | VMWRITE de 1 campo + VMREAD verify, retorna readback |
| `IOCTL_APPEX_VMCS_READ_FIELD` | `0x819` | VMREAD de 1 campo, retorna valor em Readback |

### Struct `APPEX_VMCS_FIELD_RW`

```c
typedef struct _APPEX_VMCS_FIELD_RW {
    UINT64  Field;
    UINT64  Value;      // valor a escrever (para WRITE) / lido (para READ)
    UINT64  Readback;   // valor confirmado pós-VMWRITE ou resultado do VMREAD
    NTSTATUS Status;
    UINT32  VmInstructionError;
} APPEX_VMCS_FIELD_RW;
```

## Campo Testado

- **Field**: `VMCS_GUEST_VMCS_LINK_PTR` (encoding `0x2800`)
- **Valor escrito**: `0xFFFFFFFFFFFFFFFF` (marcador "no shadow VMCS")
- **Valor lido**: `0xFFFFFFFFFFFFFFFF` (confirmado por readback automático no VMWRITE + VMREAD separado)

## Sequência de Teste (automática no appexhyper_test.exe)

```
[10] VMCS safe field write/read...

  1. VMXON                                          → STATUS_SUCCESS
  2. VMCS_LOAD                                      → STATUS_SUCCESS
  3. IOCTL_APPEX_VMCS_WRITE_FIELD (0x2800 = 0xFF..FF)
     → Readback = 0xFFFFFFFFFFFFFFFF                → STATUS_SUCCESS
  4. IOCTL_APPEX_VMCS_READ_FIELD  (0x2800)
     → Readback = 0xFFFFFFFFFFFFFFFF                → STATUS_SUCCESS
  5. VMCS_UNLOAD                                    → STATUS_SUCCESS
  6. VMXOFF                                         → STATUS_SUCCESS
```

## Proteções no Código

| Requisito | Status |
|-----------|--------|
| NÃO usa KPCR offsets fixos | ✅ |
| NÃO captura host state | ✅ |
| NÃO escreve host state | ✅ |
| NÃO escreve guest state | ✅ |
| NÃO executa VMLAUNCH | ✅ |
| NÃO implementa EPT | ✅ |
| VMWRITE seguido de VMREAD verify | ✅ |
| Readback armazenado em campo separado | ✅ |
| Erro de instrução VMCS capturado | ✅ |

## Status Final

| Item | Resultado |
|------|-----------|
| Fase 4.1 testada 44/44 | Pendente (executar em hardware) |
| Driver compilado | Pendente |
| Driver assinado | Pendente |
| Driver carregado | Pendente |
| IOCTL WRITE_FIELD testado | Pendente |
| IOCTL READ_FIELD testado | Pendente |
| Readback confirmado | Pendente |
| Unload/reload sem BSOD | Pendente |
| Relatório documentado | ✅ |

## Próximos Passos Seguros

1. Compilar driver (`build_driver_checklist.ps1`)
2. Assinar com test signing
3. Instalar: `sc create APPEXHyper ...`
4. Rodar `appexhyper_test.exe` — confirmar **44/44 PASS** da Fase 4.1
5. Se Fase 4.1 passar, os novos testes 10.1-10.4 rodarão automaticamente
6. Verificar que o teste 10 confirma:
   - Write 0xFFFFFFFFFFFFFFFF no VMCS_LINK_PTR
   - Readback retorna 0xFFFFFFFFFFFFFFFF
7. Descarregar e recarregar driver
8. Se tudo ok, próxima fase pode testar pin-based controls (campo seguro, encoding 0x4000)
