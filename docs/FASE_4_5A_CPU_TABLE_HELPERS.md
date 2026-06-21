# Fase 4.5A — Helpers ASM para estado real da CPU

## Objetivo

Criar funções ASM seguras para ler GDTR, IDTR e TR diretamente
do processador. O MSVC x64 não fornece intrínsecos para SGDT,
SIDT e STR, sendo necessário um helper ASM.

## O que foi implementado

### 1. `vmx_helpers.asm`

Três funções em assembly x64 puro (MASM/ml64):

| Função | Instrução | Propósito |
|--------|-----------|-----------|
| `AppexAsmReadGdtr(PAPPEX_DTR)` | `sgdt [rcx]` | Lê GDTR (2 bytes limit + 8 bytes base) |
| `AppexAsmReadIdtr(PAPPEX_DTR)` | `sidt [rcx]` | Lê IDTR (2 bytes limit + 8 bytes base) |
| `AppexAsmReadTr(PUSHORT)` | `str word ptr [rcx]` | Lê seletor TR (2 bytes) |

### 2. Estruturas de dados

```c
#pragma pack(push, 1)
typedef struct _APPEX_DTR {
    USHORT  Limit;      // 2 bytes
    UINT64  Base;       // 8 bytes (em x64, SGDT/SIDT armazenam 10 bytes)
} APPEX_DTR;            // Total: 10 bytes, sem padding
#pragma pack(pop)
```

### 3. IOCTL

`IOCTL_APPEX_GET_CPU_TABLE_STATE` (0x81D)

Input: nenhum
Output: `APPEX_CPU_TABLE_STATE`

```c
typedef struct _APPEX_CPU_TABLE_STATE {
    APPEX_DTR   Gdtr;          // GDTR base + limit
    APPEX_DTR   Idtr;          // IDTR base + limit
    USHORT      TrSelector;    // TR selector
    USHORT      Reserved;
    NTSTATUS    DriverStatus;
} APPEX_CPU_TABLE_STATE;
```

### 4. IOCTL handler (`AppexGetCpuTableState`)

- Executa dentro de `__try/__except` (seguro)
- Chama os três helpers ASM
- Retorna GDTR, IDTR, TR para user-mode
- **Não requer VMXON nem VMCS**

### 5. Teste

O Test 13:
1. Chama `IOCTL_APPEX_GET_CPU_TABLE_STATE`
2. Valida GDTR base != 0
3. Valida GDTR limit >= 0x1FF (mínimo para VMX)
4. Valida IDTR base != 0
5. Valida IDTR limit >= 0x1FF
6. Valida TR selector != 0
7. Valida DriverStatus == SUCCESS

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `driver/appexhyper/vmx_helpers.asm` | **NOVO** — 3 funções ASM (SGDT/SIDT/STR) |
| `driver/appexhyper/appexhyper.vcxproj` | Adicionado `vmx_helpers.asm` como MASM include |
| `driver/appexhyper/inc/appexhyper.h` | IOCTL 0x81D, `APPEX_DTR`, `APPEX_CPU_TABLE_STATE`, declarações ASM |
| `driver/appexhyper/driver.c` | `AppexGetCpuTableState`, forward decl, IOCTL dispatch |
| `tests/native-backend/appexhyper_test.cpp` | Test 13 (GDTR/IDTR/TR) |
| `docs/FASE_4_5A_CPU_TABLE_HELPERS.md` | Esta documentação |

## Segurança

- **Sem VMXON obrigatório** — funciona sem virtualização ativa
- **Sem VMCS obrigatório** — não toca no VMCS
- **Sem alocação de pool** — apenas lê registradores da CPU
- **Sem VMLAUNCH** — instruções de leitura apenas (SGDT, SIDT, STR)
- **Protegido por `__try/__except`** — qualquer exceção é capturada
