# Fase 4.8A - First Clean VMLAUNCH CPUID Exit

## 4.8A-FIX3 Runtime Result

Data: 2026-06-22

Contexto: apos o audit no-launch `0x842` passar com DR7/debugctl/PAT/EFER validos, foi executada uma unica tentativa controlada de `first_vmlaunch_cpuid_exit_test.exe`.

Log salvo em:

- `C:\APPEXTest\logs\phase_4_8a_fix3_20260622_202702.log`

## Resultado

Resultado: FAIL controlado, sem BSOD e sem freeze.

Valores principais:

- `DeviceIoControl = TRUE`
- `VmxonExecuted = 1`
- `VmxonSucceeded = 1`
- `VmclearExecuted = 1`
- `VmclearSucceeded = 1`
- `VmptrldExecuted = 1`
- `VmptrldSucceeded = 1`
- `FullVmcsWritten = 1`
- `FullVmcsValidated = 1`
- `GuestRip = 0xFFFFF800DA3768F0`
- `GuestCodeBytes = 0xF4A20F`
- `GuestDr7 = 0x400`
- `GuestIa32Debugctl = 0x0`
- `GuestIa32Pat = 0x0007010600070106`
- `GuestIa32Efer = 0xD01`
- `VmEntryControls = 0x13FB`
- `Entry bit2 load_debug = 0`
- `Entry bit9 IA-32e guest = 1`
- `Entry bit14 load_PAT = 0`
- `Entry bit15 load_EFER = 0`
- `VmlaunchExecuted = 1`
- `VmlaunchSucceeded = 0`
- `VmexitReached = 0`
- `VmInstructionError = 8`
- `ExitReason = 0`
- `InstructionLength = 0`
- `FailureMask = 0x600`
- `Flags = 0x0`

Observacao: o teste tambem mostrou `Cr4Original = 0x0` e `Cr4Restored = 0xB50EF8`; isso indica lacuna de telemetria no resultado (`Cr4Original` nao foi preenchido), nao muda o fato principal de que o `VMLAUNCH` falhou antes de qualquer VMEXIT.

## Interpretacao

O FIX3 confirmou que:

- `GUEST_DR7` nao esta mais ausente.
- `GUEST_DR7 = 0x400` foi escrito e lido corretamente no audit.
- `DEBUGCTL`, `PAT` e `EFER` estao coerentes.
- `VM_ENTRY_CONTROLS = 0x13FB` nao carrega debug controls, PAT ou EFER, mas IA-32e guest esta ligado.
- As dependencias validadas no audit passaram.

Conclusao: o `VM instruction error 8` persiste mesmo com debug state e dependencias principais validadas. Proximo passo seguro: comparar o estado guest efetivamente exigido por Intel VM-entry em IA-32e sem EPT, especialmente canonicalidade/segmentos FS/GS/DS/ES com seletores RPL 3, CR0/CR4 fixed bits completos, PDPTEs se aplicavel, e diferencas entre `0x842` e a rota de VMLAUNCH.

## Build / Sign / Deploy

- Driver build: OK, 0 warnings.
- Tests build: OK, 0 warnings.
- Certificado: `CN=APPEX Test Driver 2`.
- Unsigned SHA256: `54553A5953F3BD9A92442A8263D1C1A519F1733A83205F4383E5B026F972C941`.
- Signed/deployed SHA256: `B15A52EE1C34017BD8148D041D0DD63C9B3515D854E0D20311010EDC884C4D93`.
- Deploy: `C:\APPEXTest\appexhyper.sys`.
- Simbolos: `C:\APPEXTest\symbols\appexhyper.pdb`, `C:\APPEXTest\symbols\appexhyper.map`.

## Runtime Safety

- `first_vmlaunch_cpuid_exit_test.exe` foi executado uma unica vez.
- Nenhum `VMRESUME` foi executado.
- Stage0/Stage0A/Stage0B/SAFE/Stage1/Stage2/Test17 nao foram executados.
- Sem BSOD.
- Sem freeze.
- Servico final: `APPEXHyper STOPPED`.
- Start type final: `DEMAND_START`.

