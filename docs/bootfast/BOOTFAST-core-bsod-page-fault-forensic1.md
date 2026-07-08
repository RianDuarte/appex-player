# BOOTFAST-core-bsod-page-fault-forensic1

## Análise do Dump

### Ferramenta Usada
`cdb.exe` (WinDbg 10.0.28000.1839 AMD64) — disponível em Windows Kits 10 Debuggers x64.

### BugCheck
| Campo | Valor |
|-------|-------|
| **BugCheck Code** | `0x00000050` (PAGE_FAULT_IN_NONPAGED_AREA) |
| **Arg1** | `0xffffc88eac680000` — endereço de memória referenciado (stack guard page) |
| **Arg2** | `0x0000000000000000` — operação de leitura |
| **Arg3** | `0xfffff8061b6219b6` — instrução que referenciou a memória (`_chkstk+0x36`) |
| **Arg4** | `0x0000000000000002` — reservado |

### Módulo Provável
`appexhyper.sys` (SYMBOL_NAME: `appexhyper+5f3b`)

### Stack Trace (resumido)
```
nt!KeBugCheckEx
nt!MiSystemFault+0x1fd42a
nt!MmAccessFault+0x29c
nt!KiPageFault+0x369
nt!_chkstk+0x36              ← FAULT: stack probe
appexhyper+0x5f3b            ← CALLER em appexhyper.sys
```

### Offsets
- `appexhyper+0x5f3b` (dumps 1 e 2: 18:02 e 13:56)
- `appexhyper+0x5e7f` (dump 3: 03:36 — build diferente)

### Processo
- Dump 1: `appex_ioctl_te`
- Dump 2: `test_core_mini`
- Dump 3: `test_appex_5e2`

### Todos os 3 dumps de hoje (08/07/2026) são IDÊNTICOS em causa raiz
Todos crasham com `_chkstk` chamado de `appexhyper`.

## Hipótese Raiz

**Stack overflow no kernel durante dispatch de IOCTL.**

O call chain do IOCTL (I/O Manager → AppexDeviceControl → AppexDispatchIoctl → Handle_* → *Impl) consome mais stack do que o limite de kernel stack (tipicamente 12-16KB). Quando uma das funções tenta alocar seu frame local, o probe `_chkstk` toca a guard page, causando `PAGE_FAULT_IN_NONPAGED_AREA`.

### Evidências a Favor
1. `_chkstk+0x36` é o probe de pilha — confirma stack overflow
2. Appears em TODOS os 3 dumps de hoje (padrão consistente)
3. Nenhum IOCTL runtime/VMX foi chamado (apenas handlers seguros)
4. O crash ocorre durante dispatch, não durante operação runtime
5. O processo `test_appex_5e2` confirma que o crash foi durante IOCTL 0x5E2

### Evidências Contra
1. Nenhuma função individual tem > 4KB de stack (o threshold normal do `_chkstk`)
2. Pode ser um fator combinado: acumulação de frames no call chain + kernel stack pequeno

## Próximos Passos
1. Reduzir ainda mais o stack de funções no call chain
2. Verificar se `AppexHandle51hFirstLinuxVmlaunch` (com `regions[16]` de 1408 bytes) está no call chain
3. Considerar micro-driver separado para isolar o problema
