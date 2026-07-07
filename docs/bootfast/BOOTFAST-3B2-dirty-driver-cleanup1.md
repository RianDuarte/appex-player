# BOOTFAST-3B2 - Dirty Driver Cleanup 1

Status: cleanup reviewed.

Date: 2026-07-07

## Summary

This pass reviewed the four BOOTFAST-3B2 driver files that were previously
reported as dirty after READBACK quarantine.

At the start of this pass, the working tree was already clean and HEAD was:

- `e5ada92 BOOTFAST-3B2-READBACK-QUARANTINE1: document freeze containment and quarantine strategy`

Therefore no source revert was necessary during this pass.

No driver was loaded. No service was created. No `.sys` was copied to
`C:\APPEXTest`. No runtime test was executed. No VMXON, VMREAD, VMLAUNCH, or
VMRESUME was executed.

## Safe State

Service and driver containment:

- `sc.exe query APPEXHyper` returned `1060`
- `C:\APPEXTest\appexhyper.sys` does not exist
- broken snapshots such as
  `C:\APPEXTest\appexhyper.sys.BROKEN_AFTER_READBACK_FREEZE` remain preserved

Dumps:

- latest listed minidump remains `070726-7687-01.dmp`
- `C:\Windows\MEMORY.DMP` was not found
- no new BSOD/freeze/minidump was observed during this cleanup

## Files Audited

Audited with `git diff`:

- `driver/appexhyper/appex_bootfast_3b2_runtime.c`
- `driver/appexhyper/appex_bootfast_3b2_vmcs_audit.c`
- `driver/appexhyper/appex_bootfast_3b2_vmcs_plan.c`
- `driver/appexhyper/appex_bootfast_3b2_vmentry_diag.c`

All four had no diff against HEAD at audit time.

Decision by file:

- `appex_bootfast_3b2_runtime.c`: no dirty change present; keep HEAD
- `appex_bootfast_3b2_vmcs_audit.c`: no dirty change present; keep HEAD
- `appex_bootfast_3b2_vmcs_plan.c`: no dirty change present; keep HEAD
- `appex_bootfast_3b2_vmentry_diag.c`: no dirty change present; keep HEAD

Reverted in this pass:

- `0` files

## Grep Results

READBACK quarantine grep:

`git grep -n "0x8F3|g_Bootfast3b2AllowVmcsReadback|g_Bootfast3b2HardBlockVmcsReadback|AppexBootfast3b2RunVmcsWriteReadbackOnce|AppexBootfast3b2HandleReadbackIoctl|BOOTFAST_3B2_VMCS_READBACK|IOCTL_READBACK" -- driver/appexhyper tests/native-backend`

Result:

- zero matches

The broader grep containing `VmcsReadback` still finds older committed 51x
readback names. Those are historical/legacy symbols, not the BOOTFAST-3B2
READBACK `0x8F3` path.

VMX term grep over the four audited files found only an existing committed
`VMLAUNCH` abort reason string/constant in `appex_bootfast_3b2_runtime.c`; no
new dirty VMX instruction change was present.

## Offline Build

Command:

`cmd.exe /c ".\build_driver.bat < NUL"`

Working directory:

`C:\Users\Rian\Desktop\appex player\driver\appexhyper`

Result:

- build completed successfully with existing warnings
- output remained under `driver\appexhyper\build`
- no signing, deployment, service creation, or driver load was performed

## Offline Tests

Safe offline tests compiled and ran:

- `test_bootfast3b2_abi_layout.exe --full`
  - `passed=14 failed=0 RESULT=PASS`
- `test_bootfast3b2_vmcs_audit_offline.exe --full`
  - `passed=30 failed=0 RESULT=PASS`

No runtime or enabled test was executed.

## Final State

Before creating this document, the working tree was clean.

Creating this cleanup document intentionally leaves:

- `docs/bootfast/BOOTFAST-3B2-dirty-driver-cleanup1.md`

as an untracked documentation file until an explicit commit decision is made.

## Decision

The driver tree is ready for `BOOTFAST-3C-KNOWN-GOOD-MINIMAL-VMCS1` from a
source-clean baseline.

Do not commit automatically. Await explicit authorization.
