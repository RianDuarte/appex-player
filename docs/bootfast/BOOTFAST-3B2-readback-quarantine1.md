# BOOTFAST-3B2 - Readback Quarantine 1

Status: READBACK `0x8F3` quarantined.

Date: 2026-07-07

## Summary

The dangerous `BOOTFAST-3B2-VMCS-READBACK1-ABI-FIX1` runtime path was removed
offline after a hard freeze with no new dump. The service and deployed driver
remain contained.

No driver was loaded. No service was created. No runtime test was executed.
No VMXON, VMREAD, VMLAUNCH, or VMRESUME was executed by this quarantine pass.

## Safe State

Initial and final containment state:

- `sc.exe query APPEXHyper` returned `1060`.
- `C:\APPEXTest\appexhyper.sys` does not exist.
- `C:\APPEXTest\appexhyper.sys.BROKEN_AFTER_READBACK_FREEZE` remains preserved.
- `C:\Windows\MEMORY.DMP` does not exist.
- Latest minidump remains `070726-7687-01.dmp` from `2026-07-07 07:30:18`.

Repository:

- Branch: `safety/5.4-redesign-baseline`
- HEAD: `5e3032d BOOTFAST-3B2-AUDIT1: fix ABI layout and audit VMCS guest state`

## Removed Runtime Path

Removed/quarantined executable READBACK path:

- `IOCTL_APPEX_BOOTFAST_3B2_VMCS_READBACK`
- IOCTL function code `0x8F3`
- `AppexDeviceControl` dispatch case for `0x8F3`
- `g_Bootfast3b2AllowVmcsReadback`
- `g_Bootfast3b2HardBlockVmcsReadback`
- `AppexBootfast3b2HandleReadbackIoctl`
- `AppexBootfast3b2RunVmcsWriteReadbackOnce`
- READBACK result header used only by the dangerous runtime path
- native readback enabled test that could call `DeviceIoControl` on `0x8F3`
- readback ABI layout test tied only to the dangerous path
- build/link integration for `appex_bootfast_3b2_vmcs_readback.obj`

Files removed from the working tree:

- `driver/appexhyper/appex_bootfast_3b2_vmcs_readback.c`
- `driver/appexhyper/inc/appex_bootfast_3b2_readback_result.h`
- `tests/native-backend/test_bootfast3b2_readback_abi_layout.cpp`
- `tests/native-backend/test_bootfast3b2_vmcs_readback.cpp`

Tracked files restored to no active `0x8F3` path:

- `driver/appexhyper/inc/appexhyper.h`
- `driver/appexhyper/inc/appex_bootfast_vmx.h`
- `driver/appexhyper/driver.c`
- `driver/appexhyper/build_driver.bat`

## Preserved

Forensic documentation preserved:

- `docs/bootfast/BOOTFAST-3B2-readback-freeze-containment1.md`
- `docs/bootfast/BOOTFAST-3B2-readback-freeze-forensic1.md`
- `docs/bootfast/BOOTFAST-3B2-readback-quarantine-plan.md`

Safe offline code already committed before the READBACK failure remains intact:

- BOOTFAST-3B2 VMCS audit offline code
- BOOTFAST-3B2 runtime result ABI from `AUDIT1`
- existing BOOTFAST plans and forensic docs

## Final Grep

Command used:

`rg -n "0x8F3|BOOTFAST_3B2_VMCS_READBACK|g_Bootfast3b2AllowVmcsReadback|g_Bootfast3b2HardBlockVmcsReadback|AppexBootfast3b2RunVmcsWriteReadbackOnce|AppexBootfast3b2HandleReadbackIoctl|appex_bootfast_3b2_vmcs_readback|appex_bootfast_3b2_readback_result|IOCTL_READBACK" driver/appexhyper tests/native-backend`

Result:

- no matches in driver or tests

Docs still contain historical references to `0x8F3`, which are allowed.

## Offline Build

Command:

`cmd.exe /c ".\build_driver.bat < NUL"`

Working directory:

`C:\Users\Rian\Desktop\appex player\driver\appexhyper`

Result:

- build succeeded with existing warnings
- output generated at `driver\appexhyper\build\appexhyper.sys`
- output size: `487936` bytes
- no signing was run
- no copy to `C:\APPEXTest` was performed
- no service was created or started
- no driver was loaded

## Decision

Do not repeat the large READBACK path.

Do not reintroduce broad VMCS write/readback diagnostics behind a simple
`--enabled-once` input gate.

No commit is authorized in this phase.

## Next Action

Move to `BOOTFAST-3C-KNOWN-GOOD-MINIMAL-VMCS1` planning:

- abandon large READBACK
- do not retry VMLAUNCH on the current path
- build a smaller known-good minimal VMCS plan
- perform offline preflight before any future runtime
