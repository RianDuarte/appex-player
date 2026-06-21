# Fase 4.5E — Primeiro VMLAUNCH Controlado (Guest HLT)

## Objetivo

Executar o primeiro `VMLAUNCH` real com guest mínimo (instrução `hlt`)
e capturar o `VMEXIT` resultante sem BSOD.

## Arquitetura do VMLAUNCH

### Fluxo de execução

```
IOCTL → AppexVmLaunchTest() → AppexVmLaunchHelper() → __vmx_vmlaunch()
                                                              │
                    ┌─────────────────────────────────────────┘
                    ▼                               (se falha)
           VMEXIT (HLT)                    retorna status de erro
                    │
                    ▼
         AppexVmExitStub()
              │
              ├─ Lê VM_EXIT_REASON, EXIT_QUALIFICATION,
              │  VM_EXIT_INSTRUCTION_LEN, GUEST_RIP, GUEST_RSP
              │
              ├─ Armazena no buffer de resultado (global)
              │
              ├─ __vmx_off()
              ├─ __writecr4(CR4 sem VMXE)
              │
              └─ RET → volta para AppexVmLaunchTest()
```

### Mecanismo de retorno do VMEXIT

O maior desafio técnico: após o VMEXIT, a CPU carrega `HOST_RIP` e
`HOST_RSP` do VMCS. O fluxo normal de `__vmx_vmlaunch()` **não
retorna** em caso de sucesso — o guest roda, o VMEXIT acontece, e a
execução continua em `AppexVmExitStub`.

Para retornar ao IOCTL handler após o VMEXIT:

1. `AppexVmLaunchHelper` chama `_AddressOfReturnAddress()` e salva
   o endereço como `HOST_RSP` no VMCS
2. `__vmx_vmlaunch()` é executado
3. Se falha → retorna normalmente com status de erro
4. Se sucesso → guest → VMEXIT → `AppexVmExitStub`
5. `AppexVmExitStub` lê informações de saída do VMCS
6. Executa `__vmx_off()` + limpa CR4.VMXE
7. Executa `RET` → o endereço de retorno aponta para o caller
   de `AppexVmLaunchHelper` (que é `AppexVmLaunchTest`)

### Estruturas

```c
typedef struct _APPEX_VMLAUNCH_RESULT {
    NTSTATUS DriverStatus;
    UINT32  VmInstructionError;
    UINT64  VmlaunchStatus;
    UINT64  VmExitReason;
    UINT64  ExitQualification;
    UINT64  VmExitInstructionLen;
    UINT64  GuestRipBefore;
    UINT64  GuestRipAfter;
    UINT64  GuestRspBefore;
    UINT64  GuestRspAfter;
} APPEX_VMLAUNCH_RESULT;
```

### IOCTL

| IOCTL | Código | Descrição |
|-------|--------|-----------|
| `IOCTL_APPEX_VMLAUNCH_TEST` | 0x828 | Executa VMLAUNCH, retorna resultado |

## Teste 17

```
ForceCleanup
VMXON
VMCS_LOAD
SETUP_CONTROLS
ALLOC_HOST_STACK
ALLOC_GUEST_REGIONS (HLT=0xF4)
SETUP_REAL_STATE
VMLAUNCH_TEST
├── VmlaunchStatus == 0 (sucesso)
├── VmInstructionError == 0
├── VmExitReason == HLT (0)
├── VmExitInstructionLen > 0
├── GuestRipAfter > GuestRipBefore
└── GuestRspAfter == GuestRspBefore
VMCS_UNLOAD
VMXOFF
FREE_HOST_STACK
FREE_GUEST_REGIONS
```

## Arquivos alterados

| Arquivo | Alteração |
|---------|-----------|
| `inc/appexhyper.h` | IOCTL 0x828, struct `APPEX_VMLAUNCH_RESULT` |
| `driver/appexhyper/driver.c` | `g_VmlaunchResultPtr`, `AppexVmExitStub` (completo), `AppexVmLaunchHelper`, `AppexVmLaunchTest`, dispatch, `VmlaunchResult` no VmxState |
| `tests/native-backend/appexhyper_test.cpp` | Test 17 |
| `docs/FASE_4_5E_PRIMEIRO_VMLAUNCH.md` | Esta documentação |

## Critério de aprovação

- Todos os testes antigos continuam PASS
- Test 17 PASS (VMLAUNCH + VMEXIT por HLT)
- Sem BSOD
- `VmExitReason == 0` (HLT)
- `VmExitInstructionLen > 0`
