# Fase 4.5B — Host Stack Dedicada Segura

## Objetivo

Alocar uma stack dedicada em pool não paginável para ser usada
futuramente como `HOST_RSP` no primeiro VMEXIT. A stack é
armazenada por processador e liberada automaticamente no unload.

## O que foi implementado

### 1. Estrutura

```c
typedef struct _APPEX_HOST_STACK_STATE {
    UINT64  StackBase;      // endereco inicial da pool
    UINT64  StackTop;       // StackBase + StackSize, alinhado 16
    UINT32  StackSize;      // 8192 bytes (2 paginas)
    NTSTATUS Status;        // STATUS_SUCCESS ou erro
} APPEX_HOST_STACK_STATE;
```

### 2. Estado por processador

Adicionado campo `PVOID HostStackAllocation` ao `APPEX_VMX_PROC_STATE`,
permitindo alocação e liberação independente por CPU.

### 3. IOCTLs

| IOCTL | Código | Propósito |
|-------|--------|-----------|
| `IOCTL_APPEX_ALLOC_HOST_STACK` | 0x820 | Aloca 2 páginas NonPagedPoolNx, retorna base/top/size |
| `IOCTL_APPEX_FREE_HOST_STACK` | 0x821 | Libera pool se alocada. Seguro chamar múltiplas vezes |
| `IOCTL_APPEX_GET_HOST_STACK_STATE` | 0x822 | Retorna estado atual sem modificar |

### 4. Cleanup

- `AppexCleanupAllVmx()` libera host stack de cada processador
- `DriverUnload()` chama `AppexCleanupAllVmx()` que inclui a stack

### 5. Teste (Test 14)

```c
GET_STACK (antes)  → StackBase==0, StackTop==0, StackSize==0
ALLOC              → base!=0, top!=0, size>=8192, top>base, top 16-byte alinhado
GET_STACK (depois) → base!=0, size>=8192
FREE               → DeviceIoControl OK
GET_STACK (depois) → StackBase==0
FREE duplo         → seguro (sem erro)
```

Não requer VMXON nem VMCS.

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `inc/appexhyper.h` | IOCTLs 0x820/0x821/0x822, struct `APPEX_HOST_STACK_STATE` |
| `driver/appexhyper/driver.c` | `HostStackAllocation` no `APPEX_VMX_PROC_STATE`, funções Alloc/Free/Get, dispatch, cleanup |
| `tests/native-backend/appexhyper_test.cpp` | Test 14 com 6 sub-testes |
| `docs/FASE_4_5B_HOST_STACK.md` | Esta documentação |

## Segurança

- **Pool não paginável** — segura para uso em IRQL elevado (VMEXIT)
- **StackTop 16-byte alinhado** — requisito da ABI x64
- **Double-free safe** — verifica NULL antes de liberar
- **Cleanup automático** — liberado no unload do driver
- **Sem VMXON/VMCS obrigatório** — funciona sem virtualização ativa
