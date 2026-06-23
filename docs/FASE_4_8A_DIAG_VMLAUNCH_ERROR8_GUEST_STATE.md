# Fase 4.8A-DIAG - VMLAUNCH Error 8 Guest State

## 4.8A-FIX3 - Guest Debug State and Entry-Control Dependency Audit

Data: 2026-06-22

Objetivo: investigar o `VM instruction error 8` restante com foco em `GUEST_DR7`, `GUEST_IA32_DEBUGCTL`, `GUEST_IA32_PAT`, `GUEST_IA32_EFER` e dependencias de `VM_ENTRY_CONTROLS`.

## Alteracoes

- `GUEST_DR7` passou a ser escrito explicitamente como `0x400`.
- `GUEST_IA32_DEBUGCTL` passou a ser escrito como `0x0`.
- `GUEST_IA32_PAT` passou a usar o host `IA32_PAT`.
- `GUEST_IA32_EFER` continua usando o host `IA32_EFER`.
- O IOCTL `0x842` agora retorna write/read desses campos e flags de validade.
- Foi adicionado validador de dependencias dos entry controls:
  - `VM_ENTRY_LOAD_DEBUG_CONTROLS`
  - `VM_ENTRY_IA32E_MODE_GUEST`
  - `VM_ENTRY_LOAD_IA32_PAT`
  - `VM_ENTRY_LOAD_IA32_EFER`
- `appex_full_vmcs_smoke.c`, `appex_final_prelaunch_vmcs_ept.c` e `appex_vmcs.c` foram alinhados para expor/escrever o mesmo pacote DR7/debugctl/PAT quando aplicavel.

## Build / Sign / Deploy

- Driver build: OK, 0 warnings.
- Tests build: OK, 0 warnings.
- Certificado: `CN=APPEX Test Driver 2`.
- Unsigned SHA256: `54553A5953F3BD9A92442A8263D1C1A519F1733A83205F4383E5B026F972C941`.
- Signed/deployed SHA256: `B15A52EE1C34017BD8148D041D0DD63C9B3515D854E0D20311010EDC884C4D93`.
- Deploy: `C:\APPEXTest\appexhyper.sys`.
- Simbolos: `C:\APPEXTest\symbols\appexhyper.pdb`, `C:\APPEXTest\symbols\appexhyper.map`.

## Audit 0x842 Result

Teste executado: `build\native-backend\vmlaunch_guest_state_error8_diag_test.exe`.

Resultado: PASS.

Valores principais:

- `PinCtls = 0x1F`
- `ProcCtls = 0x04006172`
- `ProcCtls2 = 0x0`
- `ExitCtls = 0x36FFB`
- `EntryCtls = 0x13FB`
- `EntryCtls bit2 load_debug = 0`
- `EntryCtls bit9 IA-32e guest = 1`
- `EntryCtls bit14 load_PAT = 0`
- `EntryCtls bit15 load_EFER = 0`
- `GuestDr7Write = 0x400`
- `GuestDr7Read = 0x400`
- `GuestDr7Valid = 1`
- `GuestIa32DebugctlWrite = 0x0`
- `GuestIa32DebugctlRead = 0x0`
- `GuestDebugctlValid = 1`
- `GuestIa32PatWrite = 0x0007010600070106`
- `GuestIa32PatRead = 0x0007010600070106`
- `GuestPatValid = 1`
- `GuestIa32EferWrite = 0xD01`
- `GuestIa32EferRead = 0xD01`
- `GuestEferValid = 1`
- `EntryControlsDependenciesValid = 1`
- `CS AR = 0xA09B`
- `LDTR AR = 0x10000`
- `VmInstructionError = 0`
- `FailureMask = 0x0`
- `NoLaunchExecuted = 1`

Interpretacao: a hipotese FIX3 de campo debug/PAT/EFER ausente foi testada e os campos agora estao presentes e validos no audit no-launch. O erro 8 persistente deve estar em outro requisito de guest state ou em uma diferenca especifica no caminho de VMLAUNCH.

## Runtime Safety

- A auditoria `0x842` nao executou `VMLAUNCH`.
- Nenhum `VMRESUME` foi executado.
- Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17 nao foram executados.
- Servico final: `APPEXHyper STOPPED`.
- Start type final: `DEMAND_START`.

