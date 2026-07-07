# BOOTFAST-3A VMXON/VMXOFF Minimal

Status: PASS

BOOTFAST-3A adds the first real runtime step after the BOOTFAST rebase: a
CPU0-only, one-shot VMXON/VMXOFF IOCTL with no VMCS setup, no VMWRITE, no
VMLAUNCH, no VMRESUME, no guest execution, and no Android boot.

## Objective

The goal was to load APPEXHyper temporarily, run one VMXON on CPU0, immediately
run VMXOFF, clean up, close the gate, restore the hardblock, remove the service,
and delete `C:\APPEXTest\appexhyper.sys`.

This differs from 5.4J because it does not reuse the old runtime path and does
not enter a VM, resume a VM, use shared memory guest state, or attempt multiple
runtime transitions.

## Code Added

- `IOCTL_APPEX_BOOTFAST_3A_VMXON_VMXOFF` at function code `0x8F0`
- `APPEX_BOOTFAST_3A_INPUT`
- `APPEX_BOOTFAST_3A_RESULT`
- `g_Bootfast3aAllowVmxonVmxoff = 0`
- `g_Bootfast3aHardBlockAfterFailure = 1`
- `AppexBootfast3aHandleIoctl`
- `AppexBootfast3aRunVmxonVmxoffOnce`
- `tests/native-backend/test_bootfast3a_vmxon_vmxoff.cpp`

The one-shot enabled path requires an explicit acknowledgement input and always
restores `allow=0` and `hardblock=1` before returning.

## Commands And Results — First Attempt (BLOCKED by signature)

- `git status`: clean at phase start.
- `git branch --show-current`: `safety/5.4-redesign-baseline`.
- `git log --oneline -10`: BOOTFAST-2 present at `7eeafa6`.
- `sc.exe query APPEXHyper`: service absent, `1060`.
- latest minidump before: `070726-7687-01.dmp`, `07/07/2026 07:30:18`.
- `C:\Windows\MEMORY.DMP`: absent.
- `.\build_driver.bat`: PASS, output stayed under `driver\appexhyper\build`.
- `cl /EHsc test_bootfast3a_vmxon_vmxoff.cpp`: PASS.
- `test_bootfast3a_vmxon_vmxoff.exe --source-audit`: PASS.
- `sc.exe create APPEXHyper ...`: PASS.
- `sc.exe start APPEXHyper`: BLOCKED with error `577`; Windows could not verify
  the driver signature.
- `sc.exe delete APPEXHyper`: PASS.
- `C:\APPEXTest\appexhyper.sys`: removed.

**Cause**: `build\appexhyper.sys` had no Authenticode signature (`signtool verify: No signature found`).

**Fix**: Signed with existing `AppexHyperTest` test certificate (SHA1 `0F492204BBB15B52565FC1EBAE19B82D241E841E`, already in TrustedRoot/TrustedPublisher). Testsigning was already ON. No reboot required.

## Commands And Results — Second Attempt (PASS)

- `sc.exe start APPEXHyper`: **RUNNING** (STATE=4).
- `--blocked`: **PASS** (12/12, VMXON=0, VMLAUNCH=0, gate=0, hardblock=1).
- `--enabled-once` (1 vez): **PASS** (15/15):
  - VMXON attempted/succeeded: 1/1
  - VMXOFF attempted/succeeded: 1/1
  - VMLAUNCH/VMRESUME/VMWRITE: 0
  - VM-exit: 0
  - Cleanup/resources freed: 1/1
  - Gate final / hardblock final: 0 / 1
- `--post-state`: **PASS** (12/12, gate=0, hardblock=1).
- `sc.exe stop APPEXHyper`: PASS.
- `sc.exe delete APPEXHyper`: PASS.
- `C:\APPEXTest\appexhyper.sys`: removed.
- No BSOD, no freeze.
- No new minidump (last unchanged: `070726-7687-01.dmp`).
- No MEMORY.DMP.
- `sc.exe query APPEXHyper`: 1060 (service absent).

## Runtime Results

| Metric | Value |
|---|---|
| VMXON attempted | 1 |
| VMXON succeeded | 1 |
| VMXOFF attempted | 1 |
| VMXOFF succeeded | 1 |
| VMLAUNCH attempted | 0 |
| VMRESUME attempted | 0 |
| VMWRITE attempted | 0 |
| VM-exit observed | 0 |
| Cleanup completed | 1 |
| Resources freed | 1 |
| Gate final | 0 |
| Hardblock final | 1 |
| BSOD/freeze | none |
| New minidump | none |

## Post-State

- `sc.exe query APPEXHyper`: service absent, `1060`.
- `C:\APPEXTest\appexhyper.sys`: absent.
- latest minidump after: unchanged, `070726-7687-01.dmp`, `07/07/2026 07:30:18`.
- `C:\Windows\MEMORY.DMP`: absent.
- no BSOD or freeze observed.

## Risk

Resolved. The driver signed with a test certificate under Test Signing mode loaded
and executed VMXON/VMXOFF safely on CPU0. The hardblock re-engages after each run.

## Next Step

Proceed to BOOTFAST-3B planning (VMCS/VMLAUNCH with 1 HLT). See
`BOOTFAST-3B-vmcs-vmlaunch-1hlt-plan.md`.
