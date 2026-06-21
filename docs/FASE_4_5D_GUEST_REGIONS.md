# Fase 4.5D — Guest HLT Code + Guest Stack válidos

## Objetivo

Substituir os placeholders `GUEST_RIP=0x1000` e `GUEST_RSP=0x2000`
por regiões reais alocadas em pool não paginável, com código HLT
válido e uma stack para o guest. Ainda sem executar VMLAUNCH.

## O que foi implementado

### 1. IOCTLs

| IOCTL | Código | Propósito |
|-------|--------|-----------|
| `IOCTL_APPEX_ALLOC_GUEST_REGIONS` | 0x825 | Aloca 1 página (code) + 2 páginas (stack) NonPagedPoolNx |
| `IOCTL_APPEX_FREE_GUEST_REGIONS` | 0x826 | Libera regiões, seguro double-free |
| `IOCTL_APPEX_GET_GUEST_REGIONS` | 0x827 | Retorna estado atual |

### 2. Estrutura

```c
typedef struct _APPEX_GUEST_REGION_STATE {
    UINT64  GuestCodeBase;     // endereco do codigo HLT
    UINT64  GuestCodeRip;      // = GuestCodeBase (RIP aponta para o HLT)
    UINT64  GuestStackBase;    // base da stack guest
    UINT64  GuestStackTop;     // topo alinhado 16 bytes
    UINT32  CodeSize;          // 4096 bytes
    UINT32  StackSize;         // 8192 bytes
    NTSTATUS Status;
} APPEX_GUEST_REGION_STATE;
```

### 3. Atualização do SETUP_REAL_STATE

`AppexVmcsSetupRealState` agora:
- Verifica se `GuestCodeAllocation` e `GuestStackAllocation` existem
- Usa endereços reais para `GUEST_RIP` e `GUEST_RSP`
- Se regiões não alocadas, retorna `STATUS_DEVICE_NOT_READY`

### 4. Cleanup

`AppexCleanupAllVmx()` libera guest code/stack de cada processador
sob lock (mesmo padrão do host stack).

### 5. Teste 16

```
GET (antes) → GuestCodeBase==0
ALLOC       → code!=0, stack!=0, CodeRip==CodeBase, StackTop>StackBase, aligned
SETUP_REAL  → GuestRip real != 0, GuestRsp real != 0
GET_REAL    → confirmar RIP/RSP
FREE        → OK
FREE duplo  → seguro
GET (depois) → GuestCodeBase==0
```

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `inc/appexhyper.h` | IOCTLs 0x825/0x826/0x827, struct `APPEX_GUEST_REGION_STATE` |
| `driver/appexhyper/driver.c` | Defines de tamanho, campos no `APPEX_VMX_PROC_STATE`, funções Alloc/Free/Get, dispatch, SETUP_REAL_STATE atualizado, cleanup |
| `tests/native-backend/appexhyper_test.cpp` | Test 16 |
| `docs/FASE_4_5D_GUEST_REGIONS.md` | Esta documentação |

## Segurança

- **Pool não paginável** — segura para uso em qualquer IRQL
- **GuestStackTop alinhado 16** — requisito ABI x64
- **HLT write-once** — 0xF4 escrito na alocação
- **Double-free safe** — verifica NULL antes de liberar
- **Cleanup automático** — liberado no unload do driver
- **Sem VMLAUNCH** — apenas preparação de memória
