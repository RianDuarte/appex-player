# BOOTFAST-3B2 - Readback Freeze Containment 1

Status: FAIL / BLOCKED.

Date: 2026-07-07

## Phase

Correct failed phase:

- `BOOTFAST-3B2-VMCS-READBACK1-ABI-FIX1`

Containment alias:

- `BOOTFAST-3B2-READBACK-FREEZE`

The PC experienced a total hard freeze during the READBACK phase and required a
manual forced reboot. This phase is not valid for PASS evidence.

No retry is authorized.

Do not execute:

- build
- signing
- service creation
- APPEXHyper start
- enabled
- VMXON
- VMLAUNCH
- VMRESUME
- VMREAD
- READBACK retry

## Elevated Check

Administrative context was confirmed:

- `net session` returned successfully.
- Result text: `Nao existem entradas na lista.`

## Service Containment

Initial service query:

- `sc.exe query APPEXHyper`
- Initial state: `STOPPED`
- Driver service existed as `KERNEL_DRIVER`.
- Win32 exit code in service state: `1077`

Containment commands:

- `sc.exe stop APPEXHyper` returned `1062` because the service was not started.
- `sc.exe config APPEXHyper start= disabled` returned success.
- `sc.exe delete APPEXHyper` returned success.

Final service query:

- `sc.exe query APPEXHyper` returned `1060`.
- Final state: APPEXHyper is not installed.

## Driver File Containment

`C:\APPEXTest\appexhyper.sys` existed before containment:

- LastWriteTime: `07/07/2026 14:24:51`
- Size: `496032`

It was renamed to:

- `C:\APPEXTest\appexhyper.sys.BROKEN_AFTER_READBACK_FREEZE`

Final loadable path:

- `C:\APPEXTest\appexhyper.sys` does not exist.

Final broken driver snapshots present:

- `appexhyper.sys.BROKEN_5_4_BSOD`
- `appexhyper.sys.BROKEN_AFTER_BOOTFAST3B_FREEZE`
- `appexhyper.sys.BROKEN_AFTER_BSOD`
- `appexhyper.sys.BROKEN_AFTER_READBACK_FREEZE`

## Dumps And Events

Forensics folder:

`C:\APPEXTest\forensics\BOOTFAST-3B2-READBACK-FREEZE`

Minidumps listed before/at containment:

- `070726-7656-01.dmp` - `07/07/2026 00:25:14` - `3765918`
- `070726-7343-01.dmp` - `07/07/2026 03:27:44` - `4852076`
- `070726-7171-01.dmp` - `07/07/2026 03:56:50` - `3504976`
- `070726-7406-01.dmp` - `07/07/2026 06:04:35` - `4710996`
- `070726-7687-01.dmp` - `07/07/2026 07:30:18` - `4928854`

Latest minidump observed:

- `C:\Windows\Minidump\070726-7687-01.dmp`

Because the exact READBACK freeze timestamp was not recorded in this containment
pass, whether a new minidump was created after the freeze is classified as
uncertain until the dump/event timeline is reviewed offline.

`C:\Windows\MEMORY.DMP` was not found by `dir C:\Windows\MEMORY.DMP`.

Collected forensics:

- `minidump_list.txt`
- `memory_dmp_list.txt`
- `system_events_last120.txt`
- `application_events_last120.txt`
- copied minidumps:
  - `070726-7171-01.dmp`
  - `070726-7343-01.dmp`
  - `070726-7406-01.dmp`
  - `070726-7656-01.dmp`
  - `070726-7687-01.dmp`

No dumps were deleted.

## Repository State

Branch:

- `safety/5.4-redesign-baseline`

HEAD during containment:

- `5e3032d BOOTFAST-3B2-AUDIT1: fix ABI layout and audit VMCS guest state`

Dirty tracked files observed:

- `driver/appexhyper/appex_bootfast_3b2_runtime.c`
- `driver/appexhyper/appex_bootfast_3b2_vmcs_audit.c`
- `driver/appexhyper/appex_bootfast_3b2_vmcs_plan.c`
- `driver/appexhyper/appex_bootfast_3b2_vmentry_diag.c`
- `driver/appexhyper/build_driver.bat`
- `driver/appexhyper/driver.c`
- `driver/appexhyper/inc/appex_bootfast_vmx.h`
- `driver/appexhyper/inc/appexhyper.h`

Untracked READBACK files observed:

- `driver/appexhyper/appex_bootfast_3b2_vmcs_readback.c`
- `driver/appexhyper/inc/appex_bootfast_3b2_readback_result.h`
- `tests/native-backend/test_bootfast3b2_readback_abi_layout.cpp`
- `tests/native-backend/test_bootfast3b2_vmcs_readback.cpp`

Containment documentation added:

- `docs/bootfast/BOOTFAST-3B2-readback-freeze-containment1.md`

## Decision

BOOTFAST-3B2-VMCS-READBACK1-ABI-FIX1 is FAIL / BLOCKED.

Containment action passed if APPEXHyper remains deleted and
`C:\APPEXTest\appexhyper.sys` remains absent from the loadable path.

No commit is authorized.

## Next Action

Perform offline forensics on:

- copied minidumps
- `system_events_last120.txt`
- `application_events_last120.txt`

No new VMX action is allowed until the freeze is explained offline.
